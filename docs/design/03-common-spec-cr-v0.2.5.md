# 共通仕様 v0.2.5 変更案（作品02の P9 から）

2026-12-04 · @io

**提案中（v0.2.5 の候補）。採用されたら、作品02が追従する。**

共通仕様 v0.2.4 の中では決まらない点が3つある。どれも P9（v0.2.4 への追従）で見つけ、作品02の open-questions で「申し送り」にした（#7・#150・#142）。作品02の中では吸収せず、v0.2.5 の候補として iot-common-spec で扱ってほしい。

作品02は、仕様より先に決まりを入れない。採用されるまで、下の表の「作品02の今の対応」のまま動く。採用されたら、作品02が v0.2.5 に追従する。

| # | 問題 | 推奨 | 影響 | 作品02の今の対応 |
| --- | --- | --- | --- | --- |
| CR-1 | 異常による再起動（パニック・HardFault）を、reset_reason のどの値にするかが決まっていない。作品01は `watchdog`、作品02は `software` で、作品の間で食い違う | `software` は意図した再起動だけ。ソフトウェアの異常による再起動は `watchdog` という原則を、第6章に入れる | 02 | `ESP_RST_PANIC` を `software` にしている（#7） |
| CR-2 | MQTT で直接送る BOOT の `detail` に、診断用の項目を足してよいかが、文面だけでは分からない | 項目の名前を1つ決める：`platform_reason`（文字列、任意） | 02、04 | `detail.platform_reason` を送っている（#150） |
| CR-3 | `profiles/mcu-cpp-01.yaml` に、作品02が P8 で足した SHT31 の2チャネルがない | プロファイルに `temp_aux`・`humidity_aux`（周期 2000ms）を足す | 02、03、04、代役 | 7チャネルを送っている。プロファイルは5チャネルのまま（#142） |

UART のゴールデン（`uart/golden/`、35件）は、3件のどれを採っても1バイトも変わらない（各 CR の「iot-common-spec 側の変更」に、確かめた結果を書いた）。

---

## CR-1：リセット要因の割り当ての原則

### 背景

BOOT の `detail.reset_reason` は、v0.2.2（#38）で7つの値に決まった。

- spec.md 第6章の BOOT の行：「`detail.reset_reason` に再起動要因（unknown／power_on／pin／watchdog／software／brownout／low_power。v0.2.2で列挙）」
- `schemas/common.schema.json` の `reset_reason`：同じ7値の列挙

ただし、決まっているのは値の一覧だけである。**どんな再起動をどの値にするか**は書かれていない。特に、ソフトウェアの異常で起きた再起動（パニック・HardFault など）が `watchdog` なのか `software` なのかが決まっていない。

### 現状

作品01と作品02で、同じ種類の出来事に別の値を付けている。

| 作品 | 異常が起きたときの流れ | reset_reason |
| --- | --- | --- |
| 作品01（STM32F401） | HardFault の専用の処理を持たない。ST の startup の雛形（`startup_stm32f401xe.s`）では、HardFault は `Default_Handler` の無限ループに入る。止まったままなので IWDG（独立ウォッチドッグ）が切れて再起動し、RCC_CSR の IWDGRSTF から `watchdog` になる（作品01の `bsp/stm32f4/reset_decode.c`） | `watchdog` |
| 作品02（ESP32-S3） | ESP-IDF のパニックの処理が再起動し、`esp_reset_reason()` が `ESP_RST_PANIC` を返す。作品02の対応表（`src/infra/reset_cause.hpp`）はこれを `software` にしている | `software` |

この食い違いのため、作品04の画面では、同じ「プログラムが落ちた」が、作品01では watchdog、作品02では software と表示される。

作品02のそのほかの値：

- タスク・割り込みのウォッチドッグ（`ESP_RST_TASK_WDT`・`ESP_RST_INT_WDT`・`ESP_RST_WDT`）は `watchdog`
- `esp_restart()` による再起動（`ESP_RST_SW`）は `software`。ただし作品02は今、自分から `esp_restart()` を呼ばない

### 選択肢

