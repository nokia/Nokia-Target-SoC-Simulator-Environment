<!--
(C) 2026 Nokia
SPDX-License-Identifier: GPL-2.0-only
-->

# Transaction-level simulation

TSS is a transaction level simulator, meaning that it models the interactions between models as transactions. But what does that mean, exactly?

Transaction Level Modeling (TLM) is a key concept in modeling, but it is often misunderstood. TLM is probably the fastest and most economical way to model a complex system — but only if it is understood and used correctly.

TLM means that we model interactions between simulation entities as transactions. Not as signals, not as logic vectors, not as signal transitions, not as transfers on a data bus, clocked or unclocked, synchronous or asynchronous. Not as function calls, and certainly not as magic things that just happen when time passes. Transactions: abstract interactions between two entities. To be clear, almost all of the things in the list above can be represented as transactions, but they are not transactions themselves.

For example, transfers on a data bus can be transactions, but they can also be traffic between a model and its local buffer memories, which is completely private to the model and not relevant for fast simulation of the entire system when we are not that concerned about exact timing. The bus activity is there, but it is not modeled as transactions unless we are specifically interested in the performance of the bus itself — in which case we would actually model the bus as a separate entity and its activity as transactions, at the expense of slowing most simulations to a crawl.

A working strategy for model writers is to separate the bulk of data transfers from the rest of the algorithm. You can do single reads and writes as transactions, but for getting data in and out of the model, you can represent the data transfer in its entirety as a transaction: "please get me a megabyte of data from this address".

When working with RISC-V 64 processors, transactions typically transfer single words. Transferring large amounts of data should be done by declaring pointers that point to model memory. SystemC has a mechanism for this called DMI, direct memory interface. It is one of the key techniques that makes SystemC simulations faster than RTL simulations.

TSS also has a mechanism for obtaining direct pointers to memory that is shared across models: `TssCreateSharedMemory()` and `TssGetSharedMemoryPtr()`. Using shared memory and direct pointers is the way to write fast models, especially when modeling things such as DMA transfers.


## Using virtual machines in simulation

TSS is heavily based on using virtual machines to model CPU environments. Compared to simulating a CPU as a separate unit, a virtual machine encompasses the CPU, memory, virtual peripherals such as disks and communication (ethernet) ports, and is extremely fast to run.

![TSS Blocks](./blocks.png)

TSS currently uses the free QEMU virtual machine to boot the Linux operating system and load firmware.

All normal operations of a normal computer are carried out by the QEMU VM, while the operation of IP blocks specific to us is handled by hardware models. The TSS server carries transactions between QEMU and the models, and also between different models that run in different processes.

<br><br>

## Multiprocessing simulation

TSS is multiprocessing by nature. Modern PC host computers have dozens or even hundreds of CPU cores, and the ability to distribute loads across them is one of the techniques that makes TSS fast.

TSS not only runs the RISC-V 64 cores in parallel; different models can also run in different processes and thus in parallel. TSS uses special shared memory objects to allow parallel models to communicate efficiently with each other.

As TSS is a fully transaction level simulator, separate models are synchronized only by transactions. Otherwise they run decoupled from each other. There are also no central locks or semaphores in TSS. Only models that transact with each other are synchronized with each other; other models can run freely.

<br><br>

## TSS C Application Programming Interface

TSS is written in C. C is the highest common denominator between QEMU and many other language environments that we need to support. In C we can declare data structures and their layout in memory exactly as we need, and this is essential for the multiprocessor operation of TSS. C can also be used directly in C++ and its derivatives such as SystemC, and integrated or connected with shared objects at the Linux ABI level with just about anything, so there is no need to rewrite the API functions for most of the languages that we want to support.

The TSS API is perhaps the most ingenious thing about TSS, because of the way it is written to be completely distributed. What this means is that each model process that uses the TSS has its own copy of the TSS API functions that it can call without blocking any other models running on the same host machine.

Communication between different models that run on the same host machine is done via the SystemV shared memory interface, which is universally supported in all Linux kernels. This allows not only each process to run concurrently, but also the host MMU *hardware* to handle all simple memory reads and writes — even if they occur inside models that are simulated in the TSS environment, and even if they occur in the simulated RISC-V 64 CPU.

Think about it. With TSS you can use simulated SRAM that is inside our simulated SoC with the same speed and efficiency that you have when you access data in your local CPU's cache. You just need to let TSS handle the memory allocation, give you pointers to the allocated memory, and access the memory through those pointers. No transactions. No side effects. Only efficiency.
