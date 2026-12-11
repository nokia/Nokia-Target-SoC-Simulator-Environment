<!--
(C) 2026 Nokia
SPDX-License-Identifier: GPL-2.0-only
-->

# Writing the First TSS Model

Let's go ahead and write our first TSS model.
Go into your `src/models` directory and create a subdirectory named `ex1`. There may already be an `ex1` directory there; in that case you can delete it and rewrite it following this guide, or just read the code.

## Add to CMake

To get started, let's add the new model to the CMake build system. Open the `CMakeLists.txt` file in the `src/models` directory and add the following line to the end of the file:

```cmake
add_subdirectory(ex1)
```

This tells CMake to include the `ex1` directory in the build process. During the *configuration* phase, CMake will look for a `CMakeLists.txt` file in the `ex1` directory and process it. We need to create that file next.

```bash
cd ex1
touch CMakeLists.txt
```

The essential content of the `CMakeLists.txt` file for our first model is as follows:

```cmake
# Set variable TARGET to the name of the model executable
set(TARGET ex1)

# Create an executable called TARGET from ex1.c
add_executable(${TARGET} ex1.c)

# Link the tssapi library to our model
target_link_libraries(${TARGET} tss::tssapi)

# During the install phase, copy the target executable to the installation directory
install(
  TARGETS ${TARGET}
)
```

That's it. Now let's write some C code.

## Initial C code

As a sanity test, let's first write a skeleton C file that has no dependencies on TSS.

Create a new file `ex1.c` under the `src/models/ex1` directory and add something simple to it, like this:

```c
#include <stdio.h>
 
int main(void) {
  printf("Starting the journey to greatness.\n");
  return 0;
}
```

To build and install, we need to run CMake. We can use the convenience script.
```bash
./make-all.sh
```
This automatically reconfigures the build to include our new model.

The model is now installed to the `install/` directory, which is also in `PATH`.
To run our new model, just run:
```bash
ex1
```

Now, let's add some TSS-specific features. The first thing we must do is open a connection to the TSS server. This is done by calling `TssConnect`, which takes a descriptive name as a parameter. This name is used in printouts, dumps, and traces created by TSS, so it should be something that makes it easy for humans to identify the model. The maximum length of the name is 15 characters (15 bytes and a NULL character).

The code should now look like this:

```c
#include <stdio.h>
#include "tss.h"

int main(void) {
  printf("Starting the journey to greatness.\n");

  if (TssConnect("ex1") != S_OK) {
    return 1;
  }

  return 0;
}
```

and when you run it, you get this:

```
Starting the journey to greatness.
[  0.000000][ERROR   ][tssapi    ] shm_open failed for 'tss_objects_v3.473336': No such file or directory
[  0.000000][CRITICAL][tssapi    ] Cannot map shared memory 'tss_objects_v3.473336'
[  0.000000][CRITICAL][tssapi    ] Cannot open connection to TSS. Is tss-server running?
```

This means we have reached the point where the TSS server must be available to continue. We could add our model to the TSS control file and launch the complete simulation to proceed, but let's not do that just yet. Instead, let's start the TSS server manually.

## Starting the TSS server

Let's start a TSS server manually in another terminal window so that we can proceed step by step with minimal hassle, see messages from both your program and the TSS server, and not worry about other aspects of the simulation.
Go to the same tss project directory and source the environment setup script:
```bash
source setup-tss-env
```

Now the `tss-server` binary is in our `PATH` and we can simply run:

```
tss-server
```

Two things in the TSS server window are especially useful. One is the list of TSS objects, which you can update at any time by pressing `Enter`; the other is the various information and error messages the server prints about its operation.

The list of TSS objects is useful for tracking object memory leaks in your model. Typically there are not that many TSS objects live at any given time: one for each model process that is running, one for each endpoint the models have declared, and one for each transaction currently in progress, plus a handful of others that TSS uses internally. In general, the list should be quite short. 100 objects would already be a fairly large simulation. At the time of writing, there is a fixed limit of 1024 objects in the pool.

When you're testing code that creates new transactions, check the list from time to time. If it keeps growing, you have a leak: your transaction objects are not being released or reused properly.

## Testing the connection with the TSS server

