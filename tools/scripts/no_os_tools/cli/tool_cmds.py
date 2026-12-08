# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Analog Devices, Inc.
"""Host-library install, flashing, code generation and plotting commands."""

import click

from ._common import (CONTEXT_SETTINGS, GreedyOptionCommand, get_app,
                      translate_errors)


def _auto_int(ctx, param, value):
    if value is None:
        return None
    try:
        return int(value, 0)
    except ValueError:
        raise click.BadParameter(f"{value!r} is not an integer (use e.g. 0x08000000)")


# --------------------------------------------------------------------------
# ftd2xx
# --------------------------------------------------------------------------

@click.group(context_settings=CONTEXT_SETTINGS)
def ftd2xx():
    """FTDI LibMPSSE / D2XX host libraries (ftd2xx platform)."""


@ftd2xx.command("install", context_settings=CONTEXT_SETTINGS)
@click.argument("install_dir", required=False, type=click.Path(file_okay=False))
@click.option("--local-mpsse", metavar="FILE", type=click.Path(dir_okay=False),
              help="Locally downloaded LibMPSSE archive (skips download).")
@click.option("--local-d2xx", metavar="FILE", type=click.Path(dir_okay=False),
              help="Locally downloaded D2XX (libftd2xx) archive (skips download).")
@click.option("--arch", type=click.Choice(["arm-v6-hf", "arm-v7-hf", "arm-v7-hf-uclibc",
                                           "arm-v7-sf", "arm-v8", "x86_32", "x86_64"]),
              help="Override the auto-detected Linux architecture, e.g. install "
                   "x86_32 libs on an x86_64 host for a -m32 build.")
@translate_errors
def ftd2xx_install(install_dir, local_mpsse, local_d2xx, arch):
    """Download and install LibMPSSE and libftd2xx.

    INSTALL_DIR defaults to libraries/ftd2xx/ in the no-OS tree, where CMake
    finds it automatically. FTDI's site may block automated downloads; then
    download the archives manually and pass --local-mpsse/--local-d2xx.
    """
    from .. import ftd2xx as lib

    if not install_dir:
        install_dir = lib.default_install_dir(get_app().repo_root)
    lib.install(install_dir, local_mpsse=local_mpsse, local_d2xx=local_d2xx, arch=arch)


# --------------------------------------------------------------------------
# flash
# --------------------------------------------------------------------------

@click.group(context_settings=CONTEXT_SETTINGS)
def flash():
    """Program firmware onto a target."""


@flash.command("jlink", context_settings=CONTEXT_SETTINGS)
@click.option("-d", "--device", required=True,
              help="Target device name (e.g. MAX32690, STM32F756ZG).")
@click.option("-f", "--file", "firmware", required=True,
              type=click.Path(exists=True, dir_okay=False),
              help="Firmware file (.hex or .bin).")
@click.option("--addr", callback=_auto_int, metavar="ADDR",
              help="Start address for .bin files (hex 0x... accepted). "
                   "Auto-detected from the device name if omitted.")
@translate_errors
def flash_jlink(device, firmware, addr):
    """Flash an MCU over SEGGER J-Link (requires pylink-square)."""
    from ..jlink import flash as do_flash

    do_flash(device, firmware, addr)


# --------------------------------------------------------------------------
# gen
# --------------------------------------------------------------------------

@click.group(context_settings=CONTEXT_SETTINGS)
def gen():
    """Generate build-time files (used by the CMake build)."""


class _GenConfigCommand(GreedyOptionCommand):
    greedy_options = ("--defconfig",)


@gen.command("config", cls=_GenConfigCommand, context_settings=CONTEXT_SETTINGS)
@click.option("--root-dir", "--root_dir", "root_dir", required=True,
              type=click.Path(exists=True, file_okay=False),
              help="Directory holding the top-level Kconfig (the no-OS root).")
