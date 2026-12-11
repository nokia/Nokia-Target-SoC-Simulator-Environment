#!/bin/bash
#
# (C) 2026 Nokia
# Licensed under the GNU General Public License v2.0 only
# SPDX-License-Identifier: GPL-2.0-only

# QEMU configuration for Example 1
# Uses the tss-bridge device to map the model to QEMU address space
# QEMU config for PCI MMIO example with two ex1 models

qemu-system-riscv64 \
    -m 128M -cpu rv64 -smp 1 -nographic \
    -machine virt-tss \
    -bios $TSS_OS_DIR/fw_jump.bin \
    -kernel $TSS_OS_DIR/TSS_Image \
    -append 'root=/dev/vda rw rootwait console=ttyS0 earlycon=sbi' \
    -drive if=none,id=rootfs,file=$TSS_OS_DIR/tss_rootfs.ext4,format=raw \
    -device virtio-blk-device,drive=rootfs \
    -fsdev local,id=r,path=$TSS_DROPBOX_DIR,security_model=none \
    -device virtio-9p-device,fsdev=r,mount_tag=dropbox \
    -device tss-bridge,name="ex1-bridge",io-addr=0x17000000,io-size=0x1000,io-addr-space=0,debug=1 \
    -device tss-pci-dev,bus=pcie.0,id=test-pci-dev,bar0="MMIO=2:0x20000000:0x100",bar1="MMIO64=8:0x8000000000:0x100",debug=1
