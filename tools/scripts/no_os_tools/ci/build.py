# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Analog Devices, Inc.
"""Build every CMake project/variant/board combination for a CI job.

Formerly ``tools/scripts/build_projects.py``. All run state lives on a
:class:`CiRun` instead of module globals, so a run can be driven and
inspected from tests.

Outputs (in ``log_dir``), consumed by ``.github/scripts/report-build-failures.py``
and the shared-actions pr-comment step:

* ``build_failures.json`` -- list of failed combos (always written, maybe ``[]``)
* ``xsa_warnings.md`` -- missing/stale Xilinx .xsa report (maybe empty)
* ``all_builds.txt`` -- one ``Project <name> -- OK|Fail`` line per project
* ``<project>_<platform>_<variant>_<board>.txt`` -- per-combination build log
"""

import json
import multiprocessing
import os
import shutil
import subprocess
import sys
import urllib.request
from dataclasses import dataclass, field
from datetime import datetime
from pathlib import Path
from typing import Callable, Dict, List, Optional
from urllib.parse import urlsplit, urlunsplit

from ..cmake import combo_build_dir, quote_cmd, resolve_cmake
from ..discovery import (discover_all_combinations, filter_combinations,
                         load_presets, xilinx_hardware_name)
from ..errors import CiError
from ..log import gha_warning, log, log_err, log_success, log_warn, to_blue
from . import cloudsmith, hardware as hw

#: Platforms handled by the CMake build system (the only ones with board
#: presets). A project's builds.json carries only the platforms NOT in here.
CMAKE_PLATFORMS = frozenset({"maxim", "stm32", "pico", "aducm3029", "xilinx",
                             "altera", "linux-userspace", "win", "mac"})

HW_DIR_NAME = "hardware"
NEW_HW_DIR_NAME = hw.NEW_HW_DIR_NAME
BUILD_TIMEOUT = 120
XILINX_BUILD_TIMEOUT = 600
#: A found system_top.xsa whose HDL timestamp is older than this many days is
#: flagged as "stale". The build still runs; it is only warned about.
STALE_XSA_DAYS = 75
#: Used when HDL_BLACKLIST is not defined or its file cannot be downloaded.
MAIN_BLACKLIST = "blacklist_main.txt"
DEFAULT_LOG_FILE = "log.txt"
SERVER_BASE_PATH = "hdl/"
HDL_REPO = hw.HDL_REPO
TIMESTAMP_RE = hw.TIMESTAMP_RE


# --------------------------------------------------------------------------
# Pure helpers
# --------------------------------------------------------------------------

def cmake_cache_source_mismatch(build_dir, noos):
    """True if build_dir's CMakeCache.txt was generated from a different source path.

    CMake refuses to reuse a cache whose CMAKE_HOME_DIRECTORY differs, which
    happens when CI agents check the repo out under different absolute paths.
    """
    cache = os.path.join(str(build_dir), "CMakeCache.txt")
    if not os.path.isfile(cache):
        return False
    want = os.path.realpath(str(noos))
    try:
        with open(cache) as f:
            for line in f:
                if line.startswith("CMAKE_HOME_DIRECTORY:"):
                    have = line.split("=", 1)[1].strip()
                    return os.path.realpath(have) != want
    except OSError:
        # Unreadable cache: treat as mismatch so --fresh regenerates it.
        return True
    return False


def render_xsa_warnings_md(entries, stale_days=STALE_XSA_DAYS):
    """Render the .xsa warning list (missing + stale) as a Markdown comment body.

    Returns '' when there is nothing to report, so the pr-comment action
    removes any stale comment. No hidden marker -- the action tracks its own.
    """
    missing = [e for e in entries if e.get("status") != "stale"]
    stale = [e for e in entries if e.get("status") == "stale"]
    if not missing and not stale:
        return ""
    lines = []
    if missing:
        lines.append("### :warning: Xilinx builds skipped -- missing `system_top.xsa`")
        lines.append("")
        lines.append("%d Xilinx target(s) were **skipped** because their "
                     "`system_top.xsa` (HDL output) was not available for this run. "
                     "These are not build failures." % len(missing))
        lines.append("")
        lines.append("| Project | Variant | Board | Hardware |")
        lines.append("| --- | --- | --- | --- |")
        for m in missing:
            lines.append("| `%s` | %s | %s | `%s` |" % (
                m["project"], m["variant"], m["board"], m["hardware"]))
        lines.append("")
    if stale:
        lines.append("### :hourglass: Xilinx builds using a stale `system_top.xsa`")
        lines.append("")
        lines.append("%d Xilinx target(s) were **built against an HDL output "
                     "older than %d days**. The build still ran, but the design may not "
                     "reflect recent HDL changes." % (len(stale), stale_days))
        lines.append("")
        lines.append("| Project | Variant | Board | Hardware | HDL build | Age (days) |")
        lines.append("| --- | --- | --- | --- | --- | --- |")
        for m in stale:
            lines.append("| `%s` | %s | %s | `%s` | `%s` | %d |" % (
                m["project"], m["variant"], m["board"], m["hardware"],
                m.get("timestamp", "unknown"), m.get("age_days", 0)))
        lines.append("")
    lines.append("_Posted automatically by the Xilinx build workflow._")
    return "\n".join(lines) + "\n"


