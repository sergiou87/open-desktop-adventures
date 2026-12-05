#!/usr/bin/env python3
"""Generate platform-specific application icons from assets/icon.png.

Single source of truth: assets/icon.png (1024x1024 square PNG, no border).
Uses Pillow when available, with pure-Python stdlib fallbacks for PNG/ICO/C-header/
8-bit indexed Vita PNG generation so builds succeed without extra packages on
macOS, Windows, Linux, and VitaSDK. Switch JPEG generation uses Pillow,
ImageMagick (magick/convert), or macOS sips.
"""

from __future__ import annotations

import argparse
import shutil
import struct
import subprocess
import sys
import tempfile
import zlib
from pathlib import Path

try:
    from PIL import Image  # type: ignore
    HAS_PIL = True
except ImportError:
    HAS_PIL = False


# ---------------------------------------------------------------------------
# Pure-Python minimal PNG reader/writer + area downscaler + median-cut 8-bit
# ---------------------------------------------------------------------------

def _paeth(a: int, b: int, c: int) -> int:
    p = a + b - c
    pa = abs(p - a)
    pb = abs(p - b)
    pc = abs(p - c)
    if pa <= pb and pa <= pc:
        return a
    if pb <= pc:
        return b
    return c


def _read_png_rgba(path: Path) -> tuple[int, int, bytearray]:
    """Decode an 8-bit RGB or RGBA non-interlaced PNG into RGBA bytes."""
    data = path.read_bytes()
    if data[:8] != b"\x89PNG\r\n\x1a\n":
        raise ValueError(f"{path} is not a PNG file")

    pos = 8
    width = height = bit_depth = color_type = 0
    idat = bytearray()
    while pos < len(data):
        length = struct.unpack(">I", data[pos:pos + 4])[0]
        ctype = data[pos + 4:pos + 8]
        chunk = data[pos + 8:pos + 8 + length]
        pos += 12 + length
        if ctype == b"IHDR":
            width, height, bit_depth, color_type, comp, flt, interlace = struct.unpack(">IIBBBBB", chunk)
            if bit_depth != 8 or color_type not in (2, 6) or comp != 0 or flt != 0 or interlace != 0:
                raise ValueError(f"Unsupported PNG format in {path}: depth={bit_depth} type={color_type}")
        elif ctype == b"IDAT":
            idat.extend(chunk)
        elif ctype == b"IEND":
            break

    bpp = 3 if color_type == 2 else 4
    stride = width * bpp
    raw = zlib.decompress(bytes(idat))
    out = bytearray(width * height * 4)
    prev = bytearray(stride)
    cur = bytearray(stride)
    rpos = 0
    for y in range(height):
        ftype = raw[rpos]
        rpos += 1
        row = raw[rpos:rpos + stride]
        rpos += stride
        if ftype == 0:
            cur[:] = row
        elif ftype == 1:
            for i in range(stride):
                left = cur[i - bpp] if i >= bpp else 0
                cur[i] = (row[i] + left) & 0xFF
        elif ftype == 2:
            for i in range(stride):
                cur[i] = (row[i] + prev[i]) & 0xFF
        elif ftype == 3:
            for i in range(stride):
                left = cur[i - bpp] if i >= bpp else 0
                up = prev[i]
                cur[i] = (row[i] + ((left + up) >> 1)) & 0xFF
        elif ftype == 4:
            for i in range(stride):
                left = cur[i - bpp] if i >= bpp else 0
                up = prev[i]
                upleft = prev[i - bpp] if i >= bpp else 0
                cur[i] = (row[i] + _paeth(left, up, upleft)) & 0xFF
        else:
            raise ValueError(f"Unsupported PNG filter {ftype}")

        base = y * width * 4
        if bpp == 4:
            out[base:base + width * 4] = cur
        else:
            for x in range(width):
                si = x * 3
                di = base + x * 4
                out[di] = cur[si]
                out[di + 1] = cur[si + 1]
                out[di + 2] = cur[si + 2]
                out[di + 3] = 255
        prev[:] = cur

    return width, height, out


def _png_chunk(ctype: bytes, payload: bytes) -> bytes:
    crc = zlib.crc32(ctype)
    crc = zlib.crc32(payload, crc) & 0xFFFFFFFF
    return struct.pack(">I", len(payload)) + ctype + payload + struct.pack(">I", crc)