@click.option("--build-dir", "--build_dir", "build_dir", required=True,
              type=click.Path(file_okay=False),
              help="Directory receiving config, config.cmake and no_os_config.h.")
@click.option("--defconfig", "defconfigs", multiple=True, metavar="FILE",
              help="Defconfig fragment to merge (repeatable; argparse-style "
                   "'--defconfig A B C' is accepted). Relative to --root-dir.")
@click.option("--update", is_flag=True,
              help="Merge the defconfigs into BUILD_DIR/config and rewrite it.")
@click.option("--native", is_flag=True,
              help="no-OS is the top-level CMake project (omit PARENT_SCOPE copies).")
@click.option("--verbose", is_flag=True, help="List the defconfig files used.")
@translate_errors
def gen_config(root_dir, build_dir, defconfigs, update, native, verbose):
    """Generate config.cmake and no_os_config.h from Kconfig.

    CMake runs this at configure time with the srctree and KCONFIG_CONFIG
    environment variables set. Outputs are only rewritten when they change.
    """
    from ..kconfig import generate

    generate(root_dir, build_dir, list(defconfigs), update=update,
             native=native, verbose=verbose, echo=click.echo)


@gen.command("stm32-exti", context_settings=CONTEXT_SETTINGS)
@click.argument("startup_file", type=click.Path(exists=True, dir_okay=False))
@click.argument("output_file", type=click.Path(dir_okay=False, writable=True))
@translate_errors
def gen_stm32_exti(startup_file, output_file):
    """Generate stm32_get_exti_irq_id_from_pin() from an STM32 startup file."""
    from ..stm32_exti import generate

    generate(startup_file, output_file)


@gen.command("vitis-launch", context_settings=CONTEXT_SETTINGS)
@click.option("--arch", required=True,
              help="Processor (e.g. psu_cortexa53_0, ps7_cortexa9_0, sys_mb).")
@click.option("--project-name", required=True, help="Project name (e.g. adrv904x).")
@click.option("--xsa-path", required=True,
              help="XSA path relative to the project directory.")
@click.option("--elf-path", required=True, help="Absolute path to the ELF file.")
@click.option("--fsbl-path", required=True, help="FSBL path relative to the project.")
@click.option("--project-dir", required=True, help="Project (workspace) directory.")
@click.option("--output", required=True, type=click.Path(dir_okay=False),
              help="Output launch.json path.")
@translate_errors
def gen_vitis_launch(arch, project_name, xsa_path, elf_path, fsbl_path,
                     project_dir, output):
    """Generate a Vitis 2025.1+ launch.json debug configuration."""
    from ..vitis_launch import (detect_arch_config, generate_launch_json,
                                write_launch_json)

    config = generate_launch_json(arch, project_name, xsa_path, elf_path,
                                  fsbl_path, project_dir)
    path = write_launch_json(output, config)
    arch_config = detect_arch_config(arch)
    click.echo(f"Generated Vitis launch configuration: {path}")
    click.echo(f"  Architecture: {arch}")
    click.echo(f"  Debug type: {arch_config['debugType']}")
    click.echo(f"  Target CPU: {arch_config['targetCpu']}")
    click.echo(f"  Uses FSBL: {arch_config['useFsbl']}")


# --------------------------------------------------------------------------
# plot
# --------------------------------------------------------------------------

@click.command("plot", context_settings=CONTEXT_SETTINGS)
@click.argument("num_channels", type=click.IntRange(min=1))
@click.argument("num_samples", required=False, type=click.IntRange(min=1))
@click.option("--dir", "directory", type=click.Path(exists=True, file_okay=False),
              help="Directory holding capture_ch<N>.csv (default: current directory).")
@translate_errors
def plot_cmd(num_channels, num_samples, directory):
    """Plot capture_ch1..N.csv sample captures into capture.png (needs matplotlib)."""
    from ..plot import plot_capture

    plot_capture(num_channels, num_samples, directory)
