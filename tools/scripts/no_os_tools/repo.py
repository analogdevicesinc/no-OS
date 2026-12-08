# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Analog Devices, Inc.
"""Locate the no-OS repository root."""

from pathlib import Path

from .errors import RepoNotFoundError

#: Environment variable that overrides repository discovery.
REPO_ROOT_ENV = "NO_OS_DIR"


def is_repo_root(path):
    """True if ``path`` looks like the top of a no-OS checkout."""
    path = Path(path)
    return (path / "CMakePresets.json").is_file() and (path / "projects").is_dir()


def find_root_from(start):
    """Walk up from ``start`` (inclusive); return the repo root or None."""
    path = Path(start).resolve()
    if path.is_file():
        path = path.parent
    for candidate in (path, *path.parents):
        if is_repo_root(candidate):
            return candidate
    return None


def find_repo_root(explicit=None, hint=None, cwd=None):
    """Resolve the no-OS repository root.

    Precedence:

    1. ``explicit`` (``--repo-root`` / ``$NO_OS_DIR``): must be a repo root.
    2. ``hint``: a path inside the checkout the caller belongs to (the legacy
       ``tools/scripts/*.py`` shims pass their own location, preserving their
       historical "operate on the repo I live in" behaviour).
    3. The current working directory, walking upwards.
    4. This package's own location (source-tree / editable installs).
    """
    if explicit:
        root = Path(explicit).expanduser().resolve()
        if not is_repo_root(root):
            raise RepoNotFoundError(
                f"{root} is not a no-OS repository root "
                "(expected CMakePresets.json and a projects/ directory)")
        return root
    starts = [hint, cwd if cwd is not None else Path.cwd(), Path(__file__)]
    for start in starts:
        if start is None:
            continue
        root = find_root_from(start)
        if root is not None:
            return root
    raise RepoNotFoundError(
        "Could not find no-OS repo root (no CMakePresets.json found)")
