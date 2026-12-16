// SPDX-License-Identifier: GPL-3.0-or-later
#include "shell/Features.h"

#include "features/Areas.h"
#include "features/Credits.h"
#include "features/Designer.h"
#include "features/Ergonomics.h"
#include "features/Hub.h"
#include "features/Progress.h"
#include "features/Settings.h"
#include "features/Vcr.h"
#include "features/LapTop.h"
#include "shell/Shell.h"

namespace qe {

void registerGames1(Shell &shell);
void registerGames2(Shell &shell);
void registerGames3(Shell &shell);
void registerGames4(Shell &shell);
void registerGames5(Shell &shell);

void registerFeatures(Shell &shell)
{
    registerHubFeatures(shell);
    registerSettingsActions(shell);
    registerProgressActions(shell);
    registerErgonomicsAction(shell);
    registerVcrAction(shell);
    registerGames1(shell);
    registerGames2(shell);
    registerGames3(shell);
    registerGames4(shell);
    registerGames5(shell);
    shell.registerFeature(QStringLiteral("PracticeArea"), [](Shell &s) { return createPracticeArea(s); });
    shell.registerFeature(QStringLiteral("SpeedTestArea"), [](Shell &s) { return createSpeedTestArea(s); });
    shell.registerFeature(QStringLiteral("KeysNFingers"), [](Shell &s) { return createKeysNFingers(s); });
    shell.registerFeature(QStringLiteral("LessonDesigner"), [](Shell &s) { return createLessonDesigner(s); });
    shell.registerFeature(QStringLiteral("Credits"), [](Shell &s) { return createCredits(s); });
    shell.registerFeature(QStringLiteral("LapTop"), [](Shell &s) { return createLapTop(s); });
}

} // namespace qe
