#!/bin/bash
#
# (C) 2026 Nokia
# Licensed under the GNU General Public License v2.0 only
# SPDX-License-Identifier: GPL-2.0-only


# QEMU configuration for Example 1
# Uses the tss-bridge device to map the model to QEMU address space

#


qemu-system-riscv64 \
    -m 128M -cpu rv64 -smp 1 -nographic \
    -machine virt-tss \
    -bios $TSS_OS_DIR/fw_jump.bin \
    -kernel $TSS_OS_DIR/TSS_Image \
    -append 'root=/dev/vda rw console=ttyS0 earlycon=sbi' \
    -drive file=$TSS_OS_DIR/tss_rootfs.ext4,format=raw \
    -fsdev local,id=r,path=$TSS_DROPBOX_DIR,security_model=none \
    -device virtio-9p-device,fsdev=r,mount_tag=dropbox \
    -device virtio-net-device,netdev=net0 \
    -netdev user,id=net0 \
    -device tss-bridge,name="ex1-bridge",io-addr=0x17000000,io-size=0x1000,io-addr-space=0,debug=1 






