# (C) 2026 Nokia
# SPDX-License-Identifier: GPL-2.0-only

# Experimental

set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR riscv64)

# Resolve sysroot from Buildroot environment variables
if(DEFINED ENV{STAGING_DIR})
    set(CMAKE_FIND_ROOT_PATH $ENV{STAGING_DIR})
elseif(DEFINED ENV{SDKTARGETSYSROOT})
    set(CMAKE_FIND_ROOT_PATH $ENV{SDKTARGETSYSROOT})
endif()

# Resolve cross compiler from Buildroot environment variables
if(DEFINED ENV{CROSS_COMPILE})
    set(CMAKE_C_COMPILER   $ENV{CROSS_COMPILE}gcc)
    set(CMAKE_CXX_COMPILER $ENV{CROSS_COMPILE}g++)
else()
    set(CMAKE_C_COMPILER   riscv64-buildroot-linux-gnu-gcc)
    set(CMAKE_CXX_COMPILER riscv64-buildroot-linux-gnu-g++)
endif()

set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)