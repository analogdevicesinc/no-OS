CAPI (Common API)
=================

CAPI is a platform-neutral peripheral layer. Drivers and applications call
one set of functions (``capi_spi_transceive()``, ``capi_gpio_pin_set_value()``,
...) and a backend for the active platform does the hardware work.

Layout
------

* ``inc/`` - one header per interface: the public functions, the handle and
  configuration structures, and the ops structure a backend fills in.
* ``src/`` - the dispatchers: small wrappers that check the arguments and call
  the backend through its ops structure.
* ``platform/<platform>/`` - the backends, built for the active ``PLATFORM``
  only.

A handle-based interface is used in three steps: fill a configuration with
the backend's ops (and its backend-specific ``extra``), call
``capi_<if>_init()``, then pass the returned handle to the other calls. A
backend returns ``-ENOTSUP`` for an operation its hardware does not have.

Enabling
--------

Turn on ``CONFIG_CAPI`` and the interfaces the project uses, in the project
``.conf``:

.. code-block:: none

   CONFIG_CAPI=y
   CONFIG_CAPI_GPIO=y
   CONFIG_CAPI_SPI=y

Each ``CONFIG_CAPI_<IF>`` builds the dispatcher in ``src/`` and the matching
backend sources of the active platform.

Interfaces
----------

.. list-table::
   :header-rows: 1

   * - Header
     - Kconfig
     - Purpose
   * - ``capi_platform.h``
     - ``CAPI_PLATFORM``
     - platform init, CPU clock, stdio
   * - ``capi_alloc.h``
     - ``CAPI_ALLOC``
     - memory allocation
   * - ``capi_time.h``
     - ``CAPI_TIME``
     - busy waits and uptime
   * - ``capi_uart.h``
     - ``CAPI_UART``
     - serial ports
   * - ``capi_gpio.h``
     - ``CAPI_GPIO``
     - GPIO ports and pins
   * - ``capi_irq.h``
     - ``CAPI_IRQ``
     - interrupt controller
   * - ``capi_spi.h``
     - ``CAPI_SPI``
     - SPI controller and target
   * - ``capi_i2c.h``
     - ``CAPI_I2C``
     - I2C controller and target
   * - ``capi_timer.h``
     - ``CAPI_TIMER``
     - hardware timers
   * - ``capi_dma.h``
     - ``CAPI_DMA``
     - DMA controllers
   * - ``capi_wdt.h``
     - ``CAPI_WDT``
     - watchdog
   * - ``capi_pint.h``
     - ``CAPI_PINT``
     - pin interrupts
   * - ``capi_rtc.h``
     - ``CAPI_RTC``
     - real-time clock
   * - ``capi_clk.h``
     - ``CAPI_CLK``
     - clock sources: enable, get / set rate
   * - ``capi_xcvr.h``
     - ``CAPI_XCVR``
     - high-speed serial transceivers (see below)
   * - ``capi_cache.h``
     - ``CAPI_CACHE``
     - data-cache maintenance by range (see below)

``capi_coprocessor.h``, ``capi_mailbox.h`` and ``capi_sem.h`` have
dispatchers in ``src/`` but no Kconfig symbol, so they are not built yet.

Transceivers (``capi_xcvr``)
----------------------------

The FPGA-side steps a high-speed serial link (for example JESD204) needs from
its transceivers before the link protocol can run:

* ``capi_xcvr_refclk_enable()`` - gate the reference clock on, on transceivers
  that get none until software enables it;
* ``capi_xcvr_reset()`` - assert, then release, the PHY reset;
* ``capi_xcvr_wait_ready()`` / ``capi_xcvr_is_ready()`` - the PHY ready state;
* ``capi_xcvr_set_lane_rate()`` - change the lane rate, where the hardware
  allows it.

The header is vendor-neutral. Backends are per transceiver family, not per
platform: one platform can carry several families. ``CAPI_XCVR`` selects
``CAPI_ALLOC`` and ``CAPI_TIME``, which the backends use.

Backends:

* ``capi_xcvr_xilinx_gt_ops`` (``platform/xilinx/xilinx_capi_xcvr_gt.h``) -
  AMD GT transceivers whose reset controller is driven from GPIO, as in the
  Versal reference designs. ``refclk_enable`` pulses the PLL reset and
  ``reset`` the datapath reset, each followed by a wait on reset-done, all
  through CAPI GPIO pins. Built when both ``CAPI_XCVR`` and ``CAPI_GPIO`` are
  enabled.

The JESD204 link cores (``drivers/axi_core/jesd204``) take an optional
transceiver handle in their init parameters (``xcvr``) and bring the
transceiver up through it during the JESD204 state machine.
``xcvr_refclk_op`` and ``xcvr_release_op`` pick the JESD204 state for each
step: ``JESD204_OP_LINK_PRE_SETUP``, ``_LINK_SETUP``, ``_CLOCKS_ENABLE`` or
``_LINK_ENABLE``. Left at 0, the receiver does both at ``LINK_SETUP``, and
the transmitter is released at ``LINK_PRE_SETUP`` and gets its reference
clock at ``LINK_SETUP``.

Cache maintenance (``capi_cache``)
----------------------------------

For buffers shared with a bus master that bypasses the data cache, such as a
DMA controller:

* ``capi_cache_flush_range()`` before the DMA reads a buffer the CPU wrote;
* ``capi_cache_invalidate_range()`` after the DMA wrote a buffer the CPU will
  read.

A CPU has one data cache, so there is no handle: each platform implements the
two functions directly.

Implementations:

* Xilinx (``platform/xilinx/xilinx_capi_cache.c``) - the standalone BSP range
  calls ``Xil_DCacheFlushRange()`` and ``Xil_DCacheInvalidateRange()``.
