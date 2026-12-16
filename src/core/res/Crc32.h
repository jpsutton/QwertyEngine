// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QByteArrayView>
#include <cstdint>

namespace qe {

// Standard CRC-32 (reflected polynomial 0xEDB88320, initial value and final
// XOR 0xFFFFFFFF): the value zlib's crc32() returns. Spec 01 §3.
uint32_t crc32(QByteArrayView data);

} // namespace qe
