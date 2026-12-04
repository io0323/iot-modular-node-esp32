# /// script
# requires-python = ">=3.12,<3.13"
# dependencies = ["jsonschema>=4.23", "referencing>=0.35"]
# ///
"""BOOT の event を、共通仕様（submodule の版）の event の Schema で検査する（P9。共通仕様 #38）。

単体・結合テスト BootEvent.WritesBootForEveryTargetResetRow が書き出した boot_events.jsonl を読む。
読んだ件数が 0 なら失敗にする。検査そのものが働いていることは、列挙にない reset_reason と、
空の platform_reason（v0.2.5 #52）に変えた電文が不合格になることで確かめる。reset_reason の内訳は、対応表から数えた EXPECTED_REASONS と突き合わせる。

使い方（リポジトリの直下で。CTest の後）：
    uv run tests/system/boot_schema.py [build/host/tests/boot_events.jsonl]
"""

from __future__ import annotations

import copy
import json
import sys
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "external" / "iot-common-spec" / "src"))

from iotspec.schema import SCHEMA_DIR, validate  # noqa: E402

# ターゲット版の対応表（src/platform/esp32/esp32_infra.cpp の kResetRows、16行）から作る BOOT の内訳。
# 対応表を変えたら、ここも数え直す（P12：パニックと CPU のロックアップを watchdog に。共通仕様 v0.2.5 #51）
EXPECTED_REASONS = {
    "brownout": 2,  # BROWNOUT・PWR_GLITCH
    "low_power": 1,  # DEEPSLEEP
    "pin": 1,  # EXT
    "power_on": 1,  # POWERON
    "software": 1,  # SW
    "unknown": 5,  # UNKNOWN・SDIO・USB・JTAG・EFUSE
    "watchdog": 5,  # PANIC・INT_WDT・TASK_WDT・WDT・CPU_LOCKUP
}


def main() -> int:
    path = Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / "build" / "host" / "tests" / "boot_events.jsonl"
    messages = [json.loads(x) for x in path.read_text(encoding="utf-8").splitlines()] if path.is_file() else []
    if not messages:
        print(f"[不合格] BOOT の電文が0件（{path}。先に CTest を流す）")
        return 1
    failed = 0
    reasons: Counter[str] = Counter()
    for m in messages:
        detail = m["payload"]["detail"]
        reasons[detail["reset_reason"]] += 1
        errors = validate(m)
        if m["payload"]["code"] != "BOOT" or "platform_reason" not in detail:
            errors.append("BOOT でないか、platform_reason がない")
        if errors:
            failed += 1
            print(f"[不合格] {detail}: {errors}")
        broken = copy.deepcopy(m)
        broken["payload"]["detail"]["reset_reason"] = "panic"
        if not validate(broken):
            failed += 1
            print(f"[不合格] 列挙にない reset_reason が通ってしまう: {detail}")
        empty = copy.deepcopy(m)
        empty["payload"]["detail"]["platform_reason"] = ""
        if not validate(empty):
            failed += 1
            print(f"[不合格] 空の platform_reason が通ってしまう（v0.2.5 #52）: {detail}")
    if dict(reasons) != EXPECTED_REASONS:
        failed += 1
        print(f"[不合格] reset_reason の内訳が期待と違う：期待 {EXPECTED_REASONS}")
    print(f"Schema: {SCHEMA_DIR}")
    print(f"BOOT の電文 {len(messages)} 件、不合格 {failed} 件、reset_reason の内訳 {dict(sorted(reasons.items()))}")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
