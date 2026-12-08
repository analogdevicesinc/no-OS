# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Analog Devices, Inc.
from no_os_tools import stm32_exti

STARTUP = """\
g_pfnVectors:
  .word  EXTI0_IRQHandler
  .word  EXTI1_IRQHandler
  .word  EXTI2_TSC_IRQHandler
  .word  EXTI3_IRQHandler
  .word  EXTI9_5_IRQHandler
  .word  EXTI15_10_IRQHandler
  .weak      EXTI0_IRQHandler
  .thumb_set EXTI0_IRQHandler,Default_Handler
"""

EXPECTED = """\
#include "no_os_error.h"
#include "stm32_hal.h"
int stm32_get_exti_irq_id_from_pin(uint8_t pin_nb, IRQn_Type *irq_id)
{
   switch(pin_nb) {
       case 0:
           *irq_id = EXTI0_IRQn;
           break;
       case 1:
           *irq_id = EXTI1_IRQn;
           break;
       case 3:
           *irq_id = EXTI3_IRQn;
           break;
       case 5:
       case 6:
       case 7:
       case 8:
       case 9:
           *irq_id = EXTI9_5_IRQn;
           break;
       case 10:
       case 11:
       case 12:
       case 13:
       case 14:
       case 15:
           *irq_id = EXTI15_10_IRQn;
           break;
       default:
           return -ENOSYS;
   }
   return 0;
}"""


def test_parse():
    single, ranges = stm32_exti.parse_exti_lines(STARTUP)
    assert single == {0: "EXTI0_IRQ", 1: "EXTI1_IRQ", 3: "EXTI3_IRQ"}
    assert ranges == [(5, 9, "EXTI9_5_IRQ"), (10, 15, "EXTI15_10_IRQ")]


def test_generate_golden(tmp_path):
    src = tmp_path / "startup_stm32.s"
    src.write_text(STARTUP)
    out = tmp_path / "exti.c"
    stm32_exti.generate(src, out)
    assert out.read_text() == EXPECTED
    # The startup file is only read: no temporary copies left behind.
    assert sorted(p.name for p in tmp_path.iterdir()) == ["exti.c", "startup_stm32.s"]


def test_no_exti_lines():
    text = stm32_exti.render({}, [])
    assert "case" not in text and "return -ENOSYS;" in text


def test_cli(runner, tmp_path):
    from no_os_tools.cli.tool_cmds import gen_stm32_exti

    src = tmp_path / "s.s"
    src.write_text(STARTUP)
    result = runner.invoke(gen_stm32_exti, [str(src), str(tmp_path / "o.c")])
    assert result.exit_code == 0
    assert (tmp_path / "o.c").read_text() == EXPECTED
    assert runner.invoke(gen_stm32_exti, [str(tmp_path / "missing.s"), "o.c"]).exit_code == 2
