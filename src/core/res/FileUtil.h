// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QString>

namespace qe {

// The original's disc mixes upper and lower case in file names (`Grocery.res`,
// `GRTHEME.WAV`, `logo.smk`), so every asset path is matched case-insensitively
// (spec 00, "Conventions"). Resolve `relative` (separators `/` or `\`) below
// `base` and return the real path, or an empty string when there is no match.
QString resolveCaseInsensitive(const QString &base, const QString &relative);

} // namespace qe
