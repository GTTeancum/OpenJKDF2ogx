#!/usr/bin/env python3
"""Repair a verified May-era Xbox Nar Shaddaa save into a new file.

REF must be a known-good, freshly created level-entry autosave from the
target executable and game assets. This is not a general old-save converter.
"""
import argparse
import hashlib
from pathlib import Path
import struct

HEADER_BYTES = 1580
LEVEL = b"01narshadda.jkl"
SURFACES = 4595
OLD_LAYOUT = "fec31cbd35c110ddf35b8692d864c0cee8cd43724532b5155adb79b7c0066268"
EXPECTED_ANCHORS = {3297: 334, 3300: 331}


def material_fields(data):
    if len(data) < HEADER_BYTES + 60 or struct.unpack_from("<I", data)[0] != 6:
        raise ValueError("not a supported Jedi Knight save")
    if data[4:132].split(b"\0", 1)[0].lower() != b"jk1":
        raise ValueError("not a stock JK1 campaign save")
    if data[132:260].split(b"\0", 1)[0].lower() != LEVEL:
        raise ValueError("not a Nar Shaddaa save")
    pos = HEADER_BYTES
    if data[pos:pos+32].split(b"\0", 1)[0].lower() != LEVEL:
        pos += 36
    if data[pos:pos+32].split(b"\0", 1)[0].lower() != LEVEL:
        raise ValueError("unrecognized save layout")
    pos += 60
    fields = {}
    while pos < len(data):
        if pos + 8 > len(data):
            raise ValueError("truncated packet header")
        kind, size = struct.unpack_from("<II", data, pos)
        pos += 8
        if kind > 64 or size > 2048 or pos + size > len(data):
            raise ValueError("invalid save packet")
        if kind == 14:
            if size not in (40, 44):
                raise ValueError("expected original unextended surface packets")
            index, = struct.unpack_from("<H", data, pos)
            offset = pos + 6
            material, = struct.unpack_from("<i", data, offset)
            if index in fields or not -1 <= material <= 0xFFFF:
                raise ValueError("invalid or duplicate surface record")
            fields[index] = (offset, material, size)
        pos += size
    if set(fields) != set(range(SURFACES)):
        raise ValueError("unexpected surface set")
    return fields


def layout_key(fields):
    h = hashlib.sha256()
    for i in sorted(fields):
        _, material, size = fields[i]
        h.update(struct.pack("<Hii", i, material, size))
    return h.hexdigest()


def repair(source, reference):
    old, clean = material_fields(source), material_fields(reference)
    if layout_key(old) != OLD_LAYOUT:
        raise ValueError("source does not match the verified May-era material layout")
    if any(clean[i][1] != value for i, value in EXPECTED_ANCHORS.items()):
        raise ValueError("reference does not match the verified v1.0 hardware examples")
    mapping, reverse = {}, {}
    for i in old:
        _, previous, size = old[i]
        _, current, current_size = clean[i]
        if size != current_size or (previous == -1) != (current == -1):
            raise ValueError("surface shapes differ; refusing to infer a conversion")
        if mapping.setdefault(previous, current) != current or reverse.setdefault(current, previous) != previous:
            raise ValueError("material mapping is not one-to-one")
    output = bytearray(source)
    changed = 0
    for offset, previous, _ in old.values():
        current = mapping[previous]
        if previous != current:
            struct.pack_into("<i", output, offset, current)
            changed += 1
    if not changed:
        raise ValueError("the material layouts already match")
    if layout_key(material_fields(output)) != layout_key(clean):
        raise ValueError("conversion did not reproduce the reference surface layout")
    return output, changed


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("old_save", type=Path)
    parser.add_argument("reference_save", type=Path)
    parser.add_argument("output_save", type=Path)
    args = parser.parse_args()
    try:
        output, changed = repair(args.old_save.read_bytes(), args.reference_save.read_bytes())
        with args.output_save.open("xb") as file:
            file.write(output)
    except (OSError, ValueError, struct.error) as err:
        parser.exit(1, f"{err}\n")
    print(f"Updated {changed} material references in a separate copy: {args.output_save}")


if __name__ == "__main__":
    main()
