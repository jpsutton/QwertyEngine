// SPDX-License-Identifier: GPL-3.0-or-later
#include "shell/Feature.h"

namespace qe {

Feature::Feature(Shell &shell, QObject *parent) : QObject(parent), m_shell(shell) {}

Feature::~Feature() = default;

} // namespace qe
