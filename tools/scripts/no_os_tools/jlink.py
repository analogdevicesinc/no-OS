# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Analog Devices, Inc.
"""Flash an MCU over SEGGER J-Link using pylink-square.

Formerly ``tools/scripts/jlink.py``; used by the CMake ``flash`` target
(``cmake/FlashTools.cmake``).
"""

import re

from .errors import FlashError, require_module

#: Flash base addresses by device family (pattern -> address), used for .bin
#: files when no explicit address is given.
FLASH_BASE_ADDRESSES = [
    (r"^MAX\d", 0x10000000),   # Maxim MAX32xxx / MAX78xxx
    (r"^STM32", 0x08000000),   # STM32 families
    (r"^ADUCM", 0x00000000),   # ADuCM3029 / ADuCM4050
    (r"^RP2040", 0x10000000),  # Raspberry Pi Pico (XIP flash)
]

DEFAULT_FLASH_ADDR = 0x00000000


def get_flash_base(device_name):
    """Return the default flash base address for a device name."""
    upper = device_name.upper()
    for pattern, addr in FLASH_BASE_ADDRESSES:
        if re.match(pattern, upper):
            return addr
    return DEFAULT_FLASH_ADDR


def flash_progress(action, progress_string, percent):
    print(f"{action}: {percent}%")


def flash(device_name, firmware_file, start_addr=None, pylink=None):
    """Connect to a J-Link and flash ``firmware_file`` to ``device_name``.

    ``start_addr`` is where .bin files are written (ignored for .hex, whose
    addresses are embedded); it defaults to the device family's flash base.
    Raises :class:`FlashError` on J-Link failures.
    """
    if pylink is None:
        pylink = require_module("pylink", package="pylink-square", extra="jlink")
    if start_addr is None:
        start_addr = get_flash_base(device_name)
    jlink = None
    try:
        jlink = pylink.JLink()
        print("Connecting to J-Link...")
        jlink.open()
        jlink.set_tif(pylink.enums.JLinkInterfaces.SWD)

        print(f"Connecting to device: {device_name}")
        jlink.connect(device_name, verbose=True)
        print("Device connected.")
        print(jlink.target_connected())

        print(f"Flashing file: {firmware_file} at 0x{start_addr:08X}")
        jlink.flash_file(firmware_file, addr=start_addr, on_progress=flash_progress)
        print("Flashing complete.")

        print("Resetting and running target...")
        jlink.reset(halt=False)
        print("Device is running.")
    except pylink.errors.JLinkException as e:
        raise FlashError(f"An error occurred: {e}") from e
    finally:
        # jlink is None if pylink.JLink() itself failed (e.g. the J-Link
        # SDK/DLL could not be located); don't mask that with AttributeError.
        if jlink is not None:
            print("Closing J-Link connection.")
            jlink.close()
