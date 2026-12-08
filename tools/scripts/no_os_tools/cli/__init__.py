# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Analog Devices, Inc.
"""The ``no-os`` command line interface."""

import click

from .. import __version__
from ..repo import REPO_ROOT_ENV
from ._common import CONTEXT_SETTINGS, AppContext
from .build_cmds import build_cmd, list_cmd
from .ci_cmds import ci
from .tool_cmds import flash, ftd2xx, gen, plot_cmd


@click.group(context_settings=CONTEXT_SETTINGS)
@click.option("--repo-root", type=click.Path(file_okay=False, path_type=str),
              envvar=REPO_ROOT_ENV, show_envvar=True,
              help="no-OS checkout to operate on. Default: the checkout "
                   "containing the current directory (or this tool).")
@click.version_option(__version__, prog_name="no-os")
@click.pass_context
def cli(ctx, repo_root):
    """no-OS build and developer tools.

    Discover and build project/variant/board combinations with CMake, run
    the CI build matrix, install host libraries, flash targets and generate
    build-time sources.
    """
    app = ctx.find_object(AppContext)
    if app is None:
        ctx.obj = AppContext(repo_root=repo_root)
    elif repo_root:
        app.explicit_root = repo_root


cli.add_command(list_cmd)
cli.add_command(build_cmd)
cli.add_command(ci)
cli.add_command(ftd2xx)
cli.add_command(flash)
cli.add_command(gen)
cli.add_command(plot_cmd)


def main(argv=None):
    """Console-script entry point (``no-os``)."""
    from .._compat import tolerant_stdio

    tolerant_stdio()
    cli.main(args=argv, prog_name="no-os")
