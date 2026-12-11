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
#include <dirent.h>
#include <fstream>
#include <sstream>
#include "gtest/gtest.h"
extern "C" {
  #include "ex1-reg.h"
}

class TestEx1PcieMmioExample : public testing::TestWithParam<int> {
  protected:
  void SetUp() override {
  const off_t phys = get_ex1_base_address(GetParam());
  const size_t span = 0x1000;
  long ps = sysconf(_SC_PAGESIZE);
  off_t page_base = phys & ~(ps - 1);
  off_t page_off  = phys - page_base;
  map_len  = page_off + span;

  fd = open("/dev/mem", O_RDWR | O_SYNC);
  ASSERT_GE(fd, 0) << "Failed to open /dev/mem. Are you running as root?";

  map = mmap(NULL, map_len, PROT_READ | PROT_WRITE, MAP_SHARED, fd, page_base);
  ASSERT_NE(map, MAP_FAILED) << "Failed to mmap BAR" << GetParam() << " physical memory";

  regs = (Ex1RegisterInterface*)((char *)map + page_off);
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

  // Read the base address of a given BAR from sysfs
  uint64_t read_bar_from_sysf(const std::string& bdf, int barIndex) {
      std::ifstream f("/sys/bus/pci/devices/" + bdf + "/resource");
      
      if (!f) {
      throw std::runtime_error("open resource failed");
      }

      uint64_t start = 0, end = 0, flags = 0;

      for (int i = 0; i <= barIndex; i++) {
        f >> std::hex >> start >> end >> flags;
      }

      if (start == 0) {
          throw std::runtime_error("BAR0 is zero");
      }

      return start;
      }

  // Find the base address of the ex1 device by scanning PCI devices
  uint64_t get_ex1_base_address(int barIndex) {
      DIR* dir = opendir("/sys/bus/pci/devices");
      if (!dir) {
          throw std::runtime_error("Cannot open /sys/bus/pci/devices");
      }
      
      struct dirent* entry;
      while ((entry = readdir(dir)) != NULL) {
          std::string bdf = entry->d_name;
          
          std::string driver_path = "/sys/bus/pci/devices/" + bdf + "/driver";
          char driver_link[256];
          ssize_t len = readlink(driver_path.c_str(), driver_link, sizeof(driver_link) - 1);
          
          if (len > 0) {
              driver_link[len] = '\0';
              std::string driver_name(driver_link);
              
              if (driver_name.find("tss_pci_driver") != std::string::npos) {
                  uint64_t addr = read_bar_from_sysf(bdf, barIndex);
                  closedir(dir);
                  if (addr != 0) {
                      return addr;
                  }
              }
          }
      }
      closedir(dir);
      throw std::runtime_error("TSS PCI device not found");
  }
};

// Test the component code register
TEST_P(TestEx1PcieMmioExample, ComponentCode) {
ASSERT_EQ(regs->component_code, 0x755e0001);
}

// Test the version number register
TEST_P(TestEx1PcieMmioExample, VersionNumber) {
ASSERT_EQ(regs->version_number, 0x00010000);
}

// Test the product register by writing to a and b, setting busy, and checking the product
TEST_P(TestEx1PcieMmioExample, Product) {
regs->a = 5;
regs->b = 7;
regs->busy = 1;
ASSERT_EQ(regs->product, 35);
}

// Instantiate the test suite with parameters for BAR0 and BAR1
INSTANTIATE_TEST_SUITE_P(
  Bars,
  TestEx1PcieMmioExample,
  testing::Values(0, 1),
  [](const testing::TestParamInfo<TestEx1PcieMmioExample::ParamType>& info) {
      return info.param == 0 ? "BAR0" : "BAR1";
  });
