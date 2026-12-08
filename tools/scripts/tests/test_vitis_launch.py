# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Analog Devices, Inc.
import json

import pytest
from conftest import DATA_DIR

from no_os_tools import vitis_launch as vl

ARCHES = ["psu_cortexa53_0", "psu_cortexr5_0", "ps7_cortexa9_0", "sys_mb",
          "psv_cortexa72_0", "psv_cortexr5_0", "weird"]
ARGS = dict(project_name="p", xsa_path="system_top.xsa", elf_path="/ws/build/p.elf",
            fsbl_path="b/fsbl.elf", project_dir="/ws")


def _normalize(doc):
    # os.path.relpath uses the native separator.
    return json.loads(json.dumps(doc).replace("\\\\", "/"))


@pytest.mark.parametrize("arch", ARCHES)
def test_golden(arch, tmp_path):
    """Goldens were produced by the pre-package generate_vitis_launch.py."""
    expected = json.loads((DATA_DIR / "vitis_launch" / f"{arch}.json").read_text())
    path = vl.write_launch_json(tmp_path / "x" / "launch.json",
                                vl.generate_launch_json(arch, **ARGS))
    text = path.read_text()
    assert text.endswith("}\n") and "\t" in text
    assert _normalize(json.loads(text)) == expected


def test_unknown_arch_warns(capsys):
    assert vl.detect_arch_config("riscv")["debugType"] == "baremetal-zu"
    assert "Unknown architecture 'riscv'" in capsys.readouterr().err


def test_bitstream_found_in_ide_dir(tmp_path):
    ide = tmp_path / "_ide" / "system_top_vcu118"
    ide.mkdir(parents=True)
    (ide / "system_top.bit").write_text("")
    doc = vl.generate_launch_json("sys_mb", "p", "system_top_vcu118.xsa", str(tmp_path / "p.elf"),
                                  "", str(tmp_path))
    setup = doc["configurations"][0]["targetSetup"]
    assert setup["bitstreamFile"] == "${workspaceFolder}/_ide/system_top_vcu118/system_top.bit"


def test_cli(runner, tmp_path):
    from no_os_tools.cli.tool_cmds import gen_vitis_launch

    out = tmp_path / ".vscode" / "launch.json"
    result = runner.invoke(gen_vitis_launch, [
        "--arch", "ps7_cortexa9_0", "--project-name", "p", "--xsa-path", "system_top.xsa",
        "--elf-path", "/ws/build/p.elf", "--fsbl-path", "b/fsbl.elf", "--project-dir", "/ws",
        "--output", str(out)])
    assert result.exit_code == 0, result.output
    assert "Debug type: baremetal-zynq" in result.output
    assert json.loads(out.read_text())["configurations"][0]["debugType"] == "baremetal-zynq"
    assert runner.invoke(gen_vitis_launch, ["--arch", "x"]).exit_code == 2
