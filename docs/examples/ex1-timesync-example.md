<!--
(C) 2026 Nokia
SPDX-License-Identifier: GPL-2.0-only
-->

# Example 1 with Time Synchronization Example

This example demonstrates how to use the [ex1-timesync model](../models/ex1-timesync.md), which uses TSS time synchronization to simulate realistic hardware timing during multiplication operations.

## Configuration

The TSS startup script for this example is [ex1-timesync-example.tss](../../config/ex1-timesync-example/ex1-timesync-example.tss); it uses the QEMU launch script from the regular ex1 example.

The configuration maps the ex1-timesync model to address space 0 at base address `0x17000000` in TSS, which is then mapped to physical address `0x17000000` in QEMU for Linux access.

The following options are available to configure the TSS server for time synchronization:
```bash
  -i, --time-increment=<pico seconds> Timesync simulation time increment, default: 1000 ps
  -w, --time-wait=<pico seconds>      Timesync host wait time between simulation time increments, default 1000 ps
  -t, --timesync                      Enable timesync support on the server
  -k, --timesync-debug                Enable timesync debug mode
```
The `--timesync` option must be enabled for time synchronization to work.

## Running

The model simulates each multiplication cycle as taking 100 picoseconds, so the calculation completes at `startTime + (100 * b)` picoseconds.

### Quick Multiplication Example

Run the TSS server with default time synchronization settings and the ex1-timesync config:
```bash
tss-server -t ${TSS_CONFIG_DIR}/ex1-timesync-example/ex1-timesync-example.tss
```

In QEMU, set the operands first:
```bash
devmem 0x17000010 64 100    # a = 100
devmem 0x17000018 64 50     # b = 50 (5000 ps simulation time)
```

Then start the calculation with:
```bash
devmem 0x17000028 64 1      # busy = 1
```
This should be virtually instantaneous: the simulation time is only 5 ns, and by default the server increments the time by 1 ns every 1 us of host time.

You can then read the result with:
```bash
devmem 0x17000020 64        # product = 0x1388
```

### Observable Blocking Example

Without modifying the TSS server settings, you can observe the blocking effect in QEMU by running a longer multiplication — change `b` to a larger value:
```bash
devmem 0x17000018 64 100000000  # 100 microseconds simulation time
```
This time the calculation should take around 1 second.
```bash
devmem 0x17000028 64 1
```

## Related documents

* [Example 1 with Time Synchronization Model](../models/ex1-timesync.md)
* [Example 1 Model](../models/ex1.md)
* [TSS Bridge Device](../tss-qemu/tss-bridge.md)
