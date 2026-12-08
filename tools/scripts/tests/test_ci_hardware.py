# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Analog Devices, Inc.
import json
import sys
import types

import pytest

from no_os_tools.ci import cloudsmith, hardware as hw
from no_os_tools.errors import CiError


def test_collect_hardware(fake_repo):
    assert hw.collect_hardware(fake_repo) == {"legacy_hw_zed", "gdesign_zed", "other_zcu102"}
    assert hw.collect_hardware(fake_repo, ["gdesign_zed"]) == {"legacy_hw_zed", "other_zcu102"}


def test_collect_hardware_survives_discovery_errors(fake_repo, monkeypatch, capsys):
    def boom(_):
        raise RuntimeError("bad presets")

    monkeypatch.setattr(hw, "cmake_xilinx_hardware", boom)
    assert hw.collect_hardware(fake_repo) == {"legacy_hw_zed"}
    assert "Could not scan CMake .conf for xilinx hardware: bad presets" in capsys.readouterr().out


def test_latest_timestamps():
    structure = {
        "2024_01_01-00_00_00/a/": ["system_top.xsa"],
        "2025_01_01-00_00_00/a/": ["system_top.xsa"],
        "2026_01_01-00_00_00/a/": ["other.txt"],
        "2025_06_01-00_00_00/b/": ["system_top.xsa"],
        "2025_06_01-00_00_00/": ["system_top.xsa"],
    }
    assert hw.latest_timestamps(structure) == {"a": "2025_01_01-00_00_00",
                                               "b": "2025_06_01-00_00_00"}


class FakeCS:
    """Fake cloudsmith_helper: 'downloads' write system_top.xsa into the CWD."""

    def __init__(self, files=None, structure=None, props=None, fail=()):
        self.files = files or {}
        self.structure = structure or {}
        self.props = props or {}
        self.fail = fail

    def get_files(self, package_version=None, repo=None):
        return self.files.get(package_version, [])

    def get_folder_and_files_structure(self, package_version=None, repo=None):
        return self.structure

    def get_artifacts_from_location(self, package_version=None, package_name=None, repo=None):
        if any(f in package_version for f in self.fail):
            raise IOError("download failed")
        with open(package_name, "w") as f:
            f.write(package_version)

    def get_item_properties_as_dict(self, package_version=None, package_name=None, repo=None):
        return self.props.get(package_version, {})


def test_download_latest(fake_repo, tmp_path, capsys):
    build = tmp_path / "builds"
    stale = build / "new_hardware" / "old_hw"
    stale.mkdir(parents=True)
    cs = FakeCS(structure={
        "2025_01_01-00_00_00/gdesign_zed/": ["system_top.xsa"],
        "2025_02_01-00_00_00/gdesign_zed/": ["system_top.xsa"],
        "2025_01_01-00_00_00/legacy_hw_zed/": ["system_top.xsa"],
    }, props={"base/2025_02_01-00_00_00/gdesign_zed/": {"git_sha": ["abc123"]}},
        fail=("legacy_hw_zed",))
    prov = hw.download_hardware(fake_repo, build, "base/", [], cs, workdir=tmp_path)
    assert prov == {"gdesign_zed": "2025_02_01-00_00_00"}
    xsa = build / "new_hardware" / "gdesign_zed" / "system_top.xsa"
    assert xsa.read_text() == "base/2025_02_01-00_00_00/gdesign_zed/"
    assert not stale.exists()
    assert json.loads((build / "new_hardware" / "xsa_provenance.json").read_text()) == prov
    out = capsys.readouterr().out
    assert "Project other_zcu102 was not found on server" in out
    assert "Error while downloading legacy_hw_zed" in out
    assert "(git sha abc123)" in out
    assert not (tmp_path / "system_top.xsa").exists()


def test_download_pinned_timestamp(fake_repo, tmp_path, capsys):
    base = "hdl/main/hdl_output/2024_05_06-07_08_09/"
    cs = FakeCS(files={base + "gdesign_zed/": ["system_top.xsa"]})
    prov = hw.download_hardware(fake_repo, tmp_path / "b", base, ["legacy_hw_zed"], cs,
                                workdir=tmp_path)
    assert prov == {"gdesign_zed": "2024_05_06-07_08_09"}
    assert "Missing other_zcu102 from specific timestamp" in capsys.readouterr().out


def test_cli_download_hw(runner, fake_repo, tmp_path, monkeypatch):
    from no_os_tools.cli.ci_cmds import ci_download_hw

    seen = {}
    monkeypatch.setattr(cloudsmith, "load", lambda dirs: "CS")
    monkeypatch.setattr(hw, "download_hardware",
                        lambda *a: seen.update(args=a))
    result = runner.invoke(ci_download_hw, [str(fake_repo), str(tmp_path / "b"),
                                            "hdl/main/hdl_output/", "['x', 'y']"])
    assert result.exit_code == 0, result.output
    assert seen["args"][3:] == (["x", "y"], "CS")


def test_cli_download_hw_bad_blacklist(runner, fake_repo, tmp_path):
    from no_os_tools.cli.ci_cmds import ci_download_hw

    result = runner.invoke(ci_download_hw, [str(fake_repo), str(tmp_path), "p/", "not a list"])
    assert result.exit_code == 2


# ---- cloudsmith helper loading ---------------------------------------------

def test_cloudsmith_missing(tmp_path, block_modules):
    block_modules("cloudsmith_helper")
    with pytest.raises(CiError, match="curl -fL"):
        cloudsmith.load([tmp_path])


def test_cloudsmith_loaded_from_search_dir(tmp_path, monkeypatch):
    monkeypatch.delitem(sys.modules, "cloudsmith_helper", raising=False)
    monkeypatch.setattr(sys, "path", list(sys.path))
    (tmp_path / "cloudsmith_helper.py").write_text(
        "".join(f"def {n}(**kw): pass\n" for n in cloudsmith.REQUIRED))
    try:
        assert cloudsmith.load([tmp_path]).__file__.startswith(str(tmp_path))
    finally:
        sys.modules.pop("cloudsmith_helper", None)


def test_cloudsmith_incomplete(monkeypatch):
    monkeypatch.setitem(sys.modules, "cloudsmith_helper", types.ModuleType("cloudsmith_helper"))
    with pytest.raises(CiError, match="missing required function"):
        cloudsmith.load()
