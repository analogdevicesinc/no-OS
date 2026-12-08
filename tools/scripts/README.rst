no-OS tools
===========

``no_os_tools`` is the Python package behind the ``no-os`` command line tool
and the legacy ``tools/scripts/*.py`` entry points (``no_os_build.py``,
``build_projects.py``, ``config_ftd2xx.py``, ...), which are thin wrappers
around it.

Quick start::

    python3 -m venv ~/.venvs/no-os
    ~/.venvs/no-os/bin/pip install -e tools/scripts
    ~/.venvs/no-os/bin/no-os list --board max32690evkit

    # or, without installing anything but the requirements:
    python tools/scripts/no_os_build.py list --board max32690evkit

Run the tests from this directory::

    pip install -e '.[test]'
    python -m pytest

Full documentation: ``doc/sphinx/source/tools/`` (published under
"Tools" in the no-OS documentation).
