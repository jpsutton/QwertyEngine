# SPDX-License-Identifier: GPL-3.0-or-later
find_package(Qt6 REQUIRED COMPONENTS Test)

# Every tst_*.cpp is one test executable linked against the engine.
file(GLOB QWERTYENGINE_TEST_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/tst_*.cpp")

foreach(test_source ${QWERTYENGINE_TEST_SOURCES})
    get_filename_component(test_name "${test_source}" NAME_WE)
    qt_add_executable(${test_name} ${test_source})
    # Console programs: a Windows GUI-subsystem exe has no stdout, so QtTest's
    # report would be lost, and a macOS bundle would hide the binary.
    set_target_properties(${test_name} PROPERTIES WIN32_EXECUTABLE FALSE MACOSX_BUNDLE FALSE)
    target_link_libraries(${test_name} PRIVATE qwertyengine_core Qt6::Test)
    add_test(NAME ${test_name} COMMAND ${test_name})
    set_tests_properties(${test_name} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endforeach()

# The app starts and prints its version without a display.
# Windows: a GUI-subsystem exe has no console, so QCommandLineParser would show
# the version in a message box and wait; the environment variable turns that
# off. ctest sees no output there, so only the exit status is checked.
add_test(NAME app_version COMMAND qwertyengine --version)
set_tests_properties(app_version PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_COMMAND_LINE_PARSER_NO_GUI_MESSAGE_BOXES=1"
    TIMEOUT 60
)
if(NOT WIN32)
    set_tests_properties(app_version PROPERTIES
        PASS_REGULAR_EXPRESSION "QwertyEngine ${PROJECT_VERSION}"
    )
endif()
