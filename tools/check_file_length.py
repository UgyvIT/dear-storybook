#!/usr/bin/env python3
"""Fails when a C++ source file grows beyond the project's length limit.

DearStorybook prefers many small, focused files. A file that crosses the limit is a signal to
split it by responsibility; generated tables and similar data files are listed in ALLOW_LIST.
"""

from __future__ import annotations

import argparse
import subprocess
import sys
from pathlib import Path

MAX_LINES = 300
EXTENSIONS = {".h", ".hpp", ".cpp", ".inc"}
ALLOW_LIST: set[str] = set()


def tracked_files(root: Path) -> list[Path]:
    output = subprocess.run(
        ["git", "ls-files", "--cached", "--others", "--exclude-standard"],
        cwd=root,
        check=True,
        capture_output=True,
        text=True,
    ).stdout
    return [root / line for line in output.splitlines() if Path(line).suffix in EXTENSIONS]


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=Path.cwd())
    parser.add_argument("--max-lines", type=int, default=MAX_LINES)
    args = parser.parse_args()

    root = args.root.resolve()
    violations = []
    for path in tracked_files(root):
        relative = path.relative_to(root).as_posix()
        if relative in ALLOW_LIST or not path.is_file():
            continue
        with path.open(encoding="utf-8") as handle:
            count = sum(1 for _ in handle)
        if count > args.max_lines:
            violations.append((relative, count))

    for relative, count in sorted(violations):
        print(f"{relative}: {count} lines (limit {args.max_lines})", file=sys.stderr)
    return 1 if violations else 0


if __name__ == "__main__":
    sys.exit(main())
