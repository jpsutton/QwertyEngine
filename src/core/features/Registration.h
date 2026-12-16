// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <functional>

namespace qe {

class Shell;

// The seven-page registration wizard for a new user (spec 05 §5.3). It fills the
// session's new-user record; `done(true)` is called after Finish (or Use Defaults ->
// Enter Classroom), with the typed name stored in the session's pending record.
void runRegistration(Shell &shell, std::function<void(bool finished)> done);

} // namespace qe
