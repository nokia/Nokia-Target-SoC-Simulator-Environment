#!/bin/bash
#
# (C) 2026 Nokia
# Licensed under the GNU General Public License v2.0 only
# SPDX-License-Identifier: GPL-2.0-only


# Minimal QEMU config with SSH access to the VM
# Uses user-mode networking with port forwarding for SSH (host port 10022 to guest port 22)

find_free_port() {
    local base_port=$1
    local increment=${2:-1}
    local port=$base_port
    
    if command -v netstat &> /dev/null; then
        local isfree=$(netstat -taln | grep $port)
        while [[ -n "$isfree" ]]; do
            port=$((port+increment))
            isfree=$(netstat -taln | grep $port)
        done
    elif command -v ss &> /dev/null; then
        local isfree=$(ss -taln | grep $port)
        while [[ -n "$isfree" ]]; do
            port=$((port+increment))
            isfree=$(ss -taln | grep $port)
        done
    else
        echo "Error: Neither netstat nor ss command found" >&2
        return 1
    fi
    
    echo "$port"
}

BASE_PORT=10022
INCREMENT=1

port=$(find_free_port $BASE_PORT $INCREMENT)
echo "Usable Port: $port"
echo "$port" > $TSS_DROPBOX_DIR/ssh_port

qemu-system-riscv64 \
    -m 1024 -cpu rv64 -smp cores=1 -nographic \
    -machine virt-tss \
    -bios $TSS_OS_DIR/fw_jump.bin \
    -kernel $TSS_OS_DIR/TSS_Image -append 'root=/dev/vda rw rootwait' \
    -drive if=none,id=rootfs,file=$TSS_OS_DIR/tss_rootfs.ext4,format=raw \
    -device virtio-blk-device,drive=rootfs \
    -fsdev local,id=r,path=$TSS_DROPBOX_DIR,security_model=none \
    -device virtio-9p-device,fsdev=r,mount_tag=dropbox \
    -device virtio-net-device,netdev=net0 \
    -netdev user,id=net0,hostfwd=tcp::$port-:22
