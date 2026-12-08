#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Analog Devices, Inc.
"""Generate a Vitis launch.json. Same as ``no-os gen vitis-launch``.

Legacy entry point kept for existing callers; see doc/sphinx/source/tools/.
"""

import os
import sys

sys.path.insert(0, os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "../..")))

from no_os_tools._compat import run_shim  # noqa: E402

if __name__ == "__main__":
    run_shim("no_os_tools.cli.tool_cmds:gen_vitis_launch", "generate_vitis_launch.py", __file__)