| 案 | 内容 | 良い点 | 困る点 |
| --- | --- | --- | --- |
| A | `software` は意図した再起動（コマンドによる再起動・OTA など）だけにする。ソフトウェアの異常による再起動（パニック・HardFault・ウォッチドッグ）は `watchdog` にする | 値の一覧は変わらない。作品01は今のまま。作品02は1行で済む | `watchdog` の中で「パニック」と「ウォッチドッグ」を区別できない（区別は CR-2 の `platform_reason` で補える） |
| B | 異常による再起動を `software` にする | 作品02は今のまま | 作品01は、IWDG による再起動が HardFault のせいか、ただの停止のせいかを RCC_CSR から区別できない。区別するには HardFault の処理と、再起動をまたいで残る記録を作品01に足す必要がある |
| C | 新しい値（例：`fault`）を足す | 意味がいちばんはっきりする | 列挙が変わる。v0.2.4 の受信側は、Schema の検査で新しい値の電文を捨てる。UART の reset_reason の番号（7）とゴールデンも足すことになる |

### 推奨

**A。** 値の一覧を変えずに、作品の間の食い違いをなくせる。変えるのは作品02の1行だけである。

A を採ると、作品02で `software` になるのは「意図した再起動」だけになる。作品02は今、意図した再起動を持たない。そのため当面は、将来足すコマンドによる再起動と OTA だけが `software` になる。

### 推奨を採ったときの iot-common-spec 側の変更

| 対象 | 変更 |
| --- | --- |
| spec.md | 第6章の BOOT の行に、原則を1文足す。例：「`software` は意図した再起動（コマンドによる再起動・OTA など）に限る。ソフトウェアの異常による再起動（パニック・HardFault・ウォッチドッグ）は `watchdog` とする（v0.2.5）」 |
| Schema | 変えない（7値の列挙のまま）。`common.schema.json` の `reset_reason` の description に、上の原則を短く足してもよい |
| samples | 足さない。値の一覧が変わらないので、今の valid（`event__boot`・`event__boot_reset_reason_watchdog_via_uart`）と invalid（`event__boot_unknown_reset_reason`・`event__boot_reset_reason_is_number`）で足りる |
| ゴールデン | 変わらない。reset_reason を持つのは 30番（DIAG、reset_reason 3）と 33番（BOOT、from 3 = watchdog）の2件で、値の対応（3 = watchdog）は同じ |
| 契約テスト | 変えない。mcu-c-01 の `boot_reset_reason` は from が 0〜6 であることを見るだけで、どの値を選ぶかは見ない |
| 代役 | 変えない。mcu_cpp_01 は BOOT を `power_on` で送り、mcu_c_01 はシナリオの `reset_reason` を送る。どちらも異常による再起動を起こさない |
| open-questions | 1行足す（決定の記録） |

### 各作品への影響

| 作品 | 影響 |
| --- | --- |
| 作品01 | なし（もともと `watchdog`） |
| 作品02 | 対応表の1行（`ESP_RST_PANIC` → `watchdog`）と、そのテストを変える。`src/infra/reset_cause.hpp` の1行、`tests/unit/reset_cause_test.cpp` の1組。対応表の16行で作る BOOT の内訳は、watchdog 3 → 4、software 2 → 1 になる |
| 作品03 | なし（MQTT の BOOT をそのまま受ける。UART の変換も変わらない） |
| 作品04 | コードの変更はない。表示の意味がそろう |

### 互換性

値の一覧が変わらないので、v0.2.4 の電文はすべて v0.2.5 でも通る。受信側の変更も要らない。

ただし、作品02が v0.2.5 に追従する前に送った BOOT の `software` には、パニックによる再起動が混ざっている。履歴を読むときは、`detail.platform_reason`（CR-2）が `ESP_RST_PANIC` かどうかで見分けられる。

---

## CR-2：MQTT で直接送る BOOT の `detail` に足す診断用の項目

### 背景

v0.2.2 の #38 は、BOOT の `detail` について次のように決めた。

> MQTTのeventでは、BOOTのときに限り `detail` を `{"reset_reason": "<文字列>"}` だけにする（`from_state`・`to_state` は付けない）。

