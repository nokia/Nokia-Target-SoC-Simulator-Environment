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

#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/mman.h>
#include <unistd.h>
#include "gtest/gtest.h"
extern "C" {
  #include "ex1-reg.h"
}


class TestEx1 : public testing::Test {
  protected:
  void SetUp() override {
    const off_t phys = 0x17000000;
    const size_t span = 0x1000;

    long ps = sysconf(_SC_PAGESIZE);
    off_t page_base = phys & ~(ps - 1);
    off_t page_off  = phys - page_base;
    map_len = page_off + span;

    fd = open("/dev/mem", O_RDWR | O_SYNC);
    ASSERT_GE(fd, 0) << "Failed to open /dev/mem. Are you running as root?";
    
    map = mmap(NULL, map_len, PROT_READ | PROT_WRITE, MAP_SHARED, fd, page_base);
    ASSERT_NE(map, MAP_FAILED) << "Failed to mmap physical memory";

    regs = (volatile Ex1RegisterInterface*)((char *)map + page_off);
  }

  // Clean up memory mapping and file descriptor
  void TearDown() override {
    munmap(map, map_len);
    close(fd);
  }

  int fd = -1;
  void *map = nullptr;
  size_t map_len = 0;

  volatile Ex1RegisterInterface* regs = nullptr;
};

// Test the component code register
  TEST_F(TestEx1, ComponentCode) {
    ASSERT_EQ(regs->component_code, 0x755e0001);
  }

  // Test the version number register
  TEST_F(TestEx1, VersionNumber) {
    ASSERT_EQ(regs->version_number, 0x00010000);
  }

  // Test the product register by writing to a and b, setting busy, and checking the product
  TEST_F(TestEx1, Product) {
    regs->a = 5;
    regs->b = 7;
    regs->busy = 1;
    ASSERT_EQ(regs->product, 35);
  }

