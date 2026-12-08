# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Analog Devices, Inc.
"""Generate ``config.cmake`` and ``no_os_config.h`` from Kconfig.

Formerly ``tools/scripts/generate_config.py``; CMake runs it at configure
time (through the legacy script path) with ``srctree`` and
``KCONFIG_CONFIG`` set in the environment.
"""

import filecmp
import shutil
from pathlib import Path

from .errors import KconfigError, require_module


def write_if_changed(tmp_path, final_path):
    """Replace ``final_path`` only if its content differs from ``tmp_path``.

    Preserves timestamps when content is unchanged, avoiding unnecessary
    CMake reconfigures.
    """
    tmp_path, final_path = Path(tmp_path), Path(final_path)
    if final_path.exists() and filecmp.cmp(tmp_path, final_path, shallow=False):
        tmp_path.unlink()
        return False
    shutil.move(str(tmp_path), str(final_path))
    return True


def _value(sym, kconfiglib, header):
    """Render ``sym`` for config.cmake (header=False) or the C header.

    Returns None when the symbol must be omitted.
    """
    if sym.orig_type is kconfiglib.STRING:
        return f'"{sym.str_value}"' if header else sym.str_value
    if sym.orig_type is kconfiglib.INT:
        return sym.str_value
    if sym.tri_value == 2:  # y
        return "1" if header else "ON"
    return None if header else "OFF"  # n (0) or m (1)


def _active_symbols(kconf):
    # Skip symbols kconfiglib itself would not write out (dependency-unmet,
    # i.e. config_string is empty). Without this, a dependency-gated symbol
    # such as NO_OS_IP (depends on NO_OS_STATIC_IP) would leak into the CMake
    # config and make `#ifdef CONFIG_NO_OS_IP` guards always true.
    return [sym for sym in kconf.unique_defined_syms if sym.config_string]


def render_cmake(kconf, native, kconfiglib):
    lines = ["#Generated based on config"]
    for sym in _active_symbols(kconf):
        value = _value(sym, kconfiglib, header=False)
        lines.append(f"set(CONFIG_{sym.name} {value})")
        if not native:
            lines.append(f"set(CONFIG_{sym.name} {value} PARENT_SCOPE)")
    return "\n".join(lines) + "\n"


def render_header(kconf, kconfiglib):
    lines = ["/* Auto-generated configuration header — do not edit */",
             "#ifndef NO_OS_CONFIG_H",
             "#define NO_OS_CONFIG_H",
             ""]
    for sym in _active_symbols(kconf):
        value = _value(sym, kconfiglib, header=True)
        if value is not None:
            lines.append(f"#define CONFIG_{sym.name} {value}")
    lines.append("")
    lines.append("#endif /* NO_OS_CONFIG_H */")
    return "\n".join(lines) + "\n"


def _write(path, text):
    tmp = path.with_name(path.name + ".tmp")
    with open(tmp, "w", encoding="utf-8") as f:
        f.write(text)
    write_if_changed(tmp, path)


def generate(root_dir, build_dir, defconfigs=None, update=False, native=False,
             verbose=False, echo=print):
    """Load Kconfig, merge ``defconfigs`` and write the generated files.

    * ``<build_dir>/config`` -- the merged .config (rewritten when ``update``)
    * ``<build_dir>/config.cmake`` -- ``set(CONFIG_X value)`` lines
      (plus ``PARENT_SCOPE`` copies unless ``native``)
    * ``<build_dir>/no_os_config.h`` -- ``#define CONFIG_X value``

    Outputs are only replaced when their content changes. ``defconfigs``
    are resolved relative to ``root_dir``. Raises :class:`KconfigError`.
    """
    kconfiglib = require_module("kconfiglib", extra="kconfig")
    src_dir = Path(root_dir)
    build_dir = Path(build_dir)

    kconfig_path = src_dir / "Kconfig"
    if not kconfig_path.exists():
        raise KconfigError(f"Kconfig file not found: {kconfig_path}")
    try:
        kconf = kconfiglib.Kconfig(str(kconfig_path))
    except kconfiglib.KconfigError as e:
        raise KconfigError(f"failed to parse {kconfig_path}:\n{e}") from e

    main_config = build_dir / "config"
    if not main_config.exists():
        build_dir.mkdir(parents=True, exist_ok=True)
        main_config.touch()
    try:
        kconf.load_config(str(main_config))
    except kconfiglib.KconfigError as e:
        raise KconfigError(f"failed to load {main_config}:\n{e}") from e

    if update:
        if defconfigs:
            # The defconfig is merged on top of the already-loaded main config,
            # so re-applying it (e.g. on an incremental rebuild) re-assigns
            # symbols to the value they already hold. That is benign, so
            # silence kconfiglib's "set more than once" noise; other warnings
            # (unknown/undefined symbols) stay visible.
            kconf.warn_assign_redun = False
            for defconfig in defconfigs:
                defconfig_path = src_dir / defconfig
                if not defconfig_path.exists():
                    raise KconfigError(f"defconfig file not found: {defconfig_path}")
                try:
                    kconf.load_config(str(defconfig_path), replace=False)
                except kconfiglib.KconfigError as e:
                    raise KconfigError(
                        f"failed to load defconfig {defconfig_path}:\n{e}") from e
        # No <config>.old backup: the build dir config is regenerated state
        # (the pre-package script never produced one either).
        kconf.write_config(str(main_config), save_old=False)

    if not kconf.unique_defined_syms:
        echo("Empty config?")
    try:
        _write(build_dir / "config.cmake", render_cmake(kconf, native, kconfiglib))
        echo("Generated config.cmake")
        _write(build_dir / "no_os_config.h", render_header(kconf, kconfiglib))
        echo("Generated no_os_config.h")
    except OSError as e:
        raise KconfigError(f"error writing generated config: {e}") from e

    if verbose:
        echo("Config files used:")
        for defconfig in defconfigs or ():
            echo(f"  {defconfig}")
    return kconf
