# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Analog Devices, Inc.
"""Exception hierarchy shared by the library modules.

The CLI maps every :class:`NoOsError` to a clean ``Error: <message>`` line and
exit status 1; anything else is a bug and keeps its traceback.
"""


class NoOsError(Exception):
    """Base class for expected, user-facing failures."""


class RepoNotFoundError(NoOsError):
    """The no-OS repository root could not be located."""


class NoMatchError(NoOsError):
    """A project/variant/board filter matched no build combination."""


class MissingDependencyError(NoOsError):
    """An optional third-party module needed by a command is not installed."""


class KconfigError(NoOsError):
    """Kconfig parsing or config generation failed."""


class Ftd2xxError(NoOsError):
    """Installing the FTDI LibMPSSE / D2XX libraries failed."""


class FlashError(NoOsError):
    """Flashing a target over J-Link failed."""


class CiError(NoOsError):
    """A CI build step failed in a way that must abort the run."""


def require_module(name, package=None, extra=None):
    """Import and return module ``name`` or raise :class:`MissingDependencyError`.

    ``package`` is the pip distribution name when it differs from the module
    name; ``extra`` names the ``no-os-tools`` extra that provides it.
    """
    import importlib

    try:
        return importlib.import_module(name)
    except ImportError as exc:
        hint = f"pip install {package or name}"
        if extra:
            hint += f"  (or: pip install 'no-os-tools[{extra}]')"
        raise MissingDependencyError(
            f"the '{name}' module is required for this command but is not "
            f"installed ({exc}). Install it with: {hint}") from exc
