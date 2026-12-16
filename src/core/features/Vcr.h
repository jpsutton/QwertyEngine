// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

namespace qe {

class Feature;
class Shell;

// The video viewer (spec 07 §3.4) and the Disclaimer action that opens it.
Feature *createVcr(Shell &shell);
void registerVcrAction(Shell &shell);

} // namespace qe
