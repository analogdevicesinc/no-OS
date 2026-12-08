# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Analog Devices, Inc.
"""Optional dependencies are only needed by the commands that use them."""

import subprocess
import sys

from conftest import SCRIPTS_DIR

OPTIONAL = ["kconfiglib", "pylink", "matplotlib", "cloudsmith_helper", "requests"]


def test_cli_without_optional_modules(fake_repo):
    code = (
        "import sys\n"
        f"for m in {OPTIONAL!r}: sys.modules[m] = None\n"
        f"sys.path.insert(0, {str(SCRIPTS_DIR)!r})\n"
        "from no_os_tools.cli import main\n"
        "main(sys.argv[1:])\n"
    )
    for args in (["--help"], ["--repo-root", str(fake_repo), "list"],
                 ["--repo-root", str(fake_repo), "build", "--project", "alpha", "--dry-run"],
                 ["gen", "config", "--help"], ["ci", "build", "--help"]):
        result = subprocess.run([sys.executable, "-c", code] + args,
                                capture_output=True, text=True)
        assert result.returncode == 0, (args, result.stderr)


def test_importing_package_modules_does_not_import_optionals():
    code = (
        "import sys\n"
        f"sys.path.insert(0, {str(SCRIPTS_DIR)!r})\n"
        "import no_os_tools.cli, no_os_tools.kconfig, no_os_tools.jlink, no_os_tools.plot\n"
        "import no_os_tools.ci.build, no_os_tools.ci.hardware, no_os_tools.ide\n"
        f"loaded = [m for m in {OPTIONAL!r} if m in sys.modules]\n"
        "assert not loaded, loaded\n"
    )
    result = subprocess.run([sys.executable, "-c", code], capture_output=True, text=True)
    assert result.returncode == 0, result.stderr