（spec.md 第7章「変換の決め事（v0.2.2）」の「BOOTのリセット要因（#38）」。iot-common-spec の open-questions #38 にも同じ文がある）

この文は、次の2つから「作品03が UART の BOOT を MQTT に変換するときの決まり」と読める。

- 書かれている場所が、UART の変換の節（第7章）である
- かっこの中の `from_state`・`to_state` は、UART の EVENT を変換したときにだけ付く項目である（第7章「変換の決め事（v0.2.1）」の「状態名」）

一方で、文面だけを読むと「MQTT の BOOT はすべて `reset_reason` だけ」とも読める。そう読むと、MQTT で直接送る作品02も対象になる。

### 現状

- 作品02は、BOOT の `detail` に `platform_reason` も入れている。値は ESP-IDF の列挙の名前（例：`{"reset_reason": "power_on", "platform_reason": "ESP_RST_POWERON"}`）。7値に丸める前の要因を残し、作品04などで診断に使えるようにするため
- event の Schema（`schemas/event.schema.json`）は、`detail` を `"type": "object"` とし、BOOT のときは `reset_reason` だけを検査する。ほかの項目は禁止していない。そのため作品02の BOOT は v0.2.4 の Schema に合う（作品02の P9 で、対応表の16行すべての BOOT を検査して不合格0件）
- 受信側が知らない項目をどう扱うかは、BOOT の `detail` については書かれていない

### 選択肢

| 案 | 内容 | 良い点 | 困る点 |
| --- | --- | --- | --- |
| A | 診断用の項目を自由に足してよいとし、受信側は知らない項目を無視する | 作品ごとに好きな項目を足せる | 名前と型が決まらないので、作品04は表示に使いにくい |
| B | 項目の名前を1つ決める：`platform_reason`（文字列、任意）。値は、その機器が持つリセット要因の名前（作品02なら ESP-IDF の列挙の名前） | 名前と型が決まり、作品04が表示に使える。v0.2.4 の電文はそのまま通る | 項目が1つ増える（Schema と samples の追加） |
| C | 作品02が `platform_reason` を送るのをやめる | 仕様は変えなくてよい | 7値に丸める前の要因が消える。たとえばタスクと割り込みのウォッチドッグの区別、CR-1 の後のパニックとウォッチドッグの区別が、どこにも残らない |

### 推奨

**B。** 名前と型が決まるので、作品04などが表示に使える。v0.2.4 の電文はそのまま通る。

あわせて #38 の文を、対象が分かる書き方に直す。例：「作品03が UART の BOOT を変換するときは、`detail` を `{"reset_reason": ...}` だけにする」。

`platform_reason` は診断のための項目で、制御には使わない。値の一覧は機器ごとに違うので、共通仕様では列挙しない。

### 推奨を採ったときの iot-common-spec 側の変更

| 対象 | 変更 |
| --- | --- |
| spec.md | 第6章の BOOT の行に足す。例：「MQTT で直接送るデバイスは、`detail.platform_reason`（文字列、任意）に機器のリセット要因の名前を入れてよい。診断用で、制御には使わない（v0.2.5）」。第7章「変換の決め事（v0.2.2）」の #38 の文を、上の「推奨」のとおり UART の変換の決まりと分かる書き方に直す |
| Schema | `event.schema.json` の BOOT の条件（`allOf` の1つ目）の `detail.properties` に、`"platform_reason": {"type": "string", "minLength": 1}` を足す。必須にはしない |
| samples | valid に `event__boot_platform_reason`（device_id `mcu-cpp-01`、`{"reset_reason": "power_on", "platform_reason": "ESP_RST_POWERON"}`）。invalid に `event__boot_platform_reason_not_string`（値が数）と `event__boot_platform_reason_empty`（空文字） |
| ゴールデン | 変わらない。UART の BOOT には `platform_reason` にあたる欄がなく、作品03の変換の結果（33番の期待値 `{"reset_reason": "watchdog"}`）も同じ |
| 契約テスト | 変えない。mcu-cpp-01 の共通の `schema` のチェックが、新しい Schema で `platform_reason` も検査する |
| 代役 | 変えない（任意の項目なので、mcu_cpp_01 は今のまま `reset_reason` だけで送ってよい） |
| open-questions | 1行足す（決定の記録） |

