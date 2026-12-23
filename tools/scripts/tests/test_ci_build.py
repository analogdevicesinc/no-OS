# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Analog Devices, Inc.
import json
import os
from datetime import datetime, timedelta

import pytest

from no_os_tools.ci import build as cib
from no_os_tools.ci.build import CiConfig, CiRun
from no_os_tools.errors import CiError


# ---- pure helpers ---------------------------------------------------------

def test_xsa_age_days():
    now = datetime(2026, 12, 8, 12, 0, 0)
    assert cib.xsa_age_days("2026_11_28-12_00_00", now=now) == 10
    assert cib.xsa_age_days(None) is None
    assert cib.xsa_age_days("garbage") is None


def test_render_xsa_warnings_empty():
    assert cib.render_xsa_warnings_md([]) == ""


def test_render_xsa_warnings_golden():
    md = cib.render_xsa_warnings_md([
        {"status": "missing", "project": "p", "variant": "v", "board": "zed",
         "hardware": "d_zed"},
        {"status": "stale", "project": "q", "variant": "w", "board": "zcu102",
         "hardware": "e_zcu102", "timestamp": "2026_01_01-00_00_00", "age_days": 99},
    ])
    assert md == (
        "### :warning: Xilinx builds skipped -- missing `system_top.xsa`\n"
        "\n"
        "1 Xilinx target(s) were **skipped** because their `system_top.xsa` (HDL "
        "output) was not available for this run. These are not build failures.\n"
        "\n"
        "| Project | Variant | Board | Hardware |\n"
        "| --- | --- | --- | --- |\n"
        "| `p` | v | zed | `d_zed` |\n"
        "\n"
        "### :hourglass: Xilinx builds using a stale `system_top.xsa`\n"
        "\n"
        "1 Xilinx target(s) were **built against an HDL output older than 75 days**. "
        "The build still ran, but the design may not reflect recent HDL changes.\n"
        "\n"
        "| Project | Variant | Board | Hardware | HDL build | Age (days) |\n"
        "| --- | --- | --- | --- | --- | --- |\n"
        "| `q` | w | zcu102 | `e_zcu102` | `2026_01_01-00_00_00` | 99 |\n"
        "\n"
        "_Posted automatically by the Xilinx build workflow._\n")


def test_cmake_cache_source_mismatch(tmp_path):
    src = tmp_path / "src"
    src.mkdir()
    bdir = tmp_path / "b"
    bdir.mkdir()
    assert not cib.cmake_cache_source_mismatch(bdir, src)
    (bdir / "CMakeCache.txt").write_text(f"CMAKE_HOME_DIRECTORY:INTERNAL={src}\n")
    assert not cib.cmake_cache_source_mismatch(bdir, src)
    (bdir / "CMakeCache.txt").write_text("CMAKE_HOME_DIRECTORY:INTERNAL=/elsewhere\n")
    assert cib.cmake_cache_source_mismatch(bdir, src)
    (bdir / "CMakeCache.txt").write_text("OTHER:STRING=x\n")
    assert not cib.cmake_cache_source_mismatch(bdir, src)


def test_parse_blacklist():
    text = "# header\nadv7511.zed  # trailing\n\n  \nfmcomms2_zcu102\n"
    assert cib.parse_blacklist(text) == ["adv7511_zed", "fmcomms2_zcu102"]


def test_blacklist_url_keeps_query():
    assert cib.blacklist_url("https://x/api/contents/dir/?ref=main", "b.txt") == \
        "https://x/api/contents/dir/b.txt?ref=main"


def test_altera_board_env():
    base = {"PATH": "/bin", "ALTERA_BSP_DIR": "/generic/bsp",
            "ALTERA_BSP_LIB": "/generic/lib.a"}
    assert cib.altera_board_env("altera", base) is None
    per_board = dict(base, ALTERA_BSP_DIR_AGILEX5="/a5e/bsp",
                     ALTERA_BSP_LIB_AGILEX5="/a5e/lib.a")
    env = cib.altera_board_env("agilex5", per_board)
    assert env["ALTERA_BSP_DIR"] == "/a5e/bsp"
    assert env["ALTERA_BSP_LIB"] == "/a5e/lib.a"
    assert env["PATH"] == "/bin"
    # Without a per-board library the generic one must not be used.
    env = cib.altera_board_env("agilex5",
                               dict(base, ALTERA_BSP_DIR_AGILEX5="/a5e/bsp"))
    assert "ALTERA_BSP_LIB" not in env


