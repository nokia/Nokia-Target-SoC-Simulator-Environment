<!--
(C) 2026 Nokia
SPDX-License-Identifier: GPL-2.0-only
-->

Now that we've established the basic workings of endpoints and transactions, it's time to declare a proper register interface.

# Creating a register interface

Usually, the first step in making a new TSS model — or wrapping an existing model for use within the TSS — is creating a register interface.

Most IP blocks have register interfaces through which the RISC-V 64 main processor configures them. As such, they have an endpoint in TSS address space zero, which corresponds to the data bus of the CPU.

Register interfaces can be created in many different ways, depending on the modeling language and environment. For example, a model implemented in SystemC will probably rely on a bus interface to carry read and write transactions from the CPU to the model, and handle them internally using more or less convenient SystemC methods.

Here, we look at how to create a register interface directly at the TSS level, in a way that is fast, easy, and convenient — and how to model exactly the way an RISC-V 64 CPU "sees" the register interface as part of its memory space.

As part of this exercise, we declare a register interface as a C structure, in a way that can be used directly both in the model C code and in real, production-quality RISC-V 64 C code.

## Declaring a register set as a C struct

In the previous chapter we saw how to create an endpoint handler thread that receives transactions from TSS, and how to obtain the address of the transaction: addressSpace, baseAddress and offset.

We could obviously write the model code using switch-cases or if's that check the offset of the transaction: if the offset is zero, read or write this register; if the offset is eight, read or write that register. But this style of coding is cumbersome and error prone, especially for tracking changes in the register interface. It's better to declare the interface as a struct at the C level and use the struct instead of calculating addresses by hand.

Using structs for this purpose is, in fact, one of the original uses of struct in the C language, and there are ways to guarantee that the struct corresponds to the way hardware uses register addresses in a real system. Later we will see how to use the same struct for register access in target RISC-V 64 code.

First, let's define the registers as a struct of 64-bit words:

```c
// Declare a register interface
typedef struct Ex1RegisterInterface {
  uint64_t component_code;
  uint64_t version_number;
  uint64_t a;
  uint64_t b;
  uint64_t sum;
  uint64_t busy;
} Ex1Registers;
```

Basically, the register interface is just all registers listed one after another. When all registers are the same size, there is no ambiguity about the addresses of the separate registers. Preferably, each register should be 64 bits wide if we are using a 64-bit CPU, but legacy IP may use 32-bit registers. If the IP is new, you have the choice, and there is no RTL in use yet, pick 64 bits.

A `struct` is a C construct used to maintain a collection of variables together in a memory structure where the addresses (offsets) of each variable are unambiguous and follow certain rules. These rules are set by the target operating system's Application Binary Interface (ABI) and the target CPU, which may have limitations on what kind of addressing it can or cannot do.

Specifically, many machines have (or at least used to have) *alignment restrictions*. For example, many architectures require that an 8-byte word be placed on an 8-byte boundary in order for the CPU to access it with a single instruction. Similarly, a 16-bit short word must be placed on a 2-byte boundary: at *even* addresses, whose last bit is zero.

There's a famous example of this. The Motorola 68000 processors used in the first Macintosh computer could not read words from odd addresses and threw a hardware exception every time this happened. As the story goes, early MacOS programmers used to set their word pointers to one, so that if a program used a pointer without initializing it properly, the operating system would drop the system into a debug monitor immediately. The programmers could then examine the state of the system and figure out what had gone wrong.

The point of the story is that there are restrictions on how memory can be accessed, and the closer you get to the hardware, the more you need to think about these issues. If you can choose, use aligned addresses and prefer transfers of full words.

Even if modern processors can find their way around alignment restrictions, IP blocks most probably will not. It would be pointless and inefficient to create hardware constructs that realign registers for things like partial reads. It's a waste of silicon and computing time, and there is no reason to do it — other than being nice to programmers who don't know what they are doing.

## Allocating a register interface

The `struct Ex1RegisterInterface` we just created defines a layout of individual registers with separate names. This is exactly what we need when writing functionality that uses individual registers.

But at the model level we may also need different ways of accessing the registers. We might want to print a list of all register values for debugging, or access the raw memory behind the registers. All of this can be done in C using pointer trickery, but C has a much more elegant way of letting the compiler do the work without us writing pointer arithmetic: a `union`.

```c
// Declare a memory allocation union for the register interface
typedef union {
  Ex1Registers r; // Express as registers
  uint8_t r8[sizeof(Ex1Registers)]; // Express as byte array
  // Express as 32-bit words:
  uint32_t r32[sizeof(Ex1Registers) / sizeof(uint32_t)]; 
  // Express as 64-bit words:
  uint64_t r64[sizeof(Ex1Registers) / sizeof(uint64_t)]; 
} Ex1RegisterMemory;
```

