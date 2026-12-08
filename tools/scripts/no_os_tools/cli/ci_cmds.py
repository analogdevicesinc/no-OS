# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Analog Devices, Inc.
"""``no-os ci``: the CI build matrix (legacy ``build_projects.py``)."""

import ast
import os

import click

from ._common import CONTEXT_SETTINGS, translate_errors


@click.group(context_settings=CONTEXT_SETTINGS)
def ci():
    """CI build matrix and HDL hardware download."""


def _dir_option(legacy, modern, dest, default_name, help_text):
    return click.option(legacy, modern, dest, metavar="DIR",
                        help=f"{help_text} (default: ./{default_name}).")


@ci.command("build", context_settings=CONTEXT_SETTINGS)
@click.argument("noos_location", type=click.Path(exists=True, file_okay=False))
@_dir_option("-export_dir", "--export-dir", "export_dir", "exports",
             "Where built binaries are collected")
@_dir_option("-log_dir", "--log-dir", "log_dir", "logs",
             "Where per-build logs and reports are written")
@_dir_option("-builds_dir", "--builds-dir", "builds_dir", "builds",
             "Build tree prefix (suffixed with _<hdl branch>)")
@click.option("-project", "--project", "project", metavar="NAME",
              help="Only build this project.")
@click.option("-platform", "--platform", "platform", metavar="NAME",
              help="Only build combinations of this platform.")
@click.option("-build_name", "--build-name", "build_name", metavar="VARIANT",
              help="Only build this variant.")
@click.option("-hardware", "--hardware", "hardware", metavar="NAME",
              help="Accepted for compatibility; unused.")
@click.option("-hdl_branch", "--hdl-branch", "hdl_branch", default="main",
              show_default=True, metavar="BRANCH[/TIMESTAMP]",
              help="HDL branch whose hardware is downloaded, optionally pinned "
                   "to a timestamp folder: 'branch/YYYY_mm_dd-HH_MM_SS'.")
@translate_errors
def ci_build(noos_location, export_dir, log_dir, builds_dir, project, platform,
             build_name, hardware, hdl_branch):
    """Build every CMake combination of a no-OS checkout, as CI does.

    \b
    Environment:
      TOKEN, BLACKLIST_URL, HDL_BLACKLIST   HDL blacklist download
      SKIP_DOWNLOAD=1                       skip the HDL hardware download

    \b
    Writes to LOG_DIR: build_failures.json, xsa_warnings.md, all_builds.txt
    and one <project>_<platform>_<variant>_<board>.txt log per combination.
    Exits 1 if any combination failed.

    \b
    Example:
      no-os ci build . --platform maxim --project ad7124-8pmdz
    """
    from ..ci.build import CiRun

    cwd = os.getcwd()
    run = CiRun(
        noos=os.path.abspath(noos_location),
        export_dir=export_dir or os.path.join(cwd, "exports"),
        log_dir=log_dir or os.path.join(cwd, "logs"),
        builds_dir=builds_dir or os.path.join(cwd, "builds"),
        project=project, platform=platform, build_name=build_name,
        hdl_branch=hdl_branch,
    )
    run.run()


def _parse_blacklist(ctx, param, value):
    if value is None:
        return []
    try:
        parsed = ast.literal_eval(value)
    except (ValueError, SyntaxError):
        raise click.BadParameter("expected a Python list literal, e.g. \"['a', 'b']\"")
    if not isinstance(parsed, (list, tuple, set)):
        raise click.BadParameter("expected a list of hardware names")
    return list(parsed)


@ci.command("download-hw", context_settings=CONTEXT_SETTINGS)
@click.argument("noos_path", type=click.Path(exists=True, file_okay=False))
@click.argument("build_path", type=click.Path(file_okay=False))
@click.argument("hdl_server_base_path")
@click.argument("blacklist", required=False, callback=_parse_blacklist)
@translate_errors
def ci_download_hw(noos_path, build_path, hdl_server_base_path, blacklist):
    """Download the system_top.xsa of every hardware the projects need.

    Files are staged in BUILD_PATH/new_hardware/<hardware>/ together with an
    xsa_provenance.json manifest. BLACKLIST is a Python list literal of
    hardware names to skip. Requires cloudsmith_helper.py in tools/scripts/.
    """
    from ..ci import cloudsmith
    from ..ci.hardware import download_hardware

    cs = cloudsmith.load([os.path.join(os.path.abspath(noos_path), "tools", "scripts")])
    download_hardware(noos_path, build_path, hdl_server_base_path, blacklist, cs)