def test_split_hdl_branch():
    assert cib.split_hdl_branch("main") == ("main", None)
    assert cib.split_hdl_branch("hdl_2023_r2/2024_01_02-03_04_05") == (
        "hdl_2023_r2", "2024_01_02-03_04_05")


def test_config_from_env():
    cfg = CiConfig.from_env({"TOKEN": "t", "BLACKLIST_URL": "u",
                             "HDL_BLACKLIST": "h.txt", "SKIP_DOWNLOAD": "1"})
    assert cfg == CiConfig(token="t", blacklist_url="u", hdl_blacklist="h.txt",
                           skip_download=True)
    assert CiConfig.from_env({}).skip_download is False


def test_load_xsa_provenance(tmp_path):
    assert cib.load_xsa_provenance(tmp_path) == {}
    (tmp_path / "new_hardware").mkdir()
    (tmp_path / "new_hardware" / "xsa_provenance.json").write_text('{"a": "t"}')
    assert cib.load_xsa_provenance(tmp_path) == {"a": "t"}
    (tmp_path / "new_hardware" / "xsa_provenance.json").write_text("{bad")
    assert cib.load_xsa_provenance(tmp_path) == {}


# ---- blacklist download ---------------------------------------------------

def test_process_blacklist_falls_back_to_main(tmp_path, monkeypatch):
    run = make_run(tmp_path, tmp_path, config=CiConfig(token="t", blacklist_url="https://x/d",
                                                        hdl_blacklist="special.txt"))
    fetched = []

    def fake_fetch(name):
        fetched.append(name)
        return None if name == "special.txt" else "a.b\n"

    monkeypatch.setattr(run, "fetch_blacklist", fake_fetch)
    assert run.process_blacklist() == ["a_b"]
    assert fetched == ["special.txt", "blacklist_main.txt"]


def test_process_blacklist_none_available(tmp_path, monkeypatch):
    run = make_run(tmp_path, tmp_path, config=CiConfig(token="t", blacklist_url="u"))
    monkeypatch.setattr(run, "fetch_blacklist", lambda name: None)
    assert run.process_blacklist() == []


# ---- full runs ------------------------------------------------------------

def make_run(repo, tmp_path, **kwargs):
    kwargs.setdefault("config", CiConfig(skip_download=True))
    return CiRun(noos=str(repo), export_dir=str(tmp_path / "exports"),
                 log_dir=str(tmp_path / "logs"), builds_dir=str(tmp_path / "builds"),
                 log_file=str(tmp_path / "log.txt"), **kwargs)


class FakeBuilder:
    """Stands in for ``no_os_build.py build``: writes build.log and the binary."""

    def __init__(self, fail=(), no_elf=(), timeout=()):
        self.cmds = []
        self.fail, self.no_elf, self.timeout = fail, no_elf, timeout

    def __call__(self, cmd, timeout):
        import subprocess

        self.cmds.append(cmd)
        arg = lambda name: cmd[cmd.index(name) + 1]  # noqa: E731
        project, variant, board = arg("--project"), arg("--variant"), arg("--board")
        bdir = os.path.join(arg("--build-dir"), f"{project}-{variant}-{board}")
        os.makedirs(os.path.join(bdir, "build"), exist_ok=True)
        with open(os.path.join(bdir, "build.log"), "w") as f:
            f.write(f"log of {project}/{variant}/{board}\n")
        if board in self.timeout:
            raise subprocess.TimeoutExpired(cmd, timeout)
        if board in self.fail:
            return False
        if board not in self.no_elf:
            for ext in ("elf", "hex"):
                with open(os.path.join(bdir, "build", f"{project}.{ext}"), "w") as f:
                    f.write("bin")
        return True


