#!/bin/bash
#
# (C) 2026 Nokia
# Licensed under the GNU General Public License v2.0 only
# SPDX-License-Identifier: GPL-2.0-only


# pcie-irq demo QEMU config
# See tss-pci-dev.md for details about the device config

qemu-system-riscv64 \
    -m 1024 -cpu rv64 -smp 1 -nographic \
    -machine virt-tss \
    -bios $TSS_OS_DIR/fw_jump.bin \
    -kernel $TSS_OS_DIR/TSS_Image \
    -append 'root=/dev/vda rw tss_pci_driver.tss_mod_debug=1' \
    -drive file=$TSS_OS_DIR/tss_rootfs.ext4,format=raw \
    -fsdev local,id=r,path=$TSS_DROPBOX_DIR,security_model=none \
    -device virtio-9p-device,fsdev=r,mount_tag=dropbox \
    -device virtio-net-device,netdev=net0 \
    -netdev user,id=net0 \
    -device tss-pci-dev,bus=pcie.0,addr=0x2,id=tss-pci-dev-irq,bar1="PIO=208:0x17001000:0x400",irq="IRQ1=211:0",debug=1 \
    -device tss-pci-dev,bus=pcie.0,addr=0x3,id=tss-pci-dev-msi,irq="MSI=311:0:0x4",debug=1 \
    -device tss-pci-dev,bus=pcie.0,addr=0x5,id=tss-pci-dev-msix,bar0="MSI-X=411:0:0x4",debug=1
