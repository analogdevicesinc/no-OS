#!/bin/bash
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Analog Devices, Inc.

set -e

echo "Setup cloudsmith helper ..."
wget https://raw.githubusercontent.com/analogdevicesinc/wiki-scripts/refs/heads/main/utils/cloudsmith_utils/cloudsmith_helper.py \
    -O ${WORKSPACE}/tools/scripts/cloudsmith_helper.py
          
echo "Running project build ..."
    ${WORKSPACE}/tools/scripts/build_projects.py \
    ${WORKSPACE} \
    -export_dir ${RELEASES_DIR} \
    -log_dir ${LOGS_DIR} \
    -builds_dir ${BUILDS_DIR} \
    -platform ${PLATFORM} \
    -hdl_branch ${HDL_BRANCH} \
