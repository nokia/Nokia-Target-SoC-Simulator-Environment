<!--
(C) 2026 Nokia
SPDX-License-Identifier: GPL-2.0-only
-->

# Writing Model Action Code

Now that we have established a register interface to our model, we can proceed to write action code for the model.

In computing terminology, model actions are called 'side-effects' from the CPU's point of view. Specifically, they are the side effects of the CPU performing reads and writes.

Normal memory has no side effects. Words written to memory are written to memory; words read from memory are read from memory, and that's it.

Computational hardware, in contrast, does have side effects. For example, writing to a control register of a signal processing block may trigger the block to perform a Fourier transformation on input data.

Handling the concurrency of these kinds of operations is the key to making efficient and robust simulations. It is often a tradeoff between speed and simplicity.

## Blocking and non-blocking transactions

The simplest approach is to perform the computation as part of the transaction. You receive a transaction — a write to a control register that causes a Fourier computation — you perform the computation, and then you finish the transaction. This is called '*blocking*': the initiator is blocked from doing anything else while the model performs the calculation.

The alternative is to note the request to perform the computation, remember it, and end the transaction immediately, allowing the initiator to continue its operation. The computation is then started, possibly in another thread. This is called '*non-blocking*'.

Blocking transactions are simple and safe to write. There is no ambiguity between what the initiator does and what the model does, and both see the same state of the system while the computation is in progress — the initiator is not looking; it is blocked during the computation that changes the model's state.

Blocking transactions behave much as if they ran in a single thread. Indeed, in some simulation environments, notably SystemC, blocking transactions are handled in a single thread, and blocking transactions are function calls that return when the transaction is complete.

The drawback of blocking transactions is that they may not allow concurrent multiprocessing to take place while a transaction is being processed. Non-blocking transactions allow the initiator to continue more or less immediately after posting the transaction.

For writes, non-blocking transactions are relatively straightforward. An initiator posts a write transaction containing address and data, and the system handles it as it sees fit. Some environments provide a callback for post-transaction result codes, but these are irrelevant from a purely functional point of view.

From the RISC-V 64 CPU's point of view, we are limited to what a CPU and its local bus can do. For writes, the CPU sets address and data, asserts write, and that's it — done in less than a nanosecond.

For reads, the CPU sets a read address and asserts read. There may be a couple of wait cycles to account for bus delays, but largely whatever data is present at that read address arrives more or less immediately — in nanoseconds at most.

Compare this to creating a transaction from a CPU's read or write. We have QEMU simulating the RISC-V 64 CPU. The CPU performs a read. The read is handled by the Nokia TSS bridge driver inside QEMU. The TSS bridge uses the tss client API to create a read transaction and post it. TSS API code finds an endpoint to handle the transaction, notifies the model, and waits for a reply.

Whether what happens next bears any resemblance to real life is up to the model. QEMU is doing a memory read and expects a value before it can proceed. The TSS bridge has posted a transaction by calling TssPostTransaction, and that must return a value to the TSS bridge before QEMU and the RISC-V 64 CPU can proceed.

If the read result is complex to calculate, the model may choose to calculate the result and then pass it in the transaction value. This is simple and safe, but completely different from what happens in real life. In real life, the RISC-V 64 CPU does not stop its execution for the duration a model takes to perform a Fourier transform — but that is what happens if the model chooses to do it this way.

We can set the transaction's deltaTime to indicate that it actually took the time of a million CPU cycles, making the time calculations more in tune with reality, but what should then be done with those cycles? From the CPU's point of view, the whole calculation happened within the read cycle. Typically they would be wasted, but that too is not what happens with real hardware.

It is much better to end the transaction as soon as possible and take a note that the calculation needs to be done. This is much more in tune with real hardware. The CPU sets a control register, the model starts the processing, and the CPU does something else — perhaps running in a loop and polling a status register for whether the calculation is ready. Then it reads the results from a data register or from a memory buffer.

