# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Analog Devices, Inc.
import io
import os
import tarfile
import zipfile

import pytest

from no_os_tools import ftd2xx
from no_os_tools.errors import Ftd2xxError


def _tgz(path, members):
    with tarfile.open(path, "w:gz") as t:
        for name, data in members.items():
            info = tarfile.TarInfo(name)
            info.size = len(data)
            t.addfile(info, io.BytesIO(data))
    return path


def _zip(path, members):
    with zipfile.ZipFile(path, "w") as z:
        for name, data in members.items():
            z.writestr(name, data)
    return path


@pytest.fixture
def linux_archives(tmp_path):
    inner = _tgz(tmp_path / "libmpsse-x86_64-1.0.7.tgz",
                 {"release/build/libmpsse.a": b"a", "release/include/mpsse.h": b"h"})
    mpsse = _zip(tmp_path / "mpsse.zip", {"libmpsse-x86_64-1.0.7.tgz": inner.read_bytes()})
    d2xx = _tgz(tmp_path / "d2xx.tgz", {
        "linux-x86_64/libftd2xx.so.1.4.35": b"so",
        "linux-x86_64/libftd2xx.a": b"a",
        "linux-arm-v8/libftd2xx.so.1.4.35": b"arm",
    })
    return mpsse, d2xx


def test_install_linux(tmp_path, linux_archives, capsys):
    mpsse, d2xx = linux_archives
    dest = tmp_path / "ftd2xx"
    assert ftd2xx.install(dest, local_mpsse=mpsse, local_d2xx=d2xx,
                          plat="linux", machine="x86_64")
    assert (dest / "release" / "include" / "mpsse.h").read_bytes() == b"h"
    assert (dest / "release" / "build" / "libftd2xx.so.1.4.35").read_bytes() == b"so"
    assert not (dest / "release" / "build" / "libftd2xx.a").exists()
    assert not (tmp_path / "ftd2xx.mpsse_tmp").exists()
    assert f"FTD2XX_LIBRARY={dest / 'release'}" in capsys.readouterr().out


def test_already_installed(tmp_path, capsys):
    (tmp_path / "release").mkdir()
    assert ftd2xx.install(tmp_path, plat="linux", machine="x86_64") is False
    assert "Already installed" in capsys.readouterr().out


def test_wrong_arch_tarball(tmp_path, linux_archives):
    mpsse, d2xx = linux_archives
    with pytest.raises(Ftd2xxError, match="libmpsse-arm-v7-hf-1.0.7.tgz' not found"):
        ftd2xx.install(tmp_path / "x", local_mpsse=mpsse, local_d2xx=d2xx,
                       plat="linux", arch="arm-v7-hf")


def test_d2xx_arch_missing_from_tarball(tmp_path, linux_archives):
    _, d2xx = linux_archives
    (tmp_path / "x" / "release").mkdir(parents=True)
    with pytest.raises(Ftd2xxError, match="no libftd2xx .so files.*linux-x86_32/"):
        ftd2xx.install(tmp_path / "x", local_d2xx=d2xx, plat="linux", arch="x86_32")


def test_unsupported_platform(tmp_path):
    with pytest.raises(Ftd2xxError, match="Unsupported platform: sunos5"):
        ftd2xx.install(tmp_path, plat="sunos5")


def test_unknown_arch_rejected(tmp_path):
    with pytest.raises(Ftd2xxError, match="Unknown arch"):
        ftd2xx.install(tmp_path, plat="linux", arch="mips")


def test_local_file_missing(tmp_path):
    with pytest.raises(Ftd2xxError, match="LibMPSSE file not found"):
        ftd2xx.install(tmp_path / "x", local_mpsse=str(tmp_path / "nope.zip"), plat="linux",
                       machine="x86_64")


def test_detect_linux_arch(capsys):
    assert ftd2xx.detect_linux_arch(machine="aarch64") == ("arm-v8", "arm-v8")
    assert ftd2xx.detect_linux_arch(machine="riscv64") == ("x86_64", "x86_64")
    assert "unknown arch 'riscv64'" in capsys.readouterr().out
    assert ftd2xx.detect_linux_arch(arch="x86_32") == ("x86_32", "x86_32")


def test_download_failure_message(tmp_path, monkeypatch):
    def fail(url, dest):
        open(dest, "w").close()
        raise OSError("403 Forbidden")

    monkeypatch.setattr(ftd2xx, "try_download", fail)
    with pytest.raises(Ftd2xxError, match="(?s)Download failed: 403.*--local-mpsse"):
        ftd2xx.install(tmp_path / "x", plat="linux", machine="x86_64")
    assert not (tmp_path / "x" / "_mpsse_download.zip").exists()


def test_downloads_are_removed(tmp_path, linux_archives, monkeypatch):
    mpsse, d2xx = linux_archives

    def fake_download(url, dest):
        src = mpsse if url.endswith(".zip") else d2xx
        with open(dest, "wb") as f:
            f.write(src.read_bytes())

    monkeypatch.setattr(ftd2xx, "try_download", fake_download)
    dest = tmp_path / "x"
    ftd2xx.install(dest, plat="linux", machine="x86_64")
    assert not list(dest.glob("_*download*"))


def test_install_windows(tmp_path):
    nested = _zip(tmp_path / "nested.zip", {"release/build/x64/LIB/libmpsse.lib": "l"})
    mpsse = _zip(tmp_path / "LibMPSSE.zip",
                 {"LibMPSSE_1.0.7/Windows/libmpsse-windows-1.0.7.zip": nested.read_bytes()})
    cdm = _zip(tmp_path / "cdm.zip", {"amd64/ftd2xx.lib": "imp", "amd64/FTD2XX64.dll": "dll",
                                      "amd64/ftd2xx.dll": "dll32", "Static/amd64/FTD2XX.lib": "st"})
    dest = tmp_path / "ftd"
    ftd2xx.install(dest, local_mpsse=mpsse, local_d2xx=cdm, plat="win32")
    build = dest / "release" / "build" / "x64"
    assert (build / "LIB" / "libmpsse.lib").exists()
    assert (build / "DLL" / "FTD2XX.dll").read_text() == "dll32"
    assert (build / "LIB" / "FTD2XX.lib").read_text() == "st"


def test_macos_requires_hdiutil(tmp_path, monkeypatch):
    monkeypatch.setattr(ftd2xx.shutil, "which", lambda name: None)
    archive = _zip(tmp_path / "m.zip", {"x.dmg": "d"})
    with pytest.raises(Ftd2xxError, match="hdiutil not found"):
        ftd2xx.install(tmp_path / "x", local_mpsse=archive, local_d2xx=archive, plat="darwin")


def test_cli_default_dir(runner, fake_repo, monkeypatch):
    from no_os_tools.cli import cli

    seen = {}
    monkeypatch.setattr(ftd2xx, "install", lambda d, **kw: seen.update(dir=d, **kw))
    result = runner.invoke(cli, ["--repo-root", str(fake_repo), "ftd2xx", "install",
                                 "--arch", "x86_32"])
    assert result.exit_code == 0, result.output
    assert seen["dir"] == os.path.join(str(fake_repo), "libraries", "ftd2xx")
    assert seen["arch"] == "x86_32"


def test_cli_error(runner, tmp_path):
    from no_os_tools.cli.tool_cmds import ftd2xx_install

    result = runner.invoke(ftd2xx_install, [str(tmp_path / "x"), "--local-mpsse",
                                            str(tmp_path / "missing.zip")])
    assert result.exit_code == 1
    assert "Error: LibMPSSE file not found" in result.output
