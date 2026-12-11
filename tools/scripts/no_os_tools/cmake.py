# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Analog Devices, Inc.
"""Run CMake configure/build/flash steps for one build combination."""

import functools
import itertools
import json
import os
import shlex
import shutil
import subprocess
import sys
import threading
import time
from pathlib import Path


@functools.lru_cache(maxsize=None)
def resolve_cmake():
    """Return the first cmake on PATH that is not the Vitis-bundled one.

    Sourcing settings64.sh prepends Vitis's ancient bundled cmake, which is
    linked against libs absent on modern distros and fails to run. Fall back
    to ``'cmake'`` if no other candidate exists. Resolved lazily (and cached)
    so importing this module never depends on cmake being installed.
    """
    for directory in os.environ.get("PATH", "").split(os.pathsep):
        if not directory:
            continue
        candidate = os.path.join(directory, "cmake")
        if not (os.path.isfile(candidate) and os.access(candidate, os.X_OK)):
            continue
        parts = Path(candidate).resolve().parts
        # Vitis bundles cmake at <root>/tps/lnx64/cmake-<ver>/bin/cmake.
        if "tps" in parts and any(p.startswith("cmake-") for p in parts):
            continue
        return candidate
    return "cmake"


def __getattr__(name):
    # ``CMAKE`` used to be a module-level constant computed at import time.
    if name == "CMAKE":
        return resolve_cmake()
    raise AttributeError(f"module {__name__!r} has no attribute {name!r}")


def combo_build_dir(build_dir_base, combo):
    """Return the build directory path for a given combination."""
    name = f"{combo['project']}-{combo['variant']}-{combo['board']}"
    if combo.get("target_cpu"):
        name += f"-{combo['target_cpu']}"
    return Path(build_dir_base) / name


def combo_label(combo):
    return f"{combo['project']}/{combo['variant']} for {combo['board']}"


def quote_cmd(cmd):
    """Render a command list as a copy-pasteable string.

    Tokens containing spaces or shell/backslash characters are wrapped in
    double quotes so the printed command works when pasted into a shell on
    both POSIX and Windows (where build paths routinely contain spaces and
    backslashes, e.g. C:\\Users\\John Doe\\no-os).
    """
    parts = []
    for token in cmd:
        if token and not any(ch in token for ch in ' \t"\\'):
            parts.append(token)
        else:
            parts.append('"' + token.replace('"', '\\"') + '"')
    return " ".join(parts)


def echo_cmd(cmd):
    """Echo a command to stdout before it is executed."""
    print(f"  $ {quote_cmd(cmd)}", flush=True)


def first_cmake_error(stderr):
    """Return the first error CMake reported, or the tail of stderr if none.

    A failed configure usually prints one meaningful error followed by
    consequences of it (e.g. a toolchain file that aborts leaves every
    CMAKE_<LANG>_COMPILER unset), so the tail of stderr is the wrong part to
    show. The block ends at the next CMake message or at the call stack.
    """
    stderr = stderr or ""
    lines = stderr.splitlines()
    for i, line in enumerate(lines):
        if not line.startswith("CMake Error"):
            continue
        block = [line]
        for follow in lines[i + 1:]:
            if follow.startswith(("CMake Error", "CMake Warning",
                                  "Call Stack", "-- ")):
                break
            block.append(follow)
        while block and not block[-1].strip():
            block.pop()
        return "\n".join(block)
    return stderr[-500:]


def append_log(log_path, section, result):
    """Append a labelled section of captured output to the build log."""
    log_path = Path(log_path)
    log_path.parent.mkdir(parents=True, exist_ok=True)
    with open(log_path, "a") as f:
        f.write(f"=== {section} ===\n")
        if result.stdout:
            f.write(result.stdout)
        if result.stderr:
            f.write(result.stderr)
        f.write("\n")


def read_cmake_cache_value(build_dir, key):
    """Return the value of a CMakeCache.txt entry (KEY:TYPE=VALUE), or None."""
    cache = Path(build_dir) / "CMakeCache.txt"
    if not cache.exists():
        return None
    prefix = f"{key}:"
    with open(cache) as f:
        for line in f:
            if line.startswith(prefix) and "=" in line:
                return line.split("=", 1)[1].strip()
    return None


def harvest_compile_manifest(build_dir):
    """Extract the source/include/define set from compile_commands.json.

    CMake writes compile_commands.json (CMAKE_EXPORT_COMPILE_COMMANDS) at the
    build-dir root with one entry per compiled translation unit: the ground
    truth for what the no-OS ELF is built from. The -I/-D/-include flags are
    parsed out of each command so an IDE can index headers and macros exactly
    as ninja did.

    Returns ``{"sources", "includes", "defines", "force_includes"}`` lists
    (duplicates removed, insertion order kept), or None if the compile
    database is missing.
    """
    cc = Path(build_dir) / "compile_commands.json"
    if not cc.exists():
        return None
    with open(cc) as f:
        entries = json.load(f)

    sources, includes, defines, force_includes = [], [], [], []
    seen_src, seen_inc, seen_def, seen_finc = set(), set(), set(), set()
    for e in entries:
        src = e.get("file")
        if src and src not in seen_src:
            seen_src.add(src)
            sources.append(src)
        tokens = shlex.split(e.get("command", ""))
        i = 0
        while i < len(tokens):
            tok = tokens[i]
            if tok.startswith("-I"):
                val = tok[2:] or (tokens[i + 1] if tok == "-I" and i + 1 < len(tokens) else "")
                if tok == "-I":
                    i += 1
                if val and val not in seen_inc:
                    seen_inc.add(val)
                    includes.append(val)
            elif tok.startswith("-D"):
                val = tok[2:] or (tokens[i + 1] if tok == "-D" and i + 1 < len(tokens) else "")
                if tok == "-D":
                    i += 1
                if val and val not in seen_def:
                    seen_def.add(val)
                    defines.append(val)
            elif tok == "-include":
                i += 1
                if i < len(tokens):
                    val = tokens[i]
                    if val and val not in seen_finc:
                        seen_finc.add(val)
                        force_includes.append(val)
            i += 1
    return {"sources": sources, "includes": includes, "defines": defines,
            "force_includes": force_includes}


