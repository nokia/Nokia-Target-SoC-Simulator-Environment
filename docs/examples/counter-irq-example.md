<!--
(C) 2026 Nokia
SPDX-License-Identifier: GPL-2.0-only
-->

# Counter IRQ Example

This example shows how to use the counter model with interrupts in TSS. The counter counts up to a specified maximum value and generates an interrupt on overflow. The interrupt can be handled by a Linux kernel module. For details about the model, see [Example Counter Model](../models/counter.md).

## Configuration
The TSS startup script for this example is [counter-irq-example.tss](../../config/counter-irq-example/counter-irq-example.tss), and the QEMU launch script is [counter-irq-example-qemu.sh](../../config/counter-irq-example/counter-irq-example-qemu.sh).
The configuration steps are:
1. Decide a TSS address at which to map the counter model endpoint. In this example, we use `0x20000000` with size `0x100`.
2. Map the counter model to an address in QEMU. In this example it is mapped to `0x17000000` in QEMU, demonstrating the use of the `map-addr` property of `tss-bridge`.
3. Configure interrupts in QEMU. You need to set `tss-irq-as` (the interrupt address space) to some value. The model has it hardcoded to 7, so we use that.
4. Add the debugging options `-d tss-irq-be,tss-irq-trace` to the QEMU command line if you want to see the interrupt backend device debug and IRQ trace messages in the QEMU console.


## Running the example
Run `tss-server` with the counter startup script:
```bash
tss-server ${TSS_CONFIG_DIR}/counter-irq-example/counter-irq-example.tss
```
Once booted, configure the counter with, for example, a 5 second period:
```
devmem 0x17000008 64 5        # Set max to 5
```

Then write to the control register to start the counter with the overflow IRQ enabled:
```
devmem 0x17000010 64 9     # Control: START | IRQ_ENABLE
```

If you enabled the debug options in QEMU, you should see the IRQ received in the QEMU console after 5 seconds.
In any case, you should see a tss_irq_driver message when the interrupt occurs. You can check the kernel log with the `dmesg` command:
```
# dmesg | tail -n 5
tss_irq_driver 90c0000.tss-irq-be: TSS IRQ: irq[126]=148
tss_irq_driver 90c0000.tss-irq-be: TSS IRQ: irq[127]=149
tss_irq_driver 90c0000.tss-irq-be: of_iomap: 0x0000000071be9eb1
tss_irq_driver 90c0000.tss-irq-be: comp_code: 0x7550002
tss_irq_driver 90c0000.tss-irq-be: Interrupt Occurred: 22
```

## IRQ handling
This example relies on the generic tss_irq_driver to clear the interrupt. This driver only clears the IRQ and prints a message to the kernel log. In a real model, the model would have a register that the driver writes to in order to clear the interrupt in the model and forward it to tss-irq-be.


## Related documents

* [Example Counter Model](../models/counter.md)
* [TSS Bridge Device](../tss-qemu/tss-bridge.md)
* [TSS IRQ Backend (tss-irq-be)](../tss-qemu/tss-irq-be.md)
