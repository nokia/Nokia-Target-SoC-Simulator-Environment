#!/bin/bash
#
# (C) 2026 Nokia
# Licensed under the GNU General Public License v2.0 only
# SPDX-License-Identifier: GPL-2.0-only


# Minimal QEMU config with a TSS endpoint at 0x25000000 mapped to 0x16000000 in QEMU
# Note: tss-endpoints= is not available on RISC-V virt-tss; if this example regresses,
# reintroduce endpoint mapping via a RISC-V-supported mechanism.

qemu-system-riscv64 \
    -m 1024 -cpu rv64 -smp 1 -nographic \
    -machine virt-tss,tss-endpoints="0:0x25000000:0x1000:0x16000000" \
    -bios $TSS_OS_DIR/fw_jump.bin \
    -kernel $TSS_OS_DIR/TSS_Image \
    -append 'root=/dev/vda rw' \
    -drive file=$TSS_OS_DIR/tss_rootfs.ext4,format=raw \
    -fsdev local,id=r,path=$TSS_DROPBOX_DIR,security_model=none \
    -device virtio-9p-device,fsdev=r,mount_tag=dropbox \
    -device virtio-net-device,netdev=net0 \
    -netdev user,id=net0 \
    -d tss-endpoint \
    -device tss-bridge,io-addr=0x25000000,io-size=0x1000 \
    -device tss-bridge,io-addr=0x17000000,io-size=0x1000,map-addr=0x16000000 
    
