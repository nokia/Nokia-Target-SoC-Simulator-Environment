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
#include "ex1-reg.h"

// Allocate memory for the registers
Ex1RegisterMemory ex1;

static void PrintRegisters64(void) {
  for (unsigned i = 0; i < sizeof(ex1) / sizeof(uint64_t); i++) {
    printf("Reg64 %16s: 0x%016lx\n", ex1_register_names[i], ex1.r64[i]);
  }
}

int main(int argc, char *argv[]) {
  printf("Starting the journey to greatness.\n");

  if (TssConnect("ex1") != S_OK) {
    printf("ERROR: Cannot register model with TSS server\n");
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
  ex1.r.component_code = EX1_COMPONENT_CODE;
  ex1.r.version_number = EX1_VERSION_NUMBER;
  ex1.r.a = 0;
  ex1.r.b = 0;

  TssSetObjName(e, "ex1_registers");  // Give the endpoint a name (optional)

  TssJoinSimulation();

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

    printf("Transaction value[0]: 0x%lx\n", t->value[0]);
    printf("Delta time: %lu ps\n", t->deltaTime);

    PrintRegisters64();

    TssTargetEndTransaction(t);
  }

  return 0;
}
