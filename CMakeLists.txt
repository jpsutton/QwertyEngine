# SPDX-License-Identifier: GPL-3.0-or-later
cmake_minimum_required(VERSION 3.21)

project(qwertyengine VERSION 0.1.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 6.8 REQUIRED COMPONENTS Core Gui Widgets)
# AVI playback (the video viewer and the ergonomics videos) needs Qt Multimedia with an
# FFmpeg backend. It is optional: without it those videos are simply unavailable.
option(QWERTYENGINE_AVI "Play AVI videos with Qt Multimedia when it is installed" ON)
if(QWERTYENGINE_AVI)
    find_package(Qt6 6.8 QUIET OPTIONAL_COMPONENTS Multimedia)
endif()

qt_standard_project_setup()

include(CTest)

include(cmake/QwertyEngineDeploy.cmake)

add_subdirectory(src/core)
add_subdirectory(src/tools)

qt_add_executable(qwertyengine src/app/main.cpp src/app/FirstRunWindow.cpp src/app/FirstRunWindow.h src/app/StageView.cpp src/app/StageView.h)
target_link_libraries(qwertyengine PRIVATE qwertyengine_core Qt6::Widgets)

set_target_properties(qwertyengine PROPERTIES
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE
    MACOSX_BUNDLE_BUNDLE_NAME "QwertyEngine"
    MACOSX_BUNDLE_GUI_IDENTIFIER "io.github.jpsutton.QwertyEngine"
    MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
    MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
    MACOSX_BUNDLE_ICON_FILE qwertyengine.icns
)
# QwertyEngine.exe and QwertyEngine.app; Linux keeps the lowercase command name.
if(WIN32 OR APPLE)
    set_target_properties(qwertyengine PROPERTIES OUTPUT_NAME QwertyEngine)
endif()

if(WIN32)
    enable_language(RC)
    configure_file(resources/qwertyengine.rc.in "${CMAKE_CURRENT_BINARY_DIR}/qwertyengine.rc" @ONLY)
    target_sources(qwertyengine PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/qwertyengine.rc")
    # The .rc file refers to qwertyengine.ico by name; the resource compiler
    # searches the include path for it.
    target_include_directories(qwertyengine PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/resources")
elseif(APPLE)
    set_target_properties(qwertyengine PROPERTIES
        MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/resources/Info.plist.in"
    )
    set_source_files_properties(resources/qwertyengine.icns PROPERTIES
        MACOSX_PACKAGE_LOCATION Resources
    )
    target_sources(qwertyengine PRIVATE resources/qwertyengine.icns)
endif()

install(TARGETS qwertyengine
    BUNDLE DESTINATION .
    RUNTIME DESTINATION bin
)

if(UNIX AND NOT APPLE)
    install(FILES flatpak/io.github.jpsutton.QwertyEngine.desktop
        DESTINATION share/applications
    )
    install(FILES flatpak/io.github.jpsutton.QwertyEngine.metainfo.xml
        DESTINATION share/metainfo
    )
    install(FILES resources/qwertyengine.svg
        DESTINATION share/icons/hicolor/scalable/apps
        RENAME io.github.jpsutton.QwertyEngine.svg
    )
endif()

# Windows/macOS: run windeployqt/macdeployqt through Qt's deploy script.
qwertyengine_add_deploy_script(qwertyengine)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
