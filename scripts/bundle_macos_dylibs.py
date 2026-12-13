#!/usr/bin/env python3
"""Bundle non-system macOS dylibs into an .app's Contents/Frameworks/ and re-sign."""

from __future__ import annotations

import os
import shutil
import stat
import subprocess
import sys
from collections import deque
from pathlib import Path


def otool_deps(binary: Path) -> list[str]:
    out = subprocess.check_output(["otool", "-L", str(binary)], text=True)
    deps: list[str] = []
    for line in out.splitlines()[1:]:
        line = line.strip()
        if not line:
            continue
        dep = line.split(" (", 1)[0]
        deps.append(dep)
    return deps


def otool_rpaths(binary: Path) -> list[str]:
    out = subprocess.check_output(["otool", "-l", str(binary)], text=True)
    rpaths: list[str] = []
    lines = out.splitlines()
    for i, line in enumerate(lines):
        if "cmd LC_RPATH" in line:
            for j in range(i + 1, min(i + 6, len(lines))):
                if "path " in lines[j]:
                    p = lines[j].split("path ", 1)[1].split(" (offset", 1)[0].strip()
                    rpaths.append(p)
                    break
    return rpaths


def is_system_dep(dep: str) -> bool:
    return (
        dep.startswith("/System/Library/")
        or dep.startswith("/usr/lib/")
        or dep.startswith("@executable_path/")
    )


def resolve_dep(dep: str, referrer: Path, rpaths: list[str]) -> Path | None:
    if dep.startswith("@loader_path/"):
        cand = referrer.parent / dep[len("@loader_path/"):]
        if cand.exists():
            return cand.resolve()
    elif dep.startswith("@rpath/"):
        rel = dep[len("@rpath/"):]
        for rp in rpaths:
            if rp.startswith("@loader_path"):
                base = referrer.parent / rp[len("@loader_path"):].lstrip("/")
            elif rp.startswith("@executable_path"):
                continue
            else:
                base = Path(rp)
            cand = base / rel
            if cand.exists():
                return cand.resolve()
        for fallback in ("/opt/homebrew/lib", "/usr/local/lib"):
            cand = Path(fallback) / rel
            if cand.exists():
                return cand.resolve()
    else:
        cand = Path(dep)
        if cand.exists():
            return cand.resolve()
    return None


def make_writable(path: Path) -> None:
    mode = path.stat().st_mode
    os.chmod(path, mode | stat.S_IWUSR)


def bundle_app(app_path: Path) -> None:
    macos_dir = app_path / "Contents" / "MacOS"
    fw_dir = app_path / "Contents" / "Frameworks"
    fw_dir.mkdir(parents=True, exist_ok=True)

    executables = [p for p in macos_dir.iterdir() if p.is_file() and os.access(p, os.X_OK)]
    if not executables:
        raise RuntimeError(f"No executable found in {macos_dir}")

    # Map original resolved path -> bundled filename in Contents/Frameworks/
    bundled: dict[Path, Path] = {}
    queue: deque[tuple[Path, Path]] = deque()
    for exe in executables:
        queue.append((exe, exe))

    while queue:
        target_in_bundle, original_src = queue.popleft()
        rpaths = otool_rpaths(original_src)
        for dep in otool_deps(target_in_bundle):
            if is_system_dep(dep):
                continue
            resolved = resolve_dep(dep, original_src, rpaths)
            if not resolved:
                print(f"warning: could not resolve {dep} (from {original_src})", file=sys.stderr)
                continue
            if resolved == original_src:
                continue
            dst = bundled.get(resolved)
            if dst is None:
                dst = fw_dir / resolved.name
                shutil.copy2(resolved, dst)
                make_writable(dst)
                subprocess.run(
                    ["install_name_tool", "-id", f"@executable_path/../Frameworks/{dst.name}", str(dst)],
                    check=True,
                )
                bundled[resolved] = dst
                queue.append((dst, resolved))
            new_ref = f"@executable_path/../Frameworks/{dst.name}"
            if dep != new_ref:
                make_writable(target_in_bundle)
                subprocess.run(
                    ["install_name_tool", "-change", dep, new_ref, str(target_in_bundle)],
                    check=True,
                )

    print(f"Bundled {len(bundled)} dylib(s) into {fw_dir}")
    subprocess.run(["codesign", "--force", "--deep", "--sign", "-", str(app_path)], check=True)


def main() -> int:
    if len(sys.argv) != 2:
        print(f"Usage: {sys.argv[0]} <path/to/App.app>", file=sys.stderr)
        return 2
    app_path = Path(sys.argv[1])
    if not app_path.is_dir():
        print(f"error: app bundle not found: {app_path}", file=sys.stderr)
        return 1
    bundle_app(app_path)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
