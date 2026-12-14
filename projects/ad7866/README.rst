ad7866 no-OS Example Project
============================

.. no-os-doxygen::

.. contents:: Table of Contents
    :depth: 3

Supported Evaluation Boards
---------------------------

* `EVAL-CN0368-SDPZ <https://www.analog.com/CN0368>`_

Overview
--------

The :adi:`AD7866` is a dual 12-bit, 1 MSPS successive approximation ADC with
two simultaneously sampled ADCs, each preceded by a 2-channel input
multiplexer, for a total of four single-ended inputs. It operates from a
single 2.7 V to 5.25 V supply, has an on-chip 2.5 V reference that can be
overdriven, and a serial interface compatible with SPI, QSPI and DSP
interfaces.

Hardware Specifications
-----------------------

Power Supply Requirements
~~~~~~~~~~~~~~~~~~~~~~~~~

AVDD and DVDD are 2.7 V to 5.25 V and must be within 0.3 V of each other.
VDRIVE (2.7 V to 5.25 V) sets the voltage of the serial interface and must
match the logic level of the host. The input signal must stay within the
supply: with the 0 V to 2 x VREF input range (5 V with the 2.5 V reference) a
supply below 2 x VREF limits the usable input range to the supply voltage.

The ``vref_mv`` field of ``ad7866_ip`` in
`src/common/common_data.c <https://github.com/analogdevicesinc/no-OS/tree/main/projects/ad7866/src/common/common_data.c>`__
must match the reference of the board.

No-OS Supported Examples
------------------------

This project is organized around the no-OS variant based build flow.
Selecting a variant at build time (``--variant <name>``) chooses which
application is compiled. The platform ``main()`` is a thin dispatcher that
calls ``example_main()``, provided by the selected example. Shared
initialization data is defined in
`src/common <https://github.com/analogdevicesinc/no-OS/tree/main/projects/ad7866/src/common>`__,
and platform-specific macros and extra init parameters are in
`src/platform <https://github.com/analogdevicesinc/no-OS/tree/main/projects/ad7866/src/platform>`__.

Basic Example
~~~~~~~~~~~~~

The basic example reads the four channels once per second and prints the raw
code and the voltage in mV on the UART console, 115200 baud. Channels that
cannot be selected because the A0 pin is not driven by the host are skipped.

IIO Example
~~~~~~~~~~~

The IIO example runs an IIOD server on the board, which can be accessed from a
host computer with IIO clients through libiio. The four channels are exposed
as ``voltage0`` to ``voltage3`` and can be read with tools like ``iio_info``,
``iio_attr`` and ``iio_readdev``. Details of the IIO implementation are
documented in the
`AD7866 driver <https://github.com/analogdevicesinc/no-OS/tree/main/drivers/adc/ad7866/README.rst>`__.

If you are not familiar with ADI IIO Application, please take a look at:
:dokuwiki:`IIO No-OS </resources/tools-software/no-os-software/iio>`

If you are not familiar with ADI IIO-Oscilloscope Client, please take a look
at:
:dokuwiki:`IIO Oscilloscope </resources/tools-software/linux-software/iio_oscilloscope>`

No-OS Supported Platforms
-------------------------

STM32
~~~~~

Used Hardware
^^^^^^^^^^^^^

* `NUCLEO-H563ZI <https://www.st.com/en/evaluation-tools/nucleo-h563zi.html>`_
* `EVAL-CN0368-SDPZ <https://www.analog.com/CN0368>`_

Connections
^^^^^^^^^^^

The EVAL-CN0368-SDPZ has an AD7866 that converts the SIN and COS outputs of an
ADA4571 on VA1 and VB1. It is connected to the Arduino header of the
NUCLEO-H563ZI with jumper wires on the J3 header. The board is powered from its
own DC jack (J4), and RANGE is tied to its 5 V supply, so the input range is
VREF +/- VREF. The SPI mode is 2 and the console is the ST-LINK virtual COM
port at 115200 baud.

==============  ==============  ============================================
NUCLEO pin      CN0368 pin      Description
==============  ==============  ============================================
D10             J3 /CS          Chip select
D12             J3 DOUT         SPI MISO, both results are read on this line
D13             J3 SCLK         SPI clock
3V3             J3 +3.3V        Logic level supply (VDRIVE)
GND             J3 DGND         Ground
D3              A0 test point   Optional, selects VA2 and VB2 when high
==============  ==============  ============================================

Without the A0 wire only VA1 and VB1 (channels 0 and 2) can be read. Wire the
A0 test point to D3 and enable ``CONFIG_AD7866_A0_WIRED`` to read all four
channels.

The SPI clock is 2 MHz. With jumper wires the reads were reliable up to about
8 MHz, the AD7866 allows up to 20 MHz.

Build Command
^^^^^^^^^^^^^

The STM32 platform uses the CMake/Ninja build system via the
``no_os_build.py`` helper script. Available variants: ``basic``,
``iio_example``. Available boards: ``nucleo-h563zi``.

For toolchain setup and prerequisites, see the
:doc:`STM32 CMake build guide </build_guides/build_stm32_cmake>`.

.. code-block:: bash

	# set the path to STM32CubeMX and STM32CubeIDE (only if they are not
	# in a default install location)
	export STM32CUBEMX=</path/to/stm32cubemx>
	export STM32CUBEIDE=</path/to/stm32cubeide>
	# Windows (PowerShell):
	#   $env:STM32CUBEMX = "C:\ST\STM32CubeMX"
	#   $env:STM32CUBEIDE = "C:\ST\STM32CubeIDE"

	cd no-OS

	# build the example on the NUCLEO-H563ZI board
	python tools/scripts/no_os_build.py build \
		--project ad7866 --variant basic --board nucleo-h563zi

	# build and flash (requires a connected debug probe)
	python tools/scripts/no_os_build.py build \
		--project ad7866 --variant basic --board nucleo-h563zi \
		--probe openocd --flash
