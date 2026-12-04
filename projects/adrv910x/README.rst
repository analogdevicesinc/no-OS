ADRV910x no-OS Example Project
==============================

.. no-os-doxygen::

.. contents:: Table of Contents
    :depth: 3

Supported Evaluation Boards
---------------------------

* `ADRV9104 Customer Evaluation board <https://www.analog.com/ADRV9104>`_

Supported Parts
---------------

* `ADRV9104 <https://www.analog.com/ADRV9104>`_

Overview
--------

The ADRV9104 is a narrowband and wideband RF transceiver of the ADRV910x
(Niue) family, with an integrated application processor. It has a single
transmitter and dual receivers (1 Tx x 2 Rx), integrated synthesizers and
digital signal processing functions, and is designed for low power,
portable and battery powered equipment. The device operates from 70 MHz to
6000 MHz, covering the VHF, UHF, ISM and cellular bands, in TDD and FDD.

The three direct conversion signal paths support 12 kHz to 40 MHz of signal
bandwidth on the transmitter and the wideband receiver (Rx1), and 12 kHz to
2 MHz on the narrowband receiver (Rx2). Each path includes quadrature error
correction, programmable digital filters, DC offset correction on the
receivers and LO leakage suppression on the transmitter. Two fractional-N
RF synthesizers are integrated, two more PLLs can control external VCOs and
an external LO is supported. The device also integrates DPD for TDD
narrowband waveforms, low power monitor and sleep modes, and a
user-programmable Arm Cortex-M4 processor (Processor Subsystem 2, PS2) with
928 kB of memory, hardware accelerators and its own peripheral interfaces.

The ADRV9104 core is powered from 1.0 V and 1.8 V supplies and is controlled
through a 4-wire SPI. The I/Q data goes through a serial synchronous
interface (SSI), configurable as CMOS or LVDS.

The Customer Evaluation (CE) board is an FMC daughter card. In this project
it is controlled from the ZCU102 by the no-OS ``adrv910x`` driver
(``drivers/rf-transceiver/niue``), which initializes the device through the
ADRV910x vendor API, and the I/Q data goes through the ``axi_adrv9001`` HDL
cores with DMA. Two HDL designs are supported, each with a matching device
profile:

- LVDS design: Rx1 and Tx, LVDS 2-lane DDR, 61.44 MSPS, TDD. The TX SSI
  clock is driven by Rx1, so the Tx and Rx sample rates are equal.
- CMOS design: Rx2 and the narrowband Tx, CMOS 4-lane SDR, 2.4 MSPS, TDD.

In the HDL, the Rx1 interface is always LVDS and the Rx2 interface always
CMOS, the Tx interface type is selected when the design is built. The driver
checks every enabled port of the profile against its HDL core and tunes the
SSI clock and data delays at start-up.

Applications
------------

* Land mobile radios
* Mobile satellite and satellite IoT
* Wireless microphones
* Mission critical communications systems
* Smart meters
* Factory automation

Hardware Specifications
-----------------------

Power Supply Requirements
~~~~~~~~~~~~~~~~~~~~~~~~~

The evaluation board is powered from the 12 V rail of the FMC connector, so
only the ZCU102 needs an external supply (12 V, 5 A, on the ZCU102 J52
header). On the board, an LT8625S steps the 12 V down to 4 V, and a dual
output LTC3315B buck converter supplies the 1.0 V and 1.8 V rails of the
ADRV9104 (VDDA_1P0, VDD_1P0, VDDA_1P8, VDD_1P8), up to 2 A each. One ADM1293
per supply domain monitors the voltage and current of the rails.

On-board Connectors
~~~~~~~~~~~~~~~~~~~

========= ===================================================================
Connector Function
========= ===================================================================
J5        FMC connector, to the ZCU102 FMC HPC0 slot (SSI data, SPI, GPIOs,
          power)
J701      Device clock (DEV_CLK) input, +6 dBm. The profiles of this project
          use a 38.4 MHz device clock
J401/J402 External LO / VCO input, +6 dBm, used only by profiles with an
          external LO (not the ones of this project)
========= ===================================================================

The quality of the DEV_CLK source directly impacts the system performance:
use a stable, low phase noise clock source.

No-OS Supported Examples
------------------------

This project is organized around the no-OS variant based build flow.
Selecting a variant at build time (``--variant <name>``) chooses which
application is compiled. The platform ``main()`` is a thin dispatcher that
calls ``example_main()``, provided by the selected example. Shared
initialization data is defined in
`src/common <https://github.com/analogdevicesinc/no-OS/tree/main/projects/adrv910x/src/common>`__,
and platform-specific macros and extra init parameters are in
`src/platform <https://github.com/analogdevicesinc/no-OS/tree/main/projects/adrv910x/src/platform>`__.

The device profiles are in ``src/common/firmware/lvds`` and
``src/common/firmware/cmos``; the board configuration (``--board``) selects
the one matching the HDL design. The PS1 ARM firmware and stream images are
the ones of the driver (``drivers/rf-transceiver/niue/firmware``). All the
examples tune to a 450 MHz carrier, set in the profiles.

Every example starts with the same bring-up: the ADRV9104 is initialized
(analog init, stream and ARM firmware load, profile, initial calibrations),
the AXI cores of the ports the profile enables are configured, the SSI is
tuned, and every enabled port, Rx and Tx, is moved to the RF enabled state
over SPI. The bring-up prints:

.. code-block:: bash

    Hello
    Starting ADRV910x initialization...
    ...
    ADRV910x initialization completed successfully!

followed by the state and the carrier of every enabled port.

Basic Example
~~~~~~~~~~~~~

The basic example runs only the bring-up, then stops. It is the starting
point for board bring-up.

Select this variant with ``--variant basic_example``.

