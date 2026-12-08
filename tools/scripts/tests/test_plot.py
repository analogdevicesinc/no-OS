# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Analog Devices, Inc.
import pytest

from no_os_tools import plot
from no_os_tools.errors import MissingDependencyError, NoOsError


def test_read_channel(tmp_path):
    f = tmp_path / "c.csv"
    f.write_text("1\n32768\n65535\n\n5\n")
    assert plot.read_channel(f) == [1, -32768, -1, 5]
    assert plot.read_channel(f, 2) == [1, -32768]


def test_channel_label():
    assert [plot.channel_label(i) for i in range(4)] == ["rx1i", "rx1q", "rx2i", "rx2q"]


def test_missing_capture(tmp_path):
    with pytest.raises(NoOsError, match="capture file not found"):
        plot.plot_capture(1, directory=tmp_path)


def test_matplotlib_missing(tmp_path, block_modules):
    (tmp_path / "capture_ch1.csv").write_text("1\n")
    block_modules("matplotlib")
    with pytest.raises(MissingDependencyError, match="matplotlib"):
        plot.plot_capture(1, directory=tmp_path)


def test_plot_writes_png(tmp_path, monkeypatch):
    pytest.importorskip("matplotlib")
    monkeypatch.delenv("DISPLAY", raising=False)
    for ch in (1, 2):
        (tmp_path / f"capture_ch{ch}.csv").write_text("1\n2\n3\n")
    out = plot.plot_capture(2, 2, directory=tmp_path, show=False)
    assert out.read_bytes()[:8] == b"\x89PNG\r\n\x1a\n"


def test_cli_validation(runner):
    from no_os_tools.cli.tool_cmds import plot_cmd

    assert runner.invoke(plot_cmd, []).exit_code == 2
    assert runner.invoke(plot_cmd, ["0"]).exit_code == 2
    assert runner.invoke(plot_cmd, ["x"]).exit_code == 2