def load_xsa_provenance(builds_dir):
    """Read the hardware -> HDL-timestamp map written by the hardware download.

    Returns {} if the manifest is absent or unreadable; a missing manifest
    just means no staleness check for this run, never an error.
    """
    path = os.path.join(str(builds_dir), NEW_HW_DIR_NAME, hw.PROVENANCE_FILE)
    try:
        with open(path) as f:
            return json.load(f)
    except (OSError, ValueError):
        return {}


def xsa_age_days(timestamp, now=None):
    """Age in whole days of an HDL timestamp 'YYYY_MM_DD-HH_MM_SS', else None."""
    if not timestamp:
        return None
    try:
        built = datetime.strptime(timestamp, "%Y_%m_%d-%H_%M_%S")
    except ValueError:
        return None
    return ((now or datetime.now()) - built).days


def parse_blacklist(text):
    """Parse a blacklist file: one project per line, ``#`` comments, '.'->'_'."""
    result = []
    for line in text.splitlines():
        project = line.split("#")[0].rstrip().replace(".", "_")
        if project:
            result.append(project)
    return result


def blacklist_url(base_url, name):
    """Append ``name`` to ``base_url``'s path, keeping any query string."""
    parts = urlsplit(base_url)
    return urlunsplit(parts._replace(path=parts.path.rstrip("/") + "/" + name))


def altera_board_env(board, environ=None):
    """Environment for building an Altera board, or None to inherit it.

    CI may prepare one BSP per board, exported as ALTERA_BSP_DIR_<BOARD> and
    ALTERA_BSP_LIB_<BOARD>. When they are set for this board they replace the
    default ALTERA_BSP_DIR / ALTERA_BSP_LIB.
    """
    environ = os.environ if environ is None else environ
    suffix = "_" + board.upper().replace("-", "_")
    if not environ.get("ALTERA_BSP_DIR" + suffix):
        return None
    env = dict(environ)
    for name in ("ALTERA_BSP_DIR", "ALTERA_BSP_LIB"):
        if env.get(name + suffix):
            env[name] = env[name + suffix]
        else:
            env.pop(name, None)
    return env


def split_hdl_branch(hdl_branch):
    """Split ``branch[/YYYY_mm_dd-HH_MM_SS]`` into (branch, timestamp-or-None)."""
    match = TIMESTAMP_RE.search(hdl_branch)
    if match:
        return hdl_branch.split("/")[0], match.group()
    return hdl_branch, None


# --------------------------------------------------------------------------
# Run state
# --------------------------------------------------------------------------

def same_contents(a, b, chunk=1 << 20):
    """True when files ``a`` and ``b`` hold the same bytes.

    Not ``filecmp.cmp``: it trusts (and caches by) size + mtime, so a changed
    file copied within the filesystem's timestamp granularity looks unchanged.
    """
    if os.path.getsize(a) != os.path.getsize(b):
        return False
    with open(a, "rb") as fa, open(b, "rb") as fb:
        while True:
            ba, bb = fa.read(chunk), fb.read(chunk)
            if ba != bb:
                return False
            if not ba:
                return True


@dataclass
class CiConfig:
    """Environment-provided CI settings."""

    token: Optional[str] = None
    blacklist_url: Optional[str] = None
    hdl_blacklist: str = ""
    skip_download: bool = False

    @classmethod
    def from_env(cls, env=None):
        env = os.environ if env is None else env
        return cls(
            token=env.get("TOKEN"),
            blacklist_url=env.get("BLACKLIST_URL"),
            hdl_blacklist=env.get("HDL_BLACKLIST", ""),
            skip_download=int(env.get("SKIP_DOWNLOAD", "0") or 0) == 1,
        )


