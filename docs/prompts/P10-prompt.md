# 作品02 フェーズ P10：Wokwi の配線図に SHT31 を足す（#151）

P8 で SHT31 を構成表に足したとき、Wokwi の配線図とカスタムチップを足さなかったため、Wokwi の `boot_readings` が PR #9 から不合格になっている（#151）。P10 はこれを直す。**製品のコード（`src/`・`firmware/`）とシナリオの判定条件は変えない。**

## はじめに読むもの

1. `CLAUDE.md`
2. `docs/open-questions.md` の #121・#127・#151、#140・#141（SHT31 のチャネルと読み方）
3. `wokwi/`（`diagram.json`・`wokwi.toml`・`chips/bme280.chip.*`・`chips/bh1750.chip.*`・`scenarios/`）、`tools/wokwi.sh`
4. `src/drivers/sht31.*` と `src/drivers/fake/fake_sht31_device.*`（P8a。データシートの出典つき）

## P10 で決めたこと（open-questions に写す）

| 論点 | 決定 |
|---|---|
| #151 直し方 | 案1：SHT31 のカスタムチップ（`wokwi/chips/sht31.chip.c`・`.json`）を作り、配線図の I2C0（アドレス 0x44）につなぐ。案2（シナリオの待つ条件を変える）は採らない。配線図が実機の構成表と食い違ったままになり、初期化の失敗を見逃す判定になるため |
| チップが返す値 | `FakeSht31Device` と同じ考えで、データシートのコマンド（単発計測・高い再現性・クロックストレッチなし）・応答（温度・湿度の各2バイト＋CRC-8）を再現する。返す生値は、BME280 のチップの気温・湿度と区別できる決まった値にし（例：25.0℃・50%RH に当たる生値は避ける）、`docs/quality.md` に値と換算後の値を書く |
| 再発の防止 | 構成表の機器と Wokwi の配線図の部品が対応していることを確かめる試験を足す（`tools/` のスクリプトで、`src/config/hw_table.hpp` の I2C の機器のアドレスと `wokwi/diagram.json`・`chips/` を突き合わせる）。CI の host ジョブで流す |

## P10 で作るもの

1. main から `fix/wokwi-sht31` を切る
2. SHT31 のカスタムチップと配線図への追加（上の決定）。WASM にビルドでき、`wokwi-cli lint` が通ること
3. 構成表と配線図の突き合わせの試験（上の決定）。わざと配線図から SHT31 を外すと失敗することも確かめ、PR に載せる
4. `boot_readings` のシナリオで、OLED の基準の画像やシリアルの期待に SHT31 の値が影響するなら、その更新（判定の条件そのものは変えない）。基準の画像を更新したら、io が見て確かめるまでコミットしない
5. open-questions の #151 を「決定」にし、README・`docs/quality.md`・`docs/test-spec.md` の Wokwi の記述を直す

## 完了条件

1. `git diff --stat main...fix/wokwi-sht31 -- src firmware` が空
2. Wokwi の4本のシナリオが Mac で合格。CI もラベル `wokwi` を付けて1回流して合格（`boot_readings` の `"read_errors":0` が出ることを PR に載せる）
3. 突き合わせの試験が CI で合格し、SHT31 を外すと失敗することを確かめてある
4. ほかの検査（CTest・契約テスト・broker_restart・`tools/quality.sh all`・ESP-IDF のビルド・QEMU）が合格
5. Wokwi で使ったシミュレーションの時間を PR に載せる（無料枠の目安を更新）

PR は `gh pr create` で作り、マージはしない。

## 止まって相談すること

- SHT31 を足しても `boot_readings` が通らず、原因が SHT31 以外にあるとき
- 基準の画像の更新が要るとき（io が見て確かめるため）
- Wokwi の Custom Chips API でデータシートの応答を再現できないとき
