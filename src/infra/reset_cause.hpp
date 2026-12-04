// リセット要因と、BOOT の detail.reset_reason（7値）への対応（基本設計書 第6章「リセット要因の対応」、P6 の決定 #100・#112）。
// 機器に依らない列挙をここに置き、ESP-IDF の esp_reset_reason() の値からの変換は platform/esp32 が受け持つ。
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace node::infra {

/// @brief 機器に依らないリセット要因（ESP-IDF の esp_reset_reason_t の区別をそのまま持つ）。
enum class PlatformResetCause : std::uint8_t {
  PowerOn,            ///< 電源投入（ESP_RST_POWERON）
  External,           ///< 外部のリセットピン（ESP_RST_EXT）
  Software,           ///< ソフトウェアのリセット（ESP_RST_SW）
  Panic,              ///< 例外・パニック（ESP_RST_PANIC）
  InterruptWatchdog,  ///< 割り込みのウォッチドッグ（ESP_RST_INT_WDT）
  TaskWatchdog,       ///< タスクのウォッチドッグ（ESP_RST_TASK_WDT）
  OtherWatchdog,      ///< そのほかのウォッチドッグ（ESP_RST_WDT）
  Brownout,           ///< 電圧低下（ESP_RST_BROWNOUT）
  PowerGlitch,        ///< 電源のグリッチ（ESP_RST_PWR_GLITCH）
  DeepSleep,          ///< ディープスリープからの復帰（ESP_RST_DEEPSLEEP）
  CpuLockup,          ///< CPU のロックアップ（ESP_RST_CPU_LOCKUP。二重例外）
  Unknown,            ///< そのほか（ESP_RST_UNKNOWN・USB・JTAG・SDIO・eFuse など）
};

/// @brief BOOT の detail.reset_reason の値（基本設計書 第6章の表。Panic は共通仕様 v0.2.5 #51 で watchdog）。
///
/// 共通仕様 v0.2.5 #51 の原則：software は意図した再起動（コマンドによる再起動・OTA など）だけ。
/// ソフトウェアの異常による再起動（パニック・CPU のロックアップ・ウォッチドッグ）は watchdog。
/// @param cause リセット要因
/// @return power_on・pin・software・watchdog・brownout・low_power・unknown のどれか
constexpr std::string_view reset_reason_of(PlatformResetCause cause) {
  // PlatformResetCause の並びの順（基本設計書 第6章の表）
  constexpr std::array<std::string_view, 12> kReasons{
      "power_on",  // PowerOn
      "pin",       // External
      "software",  // Software
      "watchdog",  // Panic（ソフトウェアの異常による再起動は watchdog。共通仕様 v0.2.5 #51）
      "watchdog",  // InterruptWatchdog
      "watchdog",  // TaskWatchdog
      "watchdog",  // OtherWatchdog
      "brownout",  // Brownout
      "brownout",  // PowerGlitch
      "low_power", // DeepSleep
      "watchdog",  // CpuLockup（二重例外。ソフトウェアの異常による再起動なので watchdog。共通仕様 v0.2.5 #51）
      "unknown",   // Unknown
  };
  const auto i = static_cast<std::size_t>(cause);
  return i < kReasons.size() ? kReasons[i] : std::string_view{"unknown"};
}

}  // namespace node::infra
