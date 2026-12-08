# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Analog Devices, Inc.
"""no-OS build and developer tooling.

The package backs the ``no-os`` command line tool and the legacy entry points
under ``tools/scripts`` (``no_os_build.py``, ``build_projects.py``, ...), which
are thin shims around :mod:`no_os_tools.cli`.

Library modules never call :func:`sys.exit`; they raise
:class:`no_os_tools.errors.NoOsError` subclasses, which the CLI layer turns
into exit codes.
"""

__version__ = "1.0.0"
