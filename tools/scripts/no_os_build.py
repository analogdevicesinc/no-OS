#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Analog Devices, Inc.
"""no-OS CMake Build Utility (legacy entry point of the ``no-os`` CLI).

Usage:
    python tools/scripts/no_os_build.py list [--project X] [--board X] [--variant X]
    python tools/scripts/no_os_build.py build --project X [--variant X] [--board X] [options]

Equivalent to the ``no-os`` command (see doc/sphinx/source/tools/). The
discovery helpers below stay importable from this module, without click, for
existing ``from no_os_build import ...`` users.
"""

import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from no_os_tools.cmake import (combo_build_dir, first_cmake_error,  # noqa: E402,F401
                               quote_cmd, resolve_cmake, run_build)
from no_os_tools.discovery import (discover_all_combinations,  # noqa: E402,F401
                                   discover_boards_for_variant, discover_projects,
                                   discover_variants, filter_combinations,
                                   load_presets, print_table,
                                   xilinx_hardware_name)

__all__ = [
    "CMAKE", "combo_build_dir", "discover_all_combinations",
    "discover_boards_for_variant", "discover_projects", "discover_variants",
    "filter_combinations", "first_cmake_error", "load_presets", "main",
    "print_table", "quote_cmd", "resolve_cmake", "run_build",
    "xilinx_hardware_name",
]


def __getattr__(name):
    # CMAKE used to be computed at import time; resolve it on first use.
    if name == "CMAKE":
        return resolve_cmake()
    raise AttributeError(f"module {__name__!r} has no attribute {name!r}")


def main(argv=None):
    from no_os_tools._compat import run_shim
    run_shim("no_os_tools.cli:cli", "no_os_build.py", __file__, argv)


if __name__ == "__main__":
    main()
