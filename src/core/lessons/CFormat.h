// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QString>
#include <QVariant>

namespace qe {

// The original's messages are printf formats: %d, %s and %% only (spec 04 §9.3).
inline QString formatC(const QString &fmt, const QVariantList &args)
{
    QString out;
    int next = 0;
    for (int i = 0; i < fmt.size(); ++i) {
        if (fmt[i] != QLatin1Char('%') || i + 1 >= fmt.size()) {
            out += fmt[i];
            continue;
        }
        const QChar c = fmt[++i];
        if (c == QLatin1Char('%')) {
            out += QLatin1Char('%');
        } else if (c == QLatin1Char('d') || c == QLatin1Char('s')) {
            out += next < args.size() ? args[next].toString() : QString();
            ++next;
        } else {
            out += QLatin1Char('%');
            out += c;
        }
    }
    return out;
}

} // namespace qe
