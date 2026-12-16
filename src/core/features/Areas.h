// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

namespace qe {

class Feature;
class Shell;

// The Practice area, the Speed Test area and Keys & Fingers (spec 04 §13, spec 08 §4).
Feature *createPracticeArea(Shell &shell);
Feature *createSpeedTestArea(Shell &shell);
Feature *createKeysNFingers(Shell &shell);

} // namespace qe
