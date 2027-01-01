#!/usr/bin/env python3
import urllib.request
from pathlib import Path

UNICODE_11_LINEBREAK_URL = "https://www.unicode.org/Public/11.0.0/ucd/LineBreak.txt"
UNICODE_11_UNICODEDATA_URL = "https://www.unicode.org/Public/11.0.0/ucd/UnicodeData.txt"

# All 43 Line_Break property values in Unicode 11.0.0 (XX = 0)
CLASSES = [
    'AL',
    'B2',
    'BA',
    'BB',
    'BK',
    'CB',
    'CL',
    'CP',
    'CR',
    'EX',
    'GL',
    'H2',
    'H3',
    'HL',
    'HY',
    'ID',
    'IN',
    'IS',
    'JL',
    'JT',
    'JV',
    'LF',
    'NL',
    'NS',
    'NU',
    'OP',
    'PO',
    'PR',
    'QU',
    'SP',
    'SY',
    'WJ',
    'ZW',
    'RI',
    'EB',
    'EM',
    'CM',
    'ZWJ',
    'AI',
    'XX',
    'SA',
    'CJ',
    'SG'
]

def fetch_data(url: str) -> str:
    with urllib.request.urlopen(url) as resp:
        text = resp.read().decode("utf-8")
    return text


def parse_range(range_str: str) -> tuple[int, int]:
    range_str = range_str.strip()
    if ".." in range_str:
        start_s, end_s = range_str.split("..", 1)
        return int(start_s, 16), int(end_s, 16)
    val = int(range_str, 16)
    return val, val


def build_tables(text: str):
    prop_to_id = {name: idx for idx, name in enumerate(CLASSES)}

    # https://unicode.org/reports/tr14/#BreakingRules
    # LB1 defines this mapping as the first step of line breaking.  We're
    # doing it in data generation instead.
    # Resolved  Original    General_Category
    # AL        AI, SG, XX  Any
    # CM        SA          Only Mn or Mc
    # AL        SA          Any except Mn and Mc
    # NS        CJ          Any

    prop_to_id['AI'] = prop_to_id['AL']
    prop_to_id['SG'] = prop_to_id['AL']
    prop_to_id['XX'] = prop_to_id['AL']
    prop_to_id['CJ'] = prop_to_id['NS']

    unicode_data_lines = fetch_data(UNICODE_11_UNICODEDATA_URL).splitlines()
    gen_category = {} # code point -> General_Category
    for line in unicode_data_lines:
        tokens = line.split(';')
        gen_category[int(tokens[0], 16)] = tokens[2]

    TOTAL_CPS = 0x110000
    table = bytearray(TOTAL_CPS)

    missing_rules: list[tuple[int, int, int]] = []
    explicit_rules: list[tuple[int, int, int]] = []

    for raw_line in text.splitlines():
        line = raw_line.strip()
        if not line:
            continue

        if line.startswith("# @missing:"):
            payload = line.removeprefix("# @missing:").strip()
            if ";" in payload:
                rng_s, prop_s = payload.split(";", 1)
                prop = prop_s.strip()
                if prop not in prop_to_id:
                    raise KeyError(f"Property '{prop}' from @missing not found in CLASSES")
                start, end = parse_range(rng_s)
                missing_rules.append((start, end, prop_to_id[prop]))
            continue

        if line.startswith("#") or ";" not in line:
            continue

        data_part = line.split("#", 1)[0].strip()
        rng_s, prop_s = data_part.split(";", 1)
        prop = prop_s.strip()
        if '..' in rng_s:
            cps = rng_s.split('.')
            cps[0] = int(cps[0], 16)
            cps[2] = int(cps[2], 16)
            if prop == 'SA':
                if gen_category[cps[0]] != gen_category[cps[2]]:
                    raise Exception('Oops!  Not all CPs in this range have the same General_Category.')
                if gen_category[cps[0]] in ['Mn', 'Mc']:
                    prop = 'CM'
                else:
                    prop = 'AL'
        if prop not in prop_to_id:
            raise KeyError(f"Property '{prop}' not found in CLASSES")
        start, end = parse_range(rng_s)
        explicit_rules.append((start, end, prop_to_id[prop]))

    for start, end, pid in missing_rules:
        table[start : end + 1] = bytes([pid]) * (end - start + 1)

    for start, end, pid in explicit_rules:
        table[start : end + 1] = bytes([pid]) * (end - start + 1)

    BLOCK_SIZE = 256
    NUM_PAGES = TOTAL_CPS // BLOCK_SIZE  # 4352

    stage1: list[int] = []
    stage2_blocks: list[bytes] = []
    block_to_idx: dict[bytes, int] = {}

    for page in range(NUM_PAGES):
        offset = page * BLOCK_SIZE
        block = bytes(table[offset : offset + BLOCK_SIZE])
        idx = block_to_idx.get(block)
        if idx is None:
            idx = len(stage2_blocks)
            block_to_idx[block] = idx
            stage2_blocks.append(block)
        stage1.append(idx)

    assert len(stage2_blocks) <= 256, f"Stage 1 overflow: {len(stage2_blocks)} blocks"
    return stage1, stage2_blocks


def format_cpp_arrays(stage1: list[int], stage2_blocks: list[bytes]) -> str:
    out: list[str] = []

    out.append(f"// Stage 1 size: {len(stage1)} bytes")
    out.append(f"// Stage 2 size: {len(stage2_blocks)} blocks * 256 = {len(stage2_blocks) * 256} bytes")
    out.append(f"// Total size:   {len(stage1) + len(stage2_blocks) * 256} bytes\n")

    out.append(f"inline constexpr std::array<std::uint8_t, {len(stage1)}> kLineBreakStage1 = {{")
    for i in range(0, len(stage1), 16):
        row = ", ".join(f"{v:3d}" for v in stage1[i : i + 16])
        out.append(f"    {row},")
    out.append("};\n")

    flat_stage2 = b"".join(stage2_blocks)
    out.append(f"inline constexpr std::array<std::uint8_t, {len(flat_stage2)}> kLineBreakStage2 = {{")
    for i in range(0, len(flat_stage2), 16):
        row = ", ".join(f"{v:2d}" for v in flat_stage2[i : i + 16])
        out.append(f"    {row},")
    out.append("};")

    return "\n".join(out)


if __name__ == "__main__":
    raw_text = fetch_data(UNICODE_11_LINEBREAK_URL)
    s1, s2 = build_tables(raw_text)
    print(format_cpp_arrays(s1, s2))
