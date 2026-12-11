# (C) 2026 Nokia
# SPDX-License-Identifier: GPL-2.0-only

add_library(tss-model-common-options INTERFACE)
target_compile_options(tss-model-common-options INTERFACE
  -pipe
  -Wall
  -Werror
  -Wextra
  -Wformat=2
  -Wformat-signedness
  -Wmissing-include-dirs
  -Wimplicit-fallthrough=5
  -Wunused-parameter
  -Wuninitialized
  -Walloca
  -Wduplicated-branches
  -Wduplicated-cond
  -Wfloat-equal
  -Wshadow
  -Wcast-qual
  -Wsign-conversion
  -Wlogical-op
  -Wformat-security
  -Walloc-zero
  -Wcast-align
  -Wredundant-decls
  -Wno-error=deprecated-declarations
  -Wno-shadow
  -Wpedantic
  -Wswitch-default
  -Wdouble-promotion
)

if (NOT TARGET tss::tssapi)
  find_package(tss REQUIRED)
endif()

add_subdirectory(examples)