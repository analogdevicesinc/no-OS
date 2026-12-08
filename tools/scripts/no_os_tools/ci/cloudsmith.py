# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Analog Devices, Inc.
"""Load the Cloudsmith helper used to fetch HDL artifacts on CI.

``cloudsmith_helper.py`` is not part of this repository: CI downloads it from
the wiki-scripts repository into ``tools/scripts/`` before building. It is
imported lazily so nothing else depends on it (or on ``requests``).
"""

import importlib
import sys
from pathlib import Path

from ..errors import CiError

HELPER_URL = ("https://raw.githubusercontent.com/analogdevicesinc/wiki-scripts/"
              "refs/heads/main/utils/cloudsmith_utils/cloudsmith_helper.py")
MODULE = "cloudsmith_helper"

#: Functions of the helper this package calls.
REQUIRED = (
    "get_subfolders",
    "get_files",
    "get_artifacts_from_location",
    "get_folder_and_files_structure",
    "get_item_properties_as_dict",
)


def load(search_dirs=()):
    """Import and return the ``cloudsmith_helper`` module.

    ``search_dirs`` (e.g. ``<repo>/tools/scripts``) are added to ``sys.path``
    first. Raises :class:`CiError` with download instructions when it is
    missing or lacks a required function.
    """
    for d in search_dirs:
        d = str(Path(d))
        if d not in sys.path:
            sys.path.insert(0, d)
    try:
        module = importlib.import_module(MODULE)
    except ImportError as exc:
        raise CiError(
            f"cannot import {MODULE} ({exc}). Download it into tools/scripts/:\n"
            f"  curl -fL -o tools/scripts/{MODULE}.py {HELPER_URL}") from exc
    missing = [name for name in REQUIRED if not hasattr(module, name)]
    if missing:
        raise CiError(f"{MODULE} is missing required function(s): {', '.join(missing)}")
    return module
