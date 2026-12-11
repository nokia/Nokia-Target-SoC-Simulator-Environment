#!/bin/bash
#
# (C) 2026 Nokia
# Licensed under the GNU General Public License v2.0 only
# SPDX-License-Identifier: GPL-2.0-only


# QEMU config for counter.tss example
# Uses tss-bridge device to map a memory-mapped I/O region for it
# TSS address space 7 is used for interrupts

qemu-system-riscv64 \
    -m 1024 -cpu rv64 -smp cores=1 -nographic \
    -machine virt-tss,tss-irq-as=7 \
    -bios $TSS_OS_DIR/fw_jump.bin \
    -kernel $TSS_OS_DIR/TSS_Image \
    -append 'root=/dev/vda rw' \
    -drive file=$TSS_OS_DIR/tss_rootfs.ext4,format=raw \
    -fsdev local,id=r,path=$TSS_DROPBOX_DIR,security_model=none \
    -device virtio-9p-device,fsdev=r,mount_tag=dropbox \
    -device virtio-net-device,netdev=net0 \
    -netdev user,id=net0 \
    -d tss-irq-be,tss-irq-trace \
    -device tss-bridge,io-addr=0x20000000,io-size=0x100,map-addr=0x17000000
