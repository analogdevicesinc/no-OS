# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Analog Devices, Inc.
"""Shared plumbing for the click commands."""

import functools
import os

import click

from ..errors import NoOsError
from ..repo import REPO_ROOT_ENV, find_repo_root

CONTEXT_SETTINGS = {"help_option_names": ["-h", "--help"]}


class AppContext:
    """Per-invocation state carried in ``click.Context.obj``.

    The repository root is resolved lazily so commands that do not need it
    (``gen stm32-exti``, ``flash jlink``, ...) work outside a checkout.
    """

    def __init__(self, repo_root=None, hint=None):
        self.explicit_root = repo_root or os.environ.get(REPO_ROOT_ENV) or None
        self.hint = hint
        self._root = None

    @property
    def repo_root(self):
        if self._root is None:
            self._root = find_repo_root(self.explicit_root, hint=self.hint)
        return self._root


def get_app(ctx=None):
    """Return the :class:`AppContext` for ``ctx``, creating one if needed."""
    ctx = ctx or click.get_current_context()
    app = ctx.find_object(AppContext)
    if app is None:
        app = ctx.ensure_object(AppContext)
    return app


def translate_errors(func):
    """Turn :class:`NoOsError` into a click error (``Error: ...``, exit 1)."""

    @functools.wraps(func)
    def wrapper(*args, **kwargs):
        try:
            return func(*args, **kwargs)
        except NoOsError as exc:
            raise click.ClickException(str(exc)) from exc

    return wrapper


def expand_greedy_option(args, names):
    """Rewrite argparse-style ``--opt a b c`` into ``--opt a --opt b --opt c``.

    click options take a fixed number of values; CMake calls
    ``generate_config.py --defconfig A B C`` (argparse ``nargs='+'``). Values
    are consumed until the next token that starts with ``-``.
    """
    out = []
    i = 0
    while i < len(args):
        arg = args[i]
        out.append(arg)
        i += 1
        if arg in names:
            first = True
            while i < len(args) and not args[i].startswith("-"):
                if not first:
                    out.append(arg)
                out.append(args[i])
                first = False
                i += 1
    return out


class GreedyOptionCommand(click.Command):
    """A command whose ``greedy_options`` accept argparse ``nargs='+'`` syntax."""

    greedy_options = ()

    def parse_args(self, ctx, args):
        return super().parse_args(ctx, expand_greedy_option(args, set(self.greedy_options)))
