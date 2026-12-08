# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Analog Devices, Inc.
"""Generate ``stm32_get_exti_irq_id_from_pin()`` from an STM32 startup file.

Formerly ``tools/scripts/platform/stm32/exti_script.py``. The startup file's
vector table names the EXTI interrupt lines either per pin (``EXTI3_IRQ``) or
per pin range (``EXTI9_5_IRQ`` covers pins 5..9).
"""

import re
from pathlib import Path

SINGLE_RE = re.compile(r"EXTI([0-9]+)_IRQ")
RANGE_RE = re.compile(r"EXTI([0-9]+)_([0-9]+)_IRQ")


def parse_exti_lines(text):
    """Return ``(single, ranges)`` found in startup-file ``text``.

    ``single`` maps pin -> IRQ base name (``EXTI3_IRQ``); ``ranges`` is a
    sorted list of ``(low, high, name)`` tuples (``(5, 9, 'EXTI9_5_IRQ')``).
    """
    single = {}
    for match in SINGLE_RE.finditer(text):
        single[int(match.group(1))] = match.group(0)
    ranges = set()
    for match in RANGE_RE.finditer(text):
        high, low = int(match.group(1)), int(match.group(2))
        ranges.add((low, high, match.group(0)))
    return single, sorted(ranges)


def render(single, ranges):
    """Render the C source for the given EXTI lines (deterministic order)."""
    out = ['#include "no_os_error.h"\n',
           '#include "stm32_hal.h"\n',
           "int stm32_get_exti_irq_id_from_pin(uint8_t pin_nb, IRQn_Type *irq_id)\n{\n",
           "   switch(pin_nb) {\n"]
    for pin in sorted(single):
        out.append(f"       case {pin}:\n")
        out.append(f"           *irq_id = {single[pin]}n;\n")
        out.append("           break;\n")
    for low, high, name in ranges:
        for pin in range(low, high + 1):
            out.append(f"       case {pin}:\n")
        out.append(f"           *irq_id = {name}n;\n")
        out.append("           break;\n")
    out.append("       default:\n")
    out.append("           return -ENOSYS;\n")
    out.append("   }\n")
    out.append("   return 0;\n}")
    return "".join(out)


def generate(startup_file, output_file):
    """Read ``startup_file`` and write the generated C file to ``output_file``."""
    text = Path(startup_file).read_text(errors="replace")
    single, ranges = parse_exti_lines(text)
    Path(output_file).write_text(render(single, ranges))
    return single, ranges