There are different ways, with varying degrees of complexity, to do this in a model. Let's explore the simple ones.

The simplest way is to run the computation algorithm inside the transaction, fully blocking the initiator.

First, let's choose what kind of computation our model performs. To get a feel for running code that takes increasing amounts of time, let's make our model do a multiplication in a decidedly inefficient way: it will add register a to register sum b times in a loop. This way we can make it use different amounts of real simulation time by choosing different values for b.

## Trivial blocking action code

Here is a slightly modified ex1.c. I've removed some of the prints, adjusted the initial values of the registers, and added the action code into the transaction handler.

```c
    if (TssIsWriteTransaction(t)) {
      // Write bytes from the transaction to the register memory
      memcpy(&ex1.r8[t->offset], t->value, t->lengthBytes);
    }

    // Calculates product = a * b in a loop if busy is set to 1, then clears busy
    if (ex1.r.busy == 1) { // Calculation requested
      ex1.r.product = 0;
      for (uint64_t i = 0; i < ex1.r.b; i++) {
        ex1.r.product = ex1.r.product + ex1.r.a;
      }
      ex1.r.busy = 0;
    }
  
    t->deltaTime = ex1.r.b * 100;  // This took 100 ps per cycle 

    if (TssIsReadTransaction(t)) {
      // Read bytes from the register memory to the transaction
      t->value[0] = 0; // Clear the first value first
      memcpy(t->value, &ex1.r8[t->offset], t->lengthBytes);
    }

    TssTargetEndTransaction(t);
```

In the transaction handler, writes are handled first. Then the `busy` register is checked. If a 1 is written to the `busy` register, we perform the calculation and restore the `busy` register to zero after finishing. Finally, deltaTime is adjusted for time bookkeeping purposes; this has no impact on the time it actually takes to run the loop.

Then let's test the code by writing increasing numbers to the `b` register and running the computation.

```bash
devmem 0x17000018 64 77777
devmem 0x17000028 64 1 
devmem 0x17000018 64 777777
devmem 0x17000028 64 1 
devmem 0x17000018 64 77777777
devmem 0x17000028 64 1 
devmem 0x17000018 64 777777777
devmem 0x17000028 64 1 
devmem 0x17000018 64 7777777777
devmem 0x17000028 64 1 
```

You should see a very clear change in how much time it takes to run the action code. In the first cases, devmem returns almost immediately, but the last case takes more than 10 seconds when I run it. Simulation time depends on the CPU load and the performance of the computer running the simulation.

You can experience the time it takes to run the simulation by observing how long it takes for the command prompt to return after writing the 1 to the `busy` register at 0x1700028. Experiment with your computer to find a suitable value that takes a few seconds to simulate.

## Slightly less blocking action code

Let's make a simple modification to the action code and change it to run *after* calling `TssTargetEndTransaction()`, which closes the transaction:

```c
    if (TssIsWriteTransaction(t)) {
      // Write bytes from the transaction to the register memory
      memcpy(&ex1.r8[t->offset], t->value, t->lengthBytes);
    }

    if (TssIsReadTransaction(t)) {
      // Read bytes from the register memory to the transaction
      t->value[0] = 0; // Clear the first value first
      memcpy(t->value, &ex1.r8[t->offset], t->lengthBytes);
    }

    TssTargetEndTransaction(t);

    // Calculates product = a * b in a loop if busy is set to 1, then clears busy
    if (ex1.r.busy == 1) { // Calculation requested
      ex1.r.product = 0;
      for (uint64_t i = 0; i < ex1.r.b; i++) {
        ex1.r.product = ex1.r.product + ex1.r.a;
      }
      ex1.r.busy = 0;
    }
  
    t->deltaTime = ex1.r.b * 100;  // DANGEROUS
```

