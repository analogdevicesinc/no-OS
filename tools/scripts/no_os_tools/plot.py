# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Analog Devices, Inc.
"""Plot ``capture_ch<N>.csv`` sample captures to ``capture.png``.

Formerly ``tools/scripts/platform/xilinx/plot.py``, used with the DMA capture
examples of several transceiver projects.
"""

import csv
import os
import sys
from pathlib import Path

from .errors import NoOsError, require_module


def read_channel(path, num_samples=None):
    """Read one capture CSV (first column, unsigned 16-bit) as signed ints."""
    samples = []
    with open(path, "r") as f:
        for row in csv.reader(f):
            if not row:
                continue
            v = int(row[0])
            samples.append(v - 65536 if v >= 32768 else v)
    return samples[:num_samples] if num_samples is not None else samples


def channel_label(ch):
    """Axis label of zero-based channel ``ch``: rx1i, rx1q, rx2i, ..."""
    return "rx{}{}".format(ch // 2 + 1, "i" if ch % 2 == 0 else "q")


def plot_capture(num_channels, num_samples=None, directory=None, show=None):
    """Plot ``num_channels`` capture files from ``directory`` (default: CWD).

    Returns the path of the written ``capture.png``.
    """
    directory = Path(directory or os.getcwd())
    data = []
    for ch in range(num_channels):
        path = directory / "capture_ch{}.csv".format(ch + 1)
        try:
            data.append(read_channel(path, num_samples))
        except FileNotFoundError as e:
            raise NoOsError(f"capture file not found: {path}") from e
        except ValueError as e:
            raise NoOsError(f"invalid sample in {path}: {e}") from e

    matplotlib = require_module("matplotlib", extra="plot")
    # Non-interactive backend when no display is available (WSL, SSH, headless).
    if not os.environ.get("DISPLAY") and sys.platform != "win32":
        matplotlib.use("Agg")
    import matplotlib.pyplot as plt

    fig, axs = plt.subplots(num_channels, 1, sharex=True, sharey=True,
                            figsize=(14, 2 * num_channels + 2))
    for ch, y in enumerate(data):
        ax = axs if num_channels == 1 else axs[ch]
        ax.set_ylabel(channel_label(ch))
        ax.plot(y)
        ax.grid(True)

    title = ("First {} samples".format(num_samples) if num_samples is not None
             else "All samples")
    plt.suptitle(title)
    plt.tight_layout()
    outfile = directory / "capture.png"
    plt.savefig(str(outfile), dpi=100)
    print("Saved {}".format(outfile))
    if show is None:
        show = matplotlib.get_backend().lower() != "agg"
    if show:
        plt.show()
    plt.close(fig)
    return outfile
