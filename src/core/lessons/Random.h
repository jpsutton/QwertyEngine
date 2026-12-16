// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QRandomGenerator>

#include <cmath>

namespace qe {

// The original's random numbers (spec 04 §12): rand15() is uniform on 0..32767 and
// Random(a, b) maps it onto the inclusive range with rounding, so the end points
// are half as likely as the values between. Exact reproduction of the C runtime's
// generator is optional.
class Rand
{
public:
    explicit Rand(quint32 seed = 0) : m_rng(seed ? seed : QRandomGenerator::global()->generate()) {}

    int rand15() { return int(m_rng.bounded(32768)); }

    int range(int a, int b)
    {
        const int lo = a < b ? a : b;
        const int hi = a < b ? b : a;
        const int r = rand15();
        if (hi == lo)
            return lo; // the divisor is infinite: q = 0
        const double q = r / (32767.0 / double(hi - lo));
        return lo + int(std::floor(q + 0.5));
    }

    // A value in [0, n) for shuffles and picks that are not part of the spec's Random().
    int below(int n) { return n <= 1 ? 0 : int(m_rng.bounded(quint32(n))); }

private:
    QRandomGenerator m_rng;
};

} // namespace qe
