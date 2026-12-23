#!/bin/bash
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Analog Devices, Inc.
#
# Prepare the Nios V BSP bundle used by the Altera CI build.
#
# The no-OS Altera build links against a BSP (system.h, linker.x, HAL
# headers and libhal2_bsp.a) generated from a Nios V hardware design.
# Generating it needs the full Quartus install, so it is done once per
# (design, Quartus, toolchain) combination and cached on the runner.
# Later runs verify the cached bundle's checksums and reuse it.
#
# The design comes either from a reference design zip (default) or from an
# ADI HDL project. An HDL project is cloned at a fixed commit and only its
# Platform Designer system is generated (no FPGA compile), which is all the
# BSP needs.
#
# Required environment:
#   ALTERA_QUARTUS_ROOT   Quartus Pro install (contains qinit.sh and niosv/)
#   ALTERA_TOOLCHAIN_BIN  directory holding riscv32-unknown-elf-gcc/g++
#   ALTERA_DESIGN_NAME    short design name, used in the cache path
# For a reference design zip:
#   ALTERA_DESIGN_URL     zip of the Nios V reference design
#   ALTERA_DESIGN_SHA256  expected SHA256 of that zip
# For an ADI HDL project:
#   ALTERA_HDL_REPO       git URL of the HDL repository
#   ALTERA_HDL_COMMIT     full commit hash to build the system from
#   ALTERA_HDL_PROJECT    project directory in that repository
#                         (e.g. projects/ad9084_ebz/nios_a5e)
# Optional:
#   ALTERA_BSP_CACHE      cache root (default: $HOME/noos-bsp/altera)
#   ALTERA_BSP_ENV_SUFFIX suffix for the exported BSP variable names, so
#                         several BSPs can be prepared in one job
#                         (e.g. _AGILEX5 exports ALTERA_BSP_DIR_AGILEX5)
#   ALTERA_DESIGN_QPF     project file, relative to the design root
#                         (default: hw/top.qpf; unused for HDL projects)
#   ALTERA_DESIGN_VDS     system file, relative to the design root
#                         (default: hw/src/vds/qsys_top/qsys_top.vds;
#                         unused for HDL projects)
#
# On success, CMAKE_{C,CXX,ASM}_COMPILER, ALTERA_BSP_DIR and ALTERA_BSP_LIB
# (with ALTERA_BSP_ENV_SUFFIX appended) are appended to $GITHUB_ENV, or
# printed when run outside GitHub Actions.

set -euo pipefail

: "${ALTERA_QUARTUS_ROOT:?ALTERA_QUARTUS_ROOT is not set}"
: "${ALTERA_TOOLCHAIN_BIN:?ALTERA_TOOLCHAIN_BIN is not set}"
: "${ALTERA_DESIGN_NAME:?ALTERA_DESIGN_NAME is not set}"
if [ -n "${ALTERA_HDL_PROJECT:-}" ]; then
	: "${ALTERA_HDL_REPO:?ALTERA_HDL_REPO is not set}"
	: "${ALTERA_HDL_COMMIT:?ALTERA_HDL_COMMIT is not set}"
else
	: "${ALTERA_DESIGN_URL:?ALTERA_DESIGN_URL is not set}"
	: "${ALTERA_DESIGN_SHA256:?ALTERA_DESIGN_SHA256 is not set}"
fi
SUFFIX=${ALTERA_BSP_ENV_SUFFIX:-}

QPF_REL=${ALTERA_DESIGN_QPF:-hw/top.qpf}
VDS_REL=${ALTERA_DESIGN_VDS:-hw/src/vds/qsys_top/qsys_top.vds}
CACHE_ROOT=${ALTERA_BSP_CACHE:-$HOME/noos-bsp/altera}

CC="$ALTERA_TOOLCHAIN_BIN/riscv32-unknown-elf-gcc"
CXX="$ALTERA_TOOLCHAIN_BIN/riscv32-unknown-elf-g++"
for tool in "$CC" "$CXX"; do
	if [ ! -x "$tool" ]; then
		echo "ERROR: $tool not found or not executable" >&2
		exit 1
	fi
done
if [ ! -f "$ALTERA_QUARTUS_ROOT/qinit.sh" ]; then
	echo "ERROR: $ALTERA_QUARTUS_ROOT/qinit.sh not found" >&2
	exit 1
fi