With the server running in another window, we can try our `ex1` model again in the first window. As before, give the command `ex1` to start the model:

```bash
# First setup the environment in the new terminal
source setup-tss-env
ex1
```

If you now look at the TSS server window, you will see a new line printed:
```
[  2.533810][INFO    ][ex1       ][620807] Model 'ex1' started with name 'ex1'
```

Since the ex1 code exits immediately without doing anything, there is nothing to show in the TSS object list, but from the TSS server printouts we can see that the connection between the TSS server and the ex1 client was established. The client's process id is also shown, which may be useful in debugging, especially if there are problems with the connection.

From the output of the ex1 model code, you can see that it also prints some additional information. First we get a confirmation that there is a connection to the TSS server and that the object pool is available. The information displayed about the object pool should always be the same.

The TSS API adds an exit handler to your program that cleans up the TSS objects and closes the connection to the TSS server automatically when your model program exits. You can see it printing `Model Cleanup done, exiting`.

Next, let's make the model handle some transactions. For that, we must declare an endpoint and understand address spaces.

## Address Spaces

```mermaid
%% Please use a Markdown wiewer that has Mermaid graph support.
graph LR
subgraph "Address Space 1 (Cmd Bus)"
d[Model 3<br>endpoint visible in<br>the command bus]
end
subgraph "Address Space 0 (Data Bus / RISC-V 64 address space)"
a[QEMU Virtual Machine<br>e.g. RISC-V 64 cluster]
b[Model 1<br>endpoint visible in<br>RISC-V 64 address space]
c[Model 2<br>endpoint visible in<br>RISC-V 64 address space]
end
a --- b
a --- c
b --- d
```
- *TSS endpoints receive transactions that are targeted to address regions inside address spaces. TSS can have an unlimited amount of address spaces, just like an IC can have an unlimited amount of signals that are not directly connected together. Models can declare endpoints in several address spaces.*

---

For our model to be able to receive transactions, it needs to tell the TSS that it wants to receive transactions at some range of addresses. For example, there can be a register interface at some range of addresses where the RISC-V 64 CPU can read and write registers. That would be an easy example of an address range to understand, but it would also be an oversimplification.

Not all signals and buses in an IC are connected to the system's data bus, and thus there are signals that have no address in the RISC-V 64 address space. Furthermore, there can be buses that have their own addresses, more or less completely unrelated to RISC-V 64 addressing, and possibly completely separate from the main system bus.

For example, there may be one data bus or network on chip (NoC) connected to the RISC-V 64 cluster's data interface, and another bus or network on chip that carries commands between different IP blocks, totally unconnected to the data NoC.

There can also be separate buses for things such as AXI streams between different pieces of hardware. They too transfer data that has no addresses in the RISC-V 64 address space. Even if the *data* transferred comes from an address in main memory, the AXI stream port itself has no address. Nobody else can write to that AXI stream port except the DMA engine that is directly connected to it. There is no address the CPU can give for a write operation that would result in the data being routed directly from the CPU to the AXI stream port.

AXI stream inputs are clearly endpoints: they accept incoming transactions. But since we've established that routing transactions to endpoints is based on addresses, how can we assign addresses to endpoints that have no address in the system memory map?

The answer is to use different memory *spaces* for these signals. One memory space is fixed: transactions that originate from the RISC-V 64 CPU cluster — or, in TSS's case, the QEMU virtual machine — always have address space 0. We call this the global address space. Configuration and data NoCs are connected to address space 0. All register interfaces that the CPU can read and write are connected to address space 0.

Other signals — such as other buses, private buses and connections between models, interrupts, individual control signals, and all simulation resources that are not present in the real IC — are declared in address spaces other than 0.

An example of a simulation resource that is not present in the final IC could be a set of stimuli data, such as pcap files, that are loaded to a semirandom address space number by the TSS when the simulation starts. Models can read and write that data as if it were an embedded local SRAM, but it would not be present in the real IC. RISC-V 64 code couldn't access that data, since RISC-V 64 code can only access address space 0.

For now, we just want things that are visible to the RISC-V 64 CPU, so we'll use address space 0 for everything.

## Declaring an Endpoint

