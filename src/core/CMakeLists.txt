# SPDX-License-Identifier: GPL-3.0-or-later
# The engine itself: everything that does not need a window. The app, the tools
# and the tests link it.
configure_file(version.h.in "${CMAKE_CURRENT_BINARY_DIR}/qwertyengine/version.h" @ONLY)

qt_add_library(qwertyengine_core STATIC
    version.cpp
    "${CMAKE_CURRENT_BINARY_DIR}/qwertyengine/version.h"
    audio/AudioEngine.cpp
    audio/MiniaudioImpl.cpp
    audio/PcmClip.cpp
    features/Areas.cpp
    features/Credits.cpp
    features/CustomWizard.cpp
    features/Designer.cpp
    features/Ergonomics.cpp
    features/Features.cpp
    features/Hub.cpp
    features/LapTop.cpp
    features/LessonDialogs.cpp
    features/LessonRunner.cpp
    features/Progress.cpp
    features/Registration.cpp
    features/Settings.cpp
    features/Vcr.cpp
    features/TypingWindow.cpp
    games/Game.cpp
    games/Games1.cpp
    games/Games2.cpp
    games/Games3.cpp
    games/Games4.cpp
    games/Games5.cpp
    gfx/AnimSprite.cpp
    gfx/Palette.cpp
    gfx/Sprite.cpp
    gfx/Stage.cpp
    session/Session.cpp
    shell/Assets.cpp
    shell/AviPlayer.cpp
    shell/Controls.cpp
    shell/Dialog.cpp
    shell/Feature.cpp
    shell/Movie.cpp
    shell/GameInstall.cpp
    shell/ScreenScript.cpp
    shell/Shell.cpp
    shell/Text.cpp
    lessons/Course.cpp
    lessons/Curriculum.cpp
    lessons/Evaluation.cpp
    lessons/ItemBuilder.cpp
    lessons/KeyAnalysis.cpp
    lessons/KeyMap.cpp
    lessons/KeyMapData.cpp
    lessons/TextGen.cpp
    lessons/TypingSession.cpp
    res/Crc32.cpp
    res/GameImport.cpp
    res/IsoImage.cpp
    users/Archive.cpp
    users/CustomLessons.cpp
    users/UserRecord.cpp
    users/UserStore.cpp
    res/Dib.cpp
    res/Smacker.cpp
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
if(TARGET Qt6::Multimedia)
    target_link_libraries(qwertyengine_core PUBLIC Qt6::Multimedia)
    target_compile_definitions(qwertyengine_core PUBLIC QE_HAVE_MULTIMEDIA)
endif()

# miniaudio (third_party/miniaudio, public domain / MIT-0): decoding and playback.
target_include_directories(qwertyengine_core SYSTEM PUBLIC "${PROJECT_SOURCE_DIR}/third_party/miniaudio")
find_package(Threads REQUIRED)
target_link_libraries(qwertyengine_core PUBLIC Threads::Threads ${CMAKE_DL_LIBS})
if(UNIX AND NOT APPLE)
    target_link_libraries(qwertyengine_core PUBLIC m)
endif()
# Third-party code: no warnings (the project builds with warnings as errors).
if(MSVC)
    set_source_files_properties(audio/MiniaudioImpl.cpp PROPERTIES COMPILE_OPTIONS "/W0")
else()
    set_source_files_properties(audio/MiniaudioImpl.cpp PROPERTIES COMPILE_OPTIONS "-w")
endif()
