# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Analog Devices, Inc.
"""Open a built project in VS Code or the Vitis Unified IDE (``build --open``)."""

import json
import os
import shlex
import shutil
import subprocess
import sys
from pathlib import Path

from .cmake import harvest_compile_manifest, read_cmake_cache_value


def _warn(msg):
    print(msg, file=sys.stderr)


def open_vscode_workspace(repo_root):
    """Open the generated VS Code workspace, if present and an editor is found.

    The workspace is generated at the repo root by the IDE backend during
    configure. VS Code does not reliably prompt to open it, so --open launches
    it explicitly.
    """
    workspace = Path(repo_root) / "no-os.code-workspace"
    if not workspace.exists():
        _warn(f"--open: workspace not found at {workspace} "
              "(it is generated during configure).")
        return False
    editor = shutil.which("code") or shutil.which("codium")
    if not editor:
        _warn(f"--open: 'code' not found on PATH. Open it manually:\n"
              f"  code {workspace}")
        return False
    print(f"Opening VS Code workspace: {workspace}")
    try:
        subprocess.run([editor, str(workspace)], check=True)
    except subprocess.CalledProcessError as e:
        _warn(f"--open: failed to launch '{editor}': {e}")
        return False
    return True


def vitis_ide_env(xsa_work):
    """Return the environment for launching the Vitis IDE.

    The IDE needs a clangd language server for code navigation. Full Vitis
    installs bundle one; the embedded-only install does not, and the IDE then
    starts whatever ``clangd`` is on PATH -- the host's clangd, which cannot
    run inside the IDE's environment (Vitis puts its own older libstdc++ on
    LD_LIBRARY_PATH). In that case, make the IDE find a wrapper first that
    drops LD_LIBRARY_PATH before running the host clangd.
    """
    env = os.environ.copy()
    if os.name == "nt":
        return env
    vitis_root = Path(env.get("XILINX_VITIS", ""))
    if list(vitis_root.glob("lnx64/tools/clang*/bin/clangd")):
        return env
    host_clangd = shutil.which("clangd")
    if not host_clangd:
        _warn("--open: this Vitis install has no clangd and none was found on "
              "PATH; code navigation (Go to Definition) will not work in the "
              "IDE. Install clangd from your distribution to enable it.")
        return env
    wrapper_dir = Path(xsa_work) / "ide" / "tools"
    wrapper_dir.mkdir(parents=True, exist_ok=True)
    wrapper = wrapper_dir / "clangd"
    # The IDE always passes --directory-map-file <file>, an option that only
    # the clangd bundled with Vitis understands; the host clangd exits on it.
    wrapper.write_text(
        "#!/bin/sh\n"
        "unset LD_LIBRARY_PATH\n"
        "skip=0\n"
        "for arg in \"$@\"; do\n"
        "\tshift\n"
        "\tif [ \"$skip\" = 1 ]; then skip=0; continue; fi\n"
        "\tcase \"$arg\" in\n"
        "\t--directory-map-file) skip=1; continue ;;\n"
        "\t--directory-map-file=*) continue ;;\n"
        "\tesac\n"
        "\tset -- \"$@\" \"$arg\"\n"
        "done\n"
        f"exec {shlex.quote(host_clangd)} \"$@\"\n")
    wrapper.chmod(0o755)
    # The Vitis launcher rebuilds PATH and ends up with /bin ahead of whatever
    # the caller had put first, so prepending to PATH is not enough. It
    # prepends VITIS_IDE_USER_TOOLCHAIN last, which keeps the wrapper in front.
    user_toolchain = env.get("VITIS_IDE_USER_TOOLCHAIN")
    env["VITIS_IDE_USER_TOOLCHAIN"] = (
        f"{wrapper_dir}{os.pathsep}{user_toolchain}" if user_toolchain
        else str(wrapper_dir))
    return env


def open_vitis_workspace(repo_root, build_dir, combo):
    """Populate and open a Vitis Unified IDE workspace for a Xilinx project.

    Materializes an openable workspace under
    ``<build>/projects/<project>/xsa_work/ide/workspace`` containing the hw0
    platform (BSP) and an 'app' component whose sources are the no-OS files
    CMake actually compiled, referenced in place with the include paths and
    -D defines harvested from compile_commands.json. CMake still owns the
    flashed ELF; Vitis gets a browsable/buildable view of the same sources.
    Then launches ``vitis -w <workspace>``.
    """
    repo_root = Path(repo_root)
    build_dir = Path(build_dir)
    proj_bin = build_dir / "projects" / combo["project"]
    xsa_work = proj_bin / "xsa_work"
    workspace = xsa_work / "ide" / "workspace"
    if not xsa_work.exists():
        _warn(f"--open: BSP work dir not found at {xsa_work} "
              "(build the project first).")
        return False
    vitis = shutil.which("vitis")
    if not vitis:
        _warn("--open: 'vitis' not found on PATH. Source settings64.sh from "
              "your Vitis install, then re-run --open.")
        return False

    manifest = harvest_compile_manifest(build_dir)
    if manifest is None:
        _warn(f"--open: compile_commands.json not found in {build_dir} "
              "(configure/build the project first).")
        return False
    # The BSP CPU/arch is resolved by the toolchain and cached; pass it
    # through so util.py need not depend on a freshly staged arch.txt.
    arch = read_cmake_cache_value(build_dir, "XILINX_ARCH")
    if arch:
        manifest["arch"] = arch
    # util.py creates symlinks preserving the directory structure.
    manifest["repo_root"] = str(repo_root)
    manifest_path = xsa_work / "ide_manifest.json"
    manifest_path.parent.mkdir(parents=True, exist_ok=True)
    with open(manifest_path, "w") as f:
        json.dump(manifest, f, indent="\t")

    # xsa_work holds a copy of the .xsa and arch.txt (staged by
    # config_xilinx_sdk); util.py reads both from hw_path.
    xsa_files = list(xsa_work.glob("*.xsa"))
    if not xsa_files:
        _warn(f"--open: no .xsa found in {xsa_work}.")
        return False
    # util.py runs inside Vitis' own Python (vitis -s), so it stays a
    # standalone script in the source tree rather than part of this package.
    util_py = repo_root / "tools" / "scripts" / "platform" / "xilinx" / "util.py"

    print(f"Populating Vitis workspace ({len(manifest['sources'])} sources)...")
    try:
        subprocess.run(
            [vitis, "-s", str(util_py), "create_ide_workspace",
             str(xsa_work), str(xsa_work), xsa_files[0].name,
             str(manifest_path)],
            check=True, cwd=str(repo_root))
    except subprocess.CalledProcessError as e:
        _warn(f"--open: failed to populate Vitis workspace: {e}")
        return False

    print(f"Opening Vitis IDE workspace: {workspace}")
    try:
        subprocess.run([vitis, "-w", str(workspace)], check=True,
                       env=vitis_ide_env(xsa_work))
    except subprocess.CalledProcessError as e:
        _warn(f"--open: failed to launch 'vitis': {e}")
        return False
    return True


def open_ide(repo_root, base_build_dir, combos):
    """Handle ``build --open`` after a successful build.

    --open targets a single project's IDE. When the filter matched exactly
    one combination, open that; otherwise fall back to the repo-root VS Code
    workspace (the multi-project view).
    """
    from .cmake import combo_build_dir

    if len(combos) == 1 and combos[0]["platform"] == "xilinx":
        combo = combos[0]
        return open_vitis_workspace(repo_root, combo_build_dir(base_build_dir, combo), combo)
    return open_vscode_workspace(repo_root)