Now that we understand the concept of address spaces and know that we must use 0 as the address space for everything visible to the RISC-V 64 CPU, we can add an endpoint to our model.

Address space 0 alone is not enough to make the model visible to the RISC-V 64 processor. The QEMU virtual machine handles some parts of the address space internally, and only some regions inside it are handled by the TSS server. For example, data used for booting the Linux OS and loading programs is handled completely within the QEMU VM, which makes it incredibly fast.

The script below uses the kernel image `TSS_Image` and rootfs `tss_rootfs.ext4` from the directory defined by the `TSS_OS_DIR` environment variable. These images are not included in the repository; you need to provide them yourself (see the [README requirements section](../../README.md#os-images-for-running-the-examples)). Ready-made startup scripts for other configurations can be found in the `config/` directory (see [Getting Started](getting-started.md)).

For an address range to be handled by the TSS, a `tss-bridge` device must be declared in the QEMU command line.

Let's create a new script called `ex1-qemu.sh` with the following properties:
```bash
#!/bin/bash
qemu-system-riscv64 \
    -m 128M -cpu rv64 -smp 1 -nographic \
    -machine virt-tss \
    -bios $TSS_OS_DIR/fw_jump.bin \
    -kernel $TSS_OS_DIR/TSS_Image \
    -append 'root=/dev/vda rw console=ttyS0 earlycon=sbi' \
    -drive file=$TSS_OS_DIR/tss_rootfs.ext4,format=raw \
    -device virtio-net-device,netdev=net0 \
    -netdev user,id=net0 \
    -device tss-bridge,name="ex1-bridge",io-addr=0x17000000,io-size=0x1000,io-addr-space=0,debug=1 

```

These are devices that QEMU places directly onto the simulated RISC-V 64 system bus, so that all accesses to these hardware address ranges are handled by QEMU. There is no merit in having several `tss-bridge` devices, other than that it allows the memory segments routed to TSS to be discontinuous. In a SoC simulation there could be just a single `tss-bridge` region encompassing the whole I/O space of the chip.

So the key requirement is that the memory space you want to receive transactions to must be included in one of the tss-bridge device spaces declared in the QEMU command line, and you must declare a TSS endpoint that claims that address space.

## TssCreateEndpoint()

Finally, we have enough information — and we have built, lost, and rebuilt the courage — to write, with full understanding of what it does, the code that declares an endpoint and tests that it works. Let's use the memory area starting from address 0x17000000 that we just assigned to the tss-bridge device in the QEMU startup script:

```c
#include <stdio.h>
#include "tss.h"

int main(void) {
  printf("Starting the journey to greatness.\n");

  if (TssConnect("ex1") != S_OK) {
    return 1;
  }

  TssEndpoint *e = TssCreateEndpoint(
    0,              // Address space: CPU global
    0x17000000,     // Base address
    0x1000,         // Size of address region
    TSS_READABLE | TSS_WRITABLE | TSS_NOTIFICATIONS  // Endpoint flags
  );

  TssSetObjName(e, "ex1_registers");  // Give the endpoint a name (optional)

  (void)e;   // Cast endpoint to void to avoid unused variable warning

  TssJoinSimulation();  // Wait for all models to be ready

  while (1); // Enter infinite loop

  return 0;
}
```
We need to add a call to `TssJoinSimulation()` to let the TSS server know we have created our endpoints. This function waits for other models to create their endpoints and ensures that the simulation doesn't start until all models are ready.
We added an infinite loop `while (1);` before the `return 0;` so that the ex1 model stays running, giving you time to view the updated list of objects in the tss-server window. Hit `Enter` to refresh the object info and type `e` to display more details about the endpoint.

```
[  1.252324][INFO    ][tssapi    ] List of TSS objects:
[  1.252433][INFO    ][tssapi    ]   0: TssServerProcess tss-server 0@0x774d9a0c6260
[  1.252441][INFO    ][tssapi    ]   1: Generic unnamed 1@0x774d9a0c64c8
[  1.252445][INFO    ][tssapi    ]   2: TssProcess ex1 2@0x774d9a0c6730
[  1.252448][INFO    ][tssapi    ]   3: TssEndpoint ex1_registers 3@0x774d9a0c6998
[  1.252463][INFO    ][tssapi    ]   Total objects: 4

? + <enter> = server command help

> e
 3:  0:0x17000000:0x1000  Flags: 0x1f  Sizes: 0xf
```
The printouts from the TSS server might vary from version to version, but here we can see the new objects 2 and 3. Object 2 holds information about the process that hosts ex1, and object 3 holds the endpoint that is listening for transactions at address 0x17000000.
The string given when registering the model process with `TssConnect()` is assigned to the process type object 2, and the name we set for the endpoint appears in object 3.

## Handling transactions

Now that we have an endpoint capable of receiving transactions and a QEMU configuration for sending transactions to it, let's test it.

To start QEMU, simply run `ex1-qemu.sh` with the tss-server and the ex1 model running in the background:
```bash
./ex1-qemu.sh
```
You should see a typical, though perhaps faster than normal, Linux boot log. The Linux image (provided by you, see above) is a very minimal buildroot image. The username should be "root".


Note: QEMU will not start if tss-server is not running.

Since Linux processes use virtual memory, and we need to access the physical memory address where the tss-bridge MMIO (memory-mapped I/O) device has been mapped, we use `devmem`. The `devmem` utility allows direct access to physical memory by mapping it into user space, bypassing standard memory protection. This requires root privileges — which we have, since we just logged in as root — and that `devmem` access to memory has not been disabled in the Linux kernel. Accesses to system DRAM are usually forbidden in the kernel, but accesses to I/O regions are allowed. The Linux kernel flag STRICT_DEVMEM_ACCESS must be disabled in order to access system DRAM memory using `devmem`. By reading and writing to the physical address range assigned to the tss-bridge device, we can interact with our TSS model from within the QEMU virtual machine.

Let's try writing a 64-bit value '1' to 0x17000000 to our model from QEMU:
```
# devmem 0x17000000 64 1
```

Running this command should make devmem hang, and after waiting a few seconds you should see a "Bus Error" printed as a result. Let's take a look at the terminal where we have tss-server running:
```
***** DETECTED STUCK TRANSACTION

  Transaction object: 5
  Write Transaction
  Flags: 0x4001b
  Address space: 0
  Base Address: 0x17000000
  Offset: 0x0
     -> Target Address: 0x17000000
  Length bytes: 4

  Initiator: 4
  5: TSS object 4@0x7732d34cec00 type:p tss-qemu.517566.0
***** TRANSACTION KILLED
```

The transaction was initiated, but it got "stuck". This is because our endpoint doesn't do anything with the transaction, so the server killed it after a timeout. Let's fix that.

```c
#include <stdio.h>
#include "tss.h"

int main(void) {
  printf("Starting the journey to greatness.\n");

  if (TssConnect("ex1") != S_OK) {
    return 1;
  }

  TssEndpoint *e = TssCreateEndpoint(
    0,              // Address space: CPU global
    0x17000000,     // Base address
    0x1000,         // Size of address region
    TSS_READABLE | TSS_WRITABLE | TSS_NOTIFICATIONS  // Endpoint flags
  );

  TssSetObjName(e, "ex1_registers");  // Give the endpoint a name (optional)

  TssJoinSimulation();  // Wait for all models to be ready

  // Get transactions in a loop
  while (1) {
    TssTransaction *t = TssWaitAndGetTransaction(e);
    printf("Whee! Got a transaction!\n");

    TssTargetEndTransaction(t);
  }

  return 0;
}
```

Ok. Let's look at the code. What we have here is a proper message handler loop. Whatever is written inside the `while (1) {...}` loop is repeated over and over again until the end of the simulation.

The loop looks like it never ends — the loop condition of (1) is always true — but opening the TSS bridge connection installs an exit handler, which allows TSS to close the model process remotely when the simulation ends.

Inside the handler loop we do what's necessary for handling transactions for a single endpoint. First we call `TssWaitAndGetTransaction(e)` to get transactions for the endpoint `e`. Then we do something with the transaction — or don't — and finally we call `TssTargetEndTransaction(t)` to make TSS return the transaction to the initiator and allow the initiator thread to continue.

Let's try writing to the model again. You can stop the model by hitting `Ctrl + C` in the model terminal window.
Remember to build your model again.

Now running the same devmem command should work, and you should see your model print:
```
Whee! Got a transaction!
```

## Returning a read value from a model

When a new TssTransaction object is created, it gets the value of all zeroes by default. But if a transaction is reused, as is recommended for efficiency's sake, then the value might not change between transactions if you don't set it each time in your model code.

Let's modify our model to return the value 0x42 whenever any 'register' is read, by writing it to the `value` array of the transaction object:
```c
  while (1) {
    TssTransaction *t = TssWaitAndGetTransaction(e);
    printf("Whee! Got a transaction!\n");

    t->value[0] = 0x42;

    TssTargetEndTransaction(t);
  }

```

Now, when you try the devmem command, you get the correct result!

```
# devmem 0x17000000
0x00000042
```

As you can see, devmem defaulted to a 32-bit read since we didn't specify the width.


## Transaction details

Let's examine the transaction in a little more detail, and write a few more lines to our transaction handler to print some basic information that TSS gives our model about the transaction.

```c
  while (1) {
    TssTransaction *t = TssWaitAndGetTransaction(e);
    printf("\nTransaction info:\n");
    printf("Is a read: %s\n",TssIsReadTransaction(t) ? "Yes" : "No");
    printf("Is a write: %s\n",TssIsWriteTransaction(t) ? "Yes" : "No");

    printf("Address space: %lu\n", t->addressSpace);
    printf("Base address: 0x%08lx\n", t->baseAddress);
    printf("Offset: 0x%08lx\n", t->offset);
    printf("Data length: %lu byte(s)\n", t->lengthBytes);
    printf("Value: 0x%lx\n", t->value[0]);

    t->value[0] = 0x42;

    TssTargetEndTransaction(t);
  }
```
Recompile and run the model again, and then give the same devmem command in QEMU:

```
devmem 0x17000000
```

Looking at the ex1 window, we now see some information about the transaction:

```
Transaction info:
Is a read: Yes
Is a write: No
Address space: 0
Base address: 0x17000000
Offset: 0x00000000
Data length: 4 byte(s)
Value: 0x0
```

The transaction object's flags were examined first to determine whether the transaction was a read or a write. It can be either, since we configured our endpoint to accept both reads and writes by setting the flags `TSS_READABLE` and `TSS_WRITABLE`.

If you need to handle reads and writes in separate threads, you can declare two TSS endpoints: one without the TSS_WRITABLE flag and another without the TSS_READABLE flag. Then use two separate threads to wait for events on these two endpoints. To make this easier for you, the TSS API has a helper function `TssCreateEndpointHandler()` that creates a listener thread automatically and sets a callback function, so that you don't have to mess with POSIX threads yourself.

The transaction was a read since it only had the TSS_READABLE flag set.

Now would be a good time to experiment and see how changing the devmem command affects the transaction. Try adjusting the address, width, and value parameters.

## Transaction address

Next, let's take a look at the transaction address. This is given as three separate values: address space, base address and offset.

The address space is zero, meaning that this is an address in the "global" address space, which is accessible by the main RISC-V 64 processor subsystem. As we've noted before, there can be any number of address spaces in TSS, which can be used for various purposes such as signaling other models, handling interrupts, transferring data between models, or designating address spaces for SRAMs that are not connected to the main CPU bus. Two address spaces are universally designated by the core TSS group: address space zero is the main address space, which is visible to the RISC-V 64 CPU, and address space one is the address space of the Command Network-on-chip, if such a NoC exists in the chip to be simulated. Others can be freely chosen on a chip-by-chip basis.

The base address corresponds to the base address of the endpoint that receives the transaction. When TSS routes the transaction, it examines the list of declared endpoints. TSS calculates a global address as the sum of baseAddress and offset and sees if it falls within any endpoint. Then TSS subtracts the endpoint's base address from the global address to get an offset. TSS modifies the addresses set in the TssTransaction object so that the base address and offset correspond to the endpoint correctly.

A real hardware IP block typically just sees the offset, since any higher bits of the address are typically discarded by the system bus or NoC: a 64 kilobyte SRAM only has 16 address lines and can only see an address between zero and 65535. This is the offset.

## Data length

Next we see the data length. This is given in bytes, so a value of 8 means it's a 64-bit transaction and the initiator expects 8 bytes of value.

For efficiency's sake, any unnecessary anding, masking, trimming or shifting of **register values** should be avoided, unless it is known that not doing so would result in data corruption. It should be part of the chip's and IP block's architectural design that there is no ambiguity in word width transactions.

As we mostly use 64-bit processors (processors whose native word width is 64 bits), all registers should be placed on 64-bit boundaries, meaning that register base addresses should be divisible by 8, even for a shorter register. We're not going to run out of address space in the register interface. And when a register's value is read, it should be represented in TSS models and transactions as a 64-bit integer, even if it is an 8, 16, 32 or 40-bit value. The higher bits should be disregarded or zeroed, whichever is the simplest natural way to write the code.

If you're asked the value of a register, give the value of the register. It's as simple as that. Typically there should be no reason to even check the data length.

Unless you're specifically modeling buses, DMAs, sub-word transfers or endianness garbage, don't mess around with transfer widths. Just set lengthBytes to a correct value when you initiate a transaction, and don't expect the target model to trim the reply to the requested length. As the writer of the initiator, do that yourself if not doing it would result in data corruption.

Don't change lengthBytes when responding to a transaction. The initiator is not expecting lengthBytes to change during the transaction.

If you're an initiator, read registers as whole words from the address of the register. Unless you really know what you are doing and know that the model supports it, don't attempt fancy tricks like reading a 32-bit register as four separate one-byte reads from offsets 0, 1, 2, and 3. The model might not support it. Do a word-length read from the register's address; it has the best likelihood of working correctly.

We're first and foremost aiming for efficiency and code simplicity in TSS. **It must be allowed to write the simplest code possible for any model in TSS; to reply with a register value if asked for a register value.** Don't expect anyone else to do the dirty work for you. Even if you initiate a one-byte question, don't expect to receive a one-byte response. Don't expect the other bytes to be zero.

Block data transfers are another matter. There, do what's necessary and try to use transfers as wide as possible and practical.

It's reasonable to expect that a register wider than 64 bits can be read or written as a sequence of separate 64-bit transfers. But a case that requires special thought is registers that are wider than 64 bits and whose atomicity is critical, for example a 128-bit timer / counter. Only single transactions are atomic, so a 128-bit counter should really be read as a 128-bit (16-byte) transaction. For the model this is trivial — TSS always supports transactions whose data is at least up to 1024 bits — but for the RISC-V 64 code it's a tightrope walk to get the software done correctly, as compilers, libraries and CPU cores are often different and incompatible. More on wide transactions later.


## C memcpy may lead to trouble

Unfortunately, the classic C way of doing block transfers with `memcpy` often does exactly what we don't want. Some implementations of `memcpy` transfer everything as a sequence of char-width reads and writes, and on most hosts a char is 8 bits. The reason is often that source or destination buffers may or may not be aligned to 64-bit word boundaries. And if you pass parameters such as void pointers or char pointers, whose alignment is not known, to a memcpy call, the compiler may have no other choice than to emit a dumb byte-copy loop. If this is used to read registers, things can go horribly wrong.

Unless you know exactly what you are doing, using memcpy in RISC-V 64 code for device input and output is generally asking for trouble. In the best case it may be grossly inefficient, using 8 transfers instead of one on a 64-bit machine, and in the worst case it completely fails register bank transfers, zeroing out all except the least significant byte in each register. At the very least, if you insist on using memcpy, declare your local buffers as arrays of uint64_t so that they have the best chance of being aligned and the compiler has the best chance of outputting code that works. You should also study your (GCC) compiler's `packed` and `align` attributes.

## Transaction value

The admittedly very simple code prints the value of the transaction as a single 64-bit value. Here it shows the value 0x42, which might seem strange. We are, after all, doing a read, so why is it 0x42? Simply because I did a read earlier, the previous read value was 0x42, and the transaction object is reused for efficiency purposes.

When you try it yourself, you might get zero as the value the first time you use devmem to read from the model, and 0x42 the second time.

A "proper" implementation of displaying the transaction value would examine the data length and print out a value that is between 1 and 128 bytes long. With a smile, I say the same as many university professors do: this is left as an exercise to the reader.
