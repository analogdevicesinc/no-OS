# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Analog Devices, Inc.
"""Support for the legacy ``tools/scripts/*.py`` entry points.

This module must stay importable without click: it is what tells a user who
runs ``python tools/scripts/no_os_build.py`` on a bare interpreter how to get
click installed.
"""

import importlib
import os
import sys

CLICK_MISSING_MSG = """\
{prog}: error: the 'click' Python package is required but is not installed.

Install the no-OS tool requirements with one of:

  # any OS, isolated virtual environment (recommended)
  python3 -m venv ~/.venvs/no-os
  ~/.venvs/no-os/bin/pip install -e {scripts_dir}
  # then run it with that interpreter, or use the `no-os` command it installs

  # pipx (installs the `no-os` command)
  pipx install -e {scripts_dir}

  # Debian/Ubuntu system Python (PEP 668 "externally managed" environments)
  sudo apt install python3-click

  # a Python you manage yourself (venv, conda, python.org installer, Windows)
  python -m pip install -r {scripts_dir}{sep}requirements.txt

See doc/sphinx/source/tools/install.rst for details.
"""

SCRIPTS_DIR = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def require_click(prog):
    """Exit with an installation hint if click cannot be imported."""
    try:
        import click  # noqa: F401
    except ImportError:
        sys.stderr.write(CLICK_MISSING_MSG.format(
            prog=prog, scripts_dir=SCRIPTS_DIR, sep=os.sep))
        sys.exit(1)


def tolerant_stdio():
    """Never crash printing non-ASCII (e.g. the ``list`` table rule).

    Windows pipes default to a legacy code page (cp1252) that cannot encode
    every character the tools print; replace those instead of raising.
    UTF-8 streams are left untouched so output stays byte-identical.
    """
    for stream in (sys.stdout, sys.stderr):
        encoding = (getattr(stream, "encoding", None) or "").lower().replace("-", "")
        if encoding != "utf8" and hasattr(stream, "reconfigure"):
            try:
                stream.reconfigure(errors="replace")
            except (ValueError, OSError):
                pass


def run_shim(target, prog_name, script_path, argv=None):
    """Run click command ``target`` ("module:attribute") as a legacy script.

    ``script_path`` is the shim's ``__file__``; the repository containing it
    becomes the default repo root, exactly as the pre-click scripts behaved.
    """
    require_click(prog_name)
    tolerant_stdio()
    from .cli._common import AppContext

    module_name, _, attr = target.partition(":")
    command = getattr(importlib.import_module(module_name), attr)
    command.main(args=argv, prog_name=prog_name,
                 obj=AppContext(hint=os.path.abspath(script_path)))
