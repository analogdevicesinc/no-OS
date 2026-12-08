# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Analog Devices, Inc.
"""Generate a Vitis 2025.1+ ``launch.json`` debug configuration.

Formerly ``tools/scripts/platform/xilinx/generate_vitis_launch.py``; invoked
by ``cmake/ide/backends/vitis.cmake`` so the Vitis Unified IDE gets a ready
debug configuration without manual steps.
"""

import json
import os
import sys
from pathlib import Path


def detect_arch_config(arch):
    """
    Detect architecture-specific configuration based on ARCH string.

    Returns: dict with debugType, targetCpu, useFsbl, initType
    """
    arch_lower = arch.lower()

    if 'cortexa53' in arch_lower or 'psu_cortexa53' in arch_lower:
        return {
            'debugType': 'baremetal-zu',
            'targetCpu': 'psu_cortexa53_0',
            'useFsbl': True,
            'initType': 'zu'
        }
    elif 'psv_cortexr5' in arch_lower:
        return {
            'debugType': 'baremetal-versal',
            'targetCpu': 'psv_cortexr5_0',
            'useFsbl': False,
            'initType': 'versal'
        }
    elif 'cortexr5' in arch_lower or 'psu_cortexr5' in arch_lower:
        return {
            'debugType': 'baremetal-zu',
            'targetCpu': 'psu_cortexr5_0',
            'useFsbl': True,
            'initType': 'zu'
        }
    elif 'cortexa9' in arch_lower or 'ps7_cortexa9' in arch_lower:
        return {
            'debugType': 'baremetal-zynq',
            'targetCpu': 'ps7_cortexa9_0',
            'useFsbl': True,
            'initType': 'zynq'
        }
    elif 'microblaze' in arch_lower or 'sys_mb' in arch_lower:
        return {
            'debugType': 'baremetal-fpga',
            'targetCpu': arch,
            'useFsbl': False,
            'initType': 'mb'
        }
    elif 'cortexa72' in arch_lower or 'psv_cortexa72' in arch_lower:
        return {
            'debugType': 'baremetal-versal',
            'targetCpu': 'psv_cortexa72_0',
            'useFsbl': False,
            'initType': 'versal'
        }
    else:
        print(f"Warning: Unknown architecture '{arch}'. Using default ZynqMP settings.", file=sys.stderr)
        return {
            'debugType': 'baremetal-zu',
            'targetCpu': 'psu_cortexa53_0',
            'useFsbl': True,
            'initType': 'zu'
        }


def generate_zu_init(fsbl_path, xsa_basename):
    """Generate ZynqMP (Zynq Ultrascale+) initialization section."""
    return {
        "zuInitialization": {
            "isFsbl": True,
            "usingFSBL": {
                "initWithFSBL": True,
                "fsblExitSymbol": "XFsbl_Exit",
                "fsblFile": f"${{workspaceFolder}}/{fsbl_path}"
            },
            "usingPsuInit": {
                "runPsuInit": True,
                "plPowerup": True,
                "psuInitTclFile": f"${{workspaceFolder}}/_ide/{xsa_basename}/psu_init.tcl"
            }
        },
        "zuTraceOptions": {
            "isSelected": False,
            "scratchAddress": "0x60000",
            "scratchSize": "0x60000",
            "traceOutputPath": ""
        }
    }


def generate_zynq_init(fsbl_path, xsa_basename):
    """Generate Zynq-7000 initialization section."""
    return {
        "zynqInitialization": {
            "isFsbl": True,
            "usingFSBL": {
                "initWithFSBL": True,
                "fsblExitSymbol": "FsblHandoffJtagExit",
                "fsblFile": f"${{workspaceFolder}}/{fsbl_path}"
            },
            "usingPs7Init": {
                "runPs7Init": True,
                "ps7InitTclFile": f"${{workspaceFolder}}/_ide/{xsa_basename}/ps7_init.tcl"
            }
        }
    }


def generate_versal_init():
    """Generate Versal-specific targetSetup fields (zuTraceOptions only)."""
    return {
        "zuTraceOptions": {
            "isSelected": False,
            "scratchAddress": "0xfffc0000",
            "scratchSize": "0x40000",
            "traceOutputPath": ""
        }
    }


