// -*- Mode: C++ -*-
#ifndef AUDIO_COMPAT_HPP__
#define AUDIO_COMPAT_HPP__

//
// JTDX-VU: one soundcard API for Qt 5.15 and Qt 6.
//
// Qt 6 replaced QAudioDeviceInfo / QAudioInput / QAudioOutput with
// QAudioDevice / QAudioSource / QAudioSink and dropped sample size, sample
// type, byte order and codec from QAudioFormat. The rest of the program uses
// the names below and these helpers, so the same sources build on both.
//
// Device names: the ini keeps the soundcard by name (SoundInName /
// SoundOutName). Qt 6 names come from QAudioDevice::description (). On
// Windows Qt 5 used WinMM, which cuts names to 31 characters, while Qt 6 uses
// WASAPI and gives the full name; find () therefore also accepts a saved name
// that is the start of a device's name, so a Qt 5 setting still finds its
// card after the upgrade.
//

#include <algorithm>
#include <QtGlobal>
#include <QList>
#include <QString>
#include <QAudioFormat>

#if QT_VERSION >= QT_VERSION_CHECK (6, 0, 0)
# include <QAudioDevice>
# include <QAudioSource>
# include <QAudioSink>
# include <QMediaDevices>
using SoundCard = QAudioDevice;
using SoundInputStream = QAudioSource;
using SoundOutputStream = QAudioSink;
#else
# include <QAudioDeviceInfo>
# include <QAudioInput>
# include <QAudioOutput>
# include <QSysInfo>
using SoundCard = QAudioDeviceInfo;
using SoundInputStream = QAudioInput;
using SoundOutputStream = QAudioOutput;
#endif

namespace audio_compat
{
  enum class Direction {Input, Output};

  inline QList<SoundCard> devices (Direction d)
  {
#if QT_VERSION >= QT_VERSION_CHECK (6, 0, 0)
    return Direction::Input == d ? QMediaDevices::audioInputs () : QMediaDevices::audioOutputs ();
#else
    return QAudioDeviceInfo::availableDevices (Direction::Input == d ? QAudio::AudioInput : QAudio::AudioOutput);
#endif
  }

  inline SoundCard default_device (Direction d)
  {
#if QT_VERSION >= QT_VERSION_CHECK (6, 0, 0)
    return Direction::Input == d ? QMediaDevices::defaultAudioInput () : QMediaDevices::defaultAudioOutput ();
#else
    return Direction::Input == d ? QAudioDeviceInfo::defaultInputDevice () : QAudioDeviceInfo::defaultOutputDevice ();
#endif
  }

  // the name shown in Settings and saved in the ini
  inline QString name (SoundCard const& device)
  {
#if QT_VERSION >= QT_VERSION_CHECK (6, 0, 0)
    return device.description ();
#else
    return device.deviceName ();
#endif
  }

  inline QList<int> channel_counts (SoundCard const& device)
  {
#if QT_VERSION >= QT_VERSION_CHECK (6, 0, 0)
    QList<int> result;
    for (int n = std::max (1, device.minimumChannelCount ()); n <= device.maximumChannelCount (); ++n)
      {
        result << n;
      }
    return result;
#else
    return device.supportedChannelCounts ();
#endif
  }

  // the device whose name is saved_name; with fallback, also one whose name
  // starts with saved_name (a Qt 5 / WinMM name cut to 31 characters)
  inline SoundCard find (Direction d, QString const& saved_name, bool * found = nullptr, bool fallback = true)
  {
    if (found) *found = false;
    if (saved_name.isEmpty ()) return SoundCard {};
    auto const list = devices (d);
    for (auto const& p : list)
      {
        if (name (p) == saved_name)
          {
            if (found) *found = true;
            return p;
          }
      }
    if (fallback && saved_name.size () >= 8)
      {
        for (auto const& p : list)
          {
            if (name (p).startsWith (saved_name))
              {
                if (found) *found = true;
                return p;
              }
          }
      }
    return SoundCard {};
  }

  // signed 16 bit PCM in the machine's byte order, the only sample format
  // JTDX-VU uses
  inline void set_pcm16 (QAudioFormat& format)
  {
#if QT_VERSION >= QT_VERSION_CHECK (6, 0, 0)
    format.setSampleFormat (QAudioFormat::Int16);
#else
    format.setCodec ("audio/pcm");
    format.setSampleType (QAudioFormat::SignedInt);
    format.setSampleSize (16);
    format.setByteOrder (QAudioFormat::Endian (QSysInfo::ByteOrder));
#endif
  }

  inline int sample_bits (QAudioFormat const& format)
  {
#if QT_VERSION >= QT_VERSION_CHECK (6, 0, 0)
    return format.bytesPerSample () * 8;
#else
    return format.sampleSize ();
#endif
  }
}

#endif