In C, unions are used to declare different ways of accessing the *same memory*. Here, we declare a union Ex1RegisterMemory that allows us to use the registers as a struct of named registers via the name `r`. Three other union members are declared: `r8` to access the register memory as an array of 8-bit bytes, `r32` to access the memory as 32-bit integers, and finally `r64` to access the memory as an array of 64-bit words. Note how the `sizeof` keyword is used to calculate the sizes of the arrays to match the size of the register structure.

Finally, we need to actually allocate the memory for the registers, which we do by simply creating a global variable:

```c
// Allocate memory for the registers
Ex1RegisterMemory ex1;
```

With this done, we can access the registers. Let's look at a few examples. For clarity, here's the complete register definition:

```c
typedef struct Ex1RegisterInterface {
  uint64_t component_code;
  uint64_t version_number;
  uint64_t a;
  uint64_t b;
  uint64_t sum;
  uint64_t busy;
} Ex1Registers;

typedef union {
  Ex1Registers r; 
  uint8_t r8[sizeof(Ex1Registers)]; 
  uint32_t r32[sizeof(Ex1Registers) / sizeof(uint32_t)]; 
  uint64_t r64[sizeof(Ex1Registers) / sizeof(uint64_t)]; 
} Ex1RegisterMemory;

Ex1RegisterMemory ex1;
```
The first register, `component_code`, can be accessed as an individual named register as `ex1.r.component_code`. We can set the value of `component_code` by writing, for example, `ex1.r.component_code = 0x755e0001;`

(I chose 755e because it kind of looks like TSSe, TSS example.)

The memory that stores the `component_code` register value is in the first 8 bytes (bytes 0 to 7) of the register interface, and the individual bytes can be accessed through `ex1.r8[0]` through `ex1.r8[7]`. The next register, `version_number`, is in bytes `ex1.r8[8]` through `ex1.r8[15]`.

The ability to access the registers as 64-bit words is particularly useful, since all of our registers are 64-bit registers. The first register, `component_code`, is `ex1.r64[0]`, and the next register is `ex1.r64[1]`. This provides a convenient way of printing the values of all registers easily:

```c
static void PrintRegisters64(void) {
  for (unsigned i = 0; i < sizeof(ex1) / sizeof(uint64_t); i++) {
    printf("Reg64 %2u: 0x%016lx\n", i, ex1.r64[i]);
  }
}
```

Linux clears all globally allocated data to zeros at program load time, but in the model it's good practice to write some code that sets initial values for the registers, so that they make at least some sense. Here, I set some initial values so that we can examine them when we run our model:

```c
  // Initial values of registers
  ex1.r.component_code = 0x755e0001;
  ex1.r.version_number = 0x00010000;
  ex1.r.a = 0xfedcba9876543210;
  ex1.r.b = 0x0123456789abcdef;
```
<br>


## Writing Setters and Getters for the Registers

Next we must add the ability to write and read the registers. We already have a transaction loop that receives transactions from the TSS server, and we know how to check whether a transaction is a read or a write.

Expressing the register bank memory allocation as a union gives us the opportunity to write generic, clean code for setting and getting register values — without resorting to pointer arithmetic, without handling the registers separately, without knowing the offsets of the separate registers (we let the compiler handle that), and without writing if/else or switch/case control structures.

It might amuse you that after ranting so much about the dangers of using `memcpy`, I'm going to use exactly that. I will allow myself this indulgence, since in this case the benefits actually might outweigh the costs, and I dare say I know exactly what I am doing (at the risk of having to say "oh, how the mighty have fallen" later).

Please study the code below *thoroughly*, until you feel you fully understand what it does:

```c
    if (TssIsWriteTransaction(t)) {
      // Write bytes from the transaction to the register memory
      memcpy(&ex1.r8[t->offset], t->value, t->lengthBytes);
    }
```
First, the transaction is checked to see whether it is a write transaction: someone from the outside is writing into our registers. Now we know that this is a write transaction, and that it is targeting our registers, because the transaction arrives at our endpoint, for which we are writing the handler code.

If our endpoint's size is larger than the size of our register interface, we should check that the offset falls within our register space. But for now, let's assume that the size of our endpoint will ultimately match the size of our register interface, and that all transactions thus fall within it.

