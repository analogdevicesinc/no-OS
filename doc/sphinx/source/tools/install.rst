*******
Install
*******

The tools need **Python 3.9 or newer** and the packages listed in
``tools/scripts/requirements.txt``: ``click`` for the command line,
``kconfiglib`` for configuration and ``pylink-square`` for J-Link flashing.

.. contents::
   :local:
   :depth: 1

What CMake installs for you
===========================

The first CMake configure creates a private virtual environment,
``.no_os_venv``, at the root of the checkout and installs
``tools/scripts/requirements.txt`` into it. CMake runs the helper scripts
(config generation, flashing, STM32 and Vitis generators) with that
interpreter.

The installed requirements are recorded by hash in
``.no_os_venv/.requirements.sha256``. When ``requirements.txt`` changes (for
example after a ``git pull``), the next configure re-runs ``pip install``
once. That needs network access; offline machines can pre-install the
requirements into ``.no_os_venv`` by hand.

You still need ``click`` in the Python you use to *start* a build, for
example ``python tools/scripts/no_os_build.py``. Pick one of the options
below.

Option 1: virtual environment (recommended)
===========================================

Works on every OS and avoids touching the system Python.

.. code-block:: bash

   # Linux / macOS
   $ python3 -m venv ~/.venvs/no-os
   $ ~/.venvs/no-os/bin/pip install -e tools/scripts
   $ source ~/.venvs/no-os/bin/activate
   (no-os) $ no-os list --board max32690evkit

.. code-block:: bat

   :: Windows
   > py -m venv %USERPROFILE%\venvs\no-os
   > %USERPROFILE%\venvs\no-os\Scripts\pip install -e tools\scripts
   > %USERPROFILE%\venvs\no-os\Scripts\activate
   (no-os) > no-os list --board max32690evkit

``-e`` (editable) keeps the command in sync with the checkout, so a
``git pull`` updates it without reinstalling. Inside the activated
environment, ``python tools/scripts/no_os_build.py ...`` works too.

Option 2: pipx
==============

`pipx <https://pipx.pypa.io/>`_ installs the ``no-os`` command into its own
environment and puts it on your ``PATH``:

.. code-block:: bash

   $ pipx install -e tools/scripts
   $ no-os --version

Option 3: system packages (Debian/Ubuntu)
=========================================

Recent distributions mark the system Python as *externally managed*
(PEP 668), so ``pip install`` into it fails. Install the distribution
package instead:

.. code-block:: bash

   $ sudo apt install python3-click
   $ python3 tools/scripts/no_os_build.py list

Option 4: a Python you manage yourself
======================================

With a Python from python.org, conda, pyenv or uv, install the
requirements directly:

.. code-block:: bash

   $ python -m pip install -r tools/scripts/requirements.txt

Optional extras
===============

The package declares optional dependency groups for the commands that need
more than ``click``:

.. list-table::
   :header-rows: 1
   :widths: 20 40 40

   * - Extra
     - Installs
     - Needed for
   * - ``kconfig``
     - ``kconfiglib``
     - ``no-os gen config``
   * - ``jlink``
     - ``pylink-square``
     - ``no-os flash jlink``
   * - ``plot``
     - ``matplotlib``
     - ``no-os plot``
   * - ``ci``
     - ``requests``
     - ``no-os ci`` (with the Cloudsmith helper)
   * - ``all``
     - all of the above
     -
   * - ``test``
     - ``pytest``, ``kconfiglib``
     - running the test suite

.. code-block:: bash

   $ pip install -e "tools/scripts[jlink,plot]"

A command whose optional dependency is missing stops with an
``Error: the '<module>' module is required ...`` message that names the
package to install.

Troubleshooting
===============

``the 'click' Python package is required but is not installed``
---------------------------------------------------------------

The interpreter running ``tools/scripts/*.py`` does not have ``click``. Use
one of the options above. The message lists the matching commands for your
checkout.

``error: externally-managed-environment``
-----------------------------------------

``pip`` refuses to modify a distribution-managed Python. Use a virtual
environment (option 1), pipx (option 2) or ``apt`` (option 3). Avoid
``--break-system-packages``.

``Could not find no-OS repo root``
----------------------------------

``no-os`` was run outside a checkout. ``cd`` into the checkout, pass
``--repo-root /path/to/no-OS`` or set ``NO_OS_DIR``.

Configure fails while "installing Python dependencies"
------------------------------------------------------

The ``.no_os_venv`` re-sync could not reach the package index. Check the
network or proxy settings. To start over, delete ``.no_os_venv`` and
configure again.
