# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Analog Devices, Inc.
import json
import os
import subprocess
from types import SimpleNamespace

import pytest

from no_os_tools import cmake

COMBO = {"project": "alpha", "variant": "basic", "board": "maxboard",
         "platform": "maxim", "preset": "maxboard"}


def test_resolve_cmake_skips_vitis_bundle(tmp_path, monkeypatch):
    if os.name == "nt":
        pytest.skip("POSIX executable-bit semantics")
    vitis = tmp_path / "Vitis" / "tps" / "lnx64" / "cmake-3.3.2" / "bin"
    good = tmp_path / "usr" / "bin"
    for d in (vitis, good):
        d.mkdir(parents=True)
        exe = d / "cmake"
        exe.write_text("#!/bin/sh\n")
        exe.chmod(0o755)
    monkeypatch.setenv("PATH", os.pathsep.join([str(vitis), "", str(good)]))
    cmake.resolve_cmake.cache_clear()
    try:
        assert cmake.resolve_cmake() == str(good / "cmake")
    finally:
        cmake.resolve_cmake.cache_clear()


def test_resolve_cmake_fallback(tmp_path, monkeypatch):
    monkeypatch.setenv("PATH", str(tmp_path))
    cmake.resolve_cmake.cache_clear()
    try:
        assert cmake.resolve_cmake() == "cmake"
        assert cmake.CMAKE == "cmake"  # lazy module attribute
    finally:
        cmake.resolve_cmake.cache_clear()


def test_unknown_module_attribute():
    with pytest.raises(AttributeError):
        cmake.NOT_A_THING  # noqa: B018


def test_combo_build_dir(tmp_path):
    assert cmake.combo_build_dir(tmp_path, COMBO) == tmp_path / "alpha-basic-maxboard"


@pytest.mark.parametrize("tokens,expected", [
    (["cmake", "-B", "/a/b"], "cmake -B /a/b"),
    (["cmake", "-B", "/a b/c"], 'cmake -B "/a b/c"'),
    (["C:\\Users\\x\\cmake.exe"], '"C:\\Users\\x\\cmake.exe"'),
    (['say "hi"'], '"say \\"hi\\""'),
    (["", "x"], '"" x'),
])
def test_quote_cmd(tokens, expected):
    assert cmake.quote_cmd(tokens) == expected


def test_first_cmake_error_picks_first_block():
    stderr = ("noise\n"
              "CMake Error at toolchain.cmake:3 (message):\n"
              "  compiler not found\n"
              "\n"
              "Call Stack (most recent call first):\n"
              "  CMakeLists.txt:1\n"
              "CMake Error: CMAKE_C_COMPILER not set\n")
    assert cmake.first_cmake_error(stderr) == (
        "CMake Error at toolchain.cmake:3 (message):\n  compiler not found")


def test_first_cmake_error_tail_when_none():
    assert cmake.first_cmake_error("x" * 600) == "x" * 500
    assert cmake.first_cmake_error(None) == ""


def test_append_log(tmp_path):
    log = tmp_path / "sub" / "build.log"
    cmake.append_log(log, "Configure", SimpleNamespace(stdout="out\n", stderr="err\n"))
    cmake.append_log(log, "Build", SimpleNamespace(stdout=None, stderr=""))
    assert log.read_text() == "=== Configure ===\nout\nerr\n\n=== Build ===\n\n"


def test_read_cmake_cache_value(tmp_path):
    (tmp_path / "CMakeCache.txt").write_text(
        "# comment\nXILINX_ARCH:STRING=psu_cortexa53_0\nOTHER:BOOL=ON\n")
    assert cmake.read_cmake_cache_value(tmp_path, "XILINX_ARCH") == "psu_cortexa53_0"
    assert cmake.read_cmake_cache_value(tmp_path, "MISSING") is None
    assert cmake.read_cmake_cache_value(tmp_path / "nope", "X") is None


def test_harvest_compile_manifest(tmp_path):
    entries = [
        {"file": "/s/a.c", "command": "gcc -I/inc1 -I /inc2 -DA=1 -D B -include cfg.h -c a.c"},
        {"file": "/s/b.c", "command": "gcc -I/inc1 -DA=1 -include cfg.h -c b.c -I"},
        {"file": "/s/a.c", "command": "gcc"},
    ]
    (tmp_path / "compile_commands.json").write_text(json.dumps(entries))
    assert cmake.harvest_compile_manifest(tmp_path) == {
        "sources": ["/s/a.c", "/s/b.c"],
        "includes": ["/inc1", "/inc2"],
        "defines": ["A=1", "B"],
        "force_includes": ["cfg.h"],
    }
    assert cmake.harvest_compile_manifest(tmp_path / "missing") is None


