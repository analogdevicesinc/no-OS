# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Analog Devices, Inc.
"""Colored console logging used by the CI build commands.

The escape sequences and the `` -> `` prefix match the historical
``build_projects.py`` output so CI logs keep their look.
"""

import os

TGREEN = "\033[32m"
TBLUE = "\033[34m"
TRED = "\033[31m"
TWHITE = "\033[39m"
TYELLOW = "\033[33m"
LOG_START = " -> "


def log(msg):
    print(TGREEN + LOG_START + TWHITE + msg)


def log_err(msg):
    print(TRED + LOG_START + msg + TWHITE)


def log_success(msg):
    print(TGREEN + LOG_START + msg + TWHITE)


def log_warn(msg):
    print(TYELLOW + LOG_START + msg + TWHITE)


def warn_plain(msg):
    """Yellow message without the arrow prefix (hardware download output)."""
    print(TYELLOW + msg + TWHITE)


def to_blue(text):
    return TBLUE + text + TWHITE


def gha_warning(title, message):
    """Surface a warning on GitHub Actions.

    Emits a ``::warning::`` workflow command (an annotation shown on the run
    and on the PR's checks) and, when running under Actions, appends a line to
    the job step summary. Locally it just prints the annotation line, which is
    harmless. Keep ``message`` to a single line -- the command is line
    oriented.
    """
    safe = message.replace("\n", " ").strip()
    print("::warning title=%s::%s" % (title.replace("\n", " "), safe))
    summary = os.environ.get("GITHUB_STEP_SUMMARY")
    if summary:
        try:
            with open(summary, "a") as f:
                f.write("- :warning: %s\n" % safe)
        except OSError:
            pass
