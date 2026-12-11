# (C) 2026 Nokia
# SPDX-License-Identifier: GPL-2.0-only

cmake_minimum_required(VERSION 3.15)

project(tss-environment VERSION 1.0.0)

include(GNUInstallDirs)             # Use GNU standard installation directories
include(CMakePackageConfigHelpers)  # For packaging

option(BUILD_TARGET_APPS "Build target applications" OFF)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(src)
