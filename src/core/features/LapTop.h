// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

namespace qe {

class Shell;
class Feature;

// The lesson ("Laptop") screen feature (spec 08 §5, spec 04).
Feature *createLapTop(Shell &shell);

} // namespace qe
