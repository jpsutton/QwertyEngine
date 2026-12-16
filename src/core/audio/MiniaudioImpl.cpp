// SPDX-License-Identifier: GPL-3.0-or-later
// The one translation unit that holds miniaudio's implementation (public domain /
// MIT-0, third_party/miniaudio). Only the WAV (PCM and ADPCM) and MP3 decoders are
// needed, plus playback.
#define MA_NO_ENCODING
#define MA_NO_GENERATION
#define MA_NO_FLAC
#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"
