#!/usr/bin/env python3
"""
Generates a constexpr C++ two-stage page table for Unicode 11.0.0 Word_Break properties.
"""

import urllib.request
from pathlib import Path

WORDBREAK_11_URL = "https://www.unicode.org/Public/11.0.0/ucd/auxiliary/WordBreakProperty.txt"
EMOJI_11_URL = "https://www.unicode.org/Public/emoji/11.0/emoji-data.txt"
BLOCK_SHIFT = 8
BLOCK_SIZE = 1 << BLOCK_SHIFT  # 256
MAX_CODEPOINT = 0x10FFFF
PAGE_COUNT = (MAX_CODEPOINT + 1) >> BLOCK_SHIFT  # 4,352

# must match the word_property enum in word_break.hpp
WORD_BREAK_VALUES = [
    "Other",
    "CR",
    "LF",
    "Newline",
    "Katakana",
    "ALetter",
    "MidLetter",
    "MidNum",
    "MidNumLet",
    "Numeric",
    "ExtendNumLet",
    "Regional_Indicator",
    "Hebrew_Letter",
    "Double_Quote",
    "Single_Quote",
    "ExtPict",
    "WSegSpace",
    "Format",
    "Extend",
    "ZWJ",
]


def fetch_ucd_file(url: str) -> str:
    with urllib.request.urlopen(url) as resp:
        text = resp.read().decode("utf-8")
    return text


def extract_extended_pictographic():
    intervals = []
    lines = fetch_ucd_file(EMOJI_11_URL).splitlines()
    for line in lines:
        line = line[:-1]
        if not line.startswith('#') and len(line) != 0:
            comment_start = line.find('#')
            comment = ''
            if comment_start != -1:
                comment = line[comment_start + 1:].strip()
                line = line[:comment_start]
            fields = list(map(lambda x: x.strip(), line.split(';')))
            prop = fields[1]
            if prop != 'Extended_Pictographic':
                continue
            code_points = fields[0]
            if '..' in code_points:
                cps = code_points.split('.')
                interval = (int(cps[0], 16), int(cps[2], 16) + 1, 'ExtPict')
            else:
                cp = int(code_points, 16)
                interval = (cp, cp + 1, 'ExtPict')
            intervals.append(interval)
    return intervals
ext_pict_intervals = extract_extended_pictographic()


def parse_word_break(raw_text: str) -> list[str]:
    table = ["Other"] * (MAX_CODEPOINT + 1)
    for line in raw_text.splitlines():
        line = line.split("#", 1)[0].strip()
        if not line:
            continue
        code_range, prop = [part.strip() for part in line.split(";", 1)]
        if ".." in code_range:
            start_s, end_s = code_range.split("..", 1)
            start, end = int(start_s, 16), int(end_s, 16)
        else:
            start = end = int(code_range, 16)
        for cp in range(start, end + 1):
            table[cp] = prop

        for interval in ext_pict_intervals:
            for cp in range(interval[0], interval[1]):
                table[cp] = 'ExtPict'
    return table


def build_two_stage_table(flat_props: list[str]) -> tuple[list[int], list[tuple[int, ...]], list[str]]:
    # Keep only enum values that actually appear in Unicode 11.0.0, preserving canonical order
    present = set(flat_props)
    active_values = [v for v in WORD_BREAK_VALUES if v in present]
    for v in sorted(present):
        if v not in active_values:
            active_values.append(v)

    prop_to_id = {name: idx for idx, name in enumerate(active_values)}

    stage1: list[int] = []
    stage2: list[tuple[int, ...]] = []
    block_to_idx: dict[tuple[int, ...], int] = {}

    for page in range(PAGE_COUNT):
        start = page * BLOCK_SIZE
        block = tuple(prop_to_id[flat_props[cp]] for cp in range(start, start + BLOCK_SIZE))
        idx = block_to_idx.get(block)
        if idx is None:
            idx = len(stage2)
            block_to_idx[block] = idx
            stage2.append(block)
        stage1.append(idx)

    return stage1, stage2, active_values


def to_cpp_enum_name(prop: str) -> str:
    return prop.lower()


def emit_cpp_header(
    stage1: list[int],
    stage2: list[tuple[int, ...]],
    active_values: list[str],
    out_path: Path,
) -> None:
    index_type = "std::uint8_t" if len(stage2) <= 256 else "std::uint16_t"
    total_bytes = len(stage1) * (1 if len(stage2) <= 256 else 2) + len(stage2) * BLOCK_SIZE

    lines: list[str] = [
        "// Auto-generated from Unicode 11.0.0 WordBreakProperty.txt",
        f"// Unique 256-entry blocks: {len(stage2)} | Total table size: {total_bytes} bytes",
        "#pragma once",
        "",
        "#include <array>",
        "#include <cstddef>",
        "#include <cstdint>",
        "",
        "namespace unicode::v11 {",
        "",
        "enum class word_break : std::uint8_t {",
    ]

    for idx, name in enumerate(active_values):
        lines.append(f"    {to_cpp_enum_name(name)} = {idx},")
    lines += [
        "};",
        "",
        f"inline constexpr std::size_t wb_block_shift = {BLOCK_SHIFT};",
        f"inline constexpr std::size_t wb_block_size  = {BLOCK_SIZE};",
        f"inline constexpr std::size_t wb_block_mask  = wb_block_size - 1;",
        f"inline constexpr std::size_t wb_page_count  = {PAGE_COUNT};",
        f"inline constexpr std::size_t wb_block_count = {len(stage2)};",
        "",
        f"inline constexpr std::array<{index_type}, wb_page_count> wb_stage1 = {{",
    ]

    for i in range(0, len(stage1), 16):
        chunk = ", ".join(f"{v:3d}" for v in stage1[i : i + 16])
        lines.append(f"    {chunk},")
    lines += [
        "};",
        "",
        "inline constexpr std::array<std::uint8_t, wb_block_count * wb_block_size> wb_stage2 = {",
    ]

    for block_idx, block in enumerate(stage2):
        for i in range(0, BLOCK_SIZE, 16):
            chunk = ", ".join(f"{v:2d}" for v in block[i : i + 16])
            lines.append(f"    {chunk},")

    lines += [
        "};",
        "",
        "constexpr word_break lookup_word_break(char32_t cp) noexcept {",
        "    if (cp < 0x80) [[likely]]",
        "        return wb_stage2[cp]; // Block 0 is always U+0000..U+00FF",
        "    if (cp > 0x10FFFF) [[unlikely]]",
        "        return word_break::other;",
        "    std::size_t const block = wb_stage1[cp >> wb_block_shift];",
        "    return wb_stage2[(block << wb_block_shift) | (cp & wb_block_mask)];",
        "}",
        "",
        "} // namespace unicode::v11",
        "",
    ]

    out_path.write_text("\n".join(lines), encoding="utf-8")
    print(f"Wrote {out_path} ({len(stage2)} unique blocks, {total_bytes:,} bytes total)")


def main() -> None:
    raw = fetch_ucd_file(WORDBREAK_11_URL)
    flat = parse_word_break(raw)
    stage1, stage2, active_values = build_two_stage_table(flat)
    emit_cpp_header(stage1, stage2, active_values, Path("word_break_u11.hpp"))


if __name__ == "__main__":
    main()