def generate_download_elf(target_cpu, elf_path, project_dir):
    """Generate downloadElf section."""
    # Make ELF path workspace-relative if possible
    try:
        rel = os.path.relpath(elf_path, project_dir)
        ws_elf = f"${{workspaceFolder}}/{rel}"
    except ValueError:
        ws_elf = elf_path
    return [
        {
            "core": target_cpu,
            "resetProcessor": True,
            "elfFile": ws_elf,
            "stopAtEntry": False,
            "isSelfRelocatingApp": False,
            "relativeAddress": ""
        }
    ]


def generate_launch_json(arch, project_name, xsa_path, elf_path, fsbl_path,
                         project_dir):
    """Return the complete launch.json document as a dict."""

    # Detect architecture configuration
    arch_config = detect_arch_config(arch)

    # Extract XSA basename (e.g., "system_top" from "system_top.xsa")
    xsa_basename = Path(xsa_path).stem

    # Generate bitstream/PDI path.
    # The filename inside the XSA may not match the XSA filename
    # (e.g., system_top.bit inside system_top_vcu118.xsa), so search
    # for the extracted file rather than assuming a name.
    ide_dir = Path(project_dir) / '_ide' / xsa_basename
    if arch_config['initType'] == 'versal':
        pdi_files = list(ide_dir.glob('*.pdi')) if ide_dir.exists() else []
        hw_name = pdi_files[0].name if pdi_files else "system_top.pdi"
        bitstream_path = f"_ide/{xsa_basename}/{hw_name}"
    else:
        bit_files = list(ide_dir.glob('*.bit')) if ide_dir.exists() else []
        hw_name = bit_files[0].name if bit_files else f"{xsa_basename}.bit"
        bitstream_path = f"_ide/{xsa_basename}/{hw_name}"

    # Generate configuration name
    config_name = f"{project_name}_app_hw_1"

    # Generate architecture-specific initialization section
    if arch_config['initType'] == 'zu':
        init_section = generate_zu_init(fsbl_path, xsa_basename)
    elif arch_config['initType'] == 'zynq':
        init_section = generate_zynq_init(fsbl_path, xsa_basename)
    elif arch_config['initType'] == 'versal':
        init_section = generate_versal_init()
    else:
        init_section = {}

    is_versal = arch_config['initType'] == 'versal'
    is_mb = arch_config['initType'] == 'mb'

    # Build the base configuration entry
    launch_entry = {
        "type": "tcf-debug",
        "request": "launch",
        "name": config_name,
        "debugType": arch_config['debugType'],
    }

    launch_entry["xsaPath"] = f"${{workspaceFolder}}/{xsa_path}"

    setup_mode = "standalone"
    exec_script = True
    script_path = ""
    launch_entry.update({
        "attachToRunningTargetOptions": {
            "targetSetupMode": setup_mode,
            "executeScript": exec_script,
            "scriptPath": script_path
        },
        "autoAttachProcessChildren": False,
        "target": {
            "targetConnectionId": "Local",
            "peersIniPath": ".peers.ini",
            "context": "Versal" if is_versal else ("fpga" if is_mb else "Device")
        },
        "pathMap": [],
    })

    # Build targetSetup
    target_setup = {
        "resetSystem": True,
        "programDevice": True,
        "partialBitstream": False,
        "skipRevisionCheck": False,
        "device": {
            "plDevice": "Auto Detect",
            "psDevice": "Auto Detect"
        },
    }
    if is_versal:
        target_setup["pdiFile"] = f"${{workspaceFolder}}/{bitstream_path}"
        target_setup["supportsSegPdi"] = False
    elif is_mb:
        target_setup["bitstreamFile"] = f"${{workspaceFolder}}/{bitstream_path}"
    else:
        target_setup["enableRPUSplitMode"] = False
        target_setup["resetAPU"] = False
        target_setup["resetRPU"] = False
        target_setup["bitstreamFile"] = f"${{workspaceFolder}}/{bitstream_path}"

    target_setup.update(init_section)
    target_setup["downloadElf"] = generate_download_elf(
        arch_config['targetCpu'], elf_path, project_dir)

    launch_entry["targetSetup"] = target_setup
    launch_entry["internalConsoleOptions"] = "openOnSessionStart"

    config = {
        "version": "0.2.0",
        "configurations": [launch_entry]
    }

    return config


def write_launch_json(output, config):
    """Write ``config`` to ``output`` (tab-indented, trailing newline)."""
    output_path = Path(output)
    output_path.parent.mkdir(parents=True, exist_ok=True)
    with open(output_path, "w") as f:
        json.dump(config, f, indent="\t")
        f.write("\n")
    return output_path
