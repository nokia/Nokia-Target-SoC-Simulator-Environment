# (C) 2026 Nokia
# SPDX-License-Identifier: GPL-2.0-only

if (BUILD_TARGET_APPS)
    add_subdirectory(target)
else()
    add_subdirectory(tss-core)
    add_subdirectory(models)
endif()