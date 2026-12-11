#!/bin/bash
#
# (C) 2026 Nokia
# Licensed under the GNU General Public License v2.0 only
# SPDX-License-Identifier: GPL-2.0-only

# Launch the tss-dev-<username> container as the current user.
# Mounts the repo root at /home/<user>/tss-environment and the X11 socket.
# Any arguments are passed to the container as the command (default: bash).
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

USERNAME="$(id -un)"
IMAGE_NAME="tss-dev-${USERNAME}"

# Use the :z volume option when SELinux is enabled
Z=""
if command -v getenforce >/dev/null 2>&1 && [ "$(getenforce)" != "Disabled" ]; then
    Z=":z"
fi

docker run --rm -it \
    --user "$(id -u):$(id -g)" \
    --shm-size=4g \
    -e DISPLAY="${DISPLAY:-}" \
    -v /tmp/.X11-unix:/tmp/.X11-unix${Z} \
    -v "${SCRIPT_DIR}:/home/${USERNAME}/tss-environment${Z}" \
    -w "/home/${USERNAME}/tss-environment" \
    "${IMAGE_NAME}" \
    "${@:-bash}"
