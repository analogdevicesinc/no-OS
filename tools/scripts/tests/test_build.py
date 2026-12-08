# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Analog Devices, Inc.
import subprocess

import pytest

from no_os_tools import build, cmake
from no_os_tools.build import BuildOptions, build_combinations, resolve_build_dir_base
from no_os_tools.errors import NoMatchError


def combo(project, board, variant="basic", platform="maxim"):
    return {"project": project, "variant": variant, "board": board,
            "platform": platform, "preset": board}


def test_resolve_build_dir_base(tmp_path):
    assert resolve_build_dir_base(tmp_path) == tmp_path / "build"
    assert resolve_build_dir_base(tmp_path, "out") == tmp_path / "out"
    assert resolve_build_dir_base(tmp_path, str(tmp_path / "abs")) == tmp_path / "abs"


def test_no_combinations_raises(tmp_path):
    with pytest.raises(NoMatchError, match="No matching build combinations found."):
        build_combinations(tmp_path, [], BuildOptions())


def test_dry_run_sequential(tmp_path, stub_cmake, capsys):
    combos = [combo("a", "b1"), combo("a", "b2")]
    report = build_combinations(tmp_path, combos, BuildOptions(dry_run=True))
    assert report.dry_run and report.ok
    out = capsys.readouterr().out
    assert out.startswith("Dry run: 2 combination(s)\n\n")
    assert out.count("CMAKE -B") == 2 and "Summary" not in out


def test_dry_run_parallel_lists_all_commands(tmp_path, stub_cmake, capsys):
    combos = [combo("a", "b1"), combo("a", "b2")]
    build_combinations(tmp_path, combos, BuildOptions(dry_run=True, parallel=True,
                                                      flash=True, probe="jlink"))
    out = capsys.readouterr().out
    assert "Phase 1: Configuring 2 combination(s) sequentially..." in out
    assert "[1/2]" in out and "[2/2]" in out
    assert out.count("--target flash") == 2
    assert "Phase 2" not in out


class FakeRun:
    def __init__(self, fail_boards=(), fail_step="build"):
        self.calls = []
        self.fail_boards = fail_boards
        self.fail_step = fail_step

    def __call__(self, cmd, **kwargs):
        self.calls.append(cmd)
        step = "flash" if "flash" in cmd else ("build" if "--build" in cmd else "configure")
        target = " ".join(cmd)
        if step == self.fail_step and any(f"-{b}" in target for b in self.fail_boards):
            raise subprocess.CalledProcessError(1, cmd, output="", stderr="l1\nl2\nl3\nl4\n")
        return subprocess.CompletedProcess(cmd, 0, stdout="", stderr="")


@pytest.mark.parametrize("parallel", [False, True])
def test_real_run_summary(tmp_path, stub_cmake, monkeypatch, capsys, parallel):
    fake = FakeRun(fail_boards=("b2",))
    monkeypatch.setattr(cmake.subprocess, "run", fake)
    monkeypatch.setattr(build.subprocess, "run", fake)
    combos = [combo("a", "b1"), combo("a", "b2")]
    report = build_combinations(tmp_path, combos, BuildOptions(parallel=parallel))
    assert (report.passed, report.failed) == (1, 1)
    assert report.failures[0][0]["board"] == "b2"
    out = capsys.readouterr().out
    assert "Summary: 1 passed, 1 failed" in out
    assert "  - a/basic for b2" in out
    # Only the stderr tail is shown for build failures.
    assert "    l2\n    l3\n    l4" in out and "    l1" not in out


def test_parallel_configure_failure_skips_build(tmp_path, stub_cmake, monkeypatch, capsys):
    fake = FakeRun(fail_boards=("b1",), fail_step="configure")
    monkeypatch.setattr(build.subprocess, "run", fake)
    combos = [combo("a", "b1"), combo("a", "b2")]
    report = build_combinations(tmp_path, combos, BuildOptions(parallel=True))
    builds = [c for c in fake.calls if "--build" in c]
    assert len(builds) == 1 and "a-basic-b2" in " ".join(builds[0])
    assert report.failures[0][1].startswith("Configure failed:")
    assert (report.passed, report.failed) == (1, 1)


def test_parallel_flash_serialized_note(tmp_path, stub_cmake, monkeypatch, capsys):
    fake = FakeRun()
    monkeypatch.setattr(build.subprocess, "run", fake)
    combos = [combo("a", "b1"), combo("a", "b2")]
    report = build_combinations(tmp_path, combos,
                                BuildOptions(parallel=True, flash=True, probe="jlink"))
    assert report.ok and report.passed == 2
    assert "flashing is serialized" in capsys.readouterr().out
    assert sum("flash" in c for c in fake.calls) == 2


def test_parallel_clean(tmp_path, stub_cmake, monkeypatch):
    monkeypatch.setattr(build.subprocess, "run", FakeRun())
    stale = tmp_path / "build" / "a-basic-b1" / "stale"
    stale.mkdir(parents=True)
    build_combinations(tmp_path, [combo("a", "b1"), combo("a", "b2")],
                       BuildOptions(parallel=True, clean=True))
    assert not stale.exists()