class Spinner:
    """Braille spinner shown only when stdout is a tty."""

    FRAMES = "⠋⠙⠹⠸⠼⠴⠦⠧⠇⠏"

    def __init__(self, label, tty=None):
        self._label = label
        self._tty = sys.stdout.isatty() if tty is None else tty
        self._stop = threading.Event()
        self._thread = threading.Thread(target=self._spin, daemon=True)

    def __enter__(self):
        if self._tty:
            self._thread.start()
        else:
            print(f"{self._label}...", flush=True)
        return self

    def __exit__(self, *_):
        self._stop.set()
        if self._tty and self._thread.is_alive():
            self._thread.join()

    def _spin(self):
        for frame in itertools.cycle(self.FRAMES):
            if self._stop.is_set():
                break
            print(f"\r{frame} {self._label}...", end="", flush=True)
            time.sleep(0.08)

    def finish(self, result):
        self._stop.set()
        if self._tty and self._thread.is_alive():
            self._thread.join()
        if self._tty:
            print(f"\r  {self._label}... {result}")
        else:
            print(result)


def configure_command(build_dir, combo, fresh=False, probe=None, hardware=None):
    """Return the ``cmake`` configure command list for a combination."""
    cmd = [
        resolve_cmake(),
        "-B", str(build_dir),
        "--preset", combo["preset"],
        f"-DPROJECT_DEFCONFIG={combo['project']}/{combo['variant']}.conf",
    ]
    if fresh:
        cmd.append("--fresh")
    if probe:
        cmd.append(f"-DPROBE={probe}")
    if hardware:
        cmd.append(f"-DHARDWARE={Path(hardware).resolve()}")
    if combo.get("target_cpu"):
        cmd.append(f"-DXILINX_CPU={combo['target_cpu']}")
    return cmd


def build_command(build_dir, combo, jobs=None):
    """Return the ``cmake --build`` command list for a combination."""
    cmd = [resolve_cmake(), "--build", str(build_dir), "--target", combo["project"]]
    if jobs:
        cmd.extend(["-j", str(jobs)])
    return cmd


def flash_command(build_dir):
    """Return the ``cmake --build ... --target flash`` command list."""
    return [resolve_cmake(), "--build", str(build_dir), "--target", "flash"]


def _run_captured(cmd, cwd):
    return subprocess.run(cmd, cwd=str(cwd), check=True,
                          capture_output=True, text=True)


def run_build(repo_root, combo, build_dir_base, jobs, clean, dry_run,
              probe=None, flash=False, fresh=False, hardware=None):
    """Run cmake configure + build (and optionally flash) for one combination.

    Returns ``(combo, success, detail)``. On failure, detail is the error
    message. On success, detail is the build artifacts path (empty for a dry
    run).
    """
    build_dir = combo_build_dir(build_dir_base, combo)
    log_path = build_dir / "build.log"

    if clean and build_dir.exists() and not dry_run:
        shutil.rmtree(build_dir)

    # append_log() opens in append mode; on a reused build_dir that
    # accumulates stale output. Start each run with a fresh log.
    if not dry_run and log_path.exists():
        log_path.unlink()

    configure_cmd = configure_command(build_dir, combo, fresh=fresh,
                                      probe=probe, hardware=hardware)
    build_cmd = build_command(build_dir, combo, jobs)
    flash_cmd = flash_command(build_dir)

    if dry_run:
        print(f"  {quote_cmd(configure_cmd)}")
        print(f"  {quote_cmd(build_cmd)}")
        if flash:
            print(f"  {quote_cmd(flash_cmd)}")
        return combo, True, ""

    label = combo_label(combo)

    with Spinner(f"Configuring {label}") as spinner:
        echo_cmd(configure_cmd)
        try:
            result = _run_captured(configure_cmd, repo_root)
            append_log(log_path, "Configure", result)
            spinner.finish("OK")
        except subprocess.CalledProcessError as e:
            append_log(log_path, "Configure", e)
            spinner.finish("FAILED")
            return combo, False, (f"Configure failed:\n"
                                  f"{first_cmake_error(e.stderr)}")

    with Spinner(f"Building {label}") as spinner:
        echo_cmd(build_cmd)
        try:
            result = _run_captured(build_cmd, repo_root)
            append_log(log_path, "Build", result)
            spinner.finish("OK")
        except subprocess.CalledProcessError as e:
            append_log(log_path, "Build", e)
            spinner.finish("FAILED")
            return combo, False, f"Build failed:\n{(e.stderr or '')[-500:]}"

    if flash:
        echo_cmd(flash_cmd)
        try:
            subprocess.run(flash_cmd, cwd=str(repo_root), check=True, text=True)
        except subprocess.CalledProcessError as e:
            stderr_tail = e.stderr[-500:] if e.stderr else "(see terminal output above)"
            return combo, False, f"Flash failed:\n{stderr_tail}"

    return combo, True, str(build_dir / "build")
