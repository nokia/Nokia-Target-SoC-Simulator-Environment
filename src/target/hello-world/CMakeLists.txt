# (C) 2026 Nokia
# SPDX-License-Identifier: GPL-2.0-only

set(TARGET hello-world)

add_executable(${TARGET} hello-world.c)

install(
  TARGETS ${TARGET}
)

