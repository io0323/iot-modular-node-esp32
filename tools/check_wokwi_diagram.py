#!/usr/bin/env python3
"""構成の I2C の機器と、Wokwi の配線図の部品が対応しているかを確かめる（P10。open-questions #151）。

P8 で SHT31 を構成表に足したとき、配線図に足し忘れて Wokwi の boot_readings が不合格になった（#151）。
その再発を防ぐため、次の3つを確かめる。

1. 構成（src/config/hw_table.hpp と hw.cpp）の `i2c(hw, アドレス)` それぞれに、同じアドレスの部品が配線図にある
2. 配線図の I2C の部品それぞれが、構成にある
3. 配線図の I2C の部品の SDA・SCL が、I2C0 のピン（src/config/esp32_pins.hpp）につながっている

配線図の部品のアドレスは、カスタムチップ（type が chip-<名前>）なら wokwi/chips/<名前>.chip.c の `#define ADDR`、
SSD1306（board-ssd1306）なら attrs の i2cAddress から読む。カスタムチップは wokwi/wokwi.toml に登録されていることも確かめる。

  python3 tools/check_wokwi_diagram.py                       # wokwi/diagram.json を確かめる
  python3 tools/check_wokwi_diagram.py --diagram <別の図>     # 試験用に図を差し替える

問題がなければ 0、あれば 1 で終わる。標準ライブラリだけを使う。
"""

from __future__ import annotations

import argparse
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
# 構成の中で I2C の機器を作っているファイル（構成表の行と、構成表の外の表示器）
CONFIG_FILES = ("src/config/hw_table.hpp", "src/config/hw.cpp")
I2C_CALL = re.compile(r"\bi2c\(\s*hw\s*,\s*([A-Za-z_][\w:]*)\s*\)")


def find_constant(name: str, files: list[Path]) -> str | None:
    """`name = 値` の値（16進か、別の定数の名前）を、files の中から探す。"""
    pat = re.compile(rf"\b{re.escape(name)}\s*=\s*([A-Za-z_0-9][\w:]*)\s*;")
    for f in files:
        m = pat.search(f.read_text(encoding="utf-8"))
        if m:
            return m.group(1)
    return None


def class_header(class_name: str) -> list[Path]:
    """`class <名前>` を宣言しているドライバのヘッダ。"""
    pat = re.compile(rf"\bclass\s+{re.escape(class_name)}\b")
    return [p for p in sorted((ROOT / "src/drivers").glob("*.hpp")) if pat.search(p.read_text(encoding="utf-8"))]


def resolve_address(expr: str, depth: int = 0) -> int:
    """`kAddrBme280` や `drivers::Sht31::kAddrA` を、アドレスの数にする。"""
    if depth > 5:
        raise ValueError(f"{expr} の値をたどれない")
    if re.fullmatch(r"0[xX][0-9A-Fa-f]+|\d+", expr):
        return int(expr, 0)
    parts = expr.split("::")
    if len(parts) >= 2:  # クラスの定数（drivers::Sht31::kAddrA）
        files = class_header(parts[-2])
    else:  # 構成の定数（config/hw.hpp の kAddrBme280）
        files = [ROOT / "src/config/hw.hpp"]
    value = find_constant(parts[-1], files)
    if value is None:
        raise ValueError(f"{expr} の定義が見つからない（{', '.join(str(f.relative_to(ROOT)) for f in files)}）")
    return resolve_address(value, depth + 1)


def config_devices() -> dict[int, str]:
    """構成の I2C の機器：アドレス → 出どころ（ファイル:行）。"""
    devices: dict[int, str] = {}
    for rel in CONFIG_FILES:
        for lineno, line in enumerate((ROOT / rel).read_text(encoding="utf-8").splitlines(), 1):
            for m in I2C_CALL.finditer(line):
                devices[resolve_address(m.group(1))] = f"{rel}:{lineno}（{m.group(1)}）"
    return devices


