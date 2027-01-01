#!/usr/bin/env python3
from pathlib import Path
import urllib.request

URL = "https://www.unicode.org/Public/11.0.0/ucd/auxiliary/SentenceBreakProperty.txt"
CACHE_FILE = Path("SentenceBreakProperty-11.0.0.txt")

CLASSES = [
    'Other',
    'CR',
    'LF',
    'Sep',
    'Sp',
    'Lower',
    'Upper',
    'OLetter',
    'Numeric',
    'ATerm',
    'STerm',
    'Close',
    'SContinue',
    'Format',
    'Extend'
]
CLASS_TO_ID = {name: idx for idx, name in enumerate(CLASSES)}

NUM_CODEPOINTS = 0x110000
PAGE_SIZE = 256
NUM_PAGES = NUM_CODEPOINTS // PAGE_SIZE  # 4352

def fetch_ucd_text() -> str:
    if not CACHE_FILE.exists():
        urllib.request.urlretrieve(URL, CACHE_FILE)
    return CACHE_FILE.read_text(encoding="utf-8")

def parse_sentence_break(text: str) -> list[int]:
    table = [0] * NUM_CODEPOINTS  # Default: Other (0)
    for raw_line in text.splitlines():
        line = raw_line.split("#", 1)[0].strip()
        if not line or ";" not in line:
            continue

        range_part, prop_part = (part.strip() for part in line.split(";", 1))
        if prop_part not in CLASS_TO_ID:
            raise ValueError(f"Unknown Sentence_Break property: {prop_part!r}")
        prop_id = CLASS_TO_ID[prop_part]

        if ".." in range_part:
            start_hex, end_hex = range_part.split("..", 1)
            start, end = int(start_hex, 16), int(end_hex, 16)
        else:
            start = end = int(range_part, 16)

        for cp in range(start, end + 1):
            table[cp] = prop_id

    return table

def build_two_stage(table: list[int]) -> tuple[list[int], list[bytes]]:
    stage1: list[int] = []
    stage2: list[bytes] = []
    block_to_idx: dict[bytes, int] = {}

    for page in range(NUM_PAGES):
        base = page * PAGE_SIZE
        # Pack two 4-bit values per byte: low nibble = even offset, high nibble = odd offset
        packed = bytes(
            table[base + i] | (table[base + i + 1] << 4)
            for i in range(0, PAGE_SIZE, 2)
        )

        idx = block_to_idx.get(packed)
        if idx is None:
            idx = len(stage2)
            block_to_idx[packed] = idx
            stage2.append(packed)

        stage1.append(idx)

    assert stage1[0] == 0, "Page 0 must map to block 0 for the ASCII fast path"
    assert len(stage2) <= 256, f"Block count {len(stage2)} exceeds uint8_t range"
    return stage1, stage2

def emit_cpp(stage1: list[int], stage2: list[bytes]) -> str:
    lines: list[str] = []

    lines.append(f"inline constexpr std::size_t kSentenceBreakNumBlocks = {len(stage2)};\n")

    lines.append(f"inline constexpr std::array<std::uint8_t, {len(stage1)}> kSentenceBreakStage1 = {{")
    for i in range(0, len(stage1), 16):
        chunk = ", ".join(f"{val:3d}" for val in stage1[i : i + 16])
        lines.append(f"    {chunk},")
    lines.append("};\n")

    lines.append(
        "inline constexpr std::array<std::array<std::uint8_t, 128>, kSentenceBreakNumBlocks> "
        "kSentenceBreakStage2 = {{"
    )
    for block_idx, block in enumerate(stage2):
        lines.append(f"    // Block {block_idx}")
        lines.append("    {")
        for i in range(0, len(block), 16):
            chunk = ", ".join(f"0x{b:02X}" for b in block[i : i + 16])
            lines.append(f"        {chunk},")
        lines.append("    },")
    lines.append("}};")

    return "\n".join(lines)

def main() -> None:
    text = fetch_ucd_text()
    table = parse_sentence_break(text)
    stage1, stage2 = build_two_stage(table)
    print(emit_cpp(stage1, stage2))

if __name__ == "__main__":
    main()
