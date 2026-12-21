# no-OS tools

`no-os` is the command line tool for the no-OS repository. It lists and
builds project/variant/board combinations with CMake, flashes boards and
generates build files such as an SD-card `BOOT.BIN`.

The `tools/scripts/*.py` scripts (`no_os_build.py`, `build_projects.py`,
`config_ftd2xx.py`, ...) are older entry points to the same tool.

## Requirements

- Python 3.9 or later.
- CMake 3.27 or later, to build projects.
- The toolchain of your platform (for example Vitis for Xilinx, the MaximSDK
  for Maxim).

## Install

Run these commands from the root of your no-OS checkout.

### Linux

1. On Ubuntu/Debian, install the venv package. Without it, the next step
   creates a virtual environment with no `pip` in it.

   ```sh
   sudo apt install python3-venv
   ```

2. Create a virtual environment and check that it has `pip`:

   ```sh
   python3 -m venv --clear ~/.venvs/no-os
   ls ~/.venvs/no-os/bin/pip
   ```

   `--clear` replaces a broken environment from an earlier attempt. If
   `ls` prints `No such file or directory`, refer to
   [Troubleshooting](#troubleshooting).

3. Install the tool into the environment:

   ```sh
   ~/.venvs/no-os/bin/pip install -e tools/scripts
   ```

   `-e` links the tool to your checkout, so a `git pull` updates it.

4. Activate the environment. Do this in every new terminal:

   ```sh
   source ~/.venvs/no-os/bin/activate
   ```

   To skip this step, add the environment to your `PATH` once:

   ```sh
   echo 'export PATH="$HOME/.venvs/no-os/bin:$PATH"' >> ~/.bashrc
   source ~/.bashrc
   ```

5. Check the install:

   ```sh
   no-os --version
   ```

   The output is `no-os, version 1.0.0` or later.

### Windows

```bat
py -m venv %USERPROFILE%\venvs\no-os
%USERPROFILE%\venvs\no-os\Scripts\pip install -e tools\scripts
%USERPROFILE%\venvs\no-os\Scripts\activate
no-os --version
```

### Without installing the tool

Install the requirements, then call the script instead of `no-os`. It
takes the same commands and options:

```sh
python3 -m pip install --user -r tools/scripts/requirements.txt
python3 tools/scripts/no_os_build.py --help
```

### Optional extras

Some commands need more packages. Add them in brackets:

```sh
~/.venvs/no-os/bin/pip install -e "tools/scripts[jlink,plot]"
```

| Extra | Needed for |
|---|---|
| `kconfig` | `no-os gen config` |
| `jlink` | `no-os flash jlink` |
| `plot` | `no-os plot` |
| `ci` | `no-os ci` |
| `all` | All of the above. |
| `test` | Running the tests. |

## Use

Run `no-os` from anywhere inside your no-OS checkout.

1. List what you can build. Each row is one project, variant and board:

   ```sh
   no-os list --board max32690evkit
   no-os list --project ltc4284
   ```

2. Build one row:

   ```sh
   no-os build --project ltc4284 --variant basic --board max32690evkit
   ```

   The build goes to `build/<project>-<variant>-<board>/` at the repo root.

3. Optionally, build and flash in one step:

   ```sh
   no-os build --project ltc4284 --variant basic --board max32690evkit \
       --probe jlink --flash
   ```

Useful `build` options:

| Option | What it does |
|---|---|
| `--dry-run` | Prints the CMake commands without running them. |
| `--clean` | Deletes the build folder first. |
| `-j N` | Builds with N parallel jobs. |
| `--hardware FILE` | The `.xsa` file. Required for Xilinx builds. |
| `--build-dir PATH` | Puts the build folders somewhere else. |
| `--open` | Opens the IDE workspace after the build. |

Xilinx example:

```sh
no-os build --project PROJECT --variant VARIANT --board zed \
    --hardware system_top.xsa
```

### All commands

| Command | What it does |
|---|---|
| `no-os list` | Lists valid build combinations. |
| `no-os build` | Configures and builds combinations. |
| `no-os flash jlink` | Flashes a `.hex` or `.bin` over J-Link. |
| `no-os gen boot-bin` | Builds a Zynq/ZynqMP `BOOT.BIN`. Refer to `platform/xilinx/gen_boot_bin.md`. |
| `no-os gen config` | Generates the Kconfig files. CMake runs this for you. |
| `no-os ftd2xx install` | Installs the FTDI host libraries. |
| `no-os plot` | Plots captured samples into `capture.png`. |
| `no-os ci` | Runs the CI build matrix and the HDL download. |

Every command shows its options with `-h`, for example `no-os build -h`.

## Troubleshooting

| Problem | Fix |
|---|---|
| `~/.venvs/no-os/bin/pip: No such file or directory` | `python3-venv` is missing. Install it (step 1), then repeat step 2. Without sudo, use `python3 -m pip install --user virtualenv` and `python3 -m virtualenv --clear ~/.venvs/no-os` instead. |
| `no-os: command not found` | Activate the environment (step 4), or call `~/.venvs/no-os/bin/no-os`. |
| `error: externally-managed-environment` | `pip` won't change the system Python. Use the virtual environment. |
| `Could not find no-OS repo root` | Run `no-os` inside the checkout, or pass `--repo-root PATH`. |
| `the 'click' Python package is required` | You ran a `tools/scripts/*.py` script without the requirements. Refer to [Install](#install). |

## Run the tests

From `tools/scripts`, with the environment active:

```sh
pip install -e ".[test]"
python -m pytest
```

## Documentation

The full guide is the "Build Tools" section of the no-OS documentation:
<https://analogdevicesinc.github.io/no-OS/>. The source is in
`doc/sphinx/source/tools/` in the repository.