def stage_xsa(tmp_path, hardware, content="xsa"):
    d = tmp_path / "builds_main" / "new_hardware" / hardware
    d.mkdir(parents=True, exist_ok=True)
    (d / "system_top.xsa").write_text(content)


def test_run_all_outputs_golden(fake_repo, tmp_path, stub_cmake):
    stage_xsa(tmp_path, "gdesign_zed")  # other_zcu102 is missing
    builder = FakeBuilder(fail=("stmboard",))
    run = make_run(fake_repo, tmp_path, runner=builder, python="PY")
    old = (datetime.now() - timedelta(days=100)).strftime("%Y_%m_%d-%H_%M_%S")
    run.xsa_provenance = {"gdesign_zed": old}

    with pytest.raises(CiError, match="Error occured: 1"):
        run.run()

    logs = tmp_path / "logs"
    failures = json.loads((logs / "build_failures.json").read_text())
    assert failures == [
        {"project": "alpha", "variant": "basic", "board": "stmboard", "platform": "stm32",
         "reason": "build failed", "log": "alpha_stm32_basic_stmboard.txt"},
        {"project": "zeta", "variant": "basic", "board": "stmboard", "platform": "stm32",
         "reason": "build failed", "log": "zeta_stm32_basic_stmboard.txt"},
    ]
    assert (logs / "all_builds.txt").read_text() == (
        "Project alpha -- Fail\nProject beta -- OK\nProject gamma -- OK\n"
        "Project zeta -- Fail\n")
    md = (logs / "xsa_warnings.md").read_text()
    assert "| `gamma` | hdl | zcu102 | `other_zcu102` |" in md
    assert "| `gamma` | hdl | zed | `gdesign_zed` | `%s` | 100 |" % old in md
    assert (logs / "alpha_maxim_basic_maxboard.txt").read_text() == \
        "log of alpha/basic/maxboard\n"
    exports = sorted(p.name for p in (tmp_path / "exports").rglob("*.*"))
    assert "alpha-basic-maxboard.elf" in exports and "gamma-hdl-zed.hex" in exports
    assert not any("stmboard" in e for e in exports)
    # Staged .xsa copied into the hardware cache and passed to the build.
    cached = tmp_path / "builds_main" / "hardware" / "gdesign_zed.xsa"
    assert cached.read_text() == "xsa"
    zed_cmd = next(c for c in builder.cmds if "zed" in c)
    assert zed_cmd[:2] == ["PY", os.path.join(str(fake_repo), "tools", "scripts",
                                              "no_os_build.py")]
    assert zed_cmd[zed_cmd.index("--hardware") + 1] == str(cached)
    assert "--fresh" in zed_cmd and "--probe" in zed_cmd


def test_run_success_writes_empty_reports(fake_repo, tmp_path):
    run = make_run(fake_repo, tmp_path, runner=FakeBuilder(), platform="maxim")
    (tmp_path / "logs").mkdir()
    (tmp_path / "logs" / "build_failures.json").write_text('["stale"]')
    run.run()
    assert json.loads((tmp_path / "logs" / "build_failures.json").read_text()) == []
    assert (tmp_path / "logs" / "xsa_warnings.md").read_text() == ""
    assert run.err == 0


def test_filters(fake_repo, tmp_path):
    builder = FakeBuilder()
    run = make_run(fake_repo, tmp_path, runner=builder, project="alpha", build_name="iio")
    run.run()
    assert [(c[c.index("--project") + 1], c[c.index("--variant") + 1]) for c in builder.cmds] \
        == [("alpha", "iio")]


def test_missing_elf_is_failure(fake_repo, tmp_path):
    run = make_run(fake_repo, tmp_path, runner=FakeBuilder(no_elf=("maxboard",)),
                   project="beta")
    with pytest.raises(CiError):
        run.run()
    assert run.build_failures[0]["reason"] == "no beta.elf produced (link likely failed)"


