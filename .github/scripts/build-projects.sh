#!/bin/bash
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Analog Devices, Inc.

set -e

echo "Setup cloudsmith helper ..."
wget https://raw.githubusercontent.com/analogdevicesinc/wiki-scripts/refs/heads/main/utils/cloudsmith_utils/cloudsmith_helper.py \
    -O ${WORKSPACE}/tools/scripts/cloudsmith_helper.py

# The build tooling (tools/scripts/no_os_tools) needs click. Install the
# requirements into a dedicated venv: system Pythons may be "externally
# managed" (PEP 668). --system-site-packages keeps the runner's own packages
# (e.g. requests, used by cloudsmith_helper) visible.
echo "Setup Python environment ..."
# If the runner cannot create a venv (no ensurepip), fall back to a user
# install into the runner's python3.
CI_VENV=${WORKSPACE}/.no_os_ci_venv
PYTHON=python3
if [ -x "${CI_VENV}/bin/python3" ] || \
   python3 -m venv --system-site-packages "${CI_VENV}"; then
    PYTHON="${CI_VENV}/bin/python3"
    "${PYTHON}" -m pip install --quiet --disable-pip-version-check \
        -r ${WORKSPACE}/tools/scripts/requirements.txt requests
else
    echo "WARNING: could not create ${CI_VENV}; installing into the user site"
    rm -rf "${CI_VENV}"
    python3 -m pip install --quiet --disable-pip-version-check --user \
        -r ${WORKSPACE}/tools/scripts/requirements.txt requests
fi

echo "Running project build ..."
"${PYTHON}" ${WORKSPACE}/tools/scripts/build_projects.py \
    ${WORKSPACE} \
    -export_dir ${RELEASES_DIR} \
    -log_dir ${LOGS_DIR} \
    -builds_dir ${BUILDS_DIR} \
    -platform ${PLATFORM} \
    -hdl_branch ${HDL_BRANCH}
