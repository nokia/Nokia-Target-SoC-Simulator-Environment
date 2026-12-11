<!--
(C) 2026 Nokia
SPDX-License-Identifier: GPL-2.0-only
-->

# TSS Shared Memory Example

This example demonstrates how to create and use shared memory (RAM, ROM, NVRAM) in TSS.
For details about the commands, see [TSS Startup Scripts](../tss-core/startup.md).

## About TSS Shared Memory
You can access the same RAM, ROM, and NVRAM regions in two ways:

1. **Transactions** — post reads and writes to an address and address space (what this example does with `tss-initiator`). Custom models can do the same with the normal transaction APIs.
2. **Direct pointers** — obtain a host pointer (`TssGetSharedMemoryPtrByName` or `TssGetSharedMemoryPtr`) and read or write the mapping directly. This is the usual approach in models for bulk data and is much faster than per-word transactions. See [Transaction-level simulation](../tutorial/transaction-level-simulation.md).

Models can also create regions at runtime with `TssCreateSharedMemory()`. Related query APIs:

- `TssGetSharedMemoryBaseAddress`
- `TssGetSharedMemorySize`
- `TssGetSharedMemoryPtrByName`
- `TssGetSharedMemoryPtr`

## Configuration
The configuration file [shared-mem-example.tss](../../config/shared-mem-example/shared-mem-example.tss) creates three shared memory regions: RAM, ROM, and NVRAM.

## Testing
First, create the files that the configuration file specifies for ROM and NVRAM:
```bash
touch ${TSS_MEM_DIR}/test_nvram_file
touch ${TSS_MEM_DIR}/test_rom_file
```

Next, write `0xdeadbeef` in big endian to the ROM file, since it cannot be written to in TSS later:
```bash
echo -n -e '\xde\xad\xbe\xef' > ${TSS_MEM_DIR}/test_rom_file
```

Then run the simulation:
```bash
tss-server ${TSS_CONFIG_DIR}/shared-mem-example/shared-mem-example.tss
```

With tss-server running in the foreground, type `m + Enter` to list the shared memory blocks:
```
List of TSS data blocks:
0 : RAM    test_ram   0:0x40000000:0x1000
0C: RAM    test_ram   0:0x40000000:0x1000
1 : NVRAM  test_nvram 0:0x15000000:0x200
1C: NVRAM  test_nvram 0:0x15000000:0x200
2 : ROM    test_rom   2:0x5000:0x100
2C: ROM    test_rom   2:0x5000:0x100
3 total objects
```
The 'C' suffix stands for 'Cache'. Each shared data block is cached locally by each process, and the cache is validated whenever the data block configuration changes.

Use `tss-initiator` to read and write the memories. For example, first read 64 bits from ROM:
```bash
tss-initiator 2 0x5000 0 64 R N
```

The output is displayed in little-endian format:
```
0 : 0x00000000efbeadde
```

Now write some data to RAM:
```bash
tss-initiator 0 0x40000000 0 64 W N 0x1122334455667788
```
Then read it back:
```bash
tss-initiator 0 0x40000000 0 64 R N
```

The output should be:
```
0 : 0x1122334455667788
```

Finally, write some data to NVRAM:
```bash
tss-initiator 0 0x15000000 0 64 W N 0xba5eba11
tss-initiator 0 0x15000000 8 64 W N 0xdeadbeef
```

Now stop the tss-server with `Ctrl-C` or `q + Enter` and check the contents of the NVRAM file:
```bash
hexdump -C ${TSS_MEM_DIR}/test_nvram_file
```
The output should be:
```
0000000 ba11 ba5e 0000 0000 beef dead 0000 0000
0000010 0000 0000 0000 0000 0000 0000 0000 0000
```