def test_timeout_is_failure(fake_repo, tmp_path):
    run = make_run(fake_repo, tmp_path, runner=FakeBuilder(timeout=("maxboard",)),
                   project="beta")
    with pytest.raises(CiError):
        run.run()
    assert run.build_failures[0]["reason"] == "timed out after 120 s"


def test_unchanged_xsa_keeps_cache_and_cleans(fake_repo, tmp_path, stub_cmake, monkeypatch):
    stage_xsa(tmp_path, "gdesign_zed")
    hwdir = tmp_path / "builds_main" / "hardware"
    hwdir.mkdir(parents=True)
    (hwdir / "gdesign_zed.xsa").write_text("xsa")
    bdir = tmp_path / "builds_main_cmake" / "gamma-hdl-zed"
    bdir.mkdir(parents=True)
    cleaned = []
    monkeypatch.setattr(cib.subprocess, "run", lambda cmd, **kw: cleaned.append(cmd))
    builder = FakeBuilder()
    run = make_run(fake_repo, tmp_path, runner=builder, project="gamma")
    run.run()
    assert cleaned == [["CMAKE", "--build", str(bdir), "--target", "clean"]]
    zed_cmd = next(c for c in builder.cmds if "zed" in c)
    assert "--fresh" not in zed_cmd


def test_xilinx_without_design_fails(fake_repo, tmp_path):
    (fake_repo / "projects" / "gamma" / "hdl.conf").write_text("")
    (fake_repo / "projects" / "gamma" / "boards" / "hdl" / "zcu102.conf").write_text("")
    run = make_run(fake_repo, tmp_path, runner=FakeBuilder(), project="gamma")
    with pytest.raises(CiError):
        run.run()
    assert {f["reason"] for f in run.build_failures} == {"no CONFIG_XILINX_HDL_DESIGN in hdl.conf"}


def test_get_hardware(tmp_path):
    run = make_run(tmp_path, tmp_path)
    builds = str(tmp_path / "builds_main")
    staged = os.path.join(builds, "new_hardware", "hw", "system_top.xsa")
    stamp = (1_700_000_000, 1_700_000_000)
    assert run.get_hardware("hw", "xilinx", builds) == ("", 0, "missing")
    stage_xsa(tmp_path, "hw", "v1")
    path, new, status = run.get_hardware("hw", "xilinx", builds)
    assert (new, status) == (1, "ok") and open(path).read() == "v1"
    # Pin every file to one mtime, as on a coarse-timestamp filesystem: size
    # and mtime then match whatever the content, so only a byte compare (not
    # filecmp, which trusts and caches stat signatures) sees the change.
    os.utime(path, stamp)
    os.utime(staged, stamp)
    assert run.get_hardware("hw", "xilinx", builds) == (path, 0, "ok")
    stage_xsa(tmp_path, "hw", "v2")
    os.utime(staged, stamp)
    assert run.get_hardware("hw", "xilinx", builds)[1] == 1
    assert open(path).read() == "v2"


# ---- HDL path resolution / download ----------------------------------------

class FakeCloudsmith:
    def __init__(self, folders=()):
        self.folders = set(folders)
        self.calls = []

    def get_subfolders(self, package_version=None, repo=None):
        self.calls.append(package_version)
        return ["x"] if package_version in self.folders else []


def test_resolve_hdl_path_main(tmp_path):
    run = make_run(tmp_path, tmp_path, cloudsmith=FakeCloudsmith())
    assert run.resolve_hdl_path() == ("main", "main/hdl_output/")
    assert run.cloudsmith.calls == []


def test_resolve_hdl_path_release_with_timestamp(tmp_path):
    cs = FakeCloudsmith({"hdl/releases/r1/",
                         "hdl/releases/r1/hdl_output/2024_01_02-03_04_05/"})
    run = make_run(tmp_path, tmp_path, cloudsmith=cs, hdl_branch="r1/2024_01_02-03_04_05")
    assert run.resolve_hdl_path() == ("r1", "releases/r1/hdl_output/2024_01_02-03_04_05/")


