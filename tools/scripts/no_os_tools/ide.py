# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Analog Devices, Inc.
"""Open a built project in VS Code, the Vitis Unified IDE or RiscFree (``build --open``)."""

import json
import os
import shlex
import shutil
import subprocess
import sys
import tempfile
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


def find_riscfree_ide(build_dir):
    """Locate the RiscFree IDE launcher.

    The Nios V toolchain ships RiscFree as <install>/riscfree/RiscFree/RiscFree
    (an Eclipse launcher), which is normally NOT on PATH. Search, in order:
    PATH; the compiler recorded in the build cache (the IDE is a sibling of the
    toolchain under the same riscfree/ root); and common env hints. Returns the
    launcher path or None.
    """
    # 1. On PATH (either spelling).
    cand = shutil.which("riscfree") or shutil.which("RiscFree")
    if cand:
        return cand

    hints = []
    # 2. Derive from the configured compiler, e.g.
    #    <root>/riscfree/toolchain/riscv32-unknown-elf/bin/riscv32-unknown-elf-gcc
    #    -> <root>/riscfree/RiscFree/RiscFree
    cc = read_cmake_cache_value(build_dir, "CMAKE_C_COMPILER") if build_dir else None
    if cc:
        for parent in Path(cc).parents:
            if parent.name == "riscfree":
                hints.append(parent / "RiscFree" / "RiscFree")
                break
    # 3. Env installs: riscfree/ sits beside niosv/ and quartus/ in the release.
    for env in ("RISCFREE_HOME", "ALTERA_NIOSV_HOME", "QUARTUS_ROOTDIR"):
        v = os.environ.get(env)
        if not v:
            continue
        hints.append(Path(v) / "RiscFree" / "RiscFree")          # env points at riscfree/
        hints.append(Path(v).parent / "riscfree" / "RiscFree" / "RiscFree")  # sibling

    for h in hints:
        if h.exists():
            return str(h)
    return None


def riscfree_headless_import(ide, workspace, project_dir):
    """Import the project into `workspace` headlessly so the GUI opens populated.

    RiscFree does not ship the CDT headless-build application, but it does ship
    the EASE scripting app with a Jython engine, which can call the Eclipse
    resources API directly. We run a tiny Jython script that imports the existing
    project in-place (no copy) and exits the JVM. Returns True on success.
    """
    loc = str(project_dir)
    script = (
        "from org.eclipse.core.resources import ResourcesPlugin\n"
        "from org.eclipse.core.runtime import Path\n"
        "from java.lang import System\n"
        "loc = " + repr(loc) + "\n"
        "ws = ResourcesPlugin.getWorkspace()\n"
        "root = ws.getRoot()\n"
        "desc = ws.loadProjectDescription(Path(loc + '/.project'))\n"
        "desc.setLocation(Path(loc))\n"
        "project = root.getProject(desc.getName())\n"
        "if not project.exists():\n"
        "    project.create(desc, None)\n"
        "project.open(None)\n"
        "ws.save(True, None)\n"
        "System.exit(0)\n"
    )
    fd, path = tempfile.mkstemp(suffix=".py", prefix="riscfree_import_")
    with os.fdopen(fd, "w") as f:
        f.write(script)
    print("Importing project into the RiscFree workspace (headless)...")
    try:
        rc = subprocess.run(
            [ide, "-nosplash", "-data", str(workspace),
             "-application", "org.eclipse.ease.runScript",
             "-script", "file:" + path],
            check=False, timeout=600,
            stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL).returncode
        return rc == 0
    except (OSError, subprocess.TimeoutExpired) as e:
        _warn(f"--open: headless import skipped ({e}).")
        return False
    finally:
        try:
            os.remove(path)
        except OSError:
            pass


def open_riscfree_workspace(repo_root, build_dir, combo):
    """Open the generated RiscFree (Nios V) project in the RiscFree IDE.

    The RiscFree backend generates an Eclipse-CDT project under <repo>/.riscfree
    during configure (build + indexing only; no debug launch). To mirror the
    Vitis flow, the project is imported headlessly into a dedicated workspace
    (unless already present) so the IDE opens populated, then the GUI launches.
    If the launcher cannot be found, print manual guidance rather than failing.
    """
    project_dir = repo_root / ".riscfree"
    if not project_dir.exists():
        _warn(f"--open: RiscFree project not found at {project_dir} "
              "(it is generated during configure).")
        return False
    ide = find_riscfree_ide(build_dir)
    if not ide:
        _warn("--open: RiscFree launcher not found (looked on PATH, the build's "
              "compiler path, and $RISCFREE_HOME/$ALTERA_NIOSV_HOME/$QUARTUS_ROOTDIR).\n"
              "Launch it manually, then import the project:\n"
              "  RiscFree -> File -> Import -> Existing Projects into Workspace\n"
              f"  Select root directory: {project_dir}")
        return False
    workspace = build_dir / "riscfree_ws"
    # Import once: skip if this workspace already has a project registered.
    projects_meta = (workspace / ".metadata" / ".plugins"
                     / "org.eclipse.core.resources" / ".projects")
    already = projects_meta.is_dir() and any(projects_meta.iterdir())
    if not already:
        if not riscfree_headless_import(ide, workspace, project_dir):
            _warn("--open: auto-import did not complete; import manually once:\n"
                  "  File -> Import -> Existing Projects into Workspace\n"
                  f"  Select root directory: {project_dir}")
    print(f"Launching RiscFree ({ide}) on {workspace}")
    try:
        subprocess.Popen([ide, "-data", str(workspace)])
    except OSError as e:
        _warn(f"--open: failed to launch '{ide}': {e}")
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
    if len(combos) == 1 and combos[0]["platform"] == "altera":
        combo = combos[0]
        return open_riscfree_workspace(repo_root, combo_build_dir(base_build_dir, combo), combo)
    return open_vscode_workspace(repo_root)
