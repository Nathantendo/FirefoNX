#!/usr/bin/env python3
"""Rewrite the embedded NACP application name in a homebrew .nro file."""
import struct
import sys
from pathlib import Path

# American English through Brazilian Portuguese (devkitPro nacptool Format0).
LANG_ENTRIES = 16
NAME_SIZE = 0x200
TITLE_ENTRY = 0x300


def _nacp_base(data: bytes) -> int:
    if data[0x10:0x14] != b"NRO0":
        raise SystemExit("not an NRO0 file")
    nro_size = struct.unpack_from("<I", data, 0x18)[0]
    aset = data[nro_size:]
    if len(aset) < 0x28 or aset[:4] != b"ASET":
        raise SystemExit("missing NRO ASET section")
    nacp_off, nacp_size = struct.unpack_from("<QQ", aset, 0x18)
    if nacp_size < TITLE_ENTRY:
        raise SystemExit("embedded NACP is too small")
    return nro_size + nacp_off


def patch_nro_title(path: Path, title: str) -> None:
    encoded = title.encode("utf-8")
    if not encoded or len(encoded) >= NAME_SIZE:
        raise SystemExit("title must be 1..511 UTF-8 bytes")

    data = bytearray(path.read_bytes())
    base = _nacp_base(data)
    name = encoded + b"\0" * (NAME_SIZE - len(encoded))
    for i in range(LANG_ENTRIES):
        off = base + i * TITLE_ENTRY
        data[off : off + NAME_SIZE] = name
    path.write_bytes(data)


def main() -> None:
    if len(sys.argv) != 3:
        raise SystemExit(f"usage: {sys.argv[0]} firefox-nx.nro 'Nightly #1'")
    patch_nro_title(Path(sys.argv[1]), sys.argv[2])


if __name__ == "__main__":
    main()