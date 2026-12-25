// -*- Mode: C++ -*-
#ifndef SOUND_CARD_FWD_HPP__
#define SOUND_CARD_FWD_HPP__

// JTDX-VU: forward declaration of the soundcard type (see AudioCompat.hpp)
// for headers used by targets that do not link Qt Multimedia.

#include <QtGlobal>

#if QT_VERSION >= QT_VERSION_CHECK (6, 0, 0)
class QAudioDevice;
using SoundCard = QAudioDevice;
#else
class QAudioDeviceInfo;
using SoundCard = QAudioDeviceInfo;
#endif

#endif