### 各作品への影響

| 作品 | 影響 |
| --- | --- |
| 作品01 | なし（UART で送るので対象外） |
| 作品02 | なし（もう送っている） |
| 作品03 | なし（UART の変換は今のまま。MQTT の BOOT はそのまま受ける） |
| 作品04 | 任意。BOOT の詳細の表示に `platform_reason` を出せる |

### 互換性

v0.2.4 の電文は、すべて v0.2.5 でも通る。新しく捨てられるのは「`platform_reason` が文字列でない、または空の BOOT」だけで、今それを送る作品はない。v0.2.4 の受信側は、Schema が `detail` のほかの項目を許すので、作品02の BOOT をそのまま受ける。

---

## CR-3：mcu-cpp-01 のプロファイルに SHT31 の2チャネルを足す

### 背景

作品02は P8 で、「機器の追加は新しいクラスと構成表の1行で済む」ことを示すために SHT31（温度・湿度のセンサー）を足した。チャネルは次の2つで、作品02の open-questions #140 で決めた。

| チャネル | 単位 | 周期 |
| --- | --- | --- |
| `temp_aux` | `degC` | 2000ms |
| `humidity_aux` | `pct_rh` | 2000ms |

単位は spec.md 第2章の単位の表にあるもの、名前は第2章の命名規則（デバイス内で一意の snake_case）に合う。

### 現状

- `profiles/mcu-cpp-01.yaml` の `channels` は5つ（`temp_air`・`humidity`・`pressure`・`lux`・`soil`）で、SHT31 の2つがない
- 作品02は、state の `channels[]` と telemetry で7チャネルを送っている。Schema はプロファイルと突き合わせないので、電文は v0.2.4 に合う
- 契約テストの mcu-cpp-01 の役は、プロファイルではなく、対象が送る state の `channels[]` から周期を読む（`src/iotspec/contract/roles/mcu_cpp_01.py`）。そのため作品02は v0.2.4 の契約テストに合格する
- 作品03は、state の `channels[]` で機器のチャネルを知るので、動作に支障はない（作品02の open-questions #142）
- ただし、プロファイルを読むもの（代役とシナリオ）は、実物の作品02と違う5チャネルで動いている

### 選択肢

| 案 | 内容 | 良い点 | 困る点 |
| --- | --- | --- | --- |
| A | プロファイルに2チャネルを足す | プロファイルが実物と一致する。代役も実物と同じ7チャネルで動く | 代役に信号を与えるシナリオと、キットの自己テストに、2行ずつ足す必要がある |
| B | プロファイルは5チャネルのままにし、SHT31 は作品02だけの拡張とする | iot-common-spec は何も変えなくてよい | プロファイルが実物と食い違ったままになる。作品03・04がプロファイルを手がかりにすると、SHT31 を知らない |

### 推奨

**A。** プロファイルは、作品02の実物を表すものだからである。変更の量も、下の表のとおり小さい。

### 推奨を採ったときの iot-common-spec 側の変更

| 対象 | 変更 |
| --- | --- |
| プロファイル | `profiles/mcu-cpp-01.yaml` の `channels` の最後に2行足す：`{channel: temp_aux, unit: degC, period_ms: 2000}`・`{channel: humidity_aux, unit: pct_rh, period_ms: 2000}` |
| spec.md | 変えない。spec.md は mcu-cpp-01 のチャネルを列挙していない（第2章の命名規則の「例」は例のまま） |
| Schema | 変えない（単位は今の表のもの） |
| samples | 変えない（Schema はプロファイルと突き合わせないので、どの sample の合否も変わらない） |
| ゴールデン | 変わらない（UART のゴールデンは作品01と作品03の間のもので、mcu-cpp-01 を含む件はない） |
| 契約テスト | チェックは変えない（mcu-cpp-01 の役はプロファイルを読まない）。キットの自己テストで代役に与える信号の表（`src/iotspec/contract/runner.py` の `_SIGNALS_CPP`）に、2チャネル分を足す。足さないと、代役を対象にした自己テストが信号の不足で動かない |
| 代役 | mcu_cpp_01 のコードは変えない（チャネルをプロファイルから読み、周期が来たチャネルを telemetry に入れる）。telemetry の件数も変わらない（1回の送信に入る計測値が増えるだけ）。ただし、信号から値を作る代役はシナリオに全チャネル分の信号を求める（`src/iotspec/sim/scenario.py`、v0.2.3）。そのため mcu-cpp-01 を使うシナリオ3本に、2行ずつ足す（下の表） |
| open-questions | 1行足す（決定の記録） |

