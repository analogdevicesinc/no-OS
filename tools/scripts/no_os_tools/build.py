# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Analog Devices, Inc.
"""Build one or more project/variant/board combinations with CMake."""

import shutil
import subprocess
import threading
from concurrent.futures import ThreadPoolExecutor, as_completed
from dataclasses import dataclass, field
from pathlib import Path
from typing import List, Optional, Tuple

from .cmake import (append_log, build_command, combo_build_dir, combo_label,
                    configure_command, echo_cmd, flash_command, quote_cmd,
                    run_build)
from .errors import NoMatchError


@dataclass
class BuildOptions:
    """Options of ``no-os build`` (see the CLI help for their meaning)."""

    build_dir: Optional[str] = None
    jobs: Optional[int] = None
    clean: bool = False
    fresh: bool = False
    dry_run: bool = False
    parallel: bool = False
    probe: Optional[str] = None
    hardware: Optional[str] = None
    flash: bool = False


@dataclass
class BuildReport:
    """Outcome of :func:`build_combinations`."""

    total: int
    passed: int = 0
    failures: List[Tuple[dict, str]] = field(default_factory=list)
    dry_run: bool = False

    @property
    def failed(self):
        return len(self.failures)

    @property
    def ok(self):
        return not self.failures


def resolve_build_dir_base(repo_root, build_dir=None):
    """Return the absolute base directory for per-combination build dirs.

    cmake runs with cwd=repo_root, so a relative ``build_dir`` is anchored
    there (not the invocation CWD) to keep the directory Python cleans/logs
    to identical to the one cmake builds in.
    """
    repo_root = Path(repo_root)
    if build_dir:
        base = Path(build_dir)
        if not base.is_absolute():
            base = repo_root / base
        return base
    return repo_root / "build"


def build_combinations(repo_root, combos, opts):
    """Configure and build ``combos``; print progress and a summary.

    Raises :class:`NoMatchError` when ``combos`` is empty. Returns a
    :class:`BuildReport`; the caller decides the exit status.
    """
    if not combos:
        raise NoMatchError("No matching build combinations found.")

    repo_root = Path(repo_root)
    base = resolve_build_dir_base(repo_root, opts.build_dir)
    report = BuildReport(total=len(combos), dry_run=opts.dry_run)

    if opts.dry_run:
        print(f"Dry run: {report.total} combination(s)\n")

    by_board = {}
    for c in combos:
        by_board.setdefault(c["board"], []).append(c)

    if opts.parallel and len(by_board) > 1:
        _build_parallel(repo_root, combos, by_board, base, opts, report)
    else:
        _build_sequential(repo_root, combos, base, opts, report)

    if not opts.dry_run:
        print_summary(report)
    return report


def _build_sequential(repo_root, combos, base, opts, report):
    total = len(combos)
    for idx, combo in enumerate(combos, 1):
        if not opts.dry_run and total > 1:
            print(f"[{idx}/{total}]")

        _, success, msg = run_build(
            repo_root, combo, base, opts.jobs, opts.clean, opts.dry_run,
            probe=opts.probe, flash=opts.flash, fresh=opts.fresh,
            hardware=opts.hardware,
        )

        if opts.dry_run:
            print()
            continue

        if success:
            print(f"  Build artifacts: {msg}")
            report.passed += 1
        else:
            report.failures.append((combo, msg))


