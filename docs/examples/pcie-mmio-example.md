<!--
(C) 2026 Nokia
SPDX-License-Identifier: GPL-2.0-only
-->

# TSS PCI Device MMIO Example

This example demonstrates two instances of the Example 1 model with different memory-mapped I/O regions — one in normal 32-bit space and one in high 64-bit space — both connected to a QEMU virtual machine via PCI.

## Configuration
The configuration file [pcie-mmio-example.tss](../../config/pcie-mmio-example/pcie-mmio-example.tss) sets up two instances of the Example 1 model with different `epbases` parameters to specify their memory-mapped I/O regions. It also launches QEMU with [pcie-mmio-example-qemu.sh](../../config/pcie-mmio-example/pcie-mmio-example-qemu.sh).

The `tss-pci-dev` is configured as follows, with 2 MMIO regions, in the QEMU script:

```
-device tss-pci-dev,bus=pcie.0,id=test-pci-dev,name=test-pci-dev,bar0="MMIO=2:0x20000000:0x100",bar1="MMIO64=8:0x8000000000:0x100",debug=1
```


## Run
To run the demo, execute the following command in a terminal:

```bash
tss-server -x ${TSS_CONFIG_DIR}/pcie-mmio-example/pcie-mmio-example.tss
```

## Addresses in Linux

Once Linux has booted, find the actual addresses of the PCI device's BARs (Base Address Registers).
The tss_pci_dev driver prints these addresses to the kernel log at boot:

```
tss_pci_driver 0000:00:02.0: TSS PCI DRIVER:
tss_pci_driver 0000:00:02.0: enabling device (0000 -> 0002)
tss_pci_driver 0000:00:02.0: BAR0 : MMIO: 0x10041000 0x100
tss_pci_driver 0000:00:02.0: BAR1 : MMIO: 0x8000004000 0x100
tss_pci_driver 0000:00:02.0: BAR2 : NONE
tss_pci_driver 0000:00:02.0: BAR3 : NONE
tss_pci_driver 0000:00:02.0: BAR4 : NONE
tss_pci_driver 0000:00:02.0: BAR5 : NONE
tss_pci_driver 0000:00:02.0: No interrupt capabilities detected
```

Alternatively, use the `lspci` command to list PCI devices and their addresses (in hex):

```
$ lspci -v
00:02.0 Unclassified device [00ff]: Nokia Telecommunications oy Device 0755
        Subsystem: Red Hat, Inc. Device 1100
        Flags: bus master, fast devsel, latency 0
        Memory at 10041000 (32-bit, non-prefetchable) [size=256]    <--- MMIO32
        Memory at 8000004000 (64-bit, non-prefetchable) [size=256]  <--- MMIO64
        Kernel driver in use: tss_pci_driver
        Kernel modules: tss_pci_driver
```

## Accessing the registers
You can use devmem to read and write the registers:

```bash
# Accessing the first model (32-bit MMIO)
devmem 0x10041010 64 100    # a = 100
devmem 0x10041018 64 50     # b = 50
devmem 0x10041028 64 1      # start multiplication
devmem 0x10041020 64        # read result = 5000 (0x1388)

# Accessing the second model (64-bit MMIO)
devmem 0x8000004010 64 200    # a = 200
devmem 0x8000004018 64 25      # b = 25
devmem 0x8000004028 64 1       # start multiplication
devmem 0x8000004020 64         # read result = 5000
```
