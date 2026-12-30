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

#include "tss.h"

#define IRQ_TYPE_NONE 0
#define IRQ_TYPE_IRQ  1
#define IRQ_TYPE_MSI  2
#define IRQ_TYPE_MSIX 3

// Declare a register interface
typedef struct PCIERegisterInterface {
  uint64_t irq;
  uint64_t component_code;
  uint64_t version_number;
} PCIERegisters;

char *RegisterNames[] = {"IRQ", "Component code", "Version number"};

// Declare a memory allocation union for the register interface
typedef union {
  PCIERegisters r;                   // Express as registers
  uint8_t r8[sizeof(PCIERegisters)]; // Express as byte array
  uint32_t r32[sizeof(PCIERegisters) / sizeof(uint32_t)];
  uint64_t r64[sizeof(PCIERegisters) / sizeof(uint64_t)];
} PCIERegisterMemory;

// Allocate memory for the registers
PCIERegisterMemory pcie;

int interrupt_type;

static void PrintRegisters(void) {
  for(uint64_t i = 0; i < sizeof(pcie) / sizeof(uint64_t); i++) {
    printf("Reg64 %2lu (%16s): 0x%02lx : 0x%016lx : %lu\n",
           i,
           RegisterNames[i],
           i * 8,
           pcie.r64[i],
           pcie.r64[i]);
  }
}

uint64_t addressSpace;
uint64_t baseAddress;
uint64_t defaultTimeSlice;

uint64_t irqAddrSpace;
uint64_t irqBaseAddr;

static void send_irq(void) {
  static TssTransaction *tr = NULL;

  // only for traditional interrupts
  if(IRQ_TYPE_IRQ != interrupt_type) {
    return;
  }

  if(tr == NULL) {
    tr = TssCreateTransaction();
  }
  tr->addressSpace = irqAddrSpace;
  tr->baseAddress = irqBaseAddr;
  tr->offset = 0;
  tr->lengthBytes = 1;
  tr->value[0] = pcie.r.irq;
  TssWrite(tr, TSS_BLOCKING);
  printf("IRQ Sent %lu\n", tr->value[0]);
}

static void *interrupt(void *ptr) {
  (void)ptr;
  int c;
  printf("Press Enter to send interrupt\n");
  while((c = getchar()) != EOF) {
    printf("Sending IRQ\n");

    // write to interrupt register
    pcie.r.irq = 1;

    PrintRegisters();
    send_irq();
    printf("IRQ Sent\n");
  }
  return NULL;
}


static void *msix_interrupt(void *ptr) {
  char c[2];
  int ch;
  uint64_t vector;
  int *vectors = (int *)ptr;
  char max_char = (char)((*vectors - 1) + '0');

  TssTransaction *tr = TssCreateTransaction();
  printf("Press number between 0 and %c and Enter to send %s interrupt\n",
         max_char,
         (IRQ_TYPE_MSIX == interrupt_type) ? "MSI-X" : "MSI");
  while((ch = getchar()) != EOF) {
    c[0] = (char)ch;
    if(c[0] >= '0' && c[0] <= max_char) {
      c[1] = '\0';
      vector = strtoul(c, 0, 0);
      printf("Sending %s IRQ\n", (IRQ_TYPE_MSIX == interrupt_type) ? "MSI-X" : "MSI");
      tr->addressSpace = irqAddrSpace;
      tr->baseAddress = irqBaseAddr;
      tr->offset = vector;
      tr->lengthBytes = 64;
      tr->value[0] = 0;
      printf("%lu:0x%lx:0x%lx  \n", tr->addressSpace, tr->baseAddress, tr->offset);
      TssWrite(tr, TSS_BLOCKING);
      printf("%s Vector %lx Sent\n", (IRQ_TYPE_MSIX == interrupt_type) ? "MSI-X" : "MSI", vector);
    }
    else {
      printf("Press number between 0 and %c and Enter to send %s interrupt\n",
             max_char,
             (IRQ_TYPE_MSIX == interrupt_type) ? "MSI-X" : "MSI");
    }
  }
  return NULL;
}


int check_vector_count(uint64_t vectors) {
  if(10ULL < vectors) {
    printf("This program supports up to 10 MSI/MSI-X vectors, exiting\n");
    exit(0);
  }
  return 0;
}


