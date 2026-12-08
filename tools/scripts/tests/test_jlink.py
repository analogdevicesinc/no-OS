# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Analog Devices, Inc.
import types

import pytest

from no_os_tools import jlink
from no_os_tools.errors import FlashError, MissingDependencyError


@pytest.mark.parametrize("device,addr", [
    ("MAX32690", 0x10000000), ("max78000", 0x10000000), ("STM32F756ZG", 0x08000000),
    ("ADuCM3029", 0), ("RP2040_M0_0", 0x10000000), ("nRF52840", 0),
])
def test_get_flash_base(device, addr):
    assert jlink.get_flash_base(device) == addr


class JLinkException(Exception):
    pass


def fake_pylink(fail_on=None):
    calls = []

    class JLink:
        def __getattr__(self, name):
            def method(*args, **kwargs):
                calls.append((name, args, kwargs))
                if name == fail_on:
                    raise JLinkException("no probe")
                return True
            return method

    mod = types.SimpleNamespace(
        JLink=JLink,
        enums=types.SimpleNamespace(JLinkInterfaces=types.SimpleNamespace(SWD="swd")),
        errors=types.SimpleNamespace(JLinkException=JLinkException))
    return mod, calls


def test_flash_sequence(capsys):
    mod, calls = fake_pylink()
    jlink.flash("STM32F756ZG", "fw.bin", pylink=mod)
    names = [c[0] for c in calls]
    assert names == ["open", "set_tif", "connect", "target_connected", "flash_file",
                     "reset", "close"]
    assert calls[4][2]["addr"] == 0x08000000
    assert "Flashing file: fw.bin at 0x08000000" in capsys.readouterr().out


def test_flash_error_closes(capsys):
    mod, calls = fake_pylink(fail_on="connect")
    with pytest.raises(FlashError, match="no probe"):
        jlink.flash("MAX32690", "fw.hex", 0x1000, pylink=mod)
    assert calls[-1][0] == "close"


def test_pylink_missing(block_modules):
    block_modules("pylink")
    with pytest.raises(MissingDependencyError, match="pylink-square"):
        jlink.flash("MAX32690", "fw.hex")


def test_cli(runner, tmp_path, monkeypatch):
    from no_os_tools.cli.tool_cmds import flash_jlink

    fw = tmp_path / "fw.bin"
    fw.write_text("x")
    seen = []
    monkeypatch.setattr(jlink, "flash", lambda *a: seen.append(a))
    result = runner.invoke(flash_jlink, ["-d", "MAX32690", "-f", str(fw), "--addr", "0x2000"])
    assert result.exit_code == 0, result.output
    assert seen == [("MAX32690", str(fw), 0x2000)]
    assert runner.invoke(flash_jlink, ["-d", "X", "-f", str(fw), "--addr", "zz"]).exit_code == 2
    assert runner.invoke(flash_jlink, ["-d", "X", "-f", str(tmp_path / "no")]).exit_code == 2
