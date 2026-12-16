// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

namespace qe {

class Shell;

// The progress window on tab 0 (Summary), 1 (Key Proficiency) or 2 (Progress Over Time)
// (spec 05 §7.2a-§7.5).
void openProgress(Shell &shell, int firstTab);
// Progress / Summary / KeyProf / OverTime.
void registerProgressActions(Shell &shell);
// Writes the Accomplishment or Completion certificate (spec 05 §7.7) as a PDF the user
// chooses; returns false when cancelled or on failure.
// `accuracy` / `adjusted` override the recent results (the speed test prints its own).
bool printCertificate(Shell &shell, bool completion, int accuracy = -1, int adjusted = -1);

} // namespace qe
