***********
Build Tools
***********

no-OS ships its build and developer tooling as a Python package,
``no_os_tools``, under ``tools/scripts/``. It provides one command line tool,
``no-os``, that discovers and builds project/variant/board combinations,
runs the CI build matrix, installs host libraries, flashes targets and
generates build-time sources.

.. toctree::
   :maxdepth: 2

   install
   cli

Two ways to run it
==================

**Through the repository scripts.** Every historical entry point under
``tools/scripts/`` still works, with the same options, and needs nothing
installed beyond the Python requirements:

.. code-block:: bash

   $ python tools/scripts/no_os_build.py list --board max32690evkit
   $ python tools/scripts/no_os_build.py build --project iio_demo --board max32690evkit

**Through the** ``no-os`` **command.** Installing the package (see
:doc:`install`) puts a ``no-os`` command on your ``PATH`` that works from any
directory:

.. code-block:: bash

   $ no-os list --board max32690evkit
   $ no-os build --project iio_demo --board max32690evkit --probe jlink --flash

Both run the same code. ``no_os_build.py`` *is* ``no-os``: every ``no-os``
subcommand is also available as ``python tools/scripts/no_os_build.py
<subcommand>``.

Which checkout is used
======================

Commands that need the repository (``list``, ``build``, ``ftd2xx install``
without a directory) locate it in this order:

#. ``--repo-root PATH`` or the ``NO_OS_DIR`` environment variable;
#. for the ``tools/scripts/*.py`` scripts, the checkout the script lives in;
#. the checkout containing the current directory;
#. the checkout the package was installed from (editable installs).

Script to command map
=====================

.. list-table::
   :header-rows: 1
   :widths: 45 55

   * - Script (still supported)
     - Command
   * - ``tools/scripts/no_os_build.py list|build``
     - ``no-os list``, ``no-os build``
   * - ``tools/scripts/build_projects.py``
     - ``no-os ci build`` (accepts the old ``-export_dir`` style options)
   * - ``tools/scripts/download_files.py``
     - ``no-os ci download-hw``
   * - ``tools/scripts/config_ftd2xx.py``
     - ``no-os ftd2xx install``
   * - ``tools/scripts/jlink.py``
     - ``no-os flash jlink``
   * - ``tools/scripts/generate_config.py``
     - ``no-os gen config`` (run by CMake at configure time)
   * - ``tools/scripts/platform/stm32/exti_script.py``
     - ``no-os gen stm32-exti`` (run by the STM32 CMake flow)
   * - ``tools/scripts/platform/xilinx/generate_vitis_launch.py``
     - ``no-os gen vitis-launch`` (run by the Vitis IDE backend)
   * - ``tools/scripts/platform/xilinx/plot.py``
     - ``no-os plot``

``tools/scripts/platform/xilinx/util.py`` is not part of the package: it runs
inside the Python interpreter bundled with Vitis (``vitis -s``).

Using the package from Python
=============================

The modules are importable and raise exceptions instead of exiting, which
makes them usable from other tooling and tests:

.. code-block:: python

   from no_os_tools.repo import find_repo_root
   from no_os_tools.discovery import (load_presets, discover_all_combinations,
                                      filter_combinations)

   root = find_repo_root()
   combos = discover_all_combinations(root, load_presets(root))
   for c in filter_combinations(combos, board="max32690evkit"):
       print(c["project"], c["variant"], c["platform"])

Errors derive from ``no_os_tools.errors.NoOsError``; the CLI prints them as
``Error: <message>`` and exits with status 1 (status 2 for usage errors).

Developing the tools
====================

The tests live in ``tools/scripts/tests`` and run with pytest. They use a
synthetic repository, so no toolchains or boards are needed:

.. code-block:: bash

   $ cd tools/scripts
   $ python -m pip install -e ".[test]"
   $ python -m pytest

CI runs them on Linux and Windows for the oldest and newest supported Python
versions (``.github/workflows/tools-python.yaml``).
