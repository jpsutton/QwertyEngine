// SPDX-License-Identifier: GPL-3.0-or-later
#include "lessons/KeyMap.h"

namespace qe {

KeyMap::KeyMap(Kind kind) : m_kind(kind)
{
    m_left.fill(0);
    m_right.fill(0);
    auto addKeys = [&](const KeyInfo *table, int count) {
        for (int i = 0; i < count; ++i) {
            const KeyInfo &k = table[i];
            if (k.code >= 0 && k.code < 128) {
                m_keys[size_t(k.code)] = k;
                m_has[size_t(k.code)] = true;
            }
        }
    };
    auto addHand = [&](std::array<int, 128> &dst, const HandFrame *table, int count) {
        for (int i = 0; i < count; ++i) {
            if (table[i].code >= 0 && table[i].code < 128)
                dst[size_t(table[i].code)] = table[i].frame;
        }
    };
    switch (kind) {
    case Standard:
        addKeys(data::kStandard, data::kStandardCount);
        addHand(m_left, data::kHandLeftStandard, data::kHandLeftStandardCount);
        addHand(m_right, data::kHandRightStandard, data::kHandRightStandardCount);
        break;
    case Natural:
        addKeys(data::kStandard, data::kStandardCount);
        addKeys(data::kNaturalOverrides, data::kNaturalOverrideCount);
        addHand(m_left, data::kHandLeftNatural, data::kHandLeftNaturalCount);
        addHand(m_right, data::kHandRightNatural, data::kHandRightNaturalCount);
        break;
    case Keypad:
        addKeys(data::kKeypad, data::kKeypadCount);
        addHand(m_right, data::kHandTenKey, data::kHandTenKeyCount);
        break;
    }
}

const KeyMap &KeyMap::get(Kind kind)
{
    static const KeyMap maps[3] = {KeyMap(Standard), KeyMap(Natural), KeyMap(Keypad)};
    return maps[kind];
}

const KeyInfo *KeyMap::find(int code) const
{
    if (code < 0 || code >= 128 || !m_has[size_t(code)])
        return nullptr;
    return &m_keys[size_t(code)];
}

int KeyMap::leftFrame(int code) const
{
    return code >= 0 && code < 128 ? m_left[size_t(code)] : 0;
}

int KeyMap::rightFrame(int code) const
{
    return code >= 0 && code < 128 ? m_right[size_t(code)] : 0;
}

} // namespace qe
