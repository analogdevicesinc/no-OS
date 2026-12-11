Hello World no-OS Example Project
===================================

.. no-os-doxygen::

.. contents:: Table of Contents
    :depth: 3

Overview
--------

This is the simplest possible no-OS project: it initializes the board's UART
peripheral and prints a "Hello World" counter message over the serial port once
per second. It also echoes back the characters typed in the serial terminal
and, on the boards that have a user LED wired to the Processing System, blinks
that LED. It is intended as a **quick-start template** for engineers who are
new to no-OS and want to understand how to build, flash, and run a bare-metal
embedded application on a Xilinx board.

What it demonstrates:

- The no-OS peripheral descriptor pattern (``no_os_uart_init`` / ``no_os_uart_remove``)
- The no-OS logging macros (``pr_info``, ``pr_err``, ...)
- Reading from the UART without blocking the main loop
  (``no_os_uart_read_nonblocking``)
- Driving an output pin (``no_os_gpio_get``, ``no_os_gpio_direction_output``,
  ``no_os_gpio_set_value``)
- The no-OS delay API (``no_os_mdelay``)
- Proper error handling (checking return values, cleanup on failure)

No-OS Supported Examples
-------------------------

This project is organized around the no-OS variant based build flow.
Selecting a variant at build time (``--variant <name>``) chooses which
application is compiled. The platform ``main()`` is a thin dispatcher that
calls ``example_main()``, provided by the selected example.
Platform-specific init parameters are in
`src/platform <https://github.com/analogdevicesinc/no-OS/tree/main/projects/hello_world/src/platform>`__.

Basic Example
~~~~~~~~~~~~~

Initializes the board's UART peripheral and prints a "Hello World" counter
message over the serial port once per second. Every character received on the
serial port is echoed back, which confirms that both directions of the UART
work. On the ZCU102 the PS_LED1 LED (DS50) is toggled with every message. No
external hardware is required beyond the board itself.

This example is built by selecting the ``basic`` variant (see the Build Command
section below).

No-OS Supported Platforms
--------------------------

Xilinx
~~~~~~

Used Hardware
^^^^^^^^^^^^^

* Any Xilinx FPGA carrier board that exposes a PS UART (ZedBoard, ZC706,
  ZCU102, Cora Z7, and others). No eval board is required.

Connections
^^^^^^^^^^^

No external hardware connections are required beyond the carrier board's USB
cable. The application uses only the ARM Processing System (PS), its
built-in UART and, for the LED, its GPIO controller — no custom PL logic is
needed. Any XSA that targets your
board will work, even one borrowed from a different no-OS or HDL project.

The UART console appears on the board's USB-UART adapter at **115200 baud,
8N1, no flow control**:

- **Linux**: ``/dev/ttyUSB0`` (ZedBoard/Cora Z7) or the first of the four
  ``/dev/ttyUSB*`` ports of the ZCU102 USB-UART bridge
- **Windows**: a COM port listed in Device Manager under *Ports (COM & LPT)*
- **macOS**: ``/dev/tty.usbserial-*``

On the ZCU102 the serial console and the JTAG interface use two separate
micro-USB connectors: J83 (USB-UART) and J2 (USB-JTAG). Connect both. To load
the application over JTAG, set the boot mode switch SW6 to JTAG (all four
positions ON).

Build Command
^^^^^^^^^^^^^

The Xilinx platform uses the CMake/Ninja build system via the
``no_os_build.py`` helper script. Available variants: ``basic``.
Available boards: ``zed``, ``zc706``, ``zcu102``, ``vcu118``, ``kcu105``,
``vpk180``.

For toolchain setup and prerequisites, see the
:doc:`Xilinx CMake build guide </build_guides/build_xilinx_cmake>`.

