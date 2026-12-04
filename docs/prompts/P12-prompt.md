# 作品02 フェーズ P12：共通仕様 v0.2.5 への追随（パニックを watchdog に）

作業は main から phase-12/v0.2.5 ブランチを切って行い、完了したら gh で PR を作ってください。

あなたは iot-modular-node-esp32（作品02、mcu-cpp-01）の実装担当です。まず CLAUDE.md を読んでください。
目的は、共通仕様 iot-common-spec を v0.2.4 から v0.2.5 に上げて追随することです。
v0.2.5 は作品02の変更案（docs/design/03-common-spec-cr-v0.2.5.md の CR-1〜3）を採用した版です。

## はじめに読むもの
- iot-common-spec v0.2.5 の CHANGELOG.md（v0.2.5 の節と「各作品への影響」）と docs/open-questions.md の #51〜#53
- このリポジトリの docs/design/03-common-spec-cr-v0.2.5.md、src/infra/reset_cause.hpp、tests/unit/reset_cause_test.cpp、
  docs/open-questions.md、共通仕様の版を書いている箇所（README、CLAUDE.md、CI、submodule、iotspec の取り込み）
読み終えたら「変えるもの・変えないもの・不明点」を短く報告してから始めてください。

## 事前確認（コミット不要）
- iot-common-spec にタグ v0.2.5 があることを確かめる（git ls-remote）。無ければ作業を止めて報告する

## 作業（3つのコミットに分ける）
コミット1「chore: 共通仕様を v0.2.5 に上げる」
- submodule と、契約テストキット（iotspec）の取り込みを v0.2.5 にする。共通仕様の版を書いている箇所をすべて v0.2.5 にそろえる

コミット2「fix: パニックによる再起動を watchdog に割り当てる（v0.2.5 #51）」
- src/infra/reset_cause.hpp の ESP_RST_PANIC を software から watchdog に変える
  （原則：software は意図した再起動だけ。ソフトウェアの異常による再起動は watchdog）
- tests/unit/reset_cause_test.cpp の対応する1組を直す。BOOT の内訳は watchdog が3から4、software が2から1になること
- 他の値の割り当ては変えない。原則に照らして他にも見直すべき値があると思ったら、変えずに報告する

コミット3「docs: v0.2.5 への追随を記録」
- docs/open-questions.md：パニックの割り当てを「決定（v0.2.5 #51）」にする
- 設計書のリセット要因の対応表を更新する。CHANGELOG（このリポジトリにあれば）に追随の内容を書く

## 確認すること（変更が要らなければ、確かめた結果だけ報告する）
1. platform_reason：BOOT に付けている detail.platform_reason が、v0.2.5 の event の Schema（空でない文字列）に適合する
2. state のチャネル：v0.2.5 の profiles/mcu-cpp-01.yaml は7チャネル（temp_aux・humidity_aux は 2000ms）になった。
   作品02が送る state の channels[] と、名前・単位・周期が一致している。違えば作業を止めて報告する（どちらに合わせるかは私が決める）
3. シナリオ：このリポジトリが iot-common-spec の代役（mcu_cpp_01）のシナリオを自前で持っていれば、v0.2.5 で読み込めるよう
   temp_aux・humidity_aux の信号を足す（コミット1に含める）。持っていなければ「なし」と報告する

## 完了条件
- ホスト版の単体テストと結合テストが通る
- ESP-IDF のターゲット版のビルドが通る（reset_cause はターゲット版でも使われるため）
- 契約テスト：v0.2.5 のキットで iotspec-contract --role mcu-cpp-01 を実行し、全チェックが合格する
- 静的解析（このリポジトリの品質ゲート）が通る
- CI が通る
- 3つのコミットに分かれている

## PR
- タイトル：「P12: 共通仕様 v0.2.5 に追随（パニックを watchdog に）」
- 本文：変えたもの、BOOT の内訳の変化、確認すること1〜3の結果、完了条件の結果、新たに見つけた論点
- gh pr create で作成し、URL を報告する。マージとタグ付けは私が行う

## 止まって相談すること
- タグ v0.2.5 が無いとき
- state のチャネルがプロファイルと一致しないとき
- 契約テストが、パニックの割り当て以外の理由で落ちるとき
