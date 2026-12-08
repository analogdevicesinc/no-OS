# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Analog Devices, Inc.
"""Discover valid project/variant/board build combinations.

Combinations come from the board presets (root ``CMakePresets.json`` and the
files it includes) crossed with each project's variant ``*.conf`` files and
its per-variant (or flat, legacy) ``boards/*.conf`` files.
"""

import json
from pathlib import Path

#: Project directories that are never built.
SKIP_PROJECTS = frozenset({"template", "no-os-sample-project"})


def load_presets(repo_root):
    """Parse root CMakePresets.json and all included files to extract board presets.

    Returns dict: preset_name -> {name, board, platform, description}.
    Hidden presets and presets without both BOARD and PLATFORM are skipped.
    """
    repo_root = Path(repo_root)
    presets = {}

    def parse_file(filepath):
        with open(filepath) as f:
            data = json.load(f)

        # Includes are resolved relative to the repository root.
        for inc in data.get("include", []):
            inc_path = repo_root / inc
            if inc_path.exists():
                parse_file(inc_path)

        for preset in data.get("configurePresets", []):
            if preset.get("hidden", False):
                continue
            cache = preset.get("cacheVariables", {})
            board = cache.get("BOARD", "")
            platform = cache.get("PLATFORM", "")
            if board and platform:
                presets[preset["name"]] = {
                    "name": preset["name"],
                    "board": board,
                    "platform": platform,
                    "description": preset.get("description", ""),
                }

    parse_file(repo_root / "CMakePresets.json")
    return presets


def discover_projects(repo_root):
    """Return sorted project names (directories under projects/ with a CMakeLists.txt)."""
    projects_dir = Path(repo_root) / "projects"
    projects = []
    for entry in sorted(projects_dir.iterdir()):
        if entry.is_dir() and entry.name not in SKIP_PROJECTS:
            if (entry / "CMakeLists.txt").exists():
                projects.append(entry.name)
    return projects


def discover_variants(repo_root, project):
    """Return variant names (the project's ``*.conf`` file stems), sorted."""
    project_dir = Path(repo_root) / "projects" / project
    return [conf.stem for conf in sorted(project_dir.glob("*.conf"))]


def discover_boards_for_variant(repo_root, project, variant):
    """Find valid boards for a project/variant combination.

    Priority:

    1. Per-variant dir: ``projects/<project>/boards/<variant>/*.conf``
    2. Flat (legacy): ``projects/<project>/boards/*.conf``
    3. No .conf files found: returns an empty list, meaning the
       configuration is not available for this example.

    Returns ``(boards, source_type)`` where source_type is ``'variant'``,
    ``'flat'`` or ``'none'``.
    """
    boards_dir = Path(repo_root) / "projects" / project / "boards"

    variant_dir = boards_dir / variant
    if variant_dir.is_dir():
        boards = sorted(f.stem for f in variant_dir.glob("*.conf"))
        if boards:
            return boards, "variant"

    if boards_dir.is_dir():
        flat_boards = sorted(
            f.stem for f in boards_dir.glob("*.conf") if f.is_file()
        )
        if flat_boards:
            return flat_boards, "flat"

    return [], "none"


def read_conf_string(conf_path, symbol):
    """Return the value of a ``CONFIG_<symbol>="..."`` assignment in a .conf file.

    Returns the unquoted value, or None if the file or symbol is absent.
    Deliberately a plain text scan so it runs before (and without) any
    cmake/Kconfig invocation.
    """
    conf_path = Path(conf_path)
    if not conf_path.is_file():
        return None
    key = f"CONFIG_{symbol}"
    for line in conf_path.read_text().splitlines():
        line = line.strip()
        if line.startswith("#") or "=" not in line:
            continue
        name, _, value = line.partition("=")
        if name.strip() == key:
            return value.strip().strip('"')
    return None


# Historical private name, kept for code that imported it from no_os_build.
_read_conf_string = read_conf_string


def xilinx_hardware_name(repo_root, project, variant, board):
    """Compose the HDL hardware name for a Xilinx (project, variant, board).

    The name is ``<CONFIG_XILINX_HDL_DESIGN>_<board>`` (e.g. ``adv7511_zed``),
    matching the artifact-server folder that holds system_top.xsa. The design
    prefix is read from the board .conf (``boards/<variant>/<board>.conf``)
    when set there, and from the variant .conf otherwise. Returns None when
    neither declares a design (i.e. not a Xilinx build).
    """
    proj_dir = Path(repo_root) / "projects" / project
    design = (
        read_conf_string(proj_dir / "boards" / variant / f"{board}.conf",
                         "XILINX_HDL_DESIGN")
        or read_conf_string(proj_dir / f"{variant}.conf", "XILINX_HDL_DESIGN")
    )
    if not design:
        return None
    return f"{design}_{board}"


def discover_all_combinations(repo_root, presets):
    """Build the full list of valid combinations.

    Each entry is a dict with ``project``, ``variant``, ``board``,
    ``platform`` and ``preset`` keys. Boards without a matching preset are
    skipped.
    """
    board_to_preset = {}
    for preset in presets.values():
        board_to_preset[preset["board"]] = preset

    combinations = []
    for project in discover_projects(repo_root):
        for variant in discover_variants(repo_root, project):
            boards, _source = discover_boards_for_variant(
                repo_root, project, variant)
            for board in boards:
                if board in board_to_preset:
                    p = board_to_preset[board]
                    combinations.append({
                        "project": project,
                        "variant": variant,
                        "board": board,
                        "platform": p["platform"],
                        "preset": p["name"],
                    })
    return combinations


def filter_combinations(combinations, project=None, variant=None, board=None):
    """Filter combinations by any subset of criteria."""
    result = combinations
    if project:
        result = [c for c in result if c["project"] == project]
    if variant:
        result = [c for c in result if c["variant"] == variant]
    if board:
        result = [c for c in result if c["board"] == board]
    return result


def format_table(combinations):
    """Render combinations as the ``list`` table (no trailing newline)."""
    if not combinations:
        return "No matching combinations found."

    headers = ["PROJECT", "VARIANT", "BOARD", "PLATFORM"]
    keys = ["project", "variant", "board", "platform"]
    widths = [len(h) for h in headers]
    for c in combinations:
        for i, key in enumerate(keys):
            widths[i] = max(widths[i], len(c[key]))

    fmt = "  ".join(f"{{:<{w}}}" for w in widths)
    lines = [fmt.format(*headers), "  ".join("─" * w for w in widths)]
    lines.extend(fmt.format(*(c[k] for k in keys)) for c in combinations)
    lines.append("")
    lines.append(f"{len(combinations)} combination(s)")
    return "\n".join(lines)


def print_table(combinations):
    """Print combinations as a formatted table."""
    print(format_table(combinations))
