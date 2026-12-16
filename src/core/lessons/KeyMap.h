// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <array>
#include <cstddef>
using std::size_t;

namespace qe {

// What the keyboard map says about one character (spec 04 §14.1, Appendix A).
struct KeyInfo {
    int code = 0;
    int row = 0;     // 1 number row, 2 top, 3 home, 4 bottom, 5 space bar
    int col = 0;
    int hand = 0;    // 0 left, 1 right
    int finger = 0;  // 0 thumb, 1..4 left pinky..index, 5..8 right index..pinky
    int shift = 0;   // needs Shift
    int mirror = 0;  // the key at the same position on the other hand, 0 for none
    int index = 0;   // index within its class: letters 0..25, digits 0..9, punctuation 0..21
};

struct HandFrame {
    int code;
    int frame;
};

namespace data {
extern const KeyInfo kStandard[];
extern const int kStandardCount;
extern const KeyInfo kNaturalOverrides[];
extern const int kNaturalOverrideCount;
extern const KeyInfo kKeypad[];
extern const int kKeypadCount;
extern const HandFrame kHandLeftStandard[];
extern const int kHandLeftStandardCount;
extern const HandFrame kHandRightStandard[];
extern const int kHandRightStandardCount;
extern const HandFrame kHandLeftNatural[];
extern const int kHandLeftNaturalCount;
extern const HandFrame kHandRightNatural[];
extern const int kHandRightNaturalCount;
extern const HandFrame kHandTenKey[];
extern const int kHandTenKeyCount;
} // namespace data

class KeyMap
{
public:
    enum Kind { Standard = 0, Natural = 1, Keypad = 2 };

    static const KeyMap &get(Kind kind);

    // Entry for a character code 0..127, or null when the map has none.
    const KeyInfo *find(int code) const;
    // 0-based frame index of the guide hand's pose for the character (0 = rest or not
    // handled by that hand, 1 = the hand's Shift pose). Keypad maps have one hand.
    int leftFrame(int code) const;
    int rightFrame(int code) const;

    Kind kind() const { return m_kind; }

private:
    explicit KeyMap(Kind kind);

    Kind m_kind;
    std::array<KeyInfo, 128> m_keys{};
    std::array<bool, 128> m_has{};
    std::array<int, 128> m_left{};
    std::array<int, 128> m_right{};
};

} // namespace qe
