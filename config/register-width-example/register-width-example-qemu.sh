#!/bin/bash
#
# (C) 2026 Nokia
# Licensed under the GNU General Public License v2.0 only
# SPDX-License-Identifier: GPL-2.0-only


# QEMU launch script for register-width example using tss-bridge device

qemu-system-riscv64 \
    -m 128M -cpu rv64 -smp 1 -nographic \
    -machine virt-tss \
    -bios $TSS_OS_DIR/fw_jump.bin \
    -kernel $TSS_OS_DIR/TSS_Image \
    -append 'root=/dev/vda rw rootwait console=ttyS0 earlycon=sbi' \
    -drive if=none,id=rootfs,file=$TSS_OS_DIR/tss_rootfs.ext4 \
    -device virtio-blk-device,drive=rootfs \
    -fsdev local,id=r,path=$TSS_DROPBOX_DIR,security_model=none \
    -device virtio-9p-device,fsdev=r,mount_tag=dropbox \
    -device tss-bridge,name="register-width",io-addr=0x16000000,io-size=0x10
