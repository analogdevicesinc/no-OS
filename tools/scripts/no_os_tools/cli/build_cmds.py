# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Analog Devices, Inc.
"""``no-os list`` and ``no-os build``."""

import click

from ..build import BuildOptions, build_combinations, resolve_build_dir_base
from ..discovery import (discover_all_combinations, filter_combinations,
                         format_table, load_presets)
from ._common import CONTEXT_SETTINGS, get_app, translate_errors


def _filters(func):
    for decl, help_text in reversed([
            ("--project", "Project name (directory under projects/)."),
            ("--variant", "Variant name (a projects/<project>/<variant>.conf)."),
            ("--board", "Board name (a board preset, e.g. max32690evkit)."),
    ]):
        func = click.option(decl, metavar="NAME", help=help_text)(func)
    return func


def _matching(repo_root, project, variant, board):
    presets = load_presets(repo_root)
    combos = discover_all_combinations(repo_root, presets)
    return filter_combinations(combos, project=project, variant=variant, board=board)


@click.command("list", context_settings=CONTEXT_SETTINGS)
@_filters
@translate_errors
def list_cmd(project, variant, board):
    """List valid build combinations."""
    root = get_app().repo_root
    click.echo(format_table(_matching(root, project, variant, board)))


@click.command("build", context_settings=CONTEXT_SETTINGS)
@_filters
@click.option("--build-dir", type=click.Path(path_type=str),
              help="Base directory where <project>-<variant>-<board> "
                   "directories are created (default: build/ at the repo "
                   "root; relative paths are anchored at the repo root).")
@click.option("--jobs", "-j", type=int,
              help="Parallel jobs for cmake --build.")
@click.option("--clean", is_flag=True, help="Remove build dir before configure.")
@click.option("--fresh", is_flag=True,
              help="Pass --fresh to cmake configure (removes CMakeCache.txt "
                   "and CMakeFiles/).")
@click.option("--dry-run", is_flag=True, help="Print cmake commands without executing.")
@click.option("--parallel", is_flag=True,
              help="Build different boards in parallel (configure stays sequential).")
@click.option("--probe", type=click.Choice(["jlink", "openocd"]),
              help="Debug probe type; sets -DPROBE=<value> at configure time.")
@click.option("--hardware", type=click.Path(dir_okay=False, path_type=str),
              help="Path to a Xilinx .xsa hardware file; passed to cmake as "
                   "-DHARDWARE=<abs path> (required for xilinx builds).")
@click.option("--target-cpu", metavar="CPU",
              help="Xilinx processor to build for when the .xsa has "
                   "several (e.g. cortexr5 on Versal or ZynqMP); sets "
                   "-DXILINX_CPU=<CPU> and suffixes the build dir with it. "
                   "--flash supports it on Versal only. "
                   "Default: the first processor in the .xsa.")
@click.option("--flash", is_flag=True,
              help="Flash the firmware after a successful build (requires --probe).")
@click.option("--open", "open_ide_", is_flag=True,
              help="Open the generated IDE workspace (VS Code, or Vitis / RiscFree "
                   "for a single xilinx / altera combination) after a successful "
                   "build.")
@click.pass_context
@translate_errors
def build_cmd(ctx, project, variant, board, build_dir, jobs, clean, fresh,
              dry_run, parallel, probe, hardware, target_cpu, flash,
              open_ide_):
    """Configure and build project combinations.

    Every combination matching --project/--variant/--board is configured
    with its board preset and built. Exits 1 if any build fails.
    """
    if flash and not probe:
        raise click.UsageError("--flash requires --probe", ctx=ctx)
    root = get_app(ctx).repo_root
    combos = _matching(root, project, variant, board)
    if target_cpu:
        for c in combos:
            c["target_cpu"] = target_cpu
    opts = BuildOptions(build_dir=build_dir, jobs=jobs, clean=clean,
                        fresh=fresh, dry_run=dry_run, parallel=parallel,
                        probe=probe, hardware=hardware, flash=flash)
    report = build_combinations(root, combos, opts)
    if report.dry_run:
        return
    if not report.ok:
        ctx.exit(1)
    if open_ide_:
        from ..ide import open_ide
        open_ide(root, resolve_build_dir_base(root, build_dir), combos)
