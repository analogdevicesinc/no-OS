****************************
Debugging with the Vitis IDE
****************************

This guide shows how to open a no-OS Xilinx project in the Vitis Unified IDE
and debug it on the board. It continues from the
:doc:`Xilinx build guide <build_xilinx_cmake>`, which covers the toolchain
setup and building a project.

.. note::
   no-OS projects are built with CMake. The ``make``, ``make sdkopen`` and
   ``make DEBUG=1`` commands of the former Make-based flow no longer exist;
   use the commands below instead.

Prerequisites
=============

- Vitis 2025.1 or newer. The flow drives Vitis through its Python API and
  uses the Unified IDE; it has been tested with Vitis 2025.1 and 2026.1.
- The host libraries Vitis needs, see
  :ref:`Host libraries <xilinx-host-libraries>`.
- The hardware design file (``.xsa``) of the board.
- JTAG and UART cables connected, and the board powered on. On WSL the USB
  devices must first be attached to WSL, see :doc:`build_wsl`.

Step 1: Build the project and open the IDE
==========================================

Source the Vitis environment, then build with ``--open``:

.. code-block:: bash

   $ source /path/to/xilinx/2026.1/Vitis/settings64.sh
   $ cd /path/to/no-OS
   $ python tools/scripts/no_os_build.py build \
         --project <project> --variant <variant> --board <board> \
         --hardware path/to/system_top.xsa --open

For example, for the ``iio_demo`` project on a ZedBoard:

.. code-block:: bash

   $ python tools/scripts/no_os_build.py build \
         --project iio_demo --variant iio --board zed \
         --hardware path/to/system_top.xsa --open

After the regular build, ``--open``:

- creates a Vitis workspace under
  ``<build dir>/projects/<project>/xsa_work/ide/workspace``, where
  ``<build dir>`` is ``build/<project>-<variant>-<board>`` unless
  ``--build-dir`` is given;
- adds a platform component (``hw0``) generated from the ``.xsa``;
- adds an application component (``app``) that refers to the no-OS sources of
  the project, with the same include paths and definitions as the CMake build;
- starts the Vitis IDE on that workspace.

The first run takes a minute or more, because the platform is generated.
Later runs reuse it.

Step 2: Build the application in the IDE
========================================

In the **FLOW** panel, make sure the ``app`` component is selected, then click
**Build**.

The IDE builds its own ELF (``app.elf``) from the same sources, without
optimization (``-O0``) and with full debug information (``-g3``), so stepping
follows the source line by line. The ELF produced by the CMake build is not
affected; it is the one the ``flash`` target downloads.

Step 3: Start debugging
=======================

In the **FLOW** panel, click **Debug**.

The IDE connects to the board over JTAG, programs the FPGA, initializes the
processor, downloads ``app.elf`` and stops at ``main()``. From there:

- set breakpoints by clicking in the left margin of a source file;
- step through the code, resume, and pause;
- inspect variables, registers, the call stack and memory.

The source files shown in the IDE are the files of the no-OS repository, not
copies. Changes made in the IDE editor are changes to the repository.

.. warning::
   Start the session from **FLOW** → **Debug**. The **Start Debugging (F5)**
   button of the Debug side panel does not set up the target and fails with
   "Could not connect to the host". This also applies to the
   ``<project>_app_hw_1`` entry listed there.

Daily workflow
==============

.. code-block:: bash

   # 1. Edit the code, in the IDE or in any editor.

   # 2. In the IDE: FLOW -> Build, then FLOW -> Debug.

Run the ``--open`` command again after adding or removing source files, or
after changing the project configuration, so the ``app`` component is
regenerated with the new file list and definitions. Close the IDE first.

Troubleshooting
===============

The Clang Language Server crashed
---------------------------------

Code navigation (Go to Definition, error markers) relies on the clangd
language server. A full Vitis install bundles it; the embedded-only install
does not. In that case install ``clangd`` from your distribution and start the
IDE through ``no_os_build.py --open``, which makes the IDE use it. Building
and debugging work without it.

"Could not find ARM device on the board"
----------------------------------------

The JTAG cable is not visible to Vitis. Check that the board is powered and
the cable connected. On WSL, USB devices are detached whenever the board is
power-cycled or the cable replugged; attach them again as described in
:doc:`build_wsl`.

"Segmentation fault" when the debug session starts (WSL2, Vitis 2025.1)
-----------------------------------------------------------------------

On WSL2, the ``xsdb`` launcher of Vitis 2025.1 can crash because of the
``rlwrap`` program it starts. Replace it once per machine with the wrapper
shipped in no-OS:

.. code-block:: bash

   $ cd /path/to/no-OS
   $ sudo tools/scripts/platform/xilinx/install_xsdb_wsl2_fix.sh \
         /path/to/xilinx/2025.1/Vitis/bin

The script keeps a copy of the original as ``xsdb.original``. This was not
needed with Vitis 2026.1.

Variables show "N/A" on Versal (Vitis 2025.1)
---------------------------------------------

When debugging a Versal (Cortex-A72) target with Vitis 2025.1, the Variables
view may show "N/A" instead of values. Breakpoints and stepping work
normally. Zynq-7000 and ZynqMP targets are not affected.