Then try writing a large value for `b` and see what happens.
What you should notice, with a proper number chosen for `b`, is that when you write the 1 to `busy`, devmem returns immediately, but the register contents are not yet printed. In fact, the model is now calculating in the background while the RISC-V 64 code is free to continue. Only when you perform the next transaction, such as writing to `b` again, do you experience a delay. That is because the model has a single thread and it is still busy doing the calculation. The calculation must finish before the model code has its next opportunity to call TssWaitAndGetTransaction(). In the meantime, the transaction is safely enqueued by TSS and nothing bad happens — you just have to wait for the model to become available.

If we use `top` on the host to list running processes, we can see that `ex1` is using a good amount of CPU time.

In fact, `ex1` fully utilizes one CPU on the host machine. But the host machine remains fully functional, and we experience no lag at the QEMU RISC-V 64 command prompt.

This shows the power of TSS and its capability of utilizing several host processors in parallel to run extremely fast! Modern host PCs and servers have a lot of processors. There is a lot of computing power available if we can keep those CPUs filled with tasks and threads to run.

But that is an exercise for a later time; now we must move on. Suffice it to say, a model can have several threads, and the host machine can run several models in several concurrent processes.

In TSS, a model can call TssCreateEndpointHandler() to automatically create parallel threads that handle reads and/or writes to endpoints. The main thread can be used for computation, and you can create several parallel threads to perform parallel computation of parallel execution units. There are no limits, but it does get trickier as parallelism increases. Writing concurrent code has its own difficulties, and deadlocks can easily occur, as we've no doubt learned in concurrent computing classes. Having a single thread handle the model avoids all these problems, and it's a good way for a beginner to start modeling work.

## One last horror

I left a dangerous line of code in the model at the last modification, because it is such an easy mistake to make — and at the C level, when we are aiming for the utmost speed and simplicity, nothing can prevent you from making the same mistake yourself.

When I moved the action code from inside the transaction handler to outside it, after TssTargetEndTransaction(), I forgot to remove the line of code that sets the deltaTime of the transaction.

```c
    // Calculates product = a * b in a loop if busy is set to 1, then clears busy
    if (ex1.r.busy == 1) { // Calculation requested
      ex1.r.product = 0;
      for (uint64_t i = 0; i < ex1.r.b; i++) {
        ex1.r.product = ex1.r.product + ex1.r.a;
      }
      ex1.r.busy = 0;
    }
  
    t->deltaTime = ex1.r.b * 100;  // DANGEROUS
```

Why is that a horrible mistake?

Not only is it utterly nonsensical to set the deltaTime of a transaction *after* calling TssTargetEndTransaction() to close the transaction and return the value to the caller, it is also very, very dangerous.

You should take care to **not** access any of the transaction members after calling TssTargetEndTransaction(). The transaction technically no longer exists, but the memory to which the `t` pointer points is still present, and has almost certainly been reused for another transaction — or (which is worse) for another type of TSS object altogether.

So setting the transaction's deltaTime *after* ending the transaction might very well set the delta time of *another* transaction, or, if a completely different kind of TSS object exists at the reused memory, corrupt that TSS object completely. Not good. Don't do it. Read your code carefully to make sure you don't access the transaction after closing it.

One way to prevent this is to set the `t` pointer to `NULL` after calling TssTargetEndTransaction(). That way you will get a segmentation fault if you mistakenly use it, which is better than corrupting the entire TSS simulation.

I tried it and it works like a charm:

```c
    TssTargetEndTransaction(t); t = NULL; 
```

With the `t = NULL` addition, the model otherwise works fine, but when 1 is written to 0x17000028 to activate the calculation, the model gets a segmentation fault and the TSS simulation terminates.

The current version of tssapi provides a function TssTargetEndTransactionAndClear() that does exactly that: it ends the transaction and clears the `t` pointer to `NULL`.
```c
    TssTargetEndTransactionAndClear(t);
```

This is the recommended way to end a transaction.
