#!/bin/bash
#
# (C) 2026 Nokia
# Licensed under the GNU General Public License v2.0 only
# SPDX-License-Identifier: GPL-2.0-only


qemu-system-riscv64 \
    -m 1024 -cpu rv64 -smp cores=1 -nographic \
    -machine virt-tss,tss-shm-be="testram;testrom;uio-ram;uio-rom",tss-endpoints="1:0x25000000:0x1000:0x970000000000" \
    -bios $TSS_OS_DIR/fw_jump.bin \
    -kernel $TSS_OS_DIR/TSS_Image \
    -append 'root=/dev/vda rw' \
    -drive file=$TSS_OS_DIR/tss_rootfs.ext4,format=raw \
    -fsdev local,id=r,path=$TSS_DROPBOX_DIR,security_model=none \
    -device virtio-9p-device,fsdev=r,mount_tag=dropbox \
    -device virtio-net-device,netdev=net0 \
    -netdev user,id=net0 \
    -device tss-bridge,io-addr=0x20000000,io-size=0x100,map-addr=0x17000000 \
    -object memory-backend-tss-shm,id=uio-ram,size=1M,qemu-address=0x97100000,uio-group=1 \
    -object memory-backend-tss-shm,id=testram,size=1M,qemu-address=0x97000000 \
    -object memory-backend-tss-shm,id=testrom,size=0x1000,qemu-address=0x98000000,read-only=on \
    -object memory-backend-tss-shm,id=uio-rom,size=0x1000,qemu-address=0x98100000,read-only=on,uio-group=1 
