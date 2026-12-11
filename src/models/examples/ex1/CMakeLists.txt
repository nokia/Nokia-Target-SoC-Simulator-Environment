# (C) 2026 Nokia
# SPDX-License-Identifier: GPL-2.0-only

set(TARGET ex1)

add_compile_options(-O0)

add_executable(${TARGET} ex1.c)

target_link_libraries(${TARGET} tss::tssapi tss-model-common-options)

install(
  TARGETS ${TARGET}
  RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
