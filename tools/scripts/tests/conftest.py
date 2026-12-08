# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Analog Devices, Inc.
"""Shared fixtures: a synthetic no-OS checkout, module blocking, CLI runner."""

import json
import sys
from pathlib import Path

import pytest
from click.testing import CliRunner

SCRIPTS_DIR = Path(__file__).resolve().parents[1]
REPO_ROOT = SCRIPTS_DIR.parents[1]
DATA_DIR = Path(__file__).resolve().parent / "data"

#: Board presets of the synthetic repository: name -> (BOARD, PLATFORM).
PRESETS = {
    "maxboard": ("maxboard", "maxim"),
    "stmboard": ("stmboard", "stm32"),
    "zed": ("zed", "xilinx"),
    "zcu102": ("zcu102", "xilinx"),
}

#: Files of the synthetic repository (path -> content).
FILES = {
    "projects/alpha/CMakeLists.txt": "",
    "projects/alpha/basic.conf": "CONFIG_FOO=y\n",
    "projects/alpha/iio.conf": "",
    "projects/alpha/boards/basic/maxboard.conf": "",
    "projects/alpha/boards/basic/stmboard.conf": "",
    "projects/alpha/boards/iio/maxboard.conf": "",
    # Flat (legacy) board layout; unknownboard has no preset.
    "projects/beta/CMakeLists.txt": "",
    "projects/beta/demo.conf": "",
    "projects/beta/boards/maxboard.conf": "",
    "projects/beta/boards/unknownboard.conf": "",
    # Xilinx: design from the variant .conf, overridden per board.
    "projects/gamma/CMakeLists.txt": "",
    "projects/gamma/hdl.conf": '# comment\nCONFIG_XILINX_HDL_DESIGN="gdesign"\n',
    "projects/gamma/boards/hdl/zed.conf": "",
    "projects/gamma/boards/hdl/zcu102.conf": 'CONFIG_XILINX_HDL_DESIGN="other"\n',
    # No CMakeLists.txt: not a CMake project.
    "projects/delta/basic.conf": "",
    "projects/delta/boards/maxboard.conf": "",
    # Never built.
    "projects/template/CMakeLists.txt": "",
    "projects/template/basic.conf": "",
    "projects/template/boards/maxboard.conf": "",
    # CMake project without variants.
    "projects/epsilon/CMakeLists.txt": "",
    # Empty per-variant dir falls back to the flat layout.
    "projects/zeta/CMakeLists.txt": "",
    "projects/zeta/basic.conf": "",
    "projects/zeta/boards/basic/.keep": "",
    "projects/zeta/boards/stmboard.conf": "",
    # Legacy builds.json hardware list (CI hardware download).
    "projects/legacy/builds.json": json.dumps(
        {"xilinx": {"legacy_zed": {"hardware": ["legacy_hw_zed"]}}}),
}

#: Combinations the synthetic repository must yield, in discovery order.
EXPECTED_COMBOS = [
    ("alpha", "basic", "maxboard", "maxim"),
    ("alpha", "basic", "stmboard", "stm32"),
    ("alpha", "iio", "maxboard", "maxim"),
    ("beta", "demo", "maxboard", "maxim"),
    ("gamma", "hdl", "zcu102", "xilinx"),
    ("gamma", "hdl", "zed", "xilinx"),
    ("zeta", "basic", "stmboard", "stm32"),
]


def make_repo(root, files=None, presets=None):
    """Create a synthetic no-OS checkout under ``root``."""
    root = Path(root)
    root.mkdir(parents=True, exist_ok=True)
    presets = PRESETS if presets is None else presets
    (root / "CMakePresets.json").write_text(json.dumps({
        "version": 6,
        "include": ["board_configs/presets.json", "board_configs/missing.json"],
        "configurePresets": [
            {"name": "base", "hidden": True,
             "cacheVariables": {"BOARD": "hidden", "PLATFORM": "maxim"}},
        ],
    }))
    (root / "board_configs").mkdir(exist_ok=True)
    configure = [{"name": name, "description": f"{board} board",
                  "cacheVariables": {"BOARD": board, "PLATFORM": platform}}
                 for name, (board, platform) in presets.items()]
    configure.append({"name": "noboard", "cacheVariables": {"PLATFORM": "maxim"}})
    (root / "board_configs" / "presets.json").write_text(
        json.dumps({"version": 6, "configurePresets": configure}))
    for rel, content in (FILES if files is None else files).items():
        path = root / rel
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(content)
    return root


@pytest.fixture
def fake_repo(tmp_path):
    """A synthetic no-OS checkout (see FILES/PRESETS)."""
    return make_repo(tmp_path / "no-OS")


@pytest.fixture
def stub_cmake(monkeypatch):
    """Make the resolved cmake path a fixed, recognizable string."""
    from no_os_tools import cmake
    from no_os_tools.ci import build as ci_build

    monkeypatch.setattr(cmake, "resolve_cmake", lambda: "CMAKE")
    monkeypatch.setattr(ci_build, "resolve_cmake", lambda: "CMAKE")
    return "CMAKE"


@pytest.fixture
def block_modules(monkeypatch):
    """Return a function that makes ``import <name>`` raise ImportError."""

    def block(*names):
        for name in names:
            monkeypatch.setitem(sys.modules, name, None)

    return block


@pytest.fixture
def runner():
    return CliRunner()


@pytest.fixture
def invoke(runner):
    """Invoke the ``no-os`` CLI: ``invoke(args, repo=None)``."""
    from no_os_tools.cli import cli

    def _invoke(args, repo=None, **kwargs):
        argv = (["--repo-root", str(repo)] if repo else []) + list(args)
        return runner.invoke(cli, argv, **kwargs)

    return _invoke
