#!/bin/bash
#
# (C) 2026 Nokia
# Licensed under the GNU General Public License v2.0 only
# SPDX-License-Identifier: GPL-2.0-only

# Build the TSS development container image tss-dev-<username>.
# The image's user matches the current host user (name, UID, GID).
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

USERNAME="$(id -un)"
IMAGE_NAME="tss-dev-${USERNAME}"

docker build \
    --build-arg USERNAME="${USERNAME}" \
    --build-arg USER_UID="$(id -u)" \
    --build-arg USER_GID="$(id -g)" \
    -t "${IMAGE_NAME}" \
    "$@" \
    "${SCRIPT_DIR}"

echo "Built image: ${IMAGE_NAME}"
