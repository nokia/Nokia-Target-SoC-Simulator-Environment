#!/bin/bash
#
# (C) 2026 Nokia
# Licensed under the GNU General Public License v2.0 only
# SPDX-License-Identifier: GPL-2.0-only


# Start tss-server in the background
runtss $TSS_CONFIG_DIR/ex1-background/bg.tss -b -l $TSS_LOG_DIR/bg-server.log

# Start tss-qemu in the foreground
$TSS_CONFIG_DIR/ex1/ex1-qemu.sh

# Kill tss-server that belongs to this user
pkill -u $(whoami) -f "tss-server"
