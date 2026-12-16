// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

namespace qe {

class Shell;

// The settings sheet on tab 0 (Typing), 1 (Audio) or 2 (User) (spec 05 §5.4).
void openSettings(Shell &shell, int firstTab);
// TypingPrefs / AudioPrefs / UserPrefs / SystemPrefs.
void registerSettingsActions(Shell &shell);

} // namespace qe
