# 作品02 フェーズ P11：共通仕様 v0.2.5 の変更案を書く

P9 で「申し送り（iot-common-spec の変更案）」にした3件を、iot-common-spec に渡す変更案の文書にまとめる。**書類だけのフェーズで、コード・テスト・CI は変えない。** 進め方は「作品02 が変更案を書く → iot-common-spec が採用して v0.2.5 → 作品02 が v0.2.5 に追従する」の順で、P11 は最初の段にあたる。作品02 が仕様より先に決まりを入れないため、P11 では対応表もプロファイルも変えない。

## はじめに読むもの

1. `CLAUDE.md`
2. `docs/open-questions.md` の #7・#142・P9 で足した BOOT の `platform_reason` の行・#12・#101・#140
3. 作品02 の `src/infra/` のリセット要因の対応表と、そのテスト（いまの値の確かめ）
4. iot-common-spec（submodule、v0.2.4）の `docs/spec.md` 第2章（単位・チャネル）・第6章（BOOT・#38）、`docs/open-questions.md` の #38・#41、`schemas/common.schema.json` の `reset_reason`、`schemas/event.schema.json` の BOOT、`profiles/mcu-cpp-01.yaml`、`src/iotspec/sim/devices/mcu_cpp_01.py`、`scenarios/` のうち mcu_cpp_01 を使うもの、`docs/contract-tests.md`
5. 書き方の手本：作品01（io0323/iot-thermal-guard-stm32）の `docs/design/03-common-spec-cr-v0.2.2.md`。同じ形（変更案ごとに 背景・現状・選択肢・推奨・各作品への影響・互換性、最後に「仕様の変更ではない作業（iot-common-spec 側）」）にそろえる

**最初に確かめること**：iot-common-spec の open-questions・PR・ブランチと、作品01 のリポジトリに、同じ3件の変更案がすでにないか。あれば書かずに止まり、どこに何があるかを報告する。

## 変更案に入れる3件

| CR | 内容 | 推奨 |
|---|---|---|
| CR-1 | リセット要因の割り当ての原則。いまの spec は7値の列挙だけで、異常による再起動（パニック・HardFault など）をどれにするかを決めていない。作品01 は HardFault → IWDG で `watchdog`、作品02 は `ESP_RST_PANIC` を `software` にしており、作品の間で食い違う | A：**`software` は意図した再起動（コマンドによる再起動・OTA など）だけ。ソフトウェアの異常による再起動（パニック・HardFault・ウォッチドッグ）は `watchdog`** という原則を第6章に入れる。作品01 は変更なし、作品02 は対応表の1行（ESP_RST_PANIC → watchdog）とテストを変える。作品02 はいま自分から再起動を呼ばないので、A の後、作品02 で `software` になる経路は将来のコマンドによる再起動と OTA だけになる |
| CR-2 | MQTT で直接送る BOOT の `detail` に、診断用の項目を足してよいか。#38 の「`detail` を `{"reset_reason": ...}` だけにする」は、文脈（「from_state・to_state は付けない」）から作品03 が UART の BOOT を変換するときの決まりと読めるが、文面だけでは MQTT で直接送る作品にも及ぶように読める。作品02 は `detail.platform_reason`（ESP-IDF の列挙の名前）を送っている。event の Schema は `detail` に他の項目を許す | 選択肢を並べる：A 任意の診断用の項目を許し、受信側は知らない項目を無視する／B 名前を1つ決める（例：`platform_reason`、文字列、任意）／C 作品02 が送るのをやめる。推奨は B（名前と型が決まり、作品04 などが表示に使える。v0.2.4 の電文はそのまま通る） |
| CR-3 | `profiles/mcu-cpp-01.yaml` に SHT31 の2チャネル `temp_aux`（degC）・`humidity_aux`（pct_rh）、周期 2000ms を足す（P8 の拡張性の実証で足したもの。#140・#142） | 足す。影響を漏れなく書く：代役（mcu_cpp_01）の telemetry、シナリオの signals を全チャネル分求める決まり（v0.2.3）によるシナリオの書き換え、契約テストの role、作品03・04 の表示。作品02 の電文は変わらない（すでに state の `channels[]` に載っている） |

各 CR に、推奨を採ったときの **spec.md・Schema・samples（valid・invalid の追加）・ゴールデン・契約テスト・代役**への変更を具体的に書く。ゴールデン（UART）は CR-1〜3 のどれでも変わらないはずなので、確かめた結果を書く。

## P11 で作るもの

1. main から `docs/cr-v0.2.5` を切る
2. `docs/design/03-common-spec-cr-v0.2.5.md`（上の3件。作品01 の手本と同じ形）
3. `docs/open-questions.md`：#7・#142・`platform_reason` の行に「変更案：`docs/design/03-common-spec-cr-v0.2.5.md` の CR-n」を書き足す（状態は「申し送り」のまま）
4. `docs/prompts/P11-prompt.md`（このファイル）と `docs/prompts/README.md` の一覧への追加
5. README の「対応する共通仕様」に、変更案の文書へのリンクを1行

## 完了条件

1. `git diff --stat main...docs/cr-v0.2.5 -- src firmware tests tools wokwi .github` が空
2. 変更案の文書が、作品01 の手本と同じ節立てで、3件それぞれに「推奨を採ったときの iot-common-spec 側の変更」が具体的に書いてある
3. 文書が引いている spec.md・open-questions・Schema の記述が、v0.2.4 の実物と一致している（引用した箇所の一覧を PR に載せる）
4. CI が合格

PR は `gh pr create` で作り、マージはしない。

## 止まって相談すること

- 同じ変更案がすでにどこかにあるとき
- CR-3 の影響が大きく（例：契約テストやシナリオの大幅な書き換え）、CR を分けた方がよさそうなとき
- v0.2.4 の記述が、P9 で読んだ内容と食い違っているとき
