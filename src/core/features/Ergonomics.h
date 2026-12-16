// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

namespace qe {

class Shell;

// The ergonomics checklist / evaluation window (spec 05 §8).
void openErgonomics(Shell &shell);
void registerErgonomicsAction(Shell &shell);

} // namespace qe