Next, in this example, memcpy is used to copy data bytes from the transaction's value into the register space. Now, I've said before that asking memcpy to handle device IO *in RISC-V 64 code* is asking for trouble, but here we are not using memcpy to *create* transactions, we are using memcpy to *handle* transactions. Thus we can maybe afford a tiny amount of inefficiency for the virtue of having safe, clear, and robust code.

The good thing about memcpy is that it can handle transfers of any number of bytes to and from any addresses, whether aligned or not. The bad thing about memcpy is that it more often than not does a byte-by-byte copy. In this code it adds a few nanoseconds to the execution time, which usually is not that big of an issue. But if it were RISC-V 64 code used to read from our model, each byte would *create a separate transaction*, which would be horrible. Please understand the difference.

For reading the registers, we can write a similar handler:

```c
    if (TssIsReadTransaction(t)) {
      // Read bytes from the register memory to the transaction
      t->value[0] = 0; // Clear the first value first
      memcpy(t->value, &ex1.r8[t->offset], t->lengthBytes);
    }
```

Let's start by examining the memcpy parameters closely. The first parameter is the destination *address* of the data to be copied. Since this is a read transaction, we are inserting data into the transaction's value buffer. The value buffer is an array of at least 16 64-bit integers. In the C language, arrays are addresses: the name of an array is a symbol that contains the address of the array. Thus we can use `t->value` as the destination address. For the same effect, we could also write `&t->value[0]`, which gives the address of the first element in the value array, but `t->value` is syntactically cleaner and easier to read.

The second parameter to memcpy is the source address. Here we take advantage of the union representation we declared for the register interface. Accessing the register space as an array of bytes allows us to use the transaction's offset to find the data within the register bank. For example, when the first register is read, the offset is 0. When the second register is read, the offset is 8. Thus `ex1.r8[t->offset]` is the first byte of the desired register, and `&ex1.r8[t->offset]` is its address.

The third parameter to memcpy is the transfer length in bytes. With memcpy this can be any number.

For reading the registers, I added one "extra" assignment: setting the first 64 bits of the transaction's value to zero before doing the memcpy. The reason is that with this code it's possible to read the register space even one byte at a time. I'm not saying that it would be practical, or that it should be done, but the code can handle it. You can read, for example, the third byte of register 2 with a single transaction. Setting all 64 bits of the value to zero before doing the memcpy ensures that the value is "correct" even if all 64 bits are used by the initiator.

We can't expect everyone to be an expert at everything they do, so there's some value in being nice and supporting seemingly crazy stuff such as reading register values one byte at a time. Someone might have a reason for doing it that way — like maybe a tester was written that many years ago or something. But let's avoid it, if possible.

## Benefits of the "memcpy" register handler

Let's summarize the benefits we get from using memcpy to handle register read and write transactions in the model.

First of all, the code is short and reasonably clear. It can handle reads and writes of all registers in the register interface. There's no need to declare reads or writes of separate registers individually. There are no control structures, no ifs or switch-cases to evaluate which register is pointed to. There is no branching in the code. The code is reasonably efficient. There's no fiddling around with pointers. There's no arithmetic done on the offsets. The code supports reading and writing of arbitrary bytes, shorts, or words in the register space. Register offsets are handled by the compiler. If the layout of the register interface changes — registers are moved, added, or removed — no change to the code is needed.

## Testing register access with RISC-V 64

Now, let's compile the ex1 example again and run it with TSS using QEMU to simulate RISC-V 64, and test the register accesses.

Here's the complete ex1.c code so far:

