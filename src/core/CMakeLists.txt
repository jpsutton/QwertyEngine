# SPDX-License-Identifier: GPL-3.0-or-later
# The engine itself: everything that does not need a window. The app and the
# tests link it.
configure_file(version.h.in "${CMAKE_CURRENT_BINARY_DIR}/qwertyengine/version.h" @ONLY)

qt_add_library(qwertyengine_core STATIC
    version.cpp
    "${CMAKE_CURRENT_BINARY_DIR}/qwertyengine/version.h"
)
target_include_directories(qwertyengine_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_CURRENT_BINARY_DIR}"
)
target_link_libraries(qwertyengine_core PUBLIC Qt6::Core)
