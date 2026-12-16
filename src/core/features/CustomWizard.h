// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <functional>

#include <QString>

namespace qe {

class Shell;
struct CustomFile;

// The Custom Lesson wizard (spec 05 §6.6). `editing` is the lesson being modified (null for
// Create); `done` receives the file name the lesson was saved under.
void openCustomWizard(Shell &shell, const CustomFile *editing, std::function<void(const QString &)> done);

} // namespace qe
