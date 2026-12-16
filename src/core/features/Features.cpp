// SPDX-License-Identifier: GPL-3.0-or-later
#include "shell/Features.h"

#include "features/Hub.h"
#include "features/LapTop.h"
#include "shell/Shell.h"

namespace qe {

void registerGames1(Shell &shell);
void registerGames2(Shell &shell);
void registerGames3(Shell &shell);

void registerFeatures(Shell &shell)
{
    registerHubFeatures(shell);
    registerGames1(shell);
    registerGames2(shell);
    registerGames3(shell);
    shell.registerFeature(QStringLiteral("LapTop"), [](Shell &s) { return createLapTop(s); });
}

} // namespace qe
