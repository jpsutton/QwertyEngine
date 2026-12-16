// SPDX-License-Identifier: GPL-3.0-or-later
#include "shell/Features.h"

#include "features/Hub.h"
#include "shell/Shell.h"

namespace qe {

void registerFeatures(Shell &shell)
{
    registerHubFeatures(shell);
}

} // namespace qe
