#!/usr/bin/env python3
import urllib.request

URL = "https://www.unicode.org/Public/11.0.0/ucd/extracted/DerivedBidiClass.txt"

BIDI_VALUES = [
    'L',
    'R',
    'EN',
    'ES',
    'ET',
    'AN',
    'CS',
    'B',
    'S',
    'WS',
    'ON',
    'BN',
    'NSM',
    'AL',
    'LRO',
    'RLO',
    'LRE',
    'RLE',
    'PDF',
    'LRI',
    'RLI',
    'FSI',
    'PDI',
]
BIDI_MAP = {name: i for i, name in enumerate(BIDI_VALUES)}


def fetch_and_parse(url: str) -> list[int]:
    table = [0] * 0x110000
    with urllib.request.urlopen(url) as response:
        for raw_line in response:
            line = raw_line.decode("utf-8").split("#", 1)[0].strip()
            if not line or ";" not in line:
                continue

            cp_range, prop = (part.strip() for part in line.split(";", 1))
            if prop not in BIDI_MAP:
                raise ValueError(f"Unknown Bidi_Class: {prop}")

            val = BIDI_MAP[prop]
            if ".." in cp_range:
                start_hex, end_hex = cp_range.split("..", 1)
                start, end = int(start_hex, 16), int(end_hex, 16)
            else:
                start = end = int(cp_range, 16)

            for cp in range(start, end + 1):
                table[cp] = val

    return table


def build_two_stage(table: list[int]) -> tuple[list[int], list[int]]:
    stage1: list[int] = []
    stage2_blocks: list[tuple[int, ...]] = []
    block_to_idx: dict[tuple[int, ...], int] = {}

    for page in range(0x1100):  # All 4,352 pages (U+0000..U+10FFFF)
        start = page << 8
        block = tuple(table[start : start + 256])
        if block not in block_to_idx:
            block_to_idx[block] = len(stage2_blocks)
            stage2_blocks.append(block)
        stage1.append(block_to_idx[block])

    assert len(stage2_blocks) <= 256, "Stage 2 block count exceeds uint8_t index capacity"
    stage2_flat = [val for block in stage2_blocks for val in block]
    return stage1, stage2_flat


def format_array(name: str, cpp_type: str, data: list[int], per_line: int = 16) -> str:
    lines = [f"inline constexpr std::array<{cpp_type}, {len(data)}> {name} = {{{{"]
    for i in range(0, len(data), per_line):
        chunk = ", ".join(f"{v:2d}" for v in data[i : i + per_line])
        lines.append(f"    {chunk},")
    lines.append("}};")
    return "\n".join(lines)


if __name__ == "__main__":
    flat_table = fetch_and_parse(URL)
    stage1, stage2 = build_two_stage(flat_table)

    print(format_array("bidi_stage1", "uint8_t", stage1))
    print()
    print(format_array("bidi_stage2", "uint8_t", stage2))
