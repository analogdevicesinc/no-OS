# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Analog Devices, Inc.
"""Sanity checks against the real no-OS checkout (fast; nothing is built)."""

import pytest
from conftest import REPO_ROOT

from no_os_tools.ci.build import CMAKE_PLATFORMS
from no_os_tools.discovery import discover_all_combinations, load_presets

pytestmark = pytest.mark.repo


@pytest.fixture(scope="module")
def combos():
    return discover_all_combinations(REPO_ROOT, load_presets(REPO_ROOT))


def test_presets_cover_known_platforms():
    platforms = {p["platform"] for p in load_presets(REPO_ROOT).values()}
    # The CI builds only CMAKE_PLATFORMS through CMake: a platform with presets
    # that is missing there (as altera once was) is silently never built.
    assert platforms <= CMAKE_PLATFORMS | {"ftd2xx"}, platforms - CMAKE_PLATFORMS
    assert {"maxim", "stm32", "xilinx"} <= platforms


def test_combinations_are_consistent(combos):
    assert len(combos) > 100
    for c in combos:
        conf = REPO_ROOT / "projects" / c["project"] / f"{c['variant']}.conf"
        assert conf.is_file(), c
        assert c["platform"] in CMAKE_PLATFORMS, c


def test_xilinx_combos_declare_a_design(combos):
    from no_os_tools.discovery import xilinx_hardware_name

    missing = [c for c in combos if c["platform"] == "xilinx"
               and not xilinx_hardware_name(REPO_ROOT, c["project"], c["variant"], c["board"])]
    assert not missing, missing[:5]


def test_cli_dry_run_against_repo(invoke, combos, stub_cmake):
    c = combos[0]
    result = invoke(["build", "--project", c["project"], "--variant", c["variant"],
                     "--board", c["board"], "--dry-run"], repo=REPO_ROOT)
    assert result.exit_code == 0, result.output
    assert f"--preset {c['preset']} -DPROJECT_DEFCONFIG={c['project']}/{c['variant']}.conf" \
        in result.output
