# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Analog Devices, Inc.
from conftest import EXPECTED_COMBOS

from no_os_tools import discovery as d


def test_load_presets_skips_hidden_and_incomplete(fake_repo):
    presets = d.load_presets(fake_repo)
    assert set(presets) == {"maxboard", "stmboard", "zed", "zcu102"}
    assert presets["zed"] == {"name": "zed", "board": "zed", "platform": "xilinx",
                              "description": "zed board"}


def test_discover_projects(fake_repo):
    # delta has no CMakeLists.txt, template is always skipped.
    assert d.discover_projects(fake_repo) == ["alpha", "beta", "epsilon", "gamma", "zeta"]


def test_discover_variants(fake_repo):
    assert d.discover_variants(fake_repo, "alpha") == ["basic", "iio"]
    assert d.discover_variants(fake_repo, "epsilon") == []


def test_boards_variant_layout(fake_repo):
    assert d.discover_boards_for_variant(fake_repo, "alpha", "basic") == (
        ["maxboard", "stmboard"], "variant")


def test_boards_flat_layout(fake_repo):
    assert d.discover_boards_for_variant(fake_repo, "beta", "demo") == (
        ["maxboard", "unknownboard"], "flat")


def test_boards_empty_variant_dir_falls_back_to_flat(fake_repo):
    assert d.discover_boards_for_variant(fake_repo, "zeta", "basic") == (["stmboard"], "flat")


def test_boards_none(fake_repo):
    assert d.discover_boards_for_variant(fake_repo, "epsilon", "x") == ([], "none")


def test_read_conf_string(fake_repo):
    conf = fake_repo / "projects" / "gamma" / "hdl.conf"
    assert d.read_conf_string(conf, "XILINX_HDL_DESIGN") == "gdesign"
    assert d.read_conf_string(conf, "MISSING") is None
    assert d.read_conf_string(conf.with_name("nope.conf"), "X") is None


def test_xilinx_hardware_name(fake_repo):
    assert d.xilinx_hardware_name(fake_repo, "gamma", "hdl", "zed") == "gdesign_zed"
    # Board .conf overrides the variant's design.
    assert d.xilinx_hardware_name(fake_repo, "gamma", "hdl", "zcu102") == "other_zcu102"
    assert d.xilinx_hardware_name(fake_repo, "alpha", "basic", "maxboard") is None


def test_discover_all_combinations(fake_repo):
    combos = d.discover_all_combinations(fake_repo, d.load_presets(fake_repo))
    assert [(c["project"], c["variant"], c["board"], c["platform"]) for c in combos] \
        == EXPECTED_COMBOS
    assert all(c["preset"] == c["board"] for c in combos)


def test_filter_combinations(fake_repo):
    combos = d.discover_all_combinations(fake_repo, d.load_presets(fake_repo))
    assert len(d.filter_combinations(combos)) == len(combos)
    assert {c["project"] for c in d.filter_combinations(combos, project="alpha")} == {"alpha"}
    got = d.filter_combinations(combos, project="alpha", variant="basic", board="stmboard")
    assert [c["board"] for c in got] == ["stmboard"]
    assert d.filter_combinations(combos, board="nope") == []


def test_format_table():
    combos = [{"project": "p", "variant": "variant", "board": "b", "platform": "maxim"}]
    lines = d.format_table(combos).split("\n")
    assert lines[0] == "PROJECT  VARIANT  BOARD  PLATFORM"
    assert lines[1] == "  ".join("\u2500" * n for n in (7, 7, 5, 8))
    assert lines[2] == "p        variant  b      maxim   "
    assert lines[-2:] == ["", "1 combination(s)"]


def test_format_table_empty():
    assert d.format_table([]) == "No matching combinations found."