def test_resolve_hdl_path_dev(tmp_path):
    run = make_run(tmp_path, tmp_path, cloudsmith=FakeCloudsmith({"hdl/dev/feat/"}),
                   hdl_branch="feat")
    assert run.resolve_hdl_path() == ("feat", "dev/feat/hdl_output/")


@pytest.mark.parametrize("branch,match", [
    ("nope", "HDL branch 'nope' not found"),
    ("main/2024_01_02-03_04_05", "Timestamp folder '2024_01_02-03_04_05' not found"),
])
def test_resolve_hdl_path_errors(tmp_path, branch, match):
    run = make_run(tmp_path, tmp_path, cloudsmith=FakeCloudsmith(), hdl_branch=branch)
    with pytest.raises(CiError, match=match):
        run.resolve_hdl_path()


def test_prepare_hardware_downloads(fake_repo, tmp_path, monkeypatch):
    calls = []

    def fake_download(noos, builds_dir, server_path, blacklist, cs):
        calls.append((server_path, blacklist))
        nh = os.path.join(builds_dir, "new_hardware")
        with open(os.path.join(nh, "xsa_provenance.json"), "w") as f:
            json.dump({"hw": "ts"}, f)

    monkeypatch.setattr(cib.hw, "download_hardware", fake_download)
    run = make_run(fake_repo, tmp_path, config=CiConfig(), cloudsmith=FakeCloudsmith())
    builds_dir, blacklist = run.prepare_hardware()
    assert builds_dir == str(tmp_path / "builds") + "_main"
    assert calls == [("hdl/main/hdl_output/", [])]
    assert run.xsa_provenance == {"hw": "ts"}


def test_prepare_hardware_non_xilinx_skips_download(fake_repo, tmp_path, monkeypatch):
    monkeypatch.setattr(cib.hw, "download_hardware",
                        lambda *a: pytest.fail("must not download"))
    run = make_run(fake_repo, tmp_path, config=CiConfig(), platform="maxim",
                   cloudsmith=FakeCloudsmith())
    run.prepare_hardware()


def test_prepare_hardware_wraps_download_errors(fake_repo, tmp_path, monkeypatch):
    def boom(*a):
        raise RuntimeError("network down")

    monkeypatch.setattr(cib.hw, "download_hardware", boom)
    run = make_run(fake_repo, tmp_path, config=CiConfig(), cloudsmith=FakeCloudsmith())
    with pytest.raises(CiError, match="Hardware download failed"):
        run.prepare_hardware()


def test_cli_ci_build_legacy_options(runner, fake_repo, tmp_path, monkeypatch):
    from no_os_tools.cli.ci_cmds import ci_build

    seen = {}
    monkeypatch.setattr(CiRun, "run", lambda self: seen.update(vars(self)))
    result = runner.invoke(ci_build, [
        str(fake_repo), "-export_dir", str(tmp_path / "e"), "-log_dir=" + str(tmp_path / "l"),
        "-builds_dir", str(tmp_path / "b"), "-platform", "maxim", "-project=alpha",
        "-build_name", "basic", "-hdl_branch", "dev_x", "-hardware", "ignored"])
    assert result.exit_code == 0, result.output
    assert seen["export_dir"] == str(tmp_path / "e")
    assert seen["log_dir"] == str(tmp_path / "l")
    assert (seen["platform"], seen["project"], seen["build_name"], seen["hdl_branch"]) == \
        ("maxim", "alpha", "basic", "dev_x")


def test_cli_ci_build_defaults_and_error(runner, fake_repo, tmp_path, monkeypatch):
    from no_os_tools.cli.ci_cmds import ci_build

    seen = {}

    def fail(self):
        seen.update(vars(self))
        raise CiError("Error occured: 1")

    monkeypatch.setattr(CiRun, "run", fail)
    monkeypatch.chdir(tmp_path)
    cwd = os.getcwd()
    result = runner.invoke(ci_build, [str(fake_repo), "--platform", "stm32"])
    assert result.exit_code == 1
    assert "Error: Error occured: 1" in result.output
    assert seen["export_dir"] == os.path.join(cwd, "exports")
    assert seen["builds_dir"] == os.path.join(cwd, "builds")
