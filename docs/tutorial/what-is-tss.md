<!--
(C) 2026 Nokia
SPDX-License-Identifier: GPL-2.0-only
-->

# What is Target simulation

Target simulation means exploring how algorithms, IP blocks, and software would work in the *target environment*, which in our case is the SoC ASIC silicon we are developing. This means using target CPUs and target addresses for data transfers.

The simulator boots the target operating system, such as Linux or FreeRTOS, on the simulated target CPU, and loads kernel drivers and application or test code, so that the execution environment is similar in TSS, FPGA, emulator, or the final silicon.

The target's main CPU runs its native binaries: if it is an RISC-V 64 processor, it runs RISC-V 64 binaries; if it is a RISC-V, it runs RISC-V binaries. Ultimately, DSPs will also run DSP binaries and ASIPs will run ASIP binaries in the simulation, although for these two the transition can be gradual. The models for DSP tiles or ASIP tiles can run X86 code to model their algorithms' operation in the early phases of the project. This may also be practical considering speed and licensing. When real DSP binaries become available, they too will be loaded and simulated as if they were running in the final silicon.

To run in the TSS environment, each model must have an interface that uses target addresses. If your model does not use one natively, it will be provided with a wrapper of some kind.

IP blocks in an SoC architecture typically have a register interface: a set of registers that the main CPU can read and write to configure and control the operation of the IP. They may also use the system buses to read and write global memory, or use DMA to stream data to them.

## Register interfaces

When you write models in a high-level language environment, for example Matlab, you typically would not care about register interfaces. But for real hardware they are the most elemental way for IP blocks to communicate with each other and with the system.

In fact, thinking about register interfaces too early may hinder the development of algorithms and limit your freedom of thought when designing them. So please go ahead and develop your algorithms as you best see fit.

When the time comes to connect your model to the TSS, a register interface can be easily created using C code. Don't be shy about making a register interface that lacks some features or might not be exactly like the final hardware implementation. Just do enough to make the model work well enough to be tested. TSS is all about failing fast: do something, try it, and if it doesn't work correctly, fix it and try again. When it seems to work, do the final implementation.

Don't waste time building the whole thing from the ground up to a final product before testing it. Don't wait for a specification before you start experimenting with the model. An early working model should be the basis for a specification, not the other way around. Modeling should be considered part of writing specifications, not something done afterwards at extra cost.

For the register interface, create a control register that can be written to trigger activities such as starting a calculation. Create another register that can be read to see whether the activity has concluded and whether there have been any errors. The final architecture might use mechanisms such as interrupts or task completion signals to indicate the completion of an operation, but such mechanisms are utterly impractical (read: impossible) to use during early testing, because they require extra infrastructure, other IP blocks, and operating system kernel and driver support to work. Status registers can always be read easily.

For the data parameters your algorithm takes, define address registers that hold the starting address and data length in bytes for every distinct memory block, such as a vector or a matrix, that is either an input or an output of your algorithm. Extra information, such as the size of each element in a vector, is always a good thing to have in a register interface: it makes the software that tests the algorithm more generic and allows checking for errors.

### Typical C wrapper functionality

The TSS API C wrapper publishes the register interface to TSS by declaring a TSS endpoint and an endpoint handler function that gets called when there are reads or writes to the registers. When the control register is written, the C wrapper typically first clears a status register to indicate that the operation is not complete, then acknowledges the control register write to TSS, then copies input data from TSS memory space to the model's memory space, then calls the model algorithm function, then copies all output data from the model's memory space to TSS memory space, and finally sets the status register to an appropriate value reflecting the outcome of the algorithm.

If an interrupt is used, a non-blocking interrupt transaction is then posted to a TSS interrupt endpoint and immediately forgotten about. There are no acknowledgements or anything else that needs to be done or worried about after posting it. The interrupt endpoint could be handled by the host CPU, by another IP block in the system such as a task scheduler, or by nobody at all — for the model, there is no difference. The model just signals that it's done, and that's it, end of story. If interrupts are not used, then the model does nothing after setting the status register.

## Memory transfers are critical for performance

The performance of memory transfers is critical to the speed of the simulation, and care must be taken to streamline them wherever possible. Using a raw pointer to read or write a word of data in an SRAM is between one thousand and one million times faster than using a system-level transaction to do the same.

Digital systems do a lot of data transfers — in fact, that is mostly what they do. While we as designers need to pay a lot of attention to the arithmetic our IP blocks perform, in the machine itself it accounts for only about 5 to 10 percent of what the machine does. The rest is data transfers, and that doesn't even include CPU program code fetching. So it is really important to pay attention to how data transfers are handled: it may make the difference between taking one minute or five hours to simulate your IP.

There should be a clear distinction between address regions used for registers that may have side effects — such as performing a calculation when a control register is written, or evaluating something when a status register is read — and address regions used for pure data with no side effects. In hardware, we could make the hardware perform any kind of side effect based on any access, transfer, or bit state or transition. For example, hardware could automatically perform an algorithm after a certain amount of data is written, but in simulation there is a huge performance difference between simulating memories with no side effects and registers with side effects.

Please don't design hardware that does automatic calculation after data transfers. Please use a control register, or in the absence of a register interface a control signal (std_logic), to trigger the calculation instead. Countless hours, days, and weeks of simulation time will be saved.
