// BOOT の event と、共通仕様 v0.2.5 の再起動要因（P9・P12。共通仕様 #38・#51）。
//
// 1. 対応表が出す文字列が、schemas/common.schema.json の reset_reason の列挙にすべて入っている
// 2. ターゲット版の対応表（src/platform/esp32/esp32_infra.cpp の kResetRows）の全行について BOOT の event を作り、
//    build の tests/boot_events.jsonl に書き出す。Schema の検査は tests/system/boot_schema.py が行う
#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <regex>
#include <span>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "app/node.hpp"
#include "drivers/sensor_io.hpp"
#include "drivers/ui_io.hpp"
#include "infra/reset_cause.hpp"
#include "support/fakes.hpp"

namespace node::app {
namespace {

using C = infra::PlatformResetCause;
using test::json_value;

constexpr std::array<std::pair<std::string_view, C>, 12> kCauses{{{"PowerOn", C::PowerOn},
                                                                  {"External", C::External},
                                                                  {"Software", C::Software},
                                                                  {"Panic", C::Panic},
                                                                  {"InterruptWatchdog", C::InterruptWatchdog},
                                                                  {"TaskWatchdog", C::TaskWatchdog},
                                                                  {"OtherWatchdog", C::OtherWatchdog},
                                                                  {"Brownout", C::Brownout},
                                                                  {"PowerGlitch", C::PowerGlitch},
                                                                  {"DeepSleep", C::DeepSleep},
                                                                  {"CpuLockup", C::CpuLockup},
                                                                  {"Unknown", C::Unknown}}};

std::string read_file(const std::filesystem::path& p) {
  std::ifstream in(p);
  std::stringstream ss;
  ss << in.rdbuf();
  return ss.str();
}

std::vector<std::string> schema_reset_reasons() {
  const std::string s = read_file(std::filesystem::path(NODE_IOTSPEC_DIR) / "schemas" / "common.schema.json");
  std::vector<std::string> out;
  const std::size_t def = s.find("\"reset_reason\": {");
  if (def == std::string::npos) return out;
  const std::size_t open = s.find('[', s.find("\"enum\"", def));
  const std::size_t close = s.find(']', open);
  if (open == std::string::npos || close == std::string::npos) return out;
  const std::string list = s.substr(open, close - open);
  const std::regex item("\"([a-z_]+)\"");
  for (std::sregex_iterator it(list.begin(), list.end(), item), end; it != end; ++it) out.push_back((*it)[1].str());
  return out;
}

TEST(BootEvent, EveryResetReasonIsInTheCommonSchema) {
  const std::vector<std::string> allowed = schema_reset_reasons();
  ASSERT_EQ(allowed.size(), 7U) << "common.schema.json の reset_reason の列挙が読めない";
  for (const auto& [name, cause] : kCauses) {
    const std::string reason(infra::reset_reason_of(cause));
    EXPECT_NE(std::find(allowed.begin(), allowed.end(), reason), allowed.end()) << name << " → " << reason;
  }
  std::cout << "[reset_reason] schema: " << allowed.size() << " 件、対応表: " << kCauses.size() << " 件\n";
}

TEST(BootEvent, WritesBootForEveryTargetResetRow) {
  const std::string source =
      read_file(std::filesystem::path(NODE_IOTSPEC_DIR) / ".." / ".." / "src/platform/esp32/esp32_infra.cpp");
  const std::regex row(R"re(\{ESP_RST_[A-Z_]+, C::([A-Za-z]+), "(ESP_RST_[A-Z_]+)"\})re");
  std::ofstream out(NODE_BOOT_EVENTS_FILE, std::ios::trunc);
  ASSERT_TRUE(out.is_open());
  int n = 0;
  for (std::sregex_iterator it(source.begin(), source.end(), row), end; it != end; ++it) {
    const std::string cause_name = (*it)[1].str();
    const std::string platform_reason = (*it)[2].str();
    const auto* const cause = std::find_if(kCauses.begin(), kCauses.end(),
                                           [&](const auto& c) { return c.first == cause_name; });
    ASSERT_NE(cause, kCauses.end()) << cause_name;

    test::FakeClock clock;
    test::FakeTimeSync sync;
    test::FakeNetwork network;
    test::FakeRandom rng;
    test::FakeMqttLink link;
    test::CapturingLog log;
    const domain::DeviceRegistry registry(std::span<domain::ISensor* const>{},
                                          std::span<const domain::ActuatorBinding>{});
    drivers::SensorIo sensor_io{registry.sensors()};
    drivers::UiIo ui_io{registry.ui()};
    NodeConfig cfg{};
    cfg.reset_reason = infra::reset_reason_of(cause->second);
    cfg.platform_reason = platform_reason;
    Node node(cfg, registry, sensor_io, ui_io, link, network, sync, clock, rng, log);
    ASSERT_TRUE(node.start());
    for (int i = 0; i < 10; ++i) {
      clock.advance(10);
      node.tick();
    }
    const auto events = link.on("event");
    ASSERT_FALSE(events.empty()) << platform_reason;
    EXPECT_EQ(json_value(events[0].payload, "code"), "BOOT");
    EXPECT_EQ(json_value(events[0].payload, "reset_reason"), cfg.reset_reason);
    EXPECT_EQ(json_value(events[0].payload, "platform_reason"), platform_reason);
    out << events[0].payload << '\n';
    ++n;
  }
  EXPECT_EQ(n, 16) << "kResetRows の行が読めない（行を足したら、この数も直す）";
  std::cout << "[boot] 書き出した BOOT: " << n << " 件\n";
}

}  // namespace
}  // namespace node::app
