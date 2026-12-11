# (C) 2026 Nokia
# SPDX-License-Identifier: GPL-2.0-only

set(TARGET register-width)
add_executable(${TARGET} register-width.c)

target_link_libraries(${TARGET} tss::tssapi tss-model-common-options)

install(
  TARGETS  ${TARGET}
  RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
