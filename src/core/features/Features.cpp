// SPDX-License-Identifier: GPL-3.0-or-later
#include "shell/Features.h"

#include "features/Hub.h"
#include "features/LapTop.h"
#include "shell/Shell.h"

namespace qe {

void registerFeatures(Shell &shell)
{
    registerHubFeatures(shell);
    shell.registerFeature(QStringLiteral("LapTop"), [](Shell &s) { return createLapTop(s); });
}

} // namespace qe
