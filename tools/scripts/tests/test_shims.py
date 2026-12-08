# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Analog Devices, Inc.
"""The legacy tools/scripts/*.py entry points keep working."""

import os
import subprocess
import sys

import pytest
from conftest import SCRIPTS_DIR

SHIMS = [
    ("no_os_build.py", "list"),
    ("build_projects.py", "-export_dir"),
    ("download_files.py", "HDL_SERVER_BASE_PATH"),
    ("config_ftd2xx.py", "--local-mpsse"),
    ("jlink.py", "--device"),
    ("generate_config.py", "--defconfig"),
    ("platform/stm32/exti_script.py", "STARTUP_FILE"),
    ("platform/xilinx/generate_vitis_launch.py", "--project-name"),
    ("platform/xilinx/plot.py", "NUM_CHANNELS"),
]


def run(args, cwd=None, env=None, code=None):
    cmd = [sys.executable] + (["-c", code] if code else []) + [str(a) for a in args]
    full_env = dict(os.environ)
    full_env.pop("NO_OS_DIR", None)
    full_env.update(env or {})
    return subprocess.run(cmd, cwd=cwd, env=full_env, capture_output=True, text=True)


@pytest.mark.parametrize("shim,marker", SHIMS)
def test_shim_help(shim, marker, tmp_path):
    # Run from an unrelated directory: shims must not depend on the CWD.
    result = run([SCRIPTS_DIR / shim, "--help"], cwd=tmp_path)
    assert result.returncode == 0, result.stderr
    assert marker in result.stdout
    assert f"Usage: {os.path.basename(shim)}" in result.stdout


def test_shims_are_executable_scripts():
    for shim, _ in SHIMS:
        assert (SCRIPTS_DIR / shim).read_text().startswith("#!/usr/bin/env python3\n")


def test_no_os_build_uses_its_own_repo(tmp_path, fake_repo):
    # Even when run from inside another checkout, the shim operates on the
    # repository it lives in (historical behaviour).
    result = run([SCRIPTS_DIR / "no_os_build.py", "list", "--board", "nonexistent"],
                 cwd=fake_repo)
    assert result.returncode == 0
    assert result.stdout == "No matching combinations found.\n"


def test_no_os_build_honours_no_os_dir(fake_repo, tmp_path):
    result = run([SCRIPTS_DIR / "no_os_build.py", "list"], cwd=tmp_path,
                 env={"NO_OS_DIR": str(fake_repo)})
    assert result.returncode == 0
    assert result.stdout.rstrip().endswith("7 combination(s)")


def test_list_on_legacy_code_page_console(fake_repo, tmp_path):
    # Windows pipes default to cp1252, which cannot encode the table rule.
    result = subprocess.run(
        [sys.executable, str(SCRIPTS_DIR / "no_os_build.py"), "list"], cwd=tmp_path,
        env={**os.environ, "NO_OS_DIR": str(fake_repo), "PYTHONIOENCODING": "cp1252"},
        capture_output=True)
    assert result.returncode == 0, result.stderr
    assert result.stdout.splitlines()[1].startswith(b"?????")
    assert result.stdout.rstrip().endswith(b"7 combination(s)")


def test_console_script_on_legacy_code_page(fake_repo, tmp_path):
    code = (f"import sys; sys.path.insert(0, {str(SCRIPTS_DIR)!r}); "
            "from no_os_tools.cli import main; main(sys.argv[1:])")
    result = subprocess.run(
        [sys.executable, "-c", code, "--repo-root", str(fake_repo), "list"], cwd=tmp_path,
        env={**os.environ, "PYTHONIOENCODING": "cp1252"}, capture_output=True)
    assert result.returncode == 0, result.stderr


def test_flash_without_probe_exit_2(tmp_path):
    result = run([SCRIPTS_DIR / "no_os_build.py", "build", "--flash"], cwd=tmp_path)
    assert result.returncode == 2
    assert "--flash requires --probe" in result.stderr


def test_build_projects_legacy_dash_options(tmp_path):
    result = run([SCRIPTS_DIR / "build_projects.py", str(tmp_path), "-platform"], cwd=tmp_path)
    assert result.returncode == 2
    assert "requires an argument" in result.stderr


BLOCK_CLICK = (
    "import runpy, sys; sys.modules['click'] = None; "
    "script = sys.argv[1]; sys.argv = sys.argv[1:]; "
    "runpy.run_path(script, run_name='__main__')"
)


@pytest.mark.parametrize("shim", [s for s, _ in SHIMS])
def test_missing_click_hint(shim, tmp_path):
    result = run([SCRIPTS_DIR / shim, "--help"], cwd=tmp_path, code=BLOCK_CLICK)
    assert result.returncode == 1
    assert "the 'click' Python package is required" in result.stderr
    assert "python3 -m venv" in result.stderr and "apt install python3-click" in result.stderr
    assert "Traceback" not in result.stderr


def test_no_os_build_importable_without_click(tmp_path):
    code = (
        "import sys; sys.modules['click'] = None; sys.path.insert(0, sys.argv[1]); "
        "import no_os_build as m; "
        "assert callable(m.load_presets) and callable(m.discover_all_combinations); "
        "assert callable(m.filter_combinations) and callable(m.combo_build_dir); "
        "assert callable(m.xilinx_hardware_name); assert isinstance(m.CMAKE, str); "
        "print('ok')"
    )
    result = run([SCRIPTS_DIR], cwd=tmp_path, code=code)
    assert result.returncode == 0, result.stderr
    assert result.stdout.strip() == "ok"


def test_generate_config_argparse_style(tmp_path):
    pytest.importorskip("kconfiglib")
    root = tmp_path / "src"
    root.mkdir()
    (root / "Kconfig").write_text('config FOO\n\tbool "foo"\n')
    (root / "a.conf").write_text("CONFIG_FOO=y\n")
    (root / "b.conf").write_text("")
    out = tmp_path / "build"
    result = run([SCRIPTS_DIR / "generate_config.py", "--native", "--root_dir", root,
                  "--build_dir", out, "--update", "--defconfig", root / "a.conf",
                  root / "b.conf"], cwd=tmp_path, env={"srctree": str(root)})
    assert result.returncode == 0, result.stderr
    assert (out / "config.cmake").read_text() == "#Generated based on config\nset(CONFIG_FOO ON)\n"
