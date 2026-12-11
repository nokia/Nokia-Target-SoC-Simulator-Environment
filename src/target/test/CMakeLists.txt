# (C) 2026 Nokia
# SPDX-License-Identifier: GPL-2.0-only

include(FetchContent)

FetchContent_Declare(
  googletest
  DOWNLOAD_EXTRACT_TIMESTAMP false
  URL https://github.com/google/googletest/archive/03597a01ee50ed33e9dfd640b249b4be3799d395.zip
)

FetchContent_MakeAvailable(googletest)

set(TARGET_EX1 test_ex1)
set(TARGET_EX1_PCIE_MMIO_EXAMPLE test_ex1-pcie-mmio)

add_executable(${TARGET_EX1} test_ex1.cpp)
add_executable(${TARGET_EX1_PCIE_MMIO_EXAMPLE} test_ex1-pcie-mmio.cpp)

target_link_libraries(${TARGET_EX1} GTest::gtest_main)
target_link_libraries(${TARGET_EX1_PCIE_MMIO_EXAMPLE} GTest::gtest_main)

target_include_directories(${TARGET_EX1} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../models/examples/ex1)
target_include_directories(${TARGET_EX1_PCIE_MMIO_EXAMPLE} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../models/examples/ex1)


install(
  TARGETS ${TARGET_EX1} ${TARGET_EX1_PCIE_MMIO_EXAMPLE}
)
