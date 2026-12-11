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
  uint64_t product;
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

// Array of register names for debugging/display purposes
static const char* register_names[] = {
  "component_code",
  "version_number", 
  "a",
  "b",
  "product",
  "busy"
};

static void PrintRegisters64(void) {
  for (unsigned i = 0; i < sizeof(ex1) / sizeof(uint64_t); i++) {
    printf("Reg64 %16s: 0x%016lx\n", register_names[i], ex1.r64[i]);
  }
}

int main(int argc, char *argv[]) {
  printf("Starting the journey to greatness.\n");

  if (TssConnect("ex1_timesync") != S_OK) {
        printf("ERROR: Failed to connect to TSS\n");
        return 1;
  }

  uint64_t addressSpace, baseAddress, sizeBytes;

  if (TssParseEpbases(argc, argv, &addressSpace, &baseAddress, &sizeBytes) != S_ERROR) {
    printf("Parsed addresses: addressSpace=%lu, baseAddress=0x%08lx, sizeBytes=0x%08lx\n",
           addressSpace, baseAddress, sizeBytes);
  } else {
    printf("Failed to parse addresses.\n");
    return 1;
  }

  TssEndpoint *e = TssCreateEndpoint(
    addressSpace,  // Address space: CPU global
    baseAddress,   // Base address
    sizeBytes,     // Size of address region
    TSS_READABLE | TSS_WRITABLE | TSS_NOTIFICATIONS  // Endpoint flags
  );

  // Initial values of registers
  ex1.r.component_code = COMPONENT_CODE;
  ex1.r.version_number = VERSION_NUMBER;
  ex1.r.a = 0;
  ex1.r.b = 0;

  TssSetObjName(e, "ex1_registers");  // Give the endpoint a name (optional)

  TssJoinSimulation();

  // Register this thread for timesync
  if (TssStartSynchronization() != S_OK) {
    printf("Failed to start timesync, too many threads\n");
  }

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

    // Calculates product = a * b in a loop if busy is set to 1, then clears busy
    if (ex1.r.busy == 1) { // Calculation requested
      uint64_t calcStartTime = TssGetCurrentTime();
      ex1.r.product = 0;
      for (uint64_t i = 0; i < ex1.r.b; i++) {
        ex1.r.product = ex1.r.product + ex1.r.a;
      }

      // Calculation will be simulated to take 100 ps per cycle 
      // This blocks until TSS time has moved forward ncycles * 100 ps since starting the calculation 
      TssSynchronize(calcStartTime + ex1.r.b * 100);
      
      // Add to deltaTime even though it is not used for anything
      t->deltaTime = ex1.r.b * 100;

      ex1.r.busy = 0;
    }

    if (TssIsReadTransaction(t)) {
      // Read bytes from the register memory to the transaction
      t->value[0] = 0; // Clear the first value first
      memcpy(t->value, &ex1.r8[t->offset], t->lengthBytes);
    }

    printf("Transaction value[0]: 0x%lx\n", t->value[0]);
    printf("Delta time: %lu ps\n", t->deltaTime);

    PrintRegisters64();

    TssTargetEndTransaction(t);
  }

  return 0;
}