int main(int argc, char *argv[]) {
  int trans = 0;
  uint64_t vectors = 0;
  pthread_t thread;

  if (TssConnect("PCIe_IRQ") != S_OK) {
        printf("ERROR: Failed to connect to TSS\n");
        return EXIT_FAILURE;
  }
  if(TssParseEpbases(argc, argv, &addressSpace, &baseAddress, NULL) == 0) {
    printf("Please provide address information\n");
    exit(1);
  }
  interrupt_type = IRQ_TYPE_NONE;

  if(TssParseEpbasesUserStringExtra(argc,
                                    argv,
                                    &irqAddrSpace,
                                    &irqBaseAddr,
                                    NULL,
                                    NULL,
                                    NULL,
                                    NULL,
                                    "irq=") != 0) {
    printf("Initializing traditional IRQ\n");
    pthread_create(&thread, NULL, interrupt, NULL);
    interrupt_type = IRQ_TYPE_IRQ;
  }
  else if(TssParseEpbasesUserStringExtra(argc,
                                         argv,
                                         &irqAddrSpace,
                                         &irqBaseAddr,
                                         &vectors,
                                         NULL,
                                         NULL,
                                         NULL,
                                         "msix=") != 0) {
    printf("Initializing MSI-X IRQ\n");
    check_vector_count(vectors);
    pthread_create(&thread, NULL, msix_interrupt, &vectors);
    interrupt_type = IRQ_TYPE_MSIX;
  }
  else if(TssParseEpbasesUserStringExtra(argc,
                                         argv,
                                         &irqAddrSpace,
                                         &irqBaseAddr,
                                         &vectors,
                                         NULL,
                                         NULL,
                                         NULL,
                                         "msi=") != 0) {
    printf("Initializing MSI IRQ\n");
    check_vector_count(vectors);
    pthread_create(&thread, NULL, msix_interrupt, &vectors);
    interrupt_type = IRQ_TYPE_MSI;
  }
  printf("Starting the journey to greatness.\n");


  TssEndpoint *e =
      TssCreateEndpoint(addressSpace, // Address space: CPU global
                        baseAddress,  // Base address
                        1024,         // Size of address region
                        TSS_READABLE | TSS_WRITABLE | TSS_NOTIFICATIONS);


  printf("Model: %lu:0x%lx\n", addressSpace, baseAddress);

  // Initial values of registers
  pcie.r.component_code = 0x755e0001ULL;
  pcie.r.version_number = 0x00011000ULL;
  pcie.r.irq = 0;
  PrintRegisters();

  TssJoinSimulation();

  while(1) {
    TssTransaction *t = TssWaitAndGetTransaction(e);
    trans++;
    printf("Got Transaction #%d\n", trans);
    printf("  Base Addr: 0x%lx\n", t->baseAddress);
    printf("  Offset: 0x%lx\n", t->offset);
    printf("  Size: %lu\n", t->lengthBytes);
    printf("  Value0: 0x%lx\n", t->value[0]);
    printf("  Value1: 0x%lx\n", t->value[1]);
    printf("  Initial time %lu\n", t->initialTime);
    printf("  Delta time %lu\n", t->deltaTime);

    printf("  t->offset:  0x%lx   size 0x%lx\n", t->offset, sizeof(pcie));

    if(t->offset >= sizeof(pcie) - 1) {
      printf("ERROR OCCURRED\n");
      TssSetTransactionError(t, 1);
      TssTargetEndTransaction(t);
      t = NULL;
      continue;
    }
    if(TssIsWriteTransaction(t)) { // Write
      memcpy(&pcie.r8[t->offset], t->value, t->lengthBytes);

      // IRQ register write
      if(0x0 == t->offset && IRQ_TYPE_IRQ == interrupt_type) {
        send_irq();
      }
    }


    if(TssIsReadTransaction(t)) { // Read
      t->value[0] = 0;              // Let's be nice and clear any extra bits
      memcpy(t->value, &pcie.r8[t->offset], t->lengthBytes);
    }

    TssTargetEndTransaction(t);
    t = NULL;
  }

  return 0;
}