def i2c_pins() -> tuple[str, str]:
    text = (ROOT / "src/config/esp32_pins.hpp").read_text(encoding="utf-8")
    sda = re.search(r"kI2cSdaGpio\s*=\s*(\d+)", text)
    scl = re.search(r"kI2cSclGpio\s*=\s*(\d+)", text)
    if not sda or not scl:
        raise ValueError("src/config/esp32_pins.hpp に kI2cSdaGpio・kI2cSclGpio がない")
    return f"esp:{sda.group(1)}", f"esp:{scl.group(1)}"


def registered_chips(toml: Path) -> set[str]:
    return set(re.findall(r"^name\s*=\s*'([^']+)'", toml.read_text(encoding="utf-8"), re.MULTILINE))


def diagram_devices(diagram: dict, chips_dir: Path, toml: Path, problems: list[str]) -> dict[int, str]:
    """配線図の I2C の部品：アドレス → 部品の id。読めない部品は problems に足す。"""
    chips = registered_chips(toml)
    devices: dict[int, str] = {}
    for part in diagram.get("parts", []):
        ptype, pid = part.get("type", ""), part.get("id", "")
        if ptype.startswith("chip-"):
            name = ptype.removeprefix("chip-")
            src = chips_dir / f"{name}.chip.c"
            if name not in chips:
                problems.append(f"部品 {pid}：チップ {name} が {toml.relative_to(ROOT)} に登録されていない")
            if not src.exists():
                problems.append(f"部品 {pid}：{src.relative_to(ROOT)} がない")
                continue
            m = re.search(r"^#define\s+ADDR\s+(0[xX][0-9A-Fa-f]+)", src.read_text(encoding="utf-8"), re.MULTILINE)
            if not m:
                problems.append(f"部品 {pid}：{src.relative_to(ROOT)} に #define ADDR がない")
                continue
            devices[int(m.group(1), 16)] = pid
        elif ptype == "board-ssd1306":
            devices[int(part.get("attrs", {}).get("i2cAddress", "0x3c"), 16)] = pid
    return devices


def check_wiring(diagram: dict, part_id: str, sda: str, scl: str) -> list[str]:
    """部品の SDA・SCL が I2C0 のピンにつながっているか。"""
    wired = {tuple(sorted(c[:2])) for c in diagram.get("connections", [])}
    problems = []
    for pin, esp_pin in (("SDA", sda), ("SCL", scl)):
        if tuple(sorted((f"{part_id}:{pin}", esp_pin))) not in wired:
            problems.append(f"部品 {part_id}：{pin} が {esp_pin} につながっていない")
    return problems


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--diagram", type=Path, default=ROOT / "wokwi/diagram.json")
    ap.add_argument("--chips", type=Path, default=ROOT / "wokwi/chips")
    ap.add_argument("--toml", type=Path, default=ROOT / "wokwi/wokwi.toml")
    args = ap.parse_args()

    diagram = json.loads(args.diagram.read_text(encoding="utf-8"))
    problems: list[str] = []
    config = config_devices()
    parts = diagram_devices(diagram, args.chips, args.toml, problems)
    sda, scl = i2c_pins()

    for addr, origin in sorted(config.items()):
        if addr in parts:
            print(f"[合格] 0x{addr:02X}：構成 {origin} ↔ 配線図の部品 {parts[addr]}")
            problems += check_wiring(diagram, parts[addr], sda, scl)
        else:
            problems.append(f"0x{addr:02X}：構成 {origin} にあるが、配線図に同じアドレスの部品がない")
    for addr, pid in sorted(parts.items()):
        if addr not in config:
            problems.append(f"0x{addr:02X}：配線図の部品 {pid} にあたる機器が構成にない")

    for p in problems:
        print(f"[不合格] {p}")
    print(f"構成の I2C の機器 {len(config)} 台、配線図の I2C の部品 {len(parts)} 個、問題 {len(problems)} 件")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
