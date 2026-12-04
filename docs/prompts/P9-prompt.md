# 作品02 フェーズ P9：共通仕様 v0.2.4 への追従

P9 は**共通仕様の版を v0.2.1 から v0.2.4 に上げ、作品02がそのまま合うことを確かめる**フェーズ。製品の動作（`src/`・`firmware/` のコード）は変えない。マージ後に io がタグ v0.1.1 を付ける。

## はじめに読むもの

1. `CLAUDE.md`（必ず従う）
2. iot-common-spec の `CHANGELOG.md` の v0.2.2・v0.2.3・v0.2.4 の節（とくに各節の「各作品への影響」）と、`docs/open-questions.md` の #37〜#50
3. `git diff v0.2.1 v0.2.4` の `schemas/`・`profiles/`・`samples/`・`src/iotspec/contract/roles/`（mcu_cpp_01・common）・`src/iotspec/sim/devices/mcu_cpp_01.py`
4. 作品02の `docs/open-questions.md`（#7・#12・#142）、`docs/design/02-detailed-design.md` 第10章、`docs/test-spec.md`、README の「対応する共通仕様」

読み終えたら、作業に入る前に「v0.2.2〜v0.2.4 で作品02に関わる変更の一覧（変更・作品02への影響・対応）」を表で報告する。影響がないものも「影響なし」と理由を書いて並べる。

## P9 の原則

- **値は変えない。** リセット要因の対応表（ESP_RST_PANIC → software を含む）は v0.1.0 のまま。パニックを watchdog にする案は iot-common-spec の変更案として扱い、採用されて v0.2.5 が出てから、別のフェーズで追従する。P9 で先取りしない
- **製品のコードは変えない。** 変えてよいのは、submodule の固定、契約テストキットの版の指定（CI・`tools/`）、テスト（`tests/`）、書類（`docs/`・README・CLAUDE.md）だけ
- v0.2.4 に合わせるためにコードを変える必要が見つかったら、変えずに止まって相談する（P9 の前提が崩れるため）

## P9 で決めたこと（open-questions に写す）

| 論点 | 決定 |
|---|---|
| #12 共通仕様の版 | v0.2.4 に上げる（submodule・CI の契約テストキット・`tools/qemu.sh`）。v0.2.2〜v0.2.4 は、作品02の電文・cmd の受け付けを変えない（各版の「各作品への影響」で作品02は「変更なし」、または作品02が発行しないコードの追加） |
| #7 ESP_RST_PANIC | P9 では software のまま。作品01と揃えて watchdog にする案（以下「案 A」）を iot-common-spec の変更案として出し、v0.2.5 で採用されたら作品02が追従して対応表の1行とテストを変える。案 A に決まった後、作品02で software になる経路は「意図した再起動」（今はない。将来のコマンドによる再起動と OTA）だけになる。状態は「申し送り（iot-common-spec の変更案）」 |
| BOOT の `detail.platform_reason` | v0.2.2 #38 は「MQTT の event の BOOT は `detail` を `{"reset_reason": ...}` だけにする」とするが、文脈は作品03が UART の BOOT を変換するときの決まり（「from_state・to_state は付けない」と続く）で、event の Schema は `detail` に他の項目を許す。作品02は MQTT で直接送る BOOT に `platform_reason` を入れたままにし、「MQTT で直接送る作品が `detail` に診断用の項目を足してよいか」を案 A と同じ変更案に含めて確かめる。区分「共通仕様」、状態「申し送り」 |
| #142 SHT31 の2チャネル | v0.2.4 の `profiles/mcu-cpp-01.yaml` にもない。変更案に含める（状態は「申し送り」のまま） |

## P9 で作るもの

1. main から `phase/p9-spec-v0.2.4` を切る
2. submodule `external/iot-common-spec` を v0.2.4 に上げる
3. 契約テストキットの版の指定をすべて v0.2.4 に上げる（`.github/workflows/` の全か所、`tools/qemu.sh`、ほかに `@v0.2.1` を指すものがあればすべて）
4. テストを足す（どれもファイルを読む形にし、読んだ件数が0なら失敗にする）
   - リセット要因の対応表が出す文字列が、すべて v0.2.4 の `schemas/common.schema.json` の `reset_reason` の列挙に入っている
   - 作品02が出す BOOT の event（各リセット要因について）が v0.2.4 の event の Schema に通る。Schema の検査は、すでにある仕組み（契約テストの schema、または Python の検査スクリプト）を使い、C++ に JSON Schema の検査器を足さない
   - P1 の samples のテスト（cmd の valid・invalid）を v0.2.4 で流し、件数を PR に載せる
5. 書類：README（対応する共通仕様、依存の表、手順）・CLAUDE.md・`docs/design/02-detailed-design.md` 第10章（「v0.2.1 で完成」の行）・`docs/test-spec.md`・`docs/quality.md`（版の記載があれば）・open-questions（上の決定、#12 を「決定」に）を v0.2.4 に直す。`docs/design/01-requirements-basic-design.md` は Claude Docs の写しなので変えない
6. `docs/prompts/P9-prompt.md`（このファイル）と、`docs/prompts/README.md` の一覧に P9 を足す

## P9 で作らないもの

リセット要因の対応表の変更、ESP_RST_PANIC の扱いの変更、`platform_reason` をやめること、SHT31 のチャネルの扱いの変更、iot-common-spec への変更（変更案の文書は io が iot-common-spec 側で扱う）。

## 完了条件（すべて満たしてから PR）

1. `git diff --stat main...phase/p9-spec-v0.2.4 -- src firmware` が空（製品のコードを変えていない）
2. host-debug・host-release・host-tsan の CTest、契約テスト（既定・fakehw、v0.2.4 のキット）、QEMU のファームウェアへの契約テスト（v0.2.4 のキット）、broker_restart.py、`tools/quality.sh all`、ESP-IDF のビルドがすべて合格・警告ゼロ。Mac と CI の両方
3. 上の4のテストがあり合格している。samples の件数（cmd の valid・invalid、BOOT の検査に使った件数）を PR に載せる
4. `git grep -n "v0\.2\.1"` の結果を PR に載せ、残っているのが「履歴として v0.2.1 を書いた箇所」（open-questions の過去の行、P1〜P8 のプロンプト、基本設計書の写しなど）だけであることを示す
5. open-questions に P9 の決定が入り、「未決」「仮実装」の行が0件のまま
6. Wokwi の CI は、ラベル `wokwi` を付けて1回流し、合格を PR に載せる（コードを変えていないので、版が上がっても同じに動くことの確かめ）

PR は `gh pr create` で作る。説明には、v0.2.2〜v0.2.4 の影響の表、完了条件ごとの結果、変更案に回したもの（案 A・`platform_reason`・SHT31 のチャネル）、マージ後にタグ v0.1.1 を付けることを書く。マージはしない。

## 止まって相談すること

- v0.2.4 の Schema・契約テストで、作品02の電文が不合格になるとき（コードを変える必要があるため）
- v0.2.2〜v0.2.4 の変更で、作品02に影響があるのに「各作品への影響」に書かれていないものが見つかったとき
- `platform_reason` を入れた BOOT が、v0.2.4 のどこかの検査で不合格になるとき
- 値や順序が書かれていないことを決める必要が出たとき

いずれも `docs/open-questions.md` に記録し、その件に関わる作業を止めて報告する。iot-common-spec 側は変更しない。
