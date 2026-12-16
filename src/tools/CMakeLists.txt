# SPDX-License-Identifier: GPL-3.0-or-later
# qe-verify: checks an installation's containers against the metadata catalog.
qt_add_executable(qe-verify qe_verify.cpp)
set_target_properties(qe-verify PROPERTIES WIN32_EXECUTABLE FALSE MACOSX_BUNDLE FALSE)
target_link_libraries(qe-verify PRIVATE qwertyengine_core)
