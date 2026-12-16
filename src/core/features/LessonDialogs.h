// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "users/UserRecord.h"

#include <functional>

namespace qe {

class Shell;

// The "Previous Lesson" dialog (button 1178, spec 08 §5.6): the user's recent lessons.
// `onStart` receives the chosen lesson.
void openHistoryDialog(Shell &shell, std::function<void(const LessonRecord &)> onStart);

// The Custom Lesson dialog (button 1020, spec 08 §5.7), or with `speedTest` the Speed
// Test area's chooser (OK instead of Start Lesson).
void openCustomDialog(Shell &shell, bool speedTest, std::function<void(const LessonRecord &)> onChosen, std::function<void()> onCancel = {});

// The Undelete dialog (spec 05 §6.5); `done` runs after the dialog closed and the
// remembered lessons were restored.
void openUndeleteDialog(Shell &shell, std::function<void()> done);

} // namespace qe