def _encode_png_rgba(width: int, height: int, rgba: bytes | bytearray) -> bytes:
    ihdr = struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0)
    raw = bytearray()
    stride = width * 4
    for y in range(height):
        raw.append(0)
        start = y * stride
        raw.extend(rgba[start:start + stride])
    idat = zlib.compress(bytes(raw), 9)
    return (
        b"\x89PNG\r\n\x1a\n"
        + _png_chunk(b"IHDR", ihdr)
        + _png_chunk(b"IDAT", idat)
        + _png_chunk(b"IEND", b"")
    )


def _encode_png_indexed(width: int, height: int, palette_rgb: list[tuple[int, int, int]], indices: bytes | bytearray) -> bytes:
    ihdr = struct.pack(">IIBBBBB", width, height, 8, 3, 0, 0, 0)
    plte = bytearray()
    for r, g, b in palette_rgb:
        plte.extend((r, g, b))
    raw = bytearray()
    for y in range(height):
        raw.append(0)
        start = y * width
        raw.extend(indices[start:start + width])
    idat = zlib.compress(bytes(raw), 9)
    return (
        b"\x89PNG\r\n\x1a\n"
        + _png_chunk(b"IHDR", ihdr)
        + _png_chunk(b"PLTE", bytes(plte))
        + _png_chunk(b"IDAT", idat)
        + _png_chunk(b"IEND", b"")
    )


def _resize_rgba(src_w: int, src_h: int, src: bytearray, dst_w: int, dst_h: int) -> bytearray:
    """Area-averaging downscale / bilinear resize in pure Python."""
    if src_w == dst_w and src_h == dst_h:
        return bytearray(src)
    dst = bytearray(dst_w * dst_h * 4)
    sx_ratio = src_w / dst_w
    sy_ratio = src_h / dst_h
    for dy in range(dst_h):
        y0 = int(dy * sy_ratio)
        y1 = max(y0 + 1, min(src_h, int((dy + 1) * sy_ratio)))
        for dx in range(dst_w):
            x0 = int(dx * sx_ratio)
            x1 = max(x0 + 1, min(src_w, int((dx + 1) * sx_ratio)))
            r = g = b = a = 0
            count = (x1 - x0) * (y1 - y0)
            for sy in range(y0, y1):
                row_off = sy * src_w * 4
                for sx in range(x0, x1):
                    idx = row_off + sx * 4
                    r += src[idx]
                    g += src[idx + 1]
                    b += src[idx + 2]
                    a += src[idx + 3]
            di = (dy * dst_w + dx) * 4
            dst[di] = r // count
            dst[di + 1] = g // count
            dst[di + 2] = b // count
            dst[di + 3] = a // count
    return dst


