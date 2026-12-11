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

uint64_t baseAddress;

// Register interface structure
typedef struct RegisterWidthInterface {
  uint64_t reg64_32_enforced;  // Accepts only 64-bit and 32-bit transactions (enforced)
  uint64_t reg8_flexible;      // Accepts 8-bit transactions (no enforcement)
} RegisterWidthRegisters;

// Union for different access patterns
typedef union {
  RegisterWidthRegisters r;
  uint8_t r8[sizeof(RegisterWidthRegisters)];
  uint32_t r32[sizeof(RegisterWidthRegisters) / sizeof(uint32_t)];
  uint64_t r64[sizeof(RegisterWidthRegisters) / sizeof(uint64_t)];
} RegisterWidthMemory;

// Allocate memory for the registers
RegisterWidthMemory regmem;

// Register names for debugging
static const char* register_names[] = {
  "reg64_32_enforced",
  "reg8_flexible"
};

static void PrintRegisters(void) {
  printf("\nCurrent register values:\n");
  printf("  %s: 0x%016lx\n", register_names[0], regmem.r.reg64_32_enforced);
  printf("  %s: 0x%016lx\n", register_names[1], regmem.r.reg8_flexible);
}

int TransactionHandler(TssTransaction *t) {
  printf("\n=== Transaction Received ===\n");
  printf("Type: %s\n", TssIsReadTransaction(t) ? "READ" : "WRITE");
  printf("Address space: %lu\n", t->addressSpace);
  printf("Base address: 0x%08lx\n", t->baseAddress);
  printf("Offset: 0x%08lx\n", t->offset);
  printf("Length: %lu bytes\n", t->lengthBytes);
  
  // Determine which register is being accessed
  uint64_t reg_offset = (t->baseAddress - baseAddress) + t->offset;
  uint64_t reg_index = reg_offset / sizeof(uint64_t);
  
  const char* reg_name = (reg_index < 2) ? register_names[reg_index] : "unknown";
  printf("Target register: %s (offset %lu)\n", reg_name, reg_index);

  if (TssIsWriteTransaction(t)) {
    // Write transaction: copy data from transaction to register memory
    memcpy(&regmem.r8[reg_offset], t->value, t->lengthBytes);
    printf("Write value: 0x%lx\n", t->value[0]);
  } else {
    // Read transaction: copy data from register memory to transaction
    memcpy(t->value, &regmem.r8[reg_offset], t->lengthBytes);
    printf("Read value: 0x%lx\n", t->value[0]);
  }

  PrintRegisters();
  
  return S_OK;
}

int main(int argc, char *argv[]) {
  printf("=== TSS Register Width Demo Model ===\n");
  printf("This model demonstrates endpoint transaction size configuration.\n\n");

  // Initialize TSS bridge
  if (TssConnect("register-width") != S_OK) {
    return 1;
  }

  // Parse command line arguments
  uint64_t addressSpace, sizeBytes;
  if (TssParseEpbases(argc, argv, &addressSpace, &baseAddress, &sizeBytes) == S_ERROR) {
    printf("Failed to parse epbases argument\n");
    return 1;
  }

  printf("Address space: %lu\n", addressSpace);
  printf("Base address: 0x%08lx\n", baseAddress);
  printf("Size: 0x%08lx bytes\n\n", sizeBytes);

  // Create first endpoint: 64-bit and 32-bit only, with enforcement
  TssEndpoint *endpoint1 = TssCreateEndpoint(
    addressSpace,
    baseAddress,
    8, // Size of first register (8 bytes)
    TSS_READABLE | TSS_WRITABLE | TSS_NOTIFICATIONS | TSS_ENDPOINT_ENFORCE_SIZES
  );
  
  if (!endpoint1) {
    printf("Failed to create first endpoint\n");
    return 1;
  }

  // Set transaction sizes for first endpoint (64-bit and 32-bit only)
  TssSizeBits sizes1 = TSS_TR_LENGTH_64 | TSS_TR_LENGTH_32;
  if (TssSetEndpointTransactionSizes(endpoint1, sizes1) != S_OK) {
    printf("Failed to set transaction sizes for first endpoint\n");
    return 1;
  }

  TssSetObjName(endpoint1, "reg64_32_enforced");
  printf("Created endpoint 1: 64/32-bit only (enforced) at 0x%08lx\n", baseAddress);

  // Create second endpoint: 8-bit transactions, no enforcement
  TssEndpoint *endpoint2 = TssCreateEndpoint(
    addressSpace,
    baseAddress + 8, // Second register starts at offset 8
    8, // Size of second register (8 bytes)
    TSS_READABLE | TSS_WRITABLE | TSS_NOTIFICATIONS // No TSS_ENDPOINT_ENFORCE_SIZES
  );

  if (!endpoint2) {
    printf("Failed to create second endpoint\n");
    return 1;
  }

  // Set transaction sizes for second endpoint (8-bit only)
  TssSizeBits sizes2 = TSS_TR_LENGTH_8;
  if (TssSetEndpointTransactionSizes(endpoint2, sizes2) != S_OK) {
    printf("Failed to set transaction sizes for second endpoint\n");
    return 1;
  }

  TssSetObjName(endpoint2, "reg8_flexible");
  printf("Created endpoint 2: 8-bit only (no enforcement) at 0x%08lx\n\n", baseAddress + 8);

  // Initialize register values
  regmem.r.reg64_32_enforced = 0xDEADBEEFCAFEBABE;
  regmem.r.reg8_flexible = 0x123456789ABCDEF0;

  printf("Initial register values:\n");
  PrintRegisters();

  // Create endpoint handlers
  if (TssCreateEndpointHandler(endpoint1, TransactionHandler) != S_OK) {
    printf("Failed to create handler for endpoint 1\n");
    return 1;
  }

  if (TssCreateEndpointHandler(endpoint2, TransactionHandler) != S_OK) {
    printf("Failed to create handler for endpoint 2\n");
    return 1;
  }

  TssJoinSimulation();

  printf("\n=== Model ready - waiting for transactions ===\n");
  printf("Register 1 (0x%08lx): Accepts 64-bit and 32-bit transactions (enforced)\n", baseAddress);
  printf("Register 2 (0x%08lx): Accepts 8-bit transactions (no enforcement)\n", baseAddress + 8);
  printf("Try different transaction sizes to see enforcement behavior!\n\n");

  // Wait to join handler threads (should block forever)
  TssCreateEndpointHandlerDone();

  return 0;
}
