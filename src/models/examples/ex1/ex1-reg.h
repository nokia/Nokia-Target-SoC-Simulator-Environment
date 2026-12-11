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

#include <stdint.h>

#define EX1_COMPONENT_CODE 0x755e0001
#define EX1_VERSION_NUMBER 0x00010000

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

// Array of register names for debugging/display purposes
static const char* ex1_register_names[] = {
  "component_code",
  "version_number", 
  "a",
  "b",
  "product",
  "busy"
};
