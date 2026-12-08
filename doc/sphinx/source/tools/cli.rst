*************
CLI Reference
*************

This reference is generated from the command definitions, so it always
matches the installed version. Run ``no-os <command> --help`` (or
``python tools/scripts/no_os_build.py <command> --help``) for the same text
in the terminal.

.. click:: no_os_tools.cli:cli
   :prog: no-os
   :nested: full

Legacy script options
=====================

The ``tools/scripts`` scripts accept the option spellings they always did, in
addition to the documented ones:

* ``build_projects.py`` (``no-os ci build``) accepts single-dash long options:
  ``-export_dir``, ``-log_dir``, ``-builds_dir``, ``-project``, ``-platform``,
  ``-build_name``, ``-hardware``, ``-hdl_branch`` (also as ``-project=NAME``).
* ``generate_config.py`` (``no-os gen config``) accepts ``--root_dir`` and
  ``--build_dir``, and several values after one ``--defconfig``.
* ``download_files.py`` (``no-os ci download-hw``) takes its four positional
  arguments, with the blacklist as a Python list literal.
* ``plot.py`` (``no-os plot``) takes ``<num_channels> [num_samples]``.
