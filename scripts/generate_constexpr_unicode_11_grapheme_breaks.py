#!/usr/bin/env python3
"""
Generates raw C++ constexpr stage1 and stage2 array data for
Unicode 11.0.0 Grapheme Cluster Break properties (UAX #29).
"""

import urllib.request
from pathlib import Path

UCD_URL = "https://unicode.org/Public/11.0.0/ucd/auxiliary/GraphemeBreakProperty.txt"
EMOJI_URL = "https://www.unicode.org/Public/emoji/11.0/emoji-data.txt"

CACHE_DIR = Path("ucd_cache_11_0")
BLOCK_SHIFT = 8
BLOCK_SIZE = 1 << BLOCK_SHIFT          # 256 code points per block
MAX_CP = 0x110000
STAGE1_SIZE = MAX_CP >> BLOCK_SHIFT    # 4352 pages

PROP_MAP = {
    "Other": 0,
    "CR": 1,
    "LF": 2,
    "Control": 3,
    "Extend": 4,
    "Regional_Indicator": 5,
    "Prepend": 6,
    "SpacingMark": 7,
    "L": 8,
    "V": 9,
    "T": 10,
    "LV": 11,
    "LVT": 12,
    "Extended_Pictographic": 13,
    "ZWJ": 14,
}


def fetch_file(url: str, filename: str) -> Path:
    CACHE_DIR.mkdir(exist_ok=True)
    path = CACHE_DIR / filename
    if not path.exists():
        print(f"Downloading {url}/{path}...")
        urllib.request.urlretrieve(url, path)
    return path


def parse_unicode_ranges(filepath: Path):
    """Yields (start_cp, end_cp, property_name) from a UCD property file."""
    with filepath.open("r", encoding="utf-8") as f:
        for line in f:
            line = line.split("#", 1)[0].strip()
            if not line or ";" not in line:
                continue
            cp_range, prop = (part.strip() for part in line.split(";", 1))
            if ".." in cp_range:
                start_s, end_s = cp_range.split("..", 1)
                start, end = int(start_s, 16), int(end_s, 16)
            else:
                start = end = int(cp_range, 16)
            yield start, end, prop


def build_table():
    gbp_path = fetch_file(UCD_URL, "GraphemeBreakProperty.txt")
    emoji_path = fetch_file(EMOJI_URL, "emoji-data.txt")

    flat = bytearray(MAX_CP)

    for start, end, prop in parse_unicode_ranges(gbp_path):
        if prop in PROP_MAP:
            val = PROP_MAP[prop]
            for cp in range(start, end + 1):
                flat[cp] = val

    ext_pic_val = PROP_MAP["Extended_Pictographic"]
    for start, end, prop in parse_unicode_ranges(emoji_path):
        if prop == "Extended_Pictographic":
            for cp in range(start, end + 1):
                if flat[cp] == 0:
                    flat[cp] = ext_pic_val

    stage1 = []
    stage2 = []
    block_to_index = {}

    for page in range(STAGE1_SIZE):
        base = page * BLOCK_SIZE
        packed = bytes(
            (flat[base + i] & 0x0F) | ((flat[base + i + 1] & 0x0F) << 4)
            for i in range(0, BLOCK_SIZE, 2)
        )

        idx = block_to_index.get(packed)
        if idx is None:
            idx = len(stage2)
            block_to_index[packed] = idx
            stage2.append(packed)
        stage1.append(idx)

    assert len(stage2) <= 256, f"Too many unique blocks ({len(stage2)}) for uint8_t!"
    return stage1, stage2


def format_array(values, indent="    ", per_line=16):
    lines = []
    for i in range(0, len(values), per_line):
        chunk = ", ".join(f"0x{v:02X}" for v in values[i : i + per_line])
        lines.append(f"{indent}{chunk},")
    return "\n".join(lines)


def write_data_only(stage1, stage2, out_path: Path):
    block_strings = [
        f"    // Block {idx}\n    {{\n{format_array(block, indent='        ')}\n    }},"
        for idx, block in enumerate(stage2)
    ]

    output = f"""// Unicode 11.0.0 Grapheme Cluster Break Table Data
// Stage 1: {len(stage1)} bytes | Stage 2: {len(stage2)} blocks x {BLOCK_SIZE // 2} bytes

inline constexpr std::array<std::uint8_t, {len(stage1)}> kGraphemeStage1{{
{format_array(stage1)}
}};

inline constexpr std::array<std::array<std::uint8_t, {BLOCK_SIZE // 2}>, {len(stage2)}> kGraphemeStage2{{{{
{chr(10).join(block_strings)}
}}}};
"""
    out_path.write_text(output, encoding="utf-8")
    print(f"Wrote {out_path} ({len(stage2)} unique blocks).")

if __name__ == "__main__":
    s1, s2 = build_table()
    write_data_only(s1, s2, Path("unicode11_grapheme_data.inc"))

