// SHT31（SHT3x-DIS。温度・相対湿度）の I2C の命令と応答だけを再現する Wokwi のカスタムチップ（P10 の決定 #151）。
// Wokwi の部品の一覧に SHT31 がないため。考え方は P8a のフェイク（src/drivers/fake/fake_sht31.hpp）と同じ。
//
// 出典：Sensirion「Datasheet SHT3x-DIS」December 2022 - Version 7。節・表の番号はこの資料のもの。
// - アドレス 0x44（ADDR を logic low。3.4 節 表8）
// - 命令は 16 ビット（4 章）。単発計測・高い再現性・クロックストレッチなし 0x2400（4.3 節 表9）、ソフトリセット 0x30A2（4.9 節 表14）
// - 計測の結果は温度 2 バイト・CRC、相対湿度 2 バイト・CRC の 6 バイト（4.4 節）。単発計測の結果は1回だけ読める
// - クロックストレッチなしでは、計測が終わる前の読み出しのヘッダに NACK を返す（4.4 節）。計測時間は tMEAS,h の typ 12.5 ms（2.2 節 表4）
// - ソフトリセットから idle までの tSR の最大 1.5 ms（2.2 節 表4）の間は、命令を受けない（NACK を返す）
// - CRC-8 は多項式 0x31、初期値 0xFF、入出力の反転なし、最後の XOR 0x00（4.12 節 表20）
//
// 返す生値は決まった値：S_T 0x608C（24716）、S_RH 0x6666（26214）。4.13 節の式で 21.000 ℃・40.000 %RH になる。
// BME280 のチップ（約 25.1 ℃）と区別できるようにした（docs/quality.md「Wokwi の SHT31」）。
#include <stdint.h>
#include <string.h>

#include "wokwi-api.h"

#define ADDR 0x44
#define RAW_T 0x608C
#define RAW_RH 0x6666
#define MEASURE_NS 12500000ULL    // tMEAS,h typ 12.5 ms
#define SOFT_RESET_NS 1500000ULL  // tSR max 1.5 ms

typedef struct {
  uint8_t cmd[2];
  int cmd_len;
  int measuring;
  uint64_t measure_start_ns;
  uint64_t reset_ns;
  int resetting;
  uint8_t out[6];
  int out_len;
  int out_index;
} chip_t;

static uint8_t crc8(uint8_t msb, uint8_t lsb) {
  uint8_t crc = 0xFF;
  const uint8_t data[2] = {msb, lsb};
  for (int i = 0; i < 2; i++) {
    crc ^= data[i];
    for (int bit = 0; bit < 8; bit++) {
      crc = (crc & 0x80) ? (uint8_t)((crc << 1) ^ 0x31) : (uint8_t)(crc << 1);
    }
  }
  return crc;
}

static void put_word(uint8_t* p, uint16_t v) {
  p[0] = (uint8_t)(v >> 8);
  p[1] = (uint8_t)(v & 0xFF);
  p[2] = crc8(p[0], p[1]);
}

// 計測時間がたっていれば、結果を読める状態にする
static void update(chip_t* c) {
  const uint64_t now = get_sim_nanos();
  if (c->resetting && now - c->reset_ns >= SOFT_RESET_NS) {
    c->resetting = 0;
  }
  if (c->measuring && now - c->measure_start_ns >= MEASURE_NS) {
    c->measuring = 0;
    put_word(&c->out[0], RAW_T);
    put_word(&c->out[3], RAW_RH);
    c->out_len = 6;
    c->out_index = 0;
  }
}

static void run_command(chip_t* c, uint16_t cmd) {
  if (cmd == 0x30A2) {  // ソフトリセット
    c->measuring = 0;
    c->out_len = 0;
    c->resetting = 1;
    c->reset_ns = get_sim_nanos();
  } else if (cmd == 0x2400) {  // 単発計測・高い再現性・クロックストレッチなし
    c->measuring = 1;
    c->measure_start_ns = get_sim_nanos();
    c->out_len = 0;
  }
}

static bool on_connect(void* user_data, uint32_t address, bool read) {
  (void)address;
  chip_t* c = user_data;
  update(c);
  if (c->resetting) {
    return false;
  }
  if (read) {
    return c->out_len > 0;  // 結果がなければ NACK（計測中を含む）
  }
  c->cmd_len = 0;
  return true;
}

static uint8_t on_read(void* user_data) {
  chip_t* c = user_data;
  if (c->out_index >= c->out_len) {
    return 0xFF;
  }
  const uint8_t b = c->out[c->out_index++];
  if (c->out_index >= c->out_len) {
    c->out_len = 0;  // 単発計測の結果は1回だけ
    c->out_index = 0;
  }
  return b;
}

static bool on_write(void* user_data, uint8_t data) {
  chip_t* c = user_data;
  if (c->cmd_len < 2) {
    c->cmd[c->cmd_len++] = data;
  }
  if (c->cmd_len == 2) {
    run_command(c, (uint16_t)((c->cmd[0] << 8) | c->cmd[1]));
    c->cmd_len = 3;  // 同じ書き込みの続きのバイトは受け流す
  }
  return true;
}

static void on_disconnect(void* user_data) { (void)user_data; }

void chip_init(void) {
  static chip_t chip;
  memset(&chip, 0, sizeof chip);
  const i2c_config_t config = {
      .user_data = &chip,
      .address = ADDR,
      .scl = pin_init("SCL", INPUT),
      .sda = pin_init("SDA", INPUT),
      .connect = on_connect,
      .read = on_read,
      .write = on_write,
      .disconnect = on_disconnect,
  };
  i2c_init(&config);
}
