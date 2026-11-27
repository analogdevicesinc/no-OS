AXI JESD204 no-OS driver
========================

.. no-os-doxygen::

Supported Devices
-----------------

This folder holds the no-OS drivers for the ADI JESD204 HDL cores and for the
FPGA transceivers that carry their lanes:

- AXI JESD204 RX link layer (``axi_jesd204_rx``)
- AXI JESD204 TX link layer (``axi_jesd204_tx``)
- AXI ADXCVR transceiver control for Xilinx FPGAs (``axi_adxcvr``,
  ``xilinx_transceiver``)
- Transceiver control for Intel Arria 10 FPGAs (``altera_adxcvr``,
  ``altera_a10_atx_pll``, ``altera_a10_cdr_pll``)
- Transceiver bring-up for Intel Agilex 5 GTS FPGAs (``altera_gts_xcvr.h``)

Overview
--------

The AXI JESD204 RX and TX cores implement the JESD204B/C link layer in the
FPGA: lane alignment, scrambling, the SYSREF/LMFC timing and the link status
reporting. The data converter on the other side of the link (for example an
AD9081 or AD9084) is configured by its own no-OS driver.

The RX and TX drivers configure the cores from the link parameters (L, M, F,
K, S, N, N', CS, subclass), enable the lane and device clocks and report the
link status. With the JESD204 framework, they register as devices of the
JESD204 topology, and the framework's state machine brings the link up in
step with the clock chip and the converter.

The transceiver drivers set the line rate and reset the serial transceivers
that the link runs on. On Xilinx FPGAs this is the AXI ADXCVR core with the
CPLL/QPLL configuration in ``xilinx_transceiver``. On Arria 10 it is the ATX
and CDR PLL reconfiguration. On Agilex 5 the GTS transceivers are set up by
the Intel IP; no-OS only enables the reference clock and resets the
transceiver.

Applications
------------

* Data converters with JESD204B/C interfaces (ADCs, DACs, MxFE, transceivers)
* Multi-chip synchronized converter systems
* Wideband RF sampling and signal generation

AXI JESD204 Device Configuration
--------------------------------

Driver Initialization
~~~~~~~~~~~~~~~~~~~~~

The cores are memory mapped, so no communication protocol is needed besides
their base address. Each link is described by a **jesd204_rx_init** or
**jesd204_tx_init** structure: name, base address, device clock, lane clock
and, for the legacy flow, the link parameters.

The first API to be called is **axi_jesd204_rx_init** or
**axi_jesd204_tx_init**. They register the link with the JESD204 framework,
which then configures it as part of the topology. Make sure that they return
0, which means that the driver was initialized correctly.

**axi_jesd204_rx_init_legacy** and **axi_jesd204_tx_init_legacy** configure
the core directly from the init structure, without the JESD204 framework.
**axi_jesd204_rx_remove** and **axi_jesd204_tx_remove** free the resources.

Link Clocks
~~~~~~~~~~~

**axi_jesd204_rx_lane_clk_enable** and **axi_jesd204_tx_lane_clk_enable**
enable the lane clock and the link. **axi_jesd204_rx_lane_clk_disable** and
**axi_jesd204_tx_lane_clk_disable** disable them.

The **jesd204_clk** helpers (**jesd204_clk_enable**, **jesd204_clk_disable**,
**jesd204_clk_set_rate**) group a transceiver with its RX and/or TX link, so
the lane rate and clocks of both are changed together.

Link Status
~~~~~~~~~~~

**axi_jesd204_rx_status_read** and **axi_jesd204_tx_status_read** print the
link state, the measured clocks and the SYSREF status.
**axi_jesd204_rx_laneinfo_read** prints the status and error count of one
lane (the ILAS configuration for 8b/10b links), and
**axi_jesd204_rx_check_lane_status** reports whether a lane has errors.
**axi_jesd204_rx_watchdog** restarts the RX link when a lane reports errors
while the link is in the DATA state.

Xilinx Transceivers
~~~~~~~~~~~~~~~~~~~

**adxcvr_init** sets up an AXI ADXCVR core and **adxcvr_remove** frees it.
**adxcvr_round_rate**, **adxcvr_set_rate** and **adxcvr_recalc_rate** set
and read back the lane rate. The ``xilinx_xcvr_*`` functions access the
CPLL, QPLL, CDR, output dividers and PRBS checkers of the GT transceivers.

Arria 10 Transceivers
~~~~~~~~~~~~~~~~~~~~~

The Intel Arria 10 support uses the same **adxcvr_init** / **adxcvr_set_rate**
interface, implemented on the ATX PLL (``altera_a10_atx_pll``) and the
channel CDR PLL (``altera_a10_cdr_pll``) reconfiguration interfaces.

Agilex 5 GTS Transceivers
~~~~~~~~~~~~~~~~~~~~~~~~~

On Agilex 5 the GTS transceivers have no separate no-OS driver. The RX and TX
drivers bring them up during the JESD204 state machine when these optional
fields of the init structure are set (``CONFIG_ALTERA_PLATFORM_NIOSV``
builds only):

* ``refclk_ready`` - GPIO that tells the transceiver that its reference clock
  is running
* ``gts_pll_base`` - base address of the GTS PLL reconfiguration interface,
  used to request the reference clock buffer
* ``xcvr_base`` - base address of the link management core, used to reset
  the transceiver and wait until it is ready

The ``refclk_ready`` GPIO and the ``gts_pll_base`` request are independent
steps; leave a field unset (NULL or 0) to skip its step.

AXI JESD204 Driver Initialization Example
-----------------------------------------

.. code-block:: bash

	struct axi_jesd204_rx *rx_jesd;
	struct axi_jesd204_tx *tx_jesd;

	struct jesd204_rx_init rx_jesd_ip = {
		.name = "rx_jesd",
		.base = RX_JESD_BASEADDR,
		.device_clk_khz = DEVICE_CLK_KHZ,
		.lane_clk_khz = LANE_RATE_KHZ,
	};

	struct jesd204_tx_init tx_jesd_ip = {
		.name = "tx_jesd",
		.base = TX_JESD_BASEADDR,
		.device_clk_khz = DEVICE_CLK_KHZ,
		.lane_clk_khz = LANE_RATE_KHZ,
	};

	ret = axi_jesd204_rx_init(&rx_jesd, &rx_jesd_ip);
	if (ret)
		goto error;

	ret = axi_jesd204_tx_init(&tx_jesd, &tx_jesd_ip);
	if (ret)
		goto error_rx;

	/* Add both links to a JESD204 topology with the clock chip and the
	 * converter, then start the JESD204 state machine. */

	axi_jesd204_rx_status_read(rx_jesd);
	axi_jesd204_tx_status_read(tx_jesd);