@dataclass
class CiRun:
    """One CI build run over the projects of a no-OS checkout."""

    noos: str
    export_dir: str
    log_dir: str
    builds_dir: str
    project: Optional[str] = None
    platform: Optional[str] = None
    build_name: Optional[str] = None
    hdl_branch: str = "main"
    config: CiConfig = field(default_factory=CiConfig.from_env)
    #: Python used to run ``no_os_build.py build`` for each combination.
    python: str = sys.executable
    #: Lazily loaded cloudsmith_helper module (injectable for tests).
    cloudsmith: object = None
    #: Override for the per-combo build runner (tests): (cmd, timeout) -> bool.
    runner: Optional[Callable] = None
    log_file: str = DEFAULT_LOG_FILE

    err: int = 0
    xsa_warnings: List[dict] = field(default_factory=list)
    build_failures: List[dict] = field(default_factory=list)
    xsa_provenance: Dict[str, str] = field(default_factory=dict)

    # ---- helpers --------------------------------------------------------

    @property
    def cs(self):
        if self.cloudsmith is None:
            self.cloudsmith = cloudsmith.load(
                [os.path.join(self.noos, "tools", "scripts")])
        return self.cloudsmith

    def record_failure(self, project, variant, board, platform, reason, log_file=None):
        self.build_failures.append({
            "project": project,
            "variant": variant,
            "board": board,
            "platform": platform,
            "reason": reason,
            "log": os.path.basename(log_file) if log_file else None,
        })

    def copy_file(self, src, dst):
        """Copy ``src`` to ``dst``, logging it like the historical ``cp`` step."""
        cmd = "cp %s %s" % (src, dst)
        log(cmd)
        sys.stdout.flush()
        try:
            with open(self.log_file, "a") as f:
                f.write(cmd + "\n")
            shutil.copy(str(src), str(dst))
        except OSError as e:
            log_err("ERROR")
            log("%s failed: %s" % (cmd, e))
            self.err = 1
            return 1
        return 0

    # ---- blacklist ------------------------------------------------------

    def fetch_blacklist(self, name):
        """Return the contents of blacklist file ``name``, or None on failure."""
        url = blacklist_url(self.config.blacklist_url, name)
        log("Fetching blacklist from %s" % url)
        req = urllib.request.Request(url, headers={
            "Accept": "application/vnd.github.v3.raw",
            "Authorization": "Bearer %s" % self.config.token})
        try:
            with urllib.request.urlopen(req, timeout=30) as resp:
                return resp.read().decode()
        except OSError as e:
            log_warn("Could not fetch %s: %s" % (name, e))
            return None

    def process_blacklist(self):
        names = [MAIN_BLACKLIST]
        hdl_blacklist = self.config.hdl_blacklist
        if not hdl_blacklist:
            log_warn("HDL_BLACKLIST not defined, using %s" % MAIN_BLACKLIST)
        elif hdl_blacklist != MAIN_BLACKLIST:
            names.insert(0, hdl_blacklist)
        for name in names:
            text = self.fetch_blacklist(name)
            if text is not None:
                break
        else:
            log_err("No blacklist available -- proceeding without filtering")
            return []
        result = parse_blacklist(text)
        if result:
            log("Blacklist loaded: %d project(s) excluded" % len(result))
        else:
            log("Blacklist file is empty -- no projects excluded")
        return result

    # ---- hardware -------------------------------------------------------

    def _fail(self, msg):
        log_err(msg)
        raise CiError(msg)

    def resolve_hdl_path(self):
        """Return (branch, '<area>/<branch>/hdl_output/[<timestamp>/]')."""
        branch, stamp = split_hdl_branch(self.hdl_branch)
        if branch == "main":
            path = branch + "/hdl_output/"
        elif self.cs.get_subfolders(package_version=SERVER_BASE_PATH + "releases/" + branch + "/",
                                    repo=HDL_REPO):
            path = "releases/" + branch + "/hdl_output/"
        elif self.cs.get_subfolders(package_version=SERVER_BASE_PATH + "dev/" + branch + "/",
                                    repo=HDL_REPO):
            path = "dev/" + branch + "/hdl_output/"
        else:
            self._fail("HDL branch '%s' not found in releases/ or dev/" % branch)
        if stamp:
            if self.cs.get_subfolders(package_version=SERVER_BASE_PATH + path + stamp + "/",
                                      repo=HDL_REPO):
                path += stamp + "/"
            else:
                self._fail("Timestamp folder '%s' not found in hdl_branch '%s'"
                           % (stamp, branch))
        return branch, path

    def prepare_hardware(self):
        """Create the builds dir and download hardware; return (builds_dir, blacklist)."""
        branch, _ = split_hdl_branch(self.hdl_branch)
        if self.config.skip_download:
            builds_dir = self.builds_dir + "_" + branch
            os.makedirs(builds_dir, exist_ok=True)
            return builds_dir, []
        branch, hdl_branch_path = self.resolve_hdl_path()
        builds_dir = self.builds_dir + "_" + branch
        os.makedirs(builds_dir, exist_ok=True)
        os.makedirs(os.path.join(builds_dir, HW_DIR_NAME), exist_ok=True)
        blacklist = []
        if self.platform is None or self.platform == "xilinx":
            if not self.config.token:
                log("Skipping blacklist: TOKEN not set")
            elif not self.config.blacklist_url:
                log("Skipping blacklist: BLACKLIST_URL not set")
            else:
                blacklist = self.process_blacklist()
            os.makedirs(os.path.join(builds_dir, NEW_HW_DIR_NAME), exist_ok=True)
            try:
                hw.download_hardware(self.noos, builds_dir,
                                     SERVER_BASE_PATH + hdl_branch_path,
                                     blacklist, self.cs)
            except CiError:
                raise
            except Exception as e:
                log_err("Hardware download failed (%r)" % e)
                raise CiError("Hardware download failed: %r" % e) from e
            self.xsa_provenance = load_xsa_provenance(builds_dir)
        return builds_dir, blacklist

    def get_hardware(self, hardware, platform, builds_dir):
        """Resolve the .xsa/.sopcinfo for a hardware target.

        Returns ``(path, new_hdf, status)``: status ``'ok'`` (path usable,
        new_hdf=1 if it changed this run), ``'missing'`` (not published this
        run -- a soft condition) or ``'error'`` (could not be staged).
        """
        if platform == "xilinx":
            ext, base_name = "xsa", "system_top"
        else:
            ext, base_name = "sopcinfo", "system_bd"
        tmp_filename = os.path.join(builds_dir, NEW_HW_DIR_NAME, hardware,
                                    "%s.%s" % (base_name, ext))
        filename = os.path.join(builds_dir, HW_DIR_NAME, "%s.%s" % (hardware, ext))

        if not os.path.isfile(tmp_filename):
            return ("", 0, "missing")
        if os.path.isfile(filename) and same_contents(filename, tmp_filename):
            log("Same hardware from last build, use existing bsp")
            return (filename, 0, "ok")
        os.makedirs(os.path.dirname(filename), exist_ok=True)
        if self.copy_file(tmp_filename, filename) != 0:
            return ("", 0, "error")
        log("Hardware changed from last build")
        return (filename, 1, "ok")

    # ---- builds ---------------------------------------------------------

    def combos_for(self, project):
        root = Path(self.noos)
        combos = discover_all_combinations(root, load_presets(root))
        combos = filter_combinations(combos, project=project)
        combos = [c for c in combos if c["platform"] in CMAKE_PLATFORMS]
        if self.platform is not None:
            combos = [c for c in combos if c["platform"] == self.platform]
        if self.build_name is not None:
            combos = [c for c in combos if c["variant"] == self.build_name]
        return combos

    def no_os_build_command(self, combo, build_dir_base, jobs, fresh, hardware_file):
        cmd = [self.python,
               os.path.join(self.noos, "tools", "scripts", "no_os_build.py"),
               "build", "--project", combo["project"], "--variant", combo["variant"],
               "--board", combo["board"], "--build-dir", os.path.abspath(str(build_dir_base)),
               "--jobs", str(jobs), "--probe", "openocd"]
        if fresh:
            cmd.append("--fresh")
        if hardware_file:
            cmd.extend(["--hardware", hardware_file])
        return cmd

    def _run_build(self, cmd, timeout, env=None):
        if self.runner is not None:
            return self.runner(cmd, timeout)
        result = subprocess.run(cmd, stdout=subprocess.DEVNULL,
                                stderr=subprocess.DEVNULL, timeout=timeout,
                                env=env)
        return result.returncode == 0

    def _xilinx_hardware(self, combo, builds_dir):
        """Resolve the .xsa for a xilinx combo.

        Returns ``(hardware_file, new_hdf)``, or None when the combo must be
        skipped (missing .xsa: warning) or failed (recorded here).
        """
        project, variant, board = combo["project"], combo["variant"], combo["board"]
        hw_name = xilinx_hardware_name(Path(self.noos), project, variant, board)
        if not hw_name:
            log_err("ERROR")
            log("%s/%s/%s: no CONFIG_XILINX_HDL_DESIGN in %s.conf"
                % (project, variant, board, variant))
            self.record_failure(project, variant, board, "xilinx",
                                "no CONFIG_XILINX_HDL_DESIGN in %s.conf" % variant)
            self.err = 1
            return None, False
        hardware_file, new_hdf, status = self.get_hardware(hw_name, "xilinx", builds_dir)
        if status == "missing":
            # A missing system_top.xsa is a warning, not a build failure: skip
            # the combo, flag it on CI and record it for the PR summary.
            msg = ("%s / %s / %s: system_top.xsa for hardware '%s' "
                   "not available -- skipping xilinx build"
                   % (project, variant, board, hw_name))
            log_warn("WARNING: " + msg)
            gha_warning("Missing XSA: %s" % hw_name, msg)
            self.xsa_warnings.append({"status": "missing", "project": project,
                                      "variant": variant, "board": board,
                                      "hardware": hw_name})
            return None, True
        if status != "ok" or not hardware_file:
            log_err("ERROR")
            log("%s: could not resolve .xsa for hardware '%s' (not downloaded?)"
                % (project, hw_name))
            self.record_failure(project, variant, board, "xilinx",
                                "could not resolve .xsa for hardware '%s'" % hw_name)
            self.err = 1
            return None, False
        # Found-but-stale: warn and record, but keep building.
        ts = self.xsa_provenance.get(hw_name)
        age = xsa_age_days(ts)
        if age is not None and age > STALE_XSA_DAYS:
            msg = ("%s / %s / %s: system_top.xsa for hardware '%s' is "
                   "%d days old (HDL build %s) -- building against a stale "
                   "HDL output" % (project, variant, board, hw_name, age, ts))
            log_warn("WARNING: " + msg)
            gha_warning("Stale XSA: %s" % hw_name, msg)
            self.xsa_warnings.append({"status": "stale", "project": project,
                                      "variant": variant, "board": board,
                                      "hardware": hw_name, "timestamp": ts,
                                      "age_days": age})
        return (hardware_file, new_hdf), True

    def build_project(self, project, cmake_builds_dir, builds_dir):
        """Build all CMake combinations of ``project``.

        Returns 1 if all succeeded, 0 if any failed, or None if there were no
        combinations for the requested platform.
        """
        combos = self.combos_for(project)
        if not combos:
            return None

        project_export = os.path.join(self.export_dir, project)
        os.makedirs(project_export, exist_ok=True)
        build_dir_base = Path(cmake_builds_dir)
        ok = 1
        for combo in combos:
            variant, board, platform = combo["variant"], combo["board"], combo["platform"]
            name = "%s-%s-%s" % (project, variant, board)
            build_dir = combo_build_dir(build_dir_base, combo)
            out_dir = build_dir / "build"
            # Every toolchain forces CMAKE_EXECUTABLE_SUFFIX to .elf except win.
            bin_ext = "exe" if platform == "win" else "elf"
            elf = out_dir / ("%s.%s" % (project, bin_ext))

            log("Building %10s (%8s) -- %s -- %s" % (
                to_blue(project), to_blue(variant), to_blue(platform), to_blue(board)))

            # The final link + .hex/.bin generation runs as a custom command
            # whose failure does NOT report as a non-zero exit, so the .elf is
            # the source of truth: remove any stale one, build, then require it.
            if elf.is_file():
                elf.unlink()

            hardware_file, new_hdf = None, False
            if platform == "xilinx":
                resolved, soft = self._xilinx_hardware(combo, builds_dir)
                if resolved is None:
                    if not soft:
                        ok = 0
                    continue
                hardware_file, new_hdf = resolved

            dst_log = os.path.join(self.log_dir, "%s_%s_%s_%s.txt"
                                   % (project, platform, variant, board))
            jobs = int(multiprocessing.cpu_count() / 2) or 1
            # Xilinx: keep the cached BSP, clean only objects unless the .xsa
            # changed or the cache came from a different source path.
            stale_cache = platform == "xilinx" and cmake_cache_source_mismatch(build_dir, self.noos)
            if platform == "xilinx" and build_dir.exists() and not new_hdf and not stale_cache:
                # resolve_cmake(), not bare 'cmake': the sourced xilinx env
                # leads PATH with Vitis's broken one.
                subprocess.run([resolve_cmake(), "--build", str(build_dir),
                                "--target", "clean"],
                               stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
                fresh = False
            else:
                fresh = True

            cmd = self.no_os_build_command(combo, build_dir_base, jobs, fresh, hardware_file)
            log(quote_cmd(cmd))
            sys.stdout.flush()
            timeout = XILINX_BUILD_TIMEOUT if platform == "xilinx" else BUILD_TIMEOUT
            reason = "build failed"
            try:
                env = altera_board_env(board) if platform == "altera" else None
                success = self._run_build(cmd, timeout, env)
            except subprocess.TimeoutExpired:
                success = False
                reason = "timed out after %d s" % timeout
                log_err("TIMEOUT")
                log("Project configuration and compilation took more than %d s, "
                    "please check the logs: %s" % (timeout, dst_log))

            # Copy the cmake configure+build log into the per-combo artifact.
            cmake_log = build_dir / "build.log"
            if cmake_log.is_file():
                shutil.copy(str(cmake_log), dst_log)
            else:
                open(dst_log, "w").close()

            if not success:
                log_err("ERROR")
                log("See log %s" % dst_log)

            # The final link runs as a custom command whose failure does NOT
            # propagate as a non-zero exit. Check for the .elf explicitly.
            if success and not elf.is_file():
                log_err("ERROR")
                log("See log %s -- no %s produced (link likely failed)" % (dst_log, elf.name))
                success = False
                reason = "no %s produced (link likely failed)" % elf.name

            if not success:
                self.record_failure(project, variant, board, platform, reason, dst_log)
                self.err = 1
                ok = 0
                continue

            for ext in ("elf", "exe", "hex", "bin", "uf2"):
                src = out_dir / ("%s.%s" % (project, ext))
                if src.is_file():
                    self.copy_file(src, os.path.join(project_export, "%s.%s" % (name, ext)))

            log_success("DONE")
        return ok

    # ---- outputs --------------------------------------------------------

    @property
    def failures_path(self):
        return os.path.join(self.log_dir, "build_failures.json")

    def write_reports(self):
        """Write xsa_warnings.md and build_failures.json (always, maybe empty)."""
        warnings_path = os.path.join(self.log_dir, "xsa_warnings.md")
        try:
            with open(warnings_path, "w") as f:
                f.write(render_xsa_warnings_md(self.xsa_warnings))
        except OSError as e:
            log_err("Could not write %s: %s" % (warnings_path, e))
        if self.xsa_warnings:
            n_missing = sum(1 for e in self.xsa_warnings if e.get("status") != "stale")
            n_stale = sum(1 for e in self.xsa_warnings if e.get("status") == "stale")
            log_warn("%d xilinx .xsa warning(s): %d missing, %d stale; see %s"
                     % (len(self.xsa_warnings), n_missing, n_stale, warnings_path))
        try:
            with open(self.failures_path, "w") as f:
                json.dump(self.build_failures, f, indent=1)
        except OSError as e:
            log_err("Could not write %s: %s" % (self.failures_path, e))

    def run(self):
        """Run the whole CI build. Raises :class:`CiError` if anything failed."""
        os.makedirs(self.export_dir, exist_ok=True)
        os.makedirs(self.log_dir, exist_ok=True)
        # Self-hosted runners keep the workspace: drop a previous run's
        # results so an early exit cannot pass them off as this run's.
        if os.path.exists(self.failures_path):
            os.remove(self.failures_path)
        builds_dir, _ = self.prepare_hardware()
        all_status = os.path.join(self.log_dir, "all_builds.txt")
        projects_dir = os.path.join(self.noos, "projects")
        for project in sorted(os.listdir(projects_dir)):
            if self.project is not None and self.project != project:
                continue
            # CMake is the only build system; skip projects without one.
            if not os.path.isfile(os.path.join(projects_dir, project, "CMakeLists.txt")):
                continue
            cmake_builds_dir = builds_dir + "_cmake"
            os.makedirs(cmake_builds_dir, exist_ok=True)
            result = self.build_project(project, cmake_builds_dir, builds_dir)
            if result is not None:
                with open(all_status, "a") as f:
                    f.write("Project %s -- %s\n" % (project, "OK" if result == 1 else "Fail"))
        self.write_reports()
        if self.err != 0:
            raise CiError("Error occured: %d" % self.err)
