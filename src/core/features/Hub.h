// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <functional>

namespace qe {

class Shell;

// The quit dialog (spec 08 §7). The result is 6 (Yes), 7 (No / closed) or 2070
// (Start As a Different User).
void openQuitDialog(Shell &shell, std::function<void(int)> result);

// The placement prompt that the Lesson Area offers to a new user (spec 08 §2.4).
void openPlacementPrompt(Shell &shell);

void registerHubFeatures(Shell &shell);

} // namespace qe
