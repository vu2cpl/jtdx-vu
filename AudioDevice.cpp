#include "AudioDevice.hpp"

std::atomic<float> g_vuRxGain {1.f};   // JTDX-VU: RX slider
std::atomic<float> g_vuTciTxGain {1.f};   // JTDX-VU: TX slider with TCI audio

bool AudioDevice::initialize (OpenMode mode, Channel channel)
{
  m_channel = channel;

  // open and ensure we are unbuffered if possible
  return QIODevice::open (mode | QIODevice::Unbuffered);
}

