// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QByteArray>
#include <QString>

namespace qe {

// Decompress the payload of a method-3 object of a TRC container: the "GL"
// header followed by the static-Huffman LZ77 bitstream. Spec 01 §3.
//
// Returns the decompressed bytes, or a null QByteArray with *error set when the
// stream is corrupt, ends early, or does not match the size and CRC-32 its
// header declares. `expectedSize` is the size the object record declares; the
// header's own sizes must agree with it.
QByteArray lzhDecompress(QByteArrayView payload, quint32 expectedSize, QString *error = nullptr);

} // namespace qe
