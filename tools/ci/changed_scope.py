#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Paul Woisard
# SPDX-License-Identifier: GPL-3.0-or-later
"""Does a pull request change documentation only?

The CI reads the names of the changed files on stdin (one per line, the old name of a renamed file
included) and prints `docs_only=true` or `docs_only=false`, which the `scope` job of
.github/workflows/ci.yml hands to the heavy jobs. Documentation only means that EVERY file is a Markdown
file or is under `docs/`. Anything else, a list that is empty, a name that looks odd or a list that may be
cut short runs the full CI: a doubt is never a reason to skip a test.
"""
from __future__ import annotations

import sys

# GitHub lists at most 3000 files of a pull request: a list that long may be cut short.
API_FILE_LIMIT = 3000


def is_documentation(path: str) -> bool:
    """One file name as the GitHub API gives it (relative, with `/`). Pure."""
    if not path or path.startswith("/") or "\\" in path or "\x00" in path:
        return False
    if any(part in ("", ".", "..") for part in path.split("/")):
        return False
    return path.endswith(".md") or path.startswith("docs/")


def docs_only(paths: list[str]) -> bool:
    """True only when there is at least one file and every one is documentation. Pure."""
    if not paths or len(paths) >= API_FILE_LIMIT:
        return False
    return all(is_documentation(path) for path in paths)


def main() -> int:
    paths = [line.rstrip("\r\n") for line in sys.stdin if line.strip()]
    answer = docs_only(paths)
    print(f"docs_only={'true' if answer else 'false'}")
    print(f"{len(paths)} file name(s) read", file=sys.stderr)
    return 0


if __name__ == "__main__":
    sys.exit(main())