# The HAL sources in libhal2_bsp.a come from the Quartus install and the
# library is compiled by this gcc, so the bundle is keyed on both versions.
QUARTUS_SH="$ALTERA_QUARTUS_ROOT/quartus/bin/quartus_sh"
if [ ! -x "$QUARTUS_SH" ]; then
	echo "ERROR: $QUARTUS_SH not found or not executable" >&2
	exit 1
fi
QUARTUS_VERSION=$("$QUARTUS_SH" --version |
	sed -n 's/.*Version \([0-9.]*\) Build \([0-9]*\).*/\1b\2/p' | head -1)
if [ -z "$QUARTUS_VERSION" ]; then
	echo "ERROR: could not read the Quartus version from $QUARTUS_SH" >&2
	exit 1
fi
GCC_VERSION=$("$CC" -dumpversion)
# The same BSP settings the CMake flow applies to a generated BSP: alt_load()
# off, as niosv-download needs load and run addresses to match. They are part
# of the bundle name, so changing them generates a new bundle.
BSP_SETTINGS=(
	"--cmd=set_setting hal.linker.enable_alt_load false"
	"--cmd=set_setting hal.linker.enable_alt_load_copy_rodata false"
	"--cmd=set_setting hal.linker.enable_alt_load_copy_rwdata false"
	"--cmd=set_setting hal.linker.enable_alt_load_copy_exceptions false"
)
SETTINGS_ID=$(printf '%s\n' "${BSP_SETTINGS[@]}" | sha256sum | cut -c1-8)
DESIGN_ID=$ALTERA_DESIGN_NAME
if [ -n "${ALTERA_HDL_PROJECT:-}" ]; then
	DESIGN_ID="$DESIGN_ID-${ALTERA_HDL_COMMIT:0:12}"
fi
BUNDLE="$CACHE_ROOT/$DESIGN_ID-quartus$QUARTUS_VERSION-gcc$GCC_VERSION-bsp$SETTINGS_ID"
echo "Quartus: $QUARTUS_VERSION"
echo "Toolchain: $("$CC" --version | head -1)"
echo "BSP bundle: $BUNDLE"

export_env() {
	local vars=(
		"CMAKE_C_COMPILER=$CC"
		"CMAKE_CXX_COMPILER=$CXX"
		"CMAKE_ASM_COMPILER=$CC"
		"ALTERA_BSP_DIR$SUFFIX=$BUNDLE/bsp"
		"ALTERA_BSP_LIB$SUFFIX=$BUNDLE/libhal2_bsp.a"
	)
	local v
	for v in "${vars[@]}"; do
		echo "$v"
		if [ -n "${GITHUB_ENV:-}" ]; then
			echo "$v" >> "$GITHUB_ENV"
		fi
	done
}

mkdir -p "$CACHE_ROOT"
# Serialize generation in case two jobs reach an empty cache at once.
exec 9> "$CACHE_ROOT/.lock"
flock 9

if [ -f "$BUNDLE/SHA256SUMS" ]; then
	echo "Reusing cached BSP bundle; verifying checksums"
	(cd "$BUNDLE" && sha256sum --quiet -c SHA256SUMS)
	export_env
	exit 0
fi

echo "No cached BSP bundle for this design and tool versions; generating it"
WORK=$(mktemp -d "$CACHE_ROOT/.work.XXXXXX")
trap 'rm -rf "$WORK"' EXIT

# niosv-bsp, niosv-app and quartus_sh need the Quartus environment. qinit.sh
# is not written for set -eu, so relax it while sourcing. The chosen gcc goes
# first on PATH so the app build below compiles the BSP library with it.
set +eu
# shellcheck source=/dev/null
source "$ALTERA_QUARTUS_ROOT/qinit.sh"
set -eu
# qinit.sh sets PATH but not this; the generated app Makefile requires it.
export QUARTUS_ROOTDIR="$ALTERA_QUARTUS_ROOT"
export PATH="$ALTERA_TOOLCHAIN_BIN:$PATH"

STAGE="$WORK/bundle"
mkdir -p "$STAGE/bsp" "$WORK/app"

