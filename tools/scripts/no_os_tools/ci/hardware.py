# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Analog Devices, Inc.
"""Collect the HDL hardware a CI run needs and download its .xsa files.

Formerly ``tools/scripts/download_files.py``.
"""

import json
import os
import re
import shutil
from pathlib import Path

from ..discovery import (discover_boards_for_variant, discover_projects,
                         discover_variants, load_presets, xilinx_hardware_name)
from ..log import warn_plain

NEW_HW_DIR_NAME = "new_hardware"
PROVENANCE_FILE = "xsa_provenance.json"
XSA_NAME = "system_top.xsa"
HDL_REPO = "sdg-hdl"
TIMESTAMP_RE = re.compile(r"\d{4}_\d{2}_\d{2}-\d{2}_\d{2}_\d{2}")


def builds_json_hardware(noos_path):
    """Hardware names listed in ``projects/*/builds.json`` 'hardware' arrays."""
    names = []
    projects_dir = Path(noos_path) / "projects"
    for entry in sorted(projects_dir.iterdir()):
        builds = entry / "builds.json"
        if not builds.is_file():
            continue
        with open(builds) as f:
            data = json.load(f)
        for config in data.values():
            for params in config.values():
                names.extend(params.get("hardware", []))
    return names


def cmake_xilinx_hardware(noos_path):
    """Hardware names of the CMake xilinx combinations.

    CMake-migrated Xilinx projects carry no 'hardware' array in builds.json.
    Their .xsa is described by CONFIG_XILINX_HDL_DESIGN in the variant (or
    board) .conf, combined with the CMake board (e.g. ``adv7511_zed``). Only
    boards with a xilinx preset are considered.
    """
    root = Path(noos_path)
    xilinx_boards = {p["board"] for p in load_presets(root).values()
                     if p.get("platform") == "xilinx"}
    names = []
    for project in discover_projects(root):
        for variant in discover_variants(root, project):
            boards, _ = discover_boards_for_variant(root, project, variant)
            for board in boards:
                if board not in xilinx_boards:
                    continue
                name = xilinx_hardware_name(root, project, variant, board)
                if name:
                    names.append(name)
    return names


def collect_hardware(noos_path, blacklist=()):
    """Return the set of hardware names to download, minus ``blacklist``."""
    names = builds_json_hardware(noos_path)
    # Guarded: a discovery failure must not break the builds.json path.
    try:
        names.extend(cmake_xilinx_hardware(noos_path))
    except Exception as e:  # noqa: BLE001 - best effort by design
        warn_plain("Could not scan CMake .conf for xilinx hardware: %s" % e)
    return set(names) - set(blacklist)


def _clear_dir(path):
    path.mkdir(parents=True, exist_ok=True)
    for child in path.iterdir():
        if child.is_dir() and not child.is_symlink():
            shutil.rmtree(child)
        else:
            child.unlink()


def _fetch_xsa(cs, package_version, dest_dir, workdir):
    """Download system_top.xsa from ``package_version`` into ``dest_dir``."""
    dest_dir.mkdir(parents=True, exist_ok=True)
    # The helper drops the artifact in the current directory.
    cwd = os.getcwd()
    os.chdir(workdir)
    try:
        cs.get_artifacts_from_location(package_version=package_version,
                                       package_name=XSA_NAME, repo=HDL_REPO)
    finally:
        os.chdir(cwd)
    shutil.move(str(Path(workdir) / XSA_NAME), str(dest_dir / XSA_NAME))


def latest_timestamps(structure):
    """Map hardware -> newest ``<timestamp>`` folder holding a system_top.xsa.

    ``structure`` is ``{"<timestamp>/<hardware>/": [files...]}``. Timestamp
    names (YYYY_MM_DD-HH_MM_SS) compare chronologically as strings.
    """
    latest = {}
    for rel_path, files in structure.items():
        if XSA_NAME not in files:
            continue
        parts = rel_path.strip("/").split("/")
        if len(parts) != 2:
            continue
        ts, hardware = parts
        if hardware not in latest or ts > latest[hardware]:
            latest[hardware] = ts
    return latest


def download_hardware(noos_path, build_path, hdl_server_base_path, blacklist,
                      cs, workdir=None):
    """Stage ``system_top.xsa`` for every needed hardware.

    Files land in ``<build_path>/new_hardware/<hardware>/system_top.xsa``. A
    hardware -> HDL-timestamp map is written to
    ``new_hardware/xsa_provenance.json`` (consumed by the staleness check)
    and returned. Individual download failures are warnings, never fatal.
    """
    new_hw_dir = Path(build_path) / NEW_HW_DIR_NAME
    _clear_dir(new_hw_dir)
    workdir = Path(workdir or os.getcwd())
    hardware_set = collect_hardware(noos_path, blacklist)
    timestamp_match = TIMESTAMP_RE.search(hdl_server_base_path)
    provenance = {}

    if timestamp_match:
        stamp = timestamp_match.group()
        for hardware in sorted(hardware_set):
            try:
                file_path = hdl_server_base_path + hardware + "/"
                if XSA_NAME in cs.get_files(package_version=file_path, repo=HDL_REPO):
                    _fetch_xsa(cs, file_path, new_hw_dir / hardware, workdir)
                    provenance[hardware] = stamp
                else:
                    warn_plain("Missing " + hardware + " from specific timestamp " + stamp)
            except Exception as e:  # noqa: BLE001 - skip, don't abort the scan
                warn_plain("Error while downloading " + hardware +
                           " from specific timestamp " + stamp + ": " + repr(e))
    else:
        # Hardware-first resolution: fetch the "<timestamp>/<hardware>/" map
        # once, then pick the NEWEST timestamp that contains a system_top.xsa
        # for each hardware, however old (its provenance is logged).
        structure = cs.get_folder_and_files_structure(
            package_version=hdl_server_base_path, repo=HDL_REPO)
        latest = latest_timestamps(structure)
        for hardware in sorted(hardware_set):
            ts = latest.get(hardware)
            if ts is None:
                warn_plain("Project " + hardware + " was not found on server")
                continue
            d_path = hdl_server_base_path + ts + "/" + hardware + "/"
            try:
                _fetch_xsa(cs, d_path, new_hw_dir / hardware, workdir)
            except Exception as e:  # noqa: BLE001
                warn_plain("Error while downloading " + hardware +
                           " from timestamp " + ts + ": " + repr(e))
                continue
            provenance[hardware] = ts
            git_sha = "unknown"
            try:
                props = cs.get_item_properties_as_dict(
                    package_version=d_path, package_name=XSA_NAME, repo=HDL_REPO)
                if props.get("git_sha"):
                    git_sha = props["git_sha"][0]
            except Exception as e:  # noqa: BLE001
                warn_plain("Could not read properties for " + hardware +
                           " on timestamp " + ts + ": " + repr(e))
            print("Building " + hardware + ": using system_top.xsa from timestamp "
                  + ts + " (git sha " + git_sha + ")")

    try:
        with open(new_hw_dir / PROVENANCE_FILE, "w") as f:
            json.dump(provenance, f)
    except OSError as e:
        warn_plain("Could not write xsa provenance manifest: " + repr(e))
    return provenance