def test_target_cpu(tmp_path, stub_cmake):
    combo = dict(COMBO, target_cpu="cortexr5")
    assert cmake.combo_build_dir(tmp_path, combo) == \
        tmp_path / "alpha-basic-maxboard-cortexr5"
    assert cmake.configure_command(tmp_path, combo)[-1] == \
        "-DXILINX_CPU=cortexr5"


def test_command_builders(tmp_path, stub_cmake):
    hw = tmp_path / "hw.xsa"
    assert cmake.configure_command(tmp_path, COMBO, fresh=True, probe="jlink",
                                   hardware=str(hw)) == [
        "CMAKE", "-B", str(tmp_path), "--preset", "maxboard",
        "-DPROJECT_DEFCONFIG=alpha/basic.conf", "--fresh", "-DPROBE=jlink",
        f"-DHARDWARE={hw.resolve()}"]
    assert cmake.build_command(tmp_path, COMBO, jobs=3) == [
        "CMAKE", "--build", str(tmp_path), "--target", "alpha", "-j", "3"]
    assert cmake.flash_command(tmp_path) == [
        "CMAKE", "--build", str(tmp_path), "--target", "flash"]


def test_run_build_dry_run(tmp_path, stub_cmake, capsys):
    combo, ok, detail = cmake.run_build(tmp_path, COMBO, tmp_path / "b", None,
                                        clean=True, dry_run=True, flash=True)
    assert (combo, ok, detail) == (COMBO, True, "")
    out = capsys.readouterr().out.splitlines()
    assert out[0].startswith("  CMAKE -B ")
    assert out[2].endswith("--target flash")
    assert not (tmp_path / "b").exists()


class FakeRun:
    """Records subprocess.run calls; fails the commands listed in ``fail``."""

    def __init__(self, fail=(), stderr="boom"):
        self.calls = []
        self.fail = fail
        self.stderr = stderr

    def __call__(self, cmd, **kwargs):
        self.calls.append(cmd)
        step = "flash" if "flash" in cmd else ("build" if "--build" in cmd else "configure")
        if step in self.fail:
            raise subprocess.CalledProcessError(1, cmd, output="out",
                                                stderr=None if step == "flash" else self.stderr)
        return subprocess.CompletedProcess(cmd, 0, stdout=f"{step} ok\n", stderr="")


@pytest.mark.parametrize("fail,ok,prefix", [
    ((), True, None),
    (("configure",), False, "Configure failed:\nCMake Error: bad"),
    (("build",), False, "Build failed:\nCMake Error: bad"),
    (("flash",), False, "Flash failed:\n(see terminal output above)"),
])
def test_run_build_steps(tmp_path, stub_cmake, monkeypatch, fail, ok, prefix):
    fake = FakeRun(fail=fail, stderr="CMake Error: bad\n")
    monkeypatch.setattr(cmake.subprocess, "run", fake)
    build_dir = tmp_path / "alpha-basic-maxboard"
    build_dir.mkdir()
    (build_dir / "build.log").write_text("stale\n")
    _, success, detail = cmake.run_build(tmp_path, COMBO, tmp_path, 2, clean=False,
                                         dry_run=False, flash=True)
    assert success is ok
    if ok:
        assert detail == str(build_dir / "build")
        assert len(fake.calls) == 3
    else:
        assert detail.startswith(prefix)
    assert "stale" not in (build_dir / "build.log").read_text()


def test_run_build_clean_removes_dir(tmp_path, stub_cmake, monkeypatch):
    monkeypatch.setattr(cmake.subprocess, "run", FakeRun())
    build_dir = tmp_path / "alpha-basic-maxboard"
    (build_dir / "old").mkdir(parents=True)
    cmake.run_build(tmp_path, COMBO, tmp_path, None, clean=True, dry_run=False)
    assert not (build_dir / "old").exists()


def test_spinner_non_tty(capsys):
    with cmake.Spinner("Working", tty=False) as s:
        s.finish("OK")
    assert capsys.readouterr().out == "Working...\nOK\n"


def test_spinner_tty(capsys):
    with cmake.Spinner("Working", tty=True) as s:
        s.finish("OK")
    assert capsys.readouterr().out.endswith("\r  Working... OK\n")
