# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Analog Devices, Inc.
import os
import time

import pytest

pytest.importorskip("kconfiglib")

from no_os_tools import kconfig  # noqa: E402
from no_os_tools.errors import KconfigError, MissingDependencyError  # noqa: E402

KCONFIG = """\
config FOO
\tbool "foo"
\tdefault y

config BAR
\tbool "bar"

config COUNT
\tint "count"
\tdefault 3

config NAME
\tstring "name"
\tdefault "abc"

config STATIC_IP
\tbool "static ip"

config IP
\tstring "ip"
\tdepends on STATIC_IP
\tdefault "10.0.0.2"
"""


@pytest.fixture
def kroot(tmp_path, monkeypatch):
    root = tmp_path / "src"
    root.mkdir()
    (root / "Kconfig").write_text(KCONFIG)
    (root / "board.conf").write_text("CONFIG_BAR=y\n")
    (root / "proj.conf").write_text('CONFIG_COUNT=7\nCONFIG_NAME="xyz"\n')
    monkeypatch.setenv("srctree", str(root))
    monkeypatch.delenv("KCONFIG_CONFIG", raising=False)
    return root


def test_generate_native(kroot, tmp_path):
    out = tmp_path / "build"
    kconfig.generate(kroot, out, ["board.conf", "proj.conf"], update=True, native=True,
                     echo=lambda *_: None)
    assert (out / "config.cmake").read_text(encoding="utf-8") == (
        "#Generated based on config\n"
        "set(CONFIG_FOO ON)\n"
        "set(CONFIG_BAR ON)\n"
        "set(CONFIG_COUNT 7)\n"
        "set(CONFIG_NAME xyz)\n"
        "set(CONFIG_STATIC_IP OFF)\n")
    assert (out / "no_os_config.h").read_text(encoding="utf-8") == (
        "/* Auto-generated configuration header — do not edit */\n"
        "#ifndef NO_OS_CONFIG_H\n#define NO_OS_CONFIG_H\n\n"
        "#define CONFIG_FOO 1\n"
        "#define CONFIG_BAR 1\n"
        "#define CONFIG_COUNT 7\n"
        '#define CONFIG_NAME "xyz"\n'
        "\n#endif /* NO_OS_CONFIG_H */\n")
    # Dependency-unmet symbols (IP needs STATIC_IP) are never emitted.
    assert "CONFIG_IP" not in (out / "config.cmake").read_text(encoding="utf-8")
    assert "CONFIG_BAR=y" in (out / "config").read_text(encoding="utf-8")
    assert not (out / "config.old").exists()


def test_generate_parent_scope(kroot, tmp_path):
    out = tmp_path / "build"
    kconfig.generate(kroot, out, update=True, echo=lambda *_: None)
    text = (out / "config.cmake").read_text(encoding="utf-8")
    assert "set(CONFIG_FOO ON)\nset(CONFIG_FOO ON PARENT_SCOPE)\n" in text


def test_dependency_met_symbol_emitted(kroot, tmp_path):
    (kroot / "ip.conf").write_text("CONFIG_STATIC_IP=y\n")
    out = tmp_path / "build"
    kconfig.generate(kroot, out, ["ip.conf"], update=True, native=True, echo=lambda *_: None)
    assert '#define CONFIG_IP "10.0.0.2"' in (out / "no_os_config.h").read_text(encoding="utf-8")


def test_rerun_keeps_mtime(kroot, tmp_path):
    out = tmp_path / "build"
    kconfig.generate(kroot, out, ["proj.conf"], update=True, native=True, echo=lambda *_: None)
    old = time.time() - 100
    for name in ("config.cmake", "no_os_config.h"):
        os.utime(out / name, (old, old))
    kconfig.generate(kroot, out, native=True, echo=lambda *_: None)
    for name in ("config.cmake", "no_os_config.h"):
        assert int((out / name).stat().st_mtime) == int(old)
    assert not list(out.glob("*.tmp"))


def test_verbose_and_messages(kroot, tmp_path):
    lines = []
    kconfig.generate(kroot, tmp_path / "b", ["proj.conf"], update=True, verbose=True,
                     echo=lines.append)
    assert lines == ["Generated config.cmake", "Generated no_os_config.h",
                     "Config files used:", "  proj.conf"]


@pytest.mark.parametrize("setup,match", [
    (lambda r: (r / "Kconfig").unlink(), "Kconfig file not found"),
    (lambda r: (r / "Kconfig").write_text("config\n\tbool\nnonsense ((\n"), "failed to parse"),
])
def test_errors(kroot, tmp_path, setup, match):
    setup(kroot)
    with pytest.raises(KconfigError, match=match):
        kconfig.generate(kroot, tmp_path / "b", echo=lambda *_: None)


def test_missing_defconfig(kroot, tmp_path):
    with pytest.raises(KconfigError, match="defconfig file not found"):
        kconfig.generate(kroot, tmp_path / "b", ["nope.conf"], update=True,
                         echo=lambda *_: None)


def test_kconfiglib_missing(kroot, tmp_path, block_modules):
    block_modules("kconfiglib")
    with pytest.raises(MissingDependencyError, match="kconfiglib"):
        kconfig.generate(kroot, tmp_path / "b")


def test_cli_argparse_style_defconfig(runner, kroot, tmp_path):
    from no_os_tools.cli.tool_cmds import gen_config

    out = tmp_path / "b"
    result = runner.invoke(gen_config, [
        "--native", "--root_dir", str(kroot), "--build_dir", str(out), "--update",
        "--defconfig", "board.conf", "proj.conf", "--verbose"])
    assert result.exit_code == 0, result.output
    assert "  board.conf\n  proj.conf\n" in result.output
    assert "set(CONFIG_BAR ON)" in (out / "config.cmake").read_text(encoding="utf-8")


def test_cli_error(runner, kroot, tmp_path):
    from no_os_tools.cli.tool_cmds import gen_config

    result = runner.invoke(gen_config, ["--root-dir", str(kroot), "--build-dir",
                                        str(tmp_path / "b"), "--update",
                                        "--defconfig", "missing.conf"])
    assert result.exit_code == 1
    assert "Error: defconfig file not found" in result.output