DMA Example
~~~~~~~~~~~

The DMA example transmits a 100 kHz DDS tone (I and Q in quadrature) on Tx
and captures 16384 I/Q samples from every enabled Rx port over DMA. With Tx
connected to the Rx port the profile uses (Rx1 in the LVDS design, Rx2 in
the CMOS design), the captured data shows the transmitted tone.

Before the capture, an SSI ramp test checks the data interface of each
enabled Rx port: the ADRV9104 sends a 16-bit ramp on the SSI and the AXI ADC
core checks it on every sample. The test is enabled by default
(``CONFIG_ADRV910X_SSI_RAMP_TEST``); a failure is reported, but the capture
still runs.

.. code-block:: bash

    DMA_EXAMPLE axi-adrv910x-tx-lpc: transmitting the DDS tone
    SSI_RAMP_TEST axi-adrv910x-rx1-lpc (LVDS, 2 lane(s), DDR): PASS
    DMA_EXAMPLE axi-adrv910x-rx1-lpc: address=<addr> samples=32768 channels=2 bits=16

The Xilinx ``xsdb`` tool can retrieve the data from memory and save it to CSV
files, which the ``plot.py`` script displays:

.. code-block:: bash

    xsdb tools/scripts/platform/xilinx/capture.tcl ZYNQ_PSU <addr> 32768 2 16
    python tools/scripts/platform/xilinx/plot.py 2

Select this variant with ``--variant dma_example``.

IIO Example
~~~~~~~~~~~

The IIO example launches an IIOD server on the ZCU102, so that a host IIO
client can connect through the serial backend. The AXI ADC core of every
enabled Rx port (``axi-adrv910x-rx1-lpc``, ``axi-adrv910x-rx2-lpc``) and the
AXI DAC core of Tx (``axi-adrv910x-tx-lpc``) are exposed through the IIO
framework, for capture and playback with IIO Oscilloscope or the ``libiio``
tools. The Tx DDS tone of the DMA example is enabled at start-up.

If you are not familiar with ADI IIO Application, please take a look at:
:dokuwiki:`IIO No-OS </resources/tools-software/no-os-software/iio>`

If you are not familiar with ADI IIO-Oscilloscope Client, please take a
look at:
:dokuwiki:`IIO Oscilloscope </resources/tools-software/linux-software/iio_oscilloscope>`

Connect to the IIOD server with a serial backend enabled IIO client, at
921600 baud, 8N1, no flow control. Only one client can use the serial port at
a time: close the serial terminal before connecting.

Select this variant with ``--variant iio_example``.

No-OS Supported Platforms
-------------------------

Xilinx
~~~~~~

Used Hardware
^^^^^^^^^^^^^

* `ADRV9104 Customer Evaluation board <https://www.analog.com/ADRV9104>`_
* `ZCU102 Zynq UltraScale+ MPSoC Evaluation Kit <https://www.xilinx.com/ZCU102>`_

Connections
^^^^^^^^^^^

- Connect the evaluation board to the **FMC HPC0** connector of the ZCU102
  through its FMC connector (J5), before powering the system.
- Provide the 38.4 MHz device clock at J701 (+6 dBm).
- For the loopback tests of the DMA and IIO examples, connect Tx to the Rx
  port the profile uses: Rx1 for the LVDS design, Rx2 for the CMOS design.
  Splitting Tx to both Rx1 and Rx2 (with attenuators) serves both designs
  without recabling.
- Set the ZCU102 SW6 switch to JTAG boot mode: the examples are loaded over
  JTAG.
- Connect the ZCU102 USB-UART (J83) to the host PC. The console appears on
  the first port of the adapter (``/dev/ttyUSB0`` on Linux, ``COMx`` on
  Windows) at **115200 baud, 8N1**; the IIO example switches it to
  921600 baud.
- Power the ZCU102 from a 12 V, 5 A supply (J52).

Build Command
^^^^^^^^^^^^^

The Xilinx platform uses the CMake/Ninja build system via the
``no_os_build.py`` helper script. Available variants: ``basic_example``,
``dma_example``, ``iio_example``. Available boards, one per HDL design:

- ``zcu102_lvds``: LVDS design, profile ``src/common/firmware/lvds``
- ``zcu102``: CMOS design, profile ``src/common/firmware/cmos``

A Xilinx hardware description file (``.xsa``) of the matching adrv9104
ZCU102 HDL design (LVDS or CMOS Tx variant) is required, given as an
absolute path. The board must match the design: the driver stops if a port
of the profile and its HDL core use different SSI types. The build was
tested with Vitis 2025.1.

For toolchain setup and prerequisites, see the
:doc:`Xilinx CMake build guide </build_guides/build_xilinx_cmake>`.

.. code-block:: bash

   # source the Vitis environment (adjust path to your Vitis install)
   source /path/to/Vitis/2025.1/settings64.sh
   # PowerShell (Windows) equivalent:
   #   & "C:\path\to\Vitis\2025.1\settings64.bat"

   cd no-OS

   # build the IIO example for the LVDS design
   python tools/scripts/no_os_build.py build \
      --project adrv910x --variant iio_example --board zcu102_lvds \
      --hardware /abs/path/to/lvds/system_top.xsa

   # build and run it over JTAG
   python tools/scripts/no_os_build.py build \
      --project adrv910x --variant iio_example --board zcu102_lvds \
      --hardware /abs/path/to/lvds/system_top.xsa \
      --probe openocd --flash

Replace ``iio_example`` with ``basic_example`` or ``dma_example``, and
``zcu102_lvds`` and the ``.xsa`` with ``zcu102`` and the CMOS design, to build
the other variants. The output goes to
``build/adrv910x-<variant>-<board>/build/adrv910x.elf``.
