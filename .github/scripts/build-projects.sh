#!/bin/bash
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Analog Devices, Inc.

set -e

echo "Setup cloudsmith helper ..."
wget https://raw.githubusercontent.com/analogdevicesinc/wiki-scripts/refs/heads/main/utils/cloudsmith_utils/cloudsmith_helper.py \
    -O ${WORKSPACE}/tools/scripts/cloudsmith_helper.py

# The build tooling (tools/scripts/no_os_tools) needs click. Use the
# runner's python3 as-is when it already has it (runners and containers that
# manage their own Python). Otherwise install the requirements into a venv:
# the system Python may be "externally managed" (PEP 668), and
# --system-site-packages keeps the runner's packages (e.g. requests, for
# cloudsmith_helper) visible. If no venv can be created (no ensurepip), fall
# back to a user-site install.
echo "Setup Python environment ..."
PYTHON=python3
if python3 -c "import click" 2>/dev/null; then
    echo "Using $(command -v python3) (click already installed)"
else
    CI_VENV=${WORKSPACE}/.no_os_ci_venv
    REQS=${WORKSPACE}/tools/scripts/requirements.txt
    if [ -x "${CI_VENV}/bin/python3" ] || \
       python3 -m venv --system-site-packages "${CI_VENV}"; then
        PYTHON="${CI_VENV}/bin/python3"
        echo "click not found; installing requirements into ${CI_VENV}"
        "${PYTHON}" -m pip install --quiet --disable-pip-version-check -r "${REQS}"
    else
        echo "WARNING: could not create ${CI_VENV}; installing into the user site"
        rm -rf "${CI_VENV}"
        python3 -m pip install --quiet --disable-pip-version-check --user -r "${REQS}"
    fi
fi

echo "Running project build ..."
"${PYTHON}" ${WORKSPACE}/tools/scripts/build_projects.py \
    ${WORKSPACE} \
    -export_dir ${RELEASES_DIR} \
    -log_dir ${LOGS_DIR} \
    -builds_dir ${BUILDS_DIR} \
    -platform ${PLATFORM} \
    -hdl_branch ${HDL_BRANCH}