def _quantize_median_cut(width: int, height: int, rgba: bytearray, max_colors: int = 256) -> tuple[list[tuple[int, int, int]], bytearray]:
    """Pure-Python 5-5-5 histogram median-cut quantizer for Vita 8-bit PNGs."""
    hist: dict[int, list[int]] = {}
    n = width * height
    for i in range(n):
        off = i * 4
        r, g, b = rgba[off], rgba[off + 1], rgba[off + 2]
        key = ((r >> 3) << 10) | ((g >> 3) << 5) | (b >> 3)
        entry = hist.get(key)
        if entry is None:
            hist[key] = [r, g, b, 1]
        else:
            entry[0] += r
            entry[1] += g
            entry[2] += b
            entry[3] += 1

    items = [
        (v[0] // v[3], v[1] // v[3], v[2] // v[3], v[3], k)
        for k, v in hist.items()
    ]
    buckets = [items]
    while len(buckets) < max_colors:
        best_idx = -1
        best_score = 0
        best_ch = 0
        for bi, bkt in enumerate(buckets):
            if len(bkt) <= 1:
                continue
            r_span = max(p[0] for p in bkt) - min(p[0] for p in bkt)
            g_span = max(p[1] for p in bkt) - min(p[1] for p in bkt)
            b_span = max(p[2] for p in bkt) - min(p[2] for p in bkt)
            span = max(r_span, g_span, b_span)
            if span > best_score:
                best_score = span
                best_idx = bi
                best_ch = 0 if span == r_span else (1 if span == g_span else 2)
        if best_idx < 0:
            break
        bkt = buckets.pop(best_idx)
        bkt.sort(key=lambda p: p[best_ch])
        mid = len(bkt) // 2
        buckets.append(bkt[:mid])
        buckets.append(bkt[mid:])

    palette: list[tuple[int, int, int]] = []
    key_to_idx: dict[int, int] = {}
    for ci, bkt in enumerate(buckets):
        tot = sum(p[3] for p in bkt)
        ar = sum(p[0] * p[3] for p in bkt) // tot
        ag = sum(p[1] * p[3] for p in bkt) // tot
        ab = sum(p[2] * p[3] for p in bkt) // tot
        palette.append((ar, ag, ab))
        for p in bkt:
            key_to_idx[p[4]] = ci

    indices = bytearray(n)
    for i in range(n):
        off = i * 4
        key = ((rgba[off] >> 3) << 10) | ((rgba[off + 1] >> 3) << 5) | (rgba[off + 2] >> 3)
        indices[i] = key_to_idx[key]
    return palette, indices


# ---------------------------------------------------------------------------
# High-level image helpers (Pillow when available, stdlib fallback otherwise)
# ---------------------------------------------------------------------------

def load_resized_rgba(src: Path, w: int, h: int) -> bytearray:
    if HAS_PIL:
        im = Image.open(src).convert("RGBA")
        if im.size != (w, h):
            im = im.resize((w, h), Image.Resampling.LANCZOS)
        return bytearray(im.tobytes())
    sw, sh, rgba = _read_png_rgba(src)
    return _resize_rgba(sw, sh, rgba, w, h)


def save_png_rgba(dst: Path, w: int, h: int, rgba: bytearray) -> None:
    dst.parent.mkdir(parents=True, exist_ok=True)
    if HAS_PIL:
        Image.frombytes("RGBA", (w, h), bytes(rgba)).save(dst, format="PNG", optimize=True)
    else:
        dst.write_bytes(_encode_png_rgba(w, h, rgba))


def save_png_indexed_8bit(dst: Path, w: int, h: int, rgba: bytearray) -> None:
    """Save 8-bit indexed palette PNG (required by PS Vita LiveArea)."""
    dst.parent.mkdir(parents=True, exist_ok=True)
    if HAS_PIL:
        im = Image.frombytes("RGBA", (w, h), bytes(rgba)).convert("RGB")
        im_q = im.quantize(colors=256, method=Image.Quantize.MEDIANCUT)
        im_q.save(dst, format="PNG", optimize=True)
    else:
        palette, indices = _quantize_median_cut(w, h, rgba, 256)
        dst.write_bytes(_encode_png_indexed(w, h, palette, indices))


# ---------------------------------------------------------------------------
# Target generators
# ---------------------------------------------------------------------------

def gen_sdl_header(src: Path, out_dir: Path, size: int = 64) -> Path:
    rgba = load_resized_rgba(src, size, size)
    out_path = out_dir / "app_icon_rgba.h"
    out_path.parent.mkdir(parents=True, exist_ok=True)
    lines = [
        "/* Auto-generated from assets/icon.png by scripts/generate_icons.py. */",
        "#ifndef ODA_APP_ICON_RGBA_H",
        "#define ODA_APP_ICON_RGBA_H",
        "",
        f"#define ODA_APP_ICON_WIDTH {size}",
        f"#define ODA_APP_ICON_HEIGHT {size}",
        "",
        f"static const unsigned char oda_app_icon_rgba[{len(rgba)}] = {{",
    ]
    for i in range(0, len(rgba), 16):
        chunk = ", ".join(str(b) for b in rgba[i:i + 16])
        lines.append(f"    {chunk},")
    lines.extend([
        "};",
        "",
        "#endif /* ODA_APP_ICON_RGBA_H */",
        "",
    ])
    out_path.write_text("\n".join(lines), encoding="utf-8")
    return out_path


def gen_windows(src: Path, out_dir: Path) -> tuple[Path, Path]:
    sizes = [256, 64, 48, 32, 16]
    frames: list[tuple[int, bytes]] = []
    for sz in sizes:
        rgba = load_resized_rgba(src, sz, sz)
        frames.append((sz, _encode_png_rgba(sz, sz, rgba)))

    out_dir.mkdir(parents=True, exist_ok=True)
    ico_path = out_dir / "open-desktop-adventures.ico"
    header = struct.pack("<HHH", 0, 1, len(frames))
    entries = bytearray()
    offset = 6 + 16 * len(frames)
    payload = bytearray()
    for sz, png_bytes in frames:
        dim = 0 if sz >= 256 else sz
        entries.extend(struct.pack("<BBBBHHII", dim, dim, 0, 0, 1, 32, len(png_bytes), offset))
        payload.extend(png_bytes)
        offset += len(png_bytes)
    ico_path.write_bytes(header + bytes(entries) + bytes(payload))

    rc_path = out_dir / "open-desktop-adventures.rc"
    rc_path.write_text('1 ICON "open-desktop-adventures.ico"\n', encoding="utf-8")
    return ico_path, rc_path


def gen_macos(src: Path, out_dir: Path) -> Path:
    out_dir.mkdir(parents=True, exist_ok=True)
    icns_path = out_dir / "open-desktop-adventures.icns"
    iconutil = shutil.which("iconutil")
    if not iconutil:
        raise RuntimeError("iconutil not found (macOS only)")
    with tempfile.TemporaryDirectory() as tmp:
        iconset = Path(tmp) / "open-desktop-adventures.iconset"
        iconset.mkdir()
        specs = [
            ("icon_16x16.png", 16),
            ("icon_16x16@2x.png", 32),
            ("icon_32x32.png", 32),
            ("icon_32x32@2x.png", 64),
            ("icon_128x128.png", 128),
            ("icon_128x128@2x.png", 256),
            ("icon_256x256.png", 256),
            ("icon_256x256@2x.png", 512),
            ("icon_512x512.png", 512),
            ("icon_512x512@2x.png", 1024),
        ]
        sips = shutil.which("sips")
        for fname, sz in specs:
            dst = iconset / fname
            if HAS_PIL:
                im = Image.open(src).convert("RGBA").resize((sz, sz), Image.Resampling.LANCZOS)
                im.save(dst, format="PNG")
            elif sips:
                subprocess.run(
                    [sips, "-z", str(sz), str(sz), str(src), "--out", str(dst)],
                    check=True,
                    stdout=subprocess.DEVNULL,
                    stderr=subprocess.DEVNULL,
                )
            else:
                save_png_rgba(dst, sz, sz, load_resized_rgba(src, sz, sz))
        subprocess.run([iconutil, "-c", "icns", str(iconset), "-o", str(icns_path)], check=True)
    return icns_path


def gen_linux(src: Path, out_dir: Path) -> Path:
    out_path = out_dir / "open-desktop-adventures.png"
    save_png_rgba(out_path, 256, 256, load_resized_rgba(src, 256, 256))
    return out_path


def gen_switch(src: Path, out_dir: Path) -> Path:
    """Generate 256x256 baseline JPEG required by devkitPro elf2nro."""
    out_dir.mkdir(parents=True, exist_ok=True)
    jpg_path = out_dir / "switch-icon.jpg"
    if HAS_PIL:
        im = Image.open(src).convert("RGB").resize((256, 256), Image.Resampling.LANCZOS)
        im.save(jpg_path, format="JPEG", quality=92, progressive=False, optimize=False)
        return jpg_path
    for tool in ("magick", "convert"):
        exe = shutil.which(tool)
        if exe:
            subprocess.run(
                [exe, str(src), "-resize", "256x256!", "-strip", "-interlace", "none", "-quality", "92", str(jpg_path)],
                check=True,
            )
            return jpg_path
    sips = shutil.which("sips")
    if sips:
        subprocess.run(
            [sips, "-s", "format", "jpeg", "-s", "formatOptions", "92", "-z", "256", "256", str(src), "--out", str(jpg_path)],
            check=True,
            stdout=subprocess.DEVNULL,
        )
        return jpg_path
    raise RuntimeError("Switch JPEG icon generation requires Pillow (python3-pil), ImageMagick, or sips")


def _compose_centered_on_dark(bg_w: int, bg_h: int, icon_size: int, icon_rgba: bytearray) -> bytearray:
    """Place a square RGBA icon centered on a dark backdrop."""
    out = bytearray(bg_w * bg_h * 4)
    cx = bg_w / 2.0
    cy = bg_h / 2.0
    max_d = (cx * cx + cy * cy) ** 0.5
    for y in range(bg_h):
        dy = y - cy
        for x in range(bg_w):
            dx = x - cx
            t = max(0.0, 1.0 - ((dx * dx + dy * dy) ** 0.5) / max_d)
            r = int(14 + 30 * (t * t))
            g = int(18 + 34 * (t * t))
            b = int(22 + 36 * (t * t))
            off = (y * bg_w + x) * 4
            out[off] = r
            out[off + 1] = g
            out[off + 2] = b
            out[off + 3] = 255
    ox = (bg_w - icon_size) // 2
    oy = (bg_h - icon_size) // 2
    for y in range(icon_size):
        dy = oy + y
        if dy < 0 or dy >= bg_h:
            continue
        for x in range(icon_size):
            dx = ox + x
            if dx < 0 or dx >= bg_w:
                continue
            si = (y * icon_size + x) * 4
            di = (dy * bg_w + dx) * 4
            out[di:di + 4] = icon_rgba[si:si + 4]
    return out


def gen_vita(src: Path, out_dir: Path) -> Path:
    """Generate PS Vita LiveArea assets (all PNGs 8-bit indexed palette)."""
    out_dir.mkdir(parents=True, exist_ok=True)
    vita_assets = src.parent / "vita"

    # 1. icon0.png: 128x128 8-bit indexed PNG
    save_png_indexed_8bit(out_dir / "icon0.png", 128, 128, load_resized_rgba(src, 128, 128))

    # 2. bg.png: 840x500 8-bit indexed PNG
    custom_bg = vita_assets / "bg.png"
    if custom_bg.is_file():
        bg_rgba = load_resized_rgba(custom_bg, 840, 500)
    else:
        bg_icon = load_resized_rgba(src, 420, 420)
        bg_rgba = _compose_centered_on_dark(840, 500, 420, bg_icon)
    save_png_indexed_8bit(out_dir / "bg.png", 840, 500, bg_rgba)

    # 3. startup.png: 280x158 8-bit indexed PNG
    custom_startup = vita_assets / "startup.png"
    if custom_startup.is_file():
        st_rgba = load_resized_rgba(custom_startup, 280, 158)
    else:
        st_icon = load_resized_rgba(src, 144, 144)
        st_rgba = _compose_centered_on_dark(280, 158, 144, st_icon)
    save_png_indexed_8bit(out_dir / "startup.png", 280, 158, st_rgba)

    # 4. pic0.png: 960x544 8-bit indexed PNG (optional boot splash)
    custom_pic0 = vita_assets / "pic0.png"
    if custom_pic0.is_file():
        pic0_rgba = load_resized_rgba(custom_pic0, 960, 544)
        save_png_indexed_8bit(out_dir / "pic0.png", 960, 544, pic0_rgba)

    # 5. template.xml (style="a2" places gate at (340, 149))
    (out_dir / "template.xml").write_text(
        '<?xml version="1.0" encoding="utf-8"?>\n'
        '<livearea style="a2" format-ver="01.00" content-rev="1">\n'
        '    <livearea-background>\n'
        '        <image>bg.png</image>\n'
        '    </livearea-background>\n'
        '    <gate>\n'
        '        <startup-image>startup.png</startup-image>\n'
        '    </gate>\n'
        '</livearea>\n',
        encoding="utf-8",
    )
    return out_dir


def gen_psp(src: Path, out_dir: Path) -> Path:
    """Generate PSP EBOOT.PBP icon (144x80) and XMB background (480x272)."""
    out_dir.mkdir(parents=True, exist_ok=True)
    psp_assets = src.parent / "psp"
    vita_assets = src.parent / "vita"

    # 1. icon0.png: 144x80 RGBA PNG
    custom_icon0 = psp_assets / "icon0.png"
    if custom_icon0.is_file():
        icon_rgba = load_resized_rgba(custom_icon0, 144, 80)
    else:
        icon_rgba = _compose_centered_on_dark(144, 80, 76, load_resized_rgba(src, 76, 76))
    save_png_rgba(out_dir / "icon0.png", 144, 80, icon_rgba)

    # 2. pic1.png: 480x272 RGBA PNG
    custom_bg = psp_assets / "pic1.png"
    if not custom_bg.is_file():
        custom_bg = vita_assets / "bg.png"
    if custom_bg.is_file():
        pic1_rgba = load_resized_rgba(custom_bg, 480, 272)
    else:
        pic1_rgba = _compose_centered_on_dark(480, 272, 220, load_resized_rgba(src, 220, 220))
    save_png_rgba(out_dir / "pic1.png", 480, 272, pic1_rgba)
    return out_dir


def main() -> int:
    parser = argparse.ArgumentParser(description="Generate platform icons from assets/icon.png")
    parser.add_argument("--src", required=True, type=Path, help="Source 1024x1024 PNG")
    parser.add_argument("--out", required=True, type=Path, help="Output directory")
    parser.add_argument(
        "--target",
        required=True,
        choices=["sdl_header", "windows", "macos", "linux", "switch", "vita", "psp"],
        help="Target platform asset to generate",
    )
    args = parser.parse_args()
    if not args.src.is_file():
        print(f"error: source icon not found: {args.src}", file=sys.stderr)
        return 1

    if args.target == "sdl_header":
        gen_sdl_header(args.src, args.out)
    elif args.target == "windows":
        gen_windows(args.src, args.out)
    elif args.target == "macos":
        gen_macos(args.src, args.out)
    elif args.target == "linux":
        gen_linux(args.src, args.out)
    elif args.target == "switch":
        gen_switch(args.src, args.out)
    elif args.target == "vita":
        gen_vita(args.src, args.out)
    elif args.target == "psp":
        gen_psp(args.src, args.out)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
