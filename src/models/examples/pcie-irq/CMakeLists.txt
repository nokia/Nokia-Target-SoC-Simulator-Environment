# (C) 2026 Nokia
# SPDX-License-Identifier: GPL-2.0-only

set(TARGET pcie-irq)
add_executable(${TARGET} pcie-irq.c)

target_link_libraries(${TARGET} tss::tssapi tss-model-common-options pthread)

install(
  TARGETS  ${TARGET}
  RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
