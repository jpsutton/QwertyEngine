// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

namespace qe {

class Feature;
class Shell;

// The credits screen (spec 07 §5): the logo and the roll scroll up, then the user's name is
// spelled out and the program exits.
Feature *createCredits(Shell &shell);

} // namespace qe