def _build_parallel(repo_root, combos, by_board, base, opts, report):
    total = len(combos)
    # Phase 1: sequential configure for all combinations (avoids racing on
    # dependency cloning).
    print(f"Phase 1: Configuring {total} combination(s) sequentially...")
    configure_failed = set()
    idx = 0
    for board_combos in by_board.values():
        for combo in board_combos:
            idx += 1
            build_dir = combo_build_dir(base, combo)

            if opts.clean and build_dir.exists() and not opts.dry_run:
                shutil.rmtree(build_dir)

            configure_cmd = configure_command(
                build_dir, combo, fresh=opts.fresh, probe=opts.probe,
                hardware=opts.hardware)

            if opts.dry_run:
                print(f"  [{idx}/{total}] {quote_cmd(configure_cmd)}")
                continue

            log_path = build_dir / "build.log"
            print(f"  [{idx}/{total}] Configuring {combo_label(combo)}...", flush=True)
            echo_cmd(configure_cmd)
            try:
                result = subprocess.run(configure_cmd, cwd=str(repo_root),
                                        check=True, capture_output=True, text=True)
                append_log(log_path, "Configure", result)
                print("OK")
            except subprocess.CalledProcessError as e:
                append_log(log_path, "Configure", e)
                print("FAILED")
                configure_failed.add((combo["project"], combo["variant"], combo["board"]))
                report.failures.append(
                    (combo, f"Configure failed:\n{(e.stderr or '')[-500:]}"))

    # Phase 2: parallel build across boards.
    if not opts.dry_run:
        print(f"\nPhase 2: Building in parallel across {len(by_board)} board(s)...")

    build_tasks = [c for c in combos
                   if (c["project"], c["variant"], c["board"]) not in configure_failed]

    # Builds run concurrently across boards, but flashing must not: all boards
    # typically share a single debug probe (and host USB), so two
    # `cmake --target flash` invocations at once would contend for it. The
    # flash step is serialized with a lock while compiles stay parallel.
    flash_lock = threading.Lock()
    if opts.flash and len(build_tasks) > 1:
        print("Note: building in parallel, but flashing is serialized "
              "(boards share a single debug probe).")

    def do_build(combo):
        build_dir = combo_build_dir(base, combo)
        log_path = build_dir / "build.log"
        build_cmd = build_command(build_dir, combo, opts.jobs)
        flash_cmd = flash_command(build_dir)

        if opts.dry_run:
            lines = f"  {quote_cmd(build_cmd)}"
            if opts.flash:
                lines += f"\n  {quote_cmd(flash_cmd)}"
            return combo, True, lines

        echo_cmd(build_cmd)
        try:
            result = subprocess.run(build_cmd, cwd=str(repo_root), check=True,
                                    capture_output=True, text=True)
            append_log(log_path, "Build", result)
        except subprocess.CalledProcessError as e:
            append_log(log_path, "Build", e)
            return combo, False, f"Build failed:\n{(e.stderr or '')[-500:]}"

        artifacts_msg = f"Build artifacts: {build_dir / 'build'}"

        if opts.flash:
            echo_cmd(flash_cmd)
            # Hold the lock for the whole flash so only one board is
            # programmed at a time, even though builds run in parallel.
            with flash_lock:
                try:
                    subprocess.run(flash_cmd, cwd=str(repo_root), check=True,
                                   text=True)
                except subprocess.CalledProcessError as e:
                    tail = e.stderr[-500:] if e.stderr else "(see terminal output above)"
                    return combo, False, f"Flash failed:\n{tail}"

        return combo, True, artifacts_msg

    with ThreadPoolExecutor(max_workers=len(by_board)) as executor:
        futures = [executor.submit(do_build, c) for c in build_tasks]
        for future in as_completed(futures):
            combo, success, msg = future.result()
            done = report.passed + report.failed + 1
            if opts.dry_run:
                print(msg)
            elif success:
                print(f"  [{done}/{total}] Building {combo_label(combo)}... OK")
                if msg:
                    print(f"  {msg}")
                report.passed += 1
            else:
                print(f"  [{done}/{total}] Building {combo_label(combo)}... FAILED")
                report.failures.append((combo, msg))

    if not opts.dry_run:
        report.passed = total - report.failed


def print_summary(report):
    """Print the pass/fail summary of a non-dry-run build."""
    print(f"\nSummary: {report.passed} passed, {report.failed} failed")
    if not report.failures:
        return
    print("\nFailed builds:")
    for combo, msg in report.failures:
        print(f"  - {combo_label(combo)}")
        if msg:
            lines = msg.strip().split("\n")
            # A configure failure is already reduced to its first error;
            # everything else is a raw stderr tail.
            if not msg.startswith("Configure failed:"):
                lines = lines[-3:]
            for line in lines:
                print(f"    {line}")
