# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Analog Devices, Inc.
import pytest

from no_os_tools import __version__


def test_root_help(invoke):
    result = invoke(["--help"])
    assert result.exit_code == 0
    for name in ("list", "build", "ci", "ftd2xx", "flash", "gen", "plot"):
        assert f"  {name} " in result.output


def test_short_help_flag(invoke):
    assert invoke(["build", "-h"]).exit_code == 0


def test_version(invoke):
    result = invoke(["--version"])
    assert result.exit_code == 0 and __version__ in result.output


@pytest.mark.parametrize("args", [
    ["list", "--help"], ["build", "--help"], ["ci", "--help"], ["ci", "build", "--help"],
    ["ci", "download-hw", "--help"], ["ftd2xx", "install", "--help"],
    ["flash", "jlink", "--help"], ["gen", "config", "--help"],
    ["gen", "stm32-exti", "--help"], ["gen", "vitis-launch", "--help"], ["plot", "--help"],
])
def test_every_help(invoke, args):
    result = invoke(args)
    assert result.exit_code == 0, result.output
    assert "Usage:" in result.output


def test_list(invoke, fake_repo):
    result = invoke(["list"], repo=fake_repo)
    assert result.exit_code == 0
    assert result.output.rstrip().endswith("7 combination(s)")
    assert "template" not in result.output and "unknownboard" not in result.output


def test_list_filters(invoke, fake_repo):
    result = invoke(["list", "--project", "alpha", "--board", "maxboard"], repo=fake_repo)
    rows = result.output.splitlines()[2:-2]
    assert [r.split()[:3] for r in rows] == [["alpha", "basic", "maxboard"],
                                             ["alpha", "iio", "maxboard"]]


def test_list_no_match(invoke, fake_repo):
    result = invoke(["list", "--variant", "nope"], repo=fake_repo)
    assert result.exit_code == 0
    assert result.output == "No matching combinations found.\n"


def test_repo_root_env(runner, fake_repo, monkeypatch):
    from no_os_tools.cli import cli

    monkeypatch.setenv("NO_OS_DIR", str(fake_repo))
    result = runner.invoke(cli, ["list", "--project", "beta"])
    assert result.exit_code == 0 and "beta" in result.output


def test_bad_repo_root(invoke, tmp_path):
    result = invoke(["list"], repo=tmp_path)
    assert result.exit_code == 1
    assert "Error:" in result.output and "not a no-OS repository root" in result.output


def test_build_dry_run(invoke, fake_repo, stub_cmake):
    result = invoke(["build", "--project", "alpha", "--variant", "basic",
                     "--board", "stmboard", "--dry-run", "-j", "4", "--fresh",
                     "--probe", "openocd", "--flash", "--build-dir", "out dir"],
                    repo=fake_repo)
    assert result.exit_code == 0, result.output
    bdir = fake_repo / "out dir" / "alpha-basic-stmboard"
    assert result.output == (
        "Dry run: 1 combination(s)\n\n"
        f'  CMAKE -B "{bdir}" --preset stmboard -DPROJECT_DEFCONFIG=alpha/basic.conf '
        "--fresh -DPROBE=openocd\n"
        f'  CMAKE --build "{bdir}" --target alpha -j 4\n'
        f'  CMAKE --build "{bdir}" --target flash\n\n')


def test_build_hardware_passed_through(invoke, fake_repo, stub_cmake, tmp_path):
    xsa = tmp_path / "system_top.xsa"
    result = invoke(["build", "--project", "gamma", "--board", "zed", "--dry-run",
                     "--hardware", str(xsa)], repo=fake_repo)
    assert f"-DHARDWARE={xsa.resolve()}" in result.output


def test_flash_requires_probe(invoke, fake_repo):
    result = invoke(["build", "--project", "alpha", "--flash"], repo=fake_repo)
    assert result.exit_code == 2
    assert "--flash requires --probe" in result.output


def test_bad_probe_choice(invoke, fake_repo):
    assert invoke(["build", "--probe", "stlink"], repo=fake_repo).exit_code == 2


def test_build_no_match(invoke, fake_repo):
    result = invoke(["build", "--project", "nope"], repo=fake_repo)
    assert result.exit_code == 1
    assert "Error: No matching build combinations found." in result.output


def test_build_failure_exit_code(invoke, fake_repo, monkeypatch):
    from no_os_tools.build import BuildReport
    import no_os_tools.cli.build_cmds as cmds

    def fake_build(root, combos, opts):
        report = BuildReport(total=len(combos))
        report.failures.append((combos[0], "Build failed"))
        return report

    monkeypatch.setattr(cmds, "build_combinations", fake_build)
    assert invoke(["build", "--project", "beta"], repo=fake_repo).exit_code == 1


def test_build_open_dispatch(invoke, fake_repo, monkeypatch):
    from no_os_tools import ide
    from no_os_tools.build import BuildReport
    import no_os_tools.cli.build_cmds as cmds

    calls = []
    monkeypatch.setattr(cmds, "build_combinations",
                        lambda root, combos, opts: BuildReport(total=len(combos), passed=1))
    monkeypatch.setattr(ide, "open_vitis_workspace", lambda *a: calls.append(("vitis", a[2]["board"])))
    monkeypatch.setattr(ide, "open_vscode_workspace", lambda root: calls.append(("code", None)))
    invoke(["build", "--project", "gamma", "--board", "zed", "--open"], repo=fake_repo)
    invoke(["build", "--project", "alpha", "--open"], repo=fake_repo)
    invoke(["build", "--project", "beta", "--open"], repo=fake_repo)
    assert calls == [("vitis", "zed"), ("code", None), ("code", None)]
