/*
 *  ######  #####  #####
 *    ##    ##     ##
 *    ##    #####  #####
 *    ##       ##     ##
 *    ##    #####  #####
 *
 *          NOKIA
 *   Target SoC Simulator
 *
 * (C) 2026 Nokia
 * Licensed under the GNU General Public License v2.0 only
 * SPDX-License-Identifier: GPL-2.0-only
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdbool.h>
#include <pthread.h>

#include "tss.h"

#define TSS_IRQ_AS 7
#define OVERFLOW_IRQ_NUM 0  // IRQ number used in the transaction
#define PERIOD_IN_SECONDS 1 // Counter period in seconds

// Register bit definitions for control_status register
#define COUNTER_CTRL_START      (1ULL << 0)  // 0 = stopped, 1 = running
#define COUNTER_CTRL_RESET      (1ULL << 1)  // Write 1 to reset counter
#define COUNTER_CTRL_AUTO_RESTART (1ULL << 2) // 0 = stop at max, 1 = auto restart
#define COUNTER_CTRL_IRQ_ENABLE (1ULL << 3)  // 0 = disabled, 1 = enabled

// Register structure for the counter device
typedef struct CounterRegisters {
    uint64_t counter_value;       // Current count value
    uint64_t counter_max;         // Maximum count value
    uint64_t control_status;      // Control and status register
} CounterRegisters;

// Register names for debugging
char *RegisterNames[] = {
    "Counter value",
    "Counter max",
    "Control/Status"
};

// Memory allocation union for the register interface
typedef union {
    CounterRegisters r;                        // Express as registers
    uint8_t r8[sizeof(CounterRegisters)];      // Express as byte array
    uint32_t r32[sizeof(CounterRegisters) / sizeof(uint32_t)];
    uint64_t r64[sizeof(CounterRegisters) / sizeof(uint64_t)];
} CounterRegisterMemory;

// Allocate memory for the registers
CounterRegisterMemory counter;

// Thread control
volatile bool counterThreadRunning = true;

static void PrintRegisters(void);
static void *CounterThread(void *arg);
static void ProcessState(void);
static void HandleCounterOverflow(void);
void SendOverflowIRQ(uint64_t value);

// Print all registers for debugging
static void PrintRegisters(void) {
    unsigned int i;
    for (i = 0; i < sizeof(counter) / sizeof(uint64_t); i++) {
        printf("Reg64 %2u (%16s): 0x%02x : 0x%016lx : %lu\n",
               i,
               RegisterNames[i],
               i * 8,
               counter.r64[i],
               counter.r64[i]);
    }
}

// Process the overall state of the counter
static void ProcessState(void) {
    // Handle reset bit
    if (counter.r.control_status & COUNTER_CTRL_RESET) {
        // Reset counter value
        counter.r.counter_value = 0;
        // Auto-clear reset bit
        counter.r.control_status &= ~COUNTER_CTRL_RESET;
        printf("Counter reset\n");
        return;
    }
}

void SendOverflowIRQ(uint64_t value) {
    static TssTransaction* tr = NULL;
    if (tr == NULL) {
        tr = TssCreateTransaction();
        if (tr == NULL) {
            printf("ERROR: Failed to create IRQ transaction\n");
            return;
        }
    }

    // Prepare the transaction for sending an IRQ to QEMU
    tr->addressSpace = TSS_IRQ_AS;  // Use tss-irq-as from QEMU config
    tr->baseAddress = 0;            // Base address for IRQ is 0
    tr->offset = OVERFLOW_IRQ_NUM;  // IRQ = offset + 128
    tr->lengthBytes = 8;            // Regular 64-bit
    tr->value[0] = value;           // Value 1 to raise the IRQ, 0 to clear it

    TssWrite(tr, TSS_NONBLOCKING); // Send non-blocking write transaction
}

// Handle counter overflow condition - called when counter value >= max
static void HandleCounterOverflow(void) {
    // Set interrupt status if enabled
    if (counter.r.control_status & COUNTER_CTRL_IRQ_ENABLE) {
        printf("Counter overflow interrupt triggered\n");
        SendOverflowIRQ(1);
    }

    counter.r.counter_value = 0;

    if (counter.r.control_status & COUNTER_CTRL_AUTO_RESTART) {
        // Auto-restart the counter
        printf("Counter auto-restarting\n");
    } else {
        // Stop the counter
        printf("Counter stopped due to overflow\n");
        counter.r.control_status &= ~COUNTER_CTRL_START; // Clear start bit
    }
}


// Counter thread function
static void *CounterThread(void *arg) {
    (void)arg;
    uint64_t ticks_to_add = 1;

    printf("Counter thread started\n");

    while (counterThreadRunning) {
        sleep(PERIOD_IN_SECONDS);
        // Check if counter is running
        if (counter.r.control_status & COUNTER_CTRL_START) {
            // Add tick to counter
            counter.r.counter_value += ticks_to_add;
            printf("\rCounter value: 0x%lx\n", counter.r.counter_value);

            // Check for overflow
            if (counter.r.counter_value >= counter.r.counter_max) {
                HandleCounterOverflow();
            }
        }
    }

    printf("Counter thread exiting\n");
    return NULL;
}

int main(int argc, char *argv[]) {
    uint64_t numTr = 0;
    uint64_t addressSpace;
    uint64_t baseAddress;
    pthread_t counter_thread;

    if (TssParseEpbases(argc, argv, &addressSpace, &baseAddress, NULL) == 0) {
        printf("Please provide address information\n");
        return EXIT_FAILURE;
    }

    printf("Starting Counter Model\n");

    if (TssConnect("counter") != S_OK) {
        printf("ERROR: Failed to connect to TSS\n");
        return EXIT_FAILURE;
    };

    TssEndpoint *e = TssCreateEndpoint(addressSpace,   // Address space: CPU global
                                      baseAddress,     // Base address
                                      1024,            // Size of address region
                                      TSS_READABLE | TSS_WRITABLE | TSS_NOTIFICATIONS);

    printf("Counter Model: %lu:0x%lx\n", addressSpace, baseAddress);

    TssSetObjName(e, "counter_regs");

    TssJoinSimulation();

    // Initial values of registers
    counter.r.counter_value = 0ULL;              // Start at 0
    counter.r.counter_max = 1000ULL;             // Default max value
    counter.r.control_status = 0ULL;             // Stopped, no auto-restart, interrupts disabled

    PrintRegisters();

    // Start counter thread
    if (pthread_create(&counter_thread, NULL, CounterThread, NULL) != 0) {
        printf("ERROR: Failed to create counter thread\n");
        return EXIT_FAILURE;
    }

    while (1) {
        TssTransaction *t = TssWaitAndGetTransaction(e);
        numTr++;

        if (t->offset >= sizeof(counter)) {
            printf("ERROR: Invalid register access\n");
            TssSetTransactionError(t, S_ERROR);
            TssTargetEndTransaction(t);
            continue;
        }

        t->deltaTime = 0;

        // Handle register write transactions
        if (TssIsWriteTransaction(t)) {
            // Write the value to the register
            memcpy(&counter.r8[t->offset], t->value, t->lengthBytes);
            t->deltaTime += 1000;
        }
        
        // Process the new state
        ProcessState();

        // Handle register read transactions
        if (TssIsReadTransaction(t)) {
            // Read the value from the register
            t->value[0] = 0UL; // Initialize to zero
            memcpy(t->value, &counter.r8[t->offset], t->lengthBytes);
            // No side effects for reading
            t->deltaTime += 500;
        }

        TssTargetEndTransaction(t);

        PrintRegisters();
    }

    // Clean up (never reached in this example)
    counterThreadRunning = false;
    pthread_join(counter_thread, NULL);

    return EXIT_SUCCESS;
}