.. code-block:: bash

   # source the Vitis environment (adjust path to your Vitis install)
   source /path/to/Vitis/2025.1/settings64.sh
   # PowerShell (Windows) equivalent:
   #   & "<path\to\Vitis\2025.1\settings64.bat"

   cd no-OS

   # build the basic example on the ZedBoard (requires a .xsa hardware file)
   python tools/scripts/no_os_build.py build \
      --project hello_world --variant basic --board zed \
      --hardware /path/to/system_top.xsa

   # build the basic example on the ZCU102
   python tools/scripts/no_os_build.py build \
      --project hello_world --variant basic --board zcu102 \
      --hardware /path/to/system_top.xsa

   # build for the VPK180 Cortex-R5 (RPU) instead of the default
   # Cortex-A72 (on ZynqMP the option builds for the R5 but cannot flash it yet)
   python tools/scripts/no_os_build.py build \
      --project hello_world --variant basic --board vpk180 \
      --hardware /path/to/system_top.xsa \
      --target-cpu cortexr5

   # build and flash (requires a connected debug probe)
   python tools/scripts/no_os_build.py build \
      --project hello_world --variant basic --board zed \
      --hardware /path/to/system_top.xsa \
      --probe openocd --flash

Where to get an XSA
^^^^^^^^^^^^^^^^^^^

**Option 1 — Reuse an existing XSA (easiest).**

If you already have an XSA from any other no-OS or Vivado project that targets
your board, pass it directly with ``--hardware``::

   python tools/scripts/no_os_build.py build \
      --project hello_world --variant basic --board zed \
      --hardware /path/to/existing/system_top.xsa

**Option 2 — Build an XSA from the ADI HDL repository.**

The `ADI HDL repository <https://github.com/analogdevicesinc/hdl>`__ contains
reference designs for many boards. Follow the
`ADI HDL build guide <https://developer.analog.com/docs/hdl/user_guide/build_hdl.html>`__
to generate a ``system_top.xsa`` for your board.

Altera / Nios V
~~~~~~~~~~~~~~~

Used Hardware
^^^^^^^^^^^^^

* An Altera/Intel FPGA board built around a Nios V soft CPU, programmed with
  a hardware design that includes a JTAG UART (Intel Quartus/Platform
  Designer reference design with ``hw/`` and ``sw/`` directories).

Connections
^^^^^^^^^^^

No external hardware connections are required. Console output goes over the
board's JTAG UART, accessed through the Nios V BSP's own HAL stdio
implementation rather than a dedicated no-OS UART driver — connect over the
Quartus/Nios V tools' JTAG terminal (e.g. ``nios2-terminal`` /
``niosv-terminal``), not a plain serial port.

Build Command
^^^^^^^^^^^^^

The Altera platform uses the CMake/Ninja build system via the
``no_os_build.py`` helper script. Available variant/board: ``altera``.

For toolchain setup, BSP resolution and prerequisites, see the
:doc:`Altera / Nios V CMake build guide </build_guides/build_altera_cmake>`.

.. code-block:: bash

   cd no-OS

   # point at your local Nios V hardware reference design (hw/, sw/)
   export ALTERA_NIOSV_REPO_DIR=/path/to/nios_v_reference_design
   # full paths to the Nios V GCC cross compiler (C, C++ and ASM are all required)
   export CMAKE_C_COMPILER=/path/to/riscv32-unknown-elf-gcc
   export CMAKE_CXX_COMPILER=/path/to/riscv32-unknown-elf-g++
   export CMAKE_ASM_COMPILER=/path/to/riscv32-unknown-elf-gcc

   # build
   python tools/scripts/no_os_build.py build \
      --project hello_world --variant altera --board altera

   # flash (requires niosv-download from the Nios V tools)
   cmake --build build/hello_world-altera-altera --target flash

Expected Output
---------------

After programming the board and opening a serial terminal at 115200 baud, you
should see:

.. code-block:: text

   *** no-OS Hello World ***

   Blinking the LED on GPIO 23
   Press any key to have it echoed back

   Hello World #1
   Hello World #2
   You pressed: 'a' (0x61)
   Hello World #3
   ...

A new line is printed every second. The ``Blinking the LED`` line is only
printed on the boards that have a user LED (the ZCU102), and a ``You pressed``
line is printed for every key typed in the terminal. If nothing appears, check that you are
connected to the correct serial device and that the baud rate is exactly 115200.
