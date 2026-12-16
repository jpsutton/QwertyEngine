# SPDX-License-Identifier: GPL-3.0-or-later
# The engine itself: everything that does not need a window. The app, the tools
# and the tests link it.
configure_file(version.h.in "${CMAKE_CURRENT_BINARY_DIR}/qwertyengine/version.h" @ONLY)

qt_add_library(qwertyengine_core STATIC
    version.cpp
    "${CMAKE_CURRENT_BINARY_DIR}/qwertyengine/version.h"
    gfx/Palette.cpp
    gfx/Sprite.cpp
    gfx/Stage.cpp
    res/Crc32.cpp
    res/Dib.cpp
    res/FileUtil.cpp
    res/Flc.cpp
    res/IniFile.cpp
    res/Lzh.cpp
    res/PeResources.cpp
    res/ResourceManager.cpp
    res/TrcFile.cpp
    res/Wav.cpp
)
target_include_directories(qwertyengine_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_CURRENT_BINARY_DIR}"
)
target_link_libraries(qwertyengine_core PUBLIC Qt6::Core Qt6::Gui)
