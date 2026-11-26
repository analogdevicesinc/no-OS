#!/bin/bash
# Copyright 2026(c) Analog Devices, Inc.
#
# SPDX-License-Identifier: BSD-3-Clause
#
# Simulation check: compare the console log of a QEMU run (built with
# -DAD9082_SIM=ON) against a board log in sim/golden/.
# Usage: compare_golden.sh <golden.txt> <run.log>
# Lines printed by the simulation models (SIM:) and by QEMU are dropped, and
# the values that also vary between board runs (measured JESD clocks, the TPL
# interface rate) are masked; everything else must match line by line.
# An example that returns from main() also prints the allocation balance
# ("SIM: alloc balance: N live ..."); a non-zero N is memory never freed and
# fails the check too. iio_example serves IIOD until stopped, so it has no
# balance line.
# Exit 0 = match (and balanced), 1 = differences or a leak.
set -e
mask() {
	tr -d '\r' < "$1" | grep -v -E '^SIM:|^qemu-system' | expand -t8 |
	sed -E 's/(Measured (Link|Device) Clock: )[0-9.]+ MHz/\1<measured> MHz/;
		s/(Successfully initialized \()[0-9]+( Hz\))/\1<rate>\2/'
}
status=0
if diff <(mask "$1") <(mask "$2"); then
	echo "MATCH: $2 == $1 (measured values masked)"
else
	status=1
fi

live=$(tr -d '\r' < "$2" |
	sed -n -E 's/^SIM: alloc balance: (-?[0-9]+) live.*/\1/p' | tail -n 1)
if [ -n "$live" ] && [ "$live" -ne 0 ]; then
	echo "LEAK: $live allocation(s) still live at exit in $2"
	status=1
elif [ -n "$live" ]; then
	echo "ALLOC: balanced at exit"
fi

exit $status