信号を足すシナリオ（値は例。`temp_air`・`humidity` と区別できる値にする）：

| ファイル | 足す行の例 |
| --- | --- |
| `sim/scenarios/normal_day.yaml` | `temp_aux: {kind: diurnal, mean: 23.5, amplitude: 5.0, peak_hour: 14, noise: 0.2}`・`humidity_aux: {kind: diurnal, mean: 57.0, amplitude: -9.0, peak_hour: 14, noise: 1.0}` |
| `sim/scenarios/duplicate_and_gap.yaml` | `temp_aux: {kind: constant, value: 21.5, noise: 0.1}`・`humidity_aux: {kind: constant, value: 52.0, noise: 0.5}` |
| `sim/scenarios/sensor_fault.yaml` | `temp_aux: {kind: diurnal, mean: 39.5, amplitude: 6.0, peak_hour: 14, noise: 0.2}`・`humidity_aux: {kind: constant, value: 42.0, noise: 1.0}` |
| `src/iotspec/contract/runner.py` の `_SIGNALS_CPP` | `"temp_aux": {"kind": "constant", "value": 24.5}`・`"humidity_aux": {"kind": "constant", "value": 52.0}` |

`sim/scenarios/` のうち、`request_flow.yaml` は mcu-cpp-01 を代役として動かさない（gw-01 と app-01 だけ）ので、変えなくてよい。`emergency_approval.yaml`・`uart_link.yaml` も mcu-cpp-01 を使わない。

iot-common-spec のテストには、mcu-cpp-01 のチャネルの数を決め打ちしたものはない（`tests/unit/test_sim.py` の代役はプロファイルから信号を作る）。

### 各作品への影響

| 作品 | 影響 |
| --- | --- |
| 作品01 | なし |
| 作品02 | なし（電文は変わらない。もう state の `channels[]` と telemetry に載っている） |
| 作品03 | 動作の変更はない（state の `channels[]` で知る）。mcu-cpp-01 のチャネルを設定や画面に書き出していれば、2つ足す。代役を使う自前のシナリオがあれば、信号を2行足す |
| 作品04 | 表示に2チャネルが増える。代役を使う自前のシナリオがあれば、信号を2行足す |

### 互換性

電文は v0.2.4 のものがすべて v0.2.5 でも通る。

ただし、**mcu_cpp_01 の代役を使うシナリオは、v0.2.5 では2チャネル分の信号がないと読み込めない**（「temp_aux の信号がない」で止まる）。作品03・04のリポジトリに自前のシナリオがあれば、v0.2.5 に上げるときに2行ずつ足す必要がある。CHANGELOG の「各作品への影響」に書いてほしい。

---

## 仕様の変更ではない作業（iot-common-spec 側）

- CR-3 の、シナリオ3本と契約テストの自己テスト（`_SIGNALS_CPP`）への信号の追加。仕様ではなくデータとキットの変更だが、プロファイルと同じ版で入れないと、代役が動かない
- `profiles/mcu-cpp-01.yaml` の先頭のコメント（「共通仕様 v0.2.1 #16・#5」）に、v0.2.5 で2チャネルを足したことを書く
- CHANGELOG の「各作品への影響」：作品02は CR-1 の1行の追従、作品03・04は CR-3 のシナリオの2行（自前のシナリオがあるとき）

作品02のリポジトリでは、iot-common-spec を変えない。v0.2.5 が出たら、作品02が submodule と契約テストキットの版を上げ、CR-1 の1行とテストを変える。
