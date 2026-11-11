#!/usr/bin/env python3
"""Print reproducible TSV fingerprints of one user-owned game installation."""

import argparse
import hashlib
import pathlib
import struct


def resolve(root, relative):
    current = root
    for component in pathlib.PurePosixPath(relative).parts:
        matches = [p for p in current.iterdir() if p.name.casefold() == component.casefold()]
        if len(matches) != 1:
            raise ValueError(f"Expected exactly one case-insensitive match for {current / component}")
        current = matches[0]
    return current


def runtime_paths(root, game):
    data_name = "DESKTOP.DAW" if game == "indydesk" else "YODESK.DTA"
    data = resolve(root, data_name).read_bytes()
    # VERS carries a four-byte version instead of a chunk size. SNDS precedes
    # ZONE, whose legacy format differs between games; no zone parsing is needed.
    if data[:4] != b"VERS":
        raise ValueError("Missing VERS header")
    offset = 8
    while data[offset:offset + 4] != b"SNDS":
        if offset + 8 > len(data):
            raise ValueError("Missing SNDS chunk")
        offset += 8 + struct.unpack_from("<I", data, offset + 4)[0]
    size = struct.unpack_from("<I", data, offset + 4)[0]
    end = offset + 8 + size
    if end > len(data):
        raise ValueError("Truncated SNDS chunk")
    count = -struct.unpack_from("<h", data, offset + 8)[0]
    if not 0 <= count <= 64:
        raise ValueError("Invalid sound count")
    offset += 10
    paths = {data_name, "DESKADV.EXE" if game == "indydesk" else "YODESK.EXE"}
    for _ in range(count):
        if offset + 2 > end:
            raise ValueError("Truncated sound length")
        length = struct.unpack_from("<h", data, offset)[0]
        offset += 2
        if length < 0 or offset + length > end:
            raise ValueError("Invalid sound length")
        name = data[offset:offset + length].rstrip(b"\0").decode("cp1252")
        offset += length
        name = pathlib.PureWindowsPath(name).name
        if name:
            paths.add(("SFX/" if game == "yodesk" else "") + name.upper())
    if game == "indydesk":
        # Additional filenames referenced directly by DESKVIEW.CPP.
        paths.update({"EEP.WAV", "EERIE.MID", "THEMW3.MID"})
    return sorted(paths)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--game", choices=["indydesk", "yodesk"], required=True)
    parser.add_argument("--language", choices=["en", "es"], required=True)
    parser.add_argument("folder", type=pathlib.Path)
    args = parser.parse_args()
    for relative in runtime_paths(args.folder, args.game):
        data = resolve(args.folder, relative).read_bytes()
        language = args.language if relative.endswith((".EXE", ".DAW", ".DTA")) else "*"
        print(args.game, language, relative, len(data), hashlib.sha256(data).hexdigest(), sep="\t")


if __name__ == "__main__":
    main()
