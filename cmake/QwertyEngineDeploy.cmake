# SPDX-License-Identifier: GPL-3.0-or-later
# Qt deployment helpers for the platform installers.
#
# Linux installs only the binary and the desktop data (see the top-level
# CMakeLists.txt). Windows and macOS use Qt's own deployment script, which
# wraps windeployqt / macdeployqt at install time.

function(qwertyengine_add_deploy_script target)
    if(NOT WIN32 AND NOT APPLE)
        return()
    endif()

    qt_generate_deploy_app_script(
        TARGET ${target}
        OUTPUT_SCRIPT deploy_script
        NO_UNSUPPORTED_PLATFORM_ERROR
    )
    install(SCRIPT ${deploy_script})
endfunction()
