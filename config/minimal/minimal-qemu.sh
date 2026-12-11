#!/bin/bash
#
# (C) 2026 Nokia
# Licensed under the GNU General Public License v2.0 only
# SPDX-License-Identifier: GPL-2.0-only


# Minimal QEMU config for a baseline VM
# Uses tss-linux images
# Shared directory called dropbox is added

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
    -netdev user,id=net0
