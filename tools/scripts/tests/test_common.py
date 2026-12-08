# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Analog Devices, Inc.
import pytest

from no_os_tools.cli._common import expand_greedy_option
from no_os_tools.errors import MissingDependencyError, require_module


@pytest.mark.parametrize("args,expected", [
    (["--defconfig", "a", "b", "--x"], ["--defconfig", "a", "--defconfig", "b", "--x"]),
    (["--defconfig", "a"], ["--defconfig", "a"]),
    (["--x", "a", "b"], ["--x", "a", "b"]),
    (["--defconfig", "a", "b", "c"],
     ["--defconfig", "a", "--defconfig", "b", "--defconfig", "c"]),
    (["--defconfig"], ["--defconfig"]),
    (["--defconfig=a", "b"], ["--defconfig=a", "b"]),
])
def test_expand_greedy_option(args, expected):
    assert expand_greedy_option(args, {"--defconfig"}) == expected


def test_require_module(block_modules):
    assert require_module("json").dumps([]) == "[]"
    block_modules("pylink")
    with pytest.raises(MissingDependencyError,
                       match=r"pip install pylink-square.*no-os-tools\[jlink\]"):
        require_module("pylink", package="pylink-square", extra="jlink")