if [ -n "${ALTERA_HDL_PROJECT:-}" ]; then
	git init -q "$WORK/hdl"
	git -C "$WORK/hdl" fetch -q --depth 1 "$ALTERA_HDL_REPO" \
		"$ALTERA_HDL_COMMIT"
	git -C "$WORK/hdl" checkout -q FETCH_HEAD
	DESIGN="$WORK/hdl/$ALTERA_HDL_PROJECT"
	if [ ! -f "$DESIGN/system_project.tcl" ]; then
		echo "ERROR: $ALTERA_HDL_PROJECT/system_project.tcl not found" >&2
		exit 1
	fi
	# Generate the Platform Designer system only: the project script
	# ends with the full FPGA compile, which the BSP does not need. The
	# HDL scripts expect one exact Quartus version; any 26.1 update
	# generates the same system.
	sed '/^execute_flow -compile/d' "$DESIGN/system_project.tcl" \
		> "$DESIGN/system_project_nocompile.tcl"
	(cd "$DESIGN" && ADI_IGNORE_VERSION_CHECK=1 \
		quartus_sh --64bit -t system_project_nocompile.tcl)
	QPF=$(find "$DESIGN" -maxdepth 1 -name '*.qpf' -print -quit)
	if [ -z "$QPF" ] || [ ! -f "$DESIGN/system_bd.qsys" ]; then
		echo "ERROR: system generation did not produce the .qpf and" \
			"system_bd.qsys" >&2
		exit 1
	fi
	# qinit.sh puts the vds/bin niosv-bsp first on PATH, and that one
	# only reads .vds systems; the niosv/bin one also reads .qsys.
	(cd "$DESIGN" && "$ALTERA_QUARTUS_ROOT/niosv/bin/niosv-bsp" -c -t=hal \
		-p="${QPF##*/}" -s=system_bd.qsys "${BSP_SETTINGS[@]}" \
		"$STAGE/bsp/settings.bsp")
else
	wget -q -O "$WORK/design.zip" "$ALTERA_DESIGN_URL"
	echo "$ALTERA_DESIGN_SHA256  $WORK/design.zip" | sha256sum -c -
	python3 -m zipfile -e "$WORK/design.zip" "$WORK/design"

	# The zip holds a single top-level folder; find the design root by
	# its project file rather than assuming the folder name.
	QPF=$(find "$WORK/design" -path "*/$QPF_REL" -print -quit)
	if [ -z "$QPF" ]; then
		echo "ERROR: $QPF_REL not found in $ALTERA_DESIGN_URL" >&2
		exit 1
	fi
	DESIGN=${QPF%/"$QPF_REL"}
	if [ ! -f "$DESIGN/$VDS_REL" ]; then
		echo "ERROR: $VDS_REL not found under $DESIGN" >&2
		exit 1
	fi
	(cd "$DESIGN" && niosv-bsp -c -t=hal -p="$QPF_REL" -s="$VDS_REL" \
		"${BSP_SETTINGS[@]}" "$STAGE/bsp/settings.bsp")
fi
if [ ! -f "$STAGE/bsp/system.h" ]; then
	echo "ERROR: niosv-bsp did not produce system.h" >&2
	exit 1
fi
if ! grep -q 'alt_load() facility is disabled' "$STAGE/bsp/linker.x"; then
	echo "ERROR: niosv-bsp did not turn alt_load() off in linker.x" >&2
	exit 1
fi

# libhal2_bsp.a is only produced by building an application against the BSP,
# so build a minimal one.
printf 'int main(void)\n{\n\treturn 0;\n}\n' > "$WORK/app/main.c"
niosv-app --bsp-dir="$STAGE/bsp" --app-dir="$WORK/app" --srcs="$WORK/app/main.c"
cmake -S "$WORK/app" -B "$WORK/app/build" -G "Unix Makefiles" \
	-DCMAKE_C_COMPILER="$CC" -DCMAKE_CXX_COMPILER="$CXX"
# Only the BSP library is needed. The app's default target also converts the
# ELF to hex, which needs QUARTUS_ROOTDIR (exported above).
cmake --build "$WORK/app/build" --target hal2_bsp
LIB=$(find "$WORK/app/build" -name libhal2_bsp.a -print -quit)
if [ -z "$LIB" ]; then
	echo "ERROR: libhal2_bsp.a was not produced" >&2
	exit 1
fi
cp "$LIB" "$STAGE/libhal2_bsp.a"

# The design ships a ready .sof; keep it with the BSP it matches, for
# hardware tests.
SOF=$(find "$DESIGN" -name '*.sof' -print -quit)
if [ -n "$SOF" ]; then
	cp "$SOF" "$STAGE/top.sof"
fi

(cd "$STAGE" && find . -type f ! -name SHA256SUMS -print0 | sort -z |
	xargs -0 sha256sum > SHA256SUMS)
mv "$STAGE" "$BUNDLE"
echo "BSP bundle ready"
export_env