```c
#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include "tss.h"

#define COMPONENT_CODE 0x755e0001
#define VERSION_NUMBER 0x00010000

// Declare a register interface
typedef struct Ex1RegisterInterface {
  uint64_t component_code;
  uint64_t version_number;
  uint64_t a;
  uint64_t b;
  uint64_t sum;
  uint64_t busy;
} Ex1Registers;

// Declare a union for the register interface
typedef union {
  Ex1Registers r; // Express as register struct
  uint8_t r8[sizeof(Ex1Registers)]; // Express as byte array
  uint32_t r32[sizeof(Ex1Registers) / sizeof(uint32_t)]; 
  uint64_t r64[sizeof(Ex1Registers) / sizeof(uint64_t)]; 
} Ex1RegisterMemory;

// Allocate memory for the registers
Ex1RegisterMemory ex1;

static void PrintRegisters64(void) {
  for (unsigned i = 0; i < sizeof(ex1) / sizeof(uint64_t); i++) {
    printf("Reg64 %2u: 0x%016lx\n", i, ex1.r64[i]);
  }
}

int main(void) {
  printf("Starting the journey to greatness.\n");
  TssOpenBridge("ex1");

  TssEndpoint *e = TssCreateEndpoint(
    0,              // Address space: CPU global
    0x17000000,     // Base address
    0x1000,         // Size of address region
    TSS_READABLE | TSS_WRITABLE | TSS_NOTIFICATIONS  // Endpoint flags
  );

  // Initial values of registers
  ex1.r.component_code = COMPONENT_CODE;
  ex1.r.version_number = VERSION_NUMBER;
  ex1.r.a = 0xfedcba9876543210;
  ex1.r.b = 0x0123456789abcdef;

  TssSetObjName(e, "ex1_registers");  // Give the endpoint a name (optional)

  // Get transactions in a loop
  while (1) {
    TssTransaction *t = TssWaitAndGetTransaction(e);

    printf("\nTransaction info:\n");
    printf("Is a read: %s\n",TssIsReadTransaction(t) ? "Yes" : "No");
    printf("Is a write: %s\n",TssIsWriteTransaction(t) ? "Yes" : "No");
    printf("Address space: %lu\n", t->addressSpace);
    printf("Base address: 0x%08lx\n", t->baseAddress);
    printf("Offset: 0x%08lx\n", t->offset);
    printf("Data length: %lu byte(s)\n", t->lengthBytes);

    if (TssIsWriteTransaction(t)) {
      // Write bytes from the transaction to the register memory
      memcpy(&ex1.r8[t->offset], t->value, t->lengthBytes);
    }
    if (TssIsReadTransaction(t)) {
      // Read bytes from the register memory to the transaction
      t->value[0] = 0; // Clear the first value first
      memcpy(t->value, &ex1.r8[t->offset], t->lengthBytes);
    }

    printf("Transaction value[0]: 0x%lx\n", t->value[0]);

    printf("Register state:\n");
    PrintRegisters64();

    TssTargetEndTransaction(t);
  }

  return 0;
}
```

Build and install the code again.

### TSS startup scripts

You can use special TSS startup scripts to automate starting the simulation. Pass the script to `tss-server` when you start it. Here is a simple `ex1.tss` script that starts the ex1 model and an appropriate QEMU configuration:

```
# Example 1 TSS startup file
XTERM_QEMU ${TSS_CONFIG_DIR}/ex1-qemu.sh
XTERM_MODEL ex1
```

This example uses the `XTERM_MODEL` and `XTERM_QEMU` commands to launch the QEMU and model processes in xterm windows. You can also use `BG_MODEL` to launch processes in the background without an xterm window. The `${TSS_CONFIG_DIR}` syntax resolves the `TSS_CONFIG_DIR` environment variable to the directory where TSS configuration files are stored.

For more information about TSS startup scripts, see [TSS Startup](../tss-core/startup.md).

### Endianness

The printout shows the contents of the entire register interface as 64-bit integers. Notice how the layout is little-endian: the first bytes in memory always store the low or "little" end.

Endianness problems are not the issue they once were in computing, because little-endian addressing has largely won.

Processing data as little-endian is objectively simpler than processing data as big-endian, since endianness conversion is free in little-endian. We can see this even in the register getters and setters in our model code. Whether we do 8-, 16-, 32-, or 64-bit transfers, we never need to shift the data around. Pointers point to the little end of the number. Suppose we have an 8-bit byte at address 0. A pointer to the byte has address zero. We can promote the byte to a 16-bit short word by adding another zero at address 1. The pointer still points to zero. Again, we can promote the short word to a 32-bit integer or to a 64-bit integer by adding 2 or 6 more zeros. No matter what the length of the word is, in little-endian addressing the pointer remains the same.

If we were to use big-endian addressing, where address zero holds the big end of the number, we would need to either shift the data or change the pointer value to promote a short integer into a long integer. Likewise, tasks such as reading characters from text files or parsing USB descriptors have similar problems on big-endian architectures. Luckily both the host machines (largely x86) and target machines (largely ARM or RISC-V) are little-endian, so there is no issue. For all intents and purposes, TSS is a little-endian environment.

Following the previous example, experiment with different `devmem` accesses to get a feel for how register accesses work. The `devmem` parameters are address, data length, and write value. If no data length is given, it assumes 32. If no write value is given, `devmem` performs a read.

A few examples:

```
# devmem 0x17000000 64
0x00000000755E0001
# devmem 0x17000008 64
0x0000000000010000
# devmem 0x17000010 64
0xFEDCBA9876543210
# devmem 0x17000018 64
0x0123456789ABCDEF
```
