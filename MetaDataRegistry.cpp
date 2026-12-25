#include "MetaDataRegistry.hpp"

#include <QMetaType>
#include <QItemEditorFactory>
#include <QStandardItemEditorCreator>

#include "Radio.hpp"
#include "FrequencyList.hpp"
#include "AudioDevice.hpp"
#include "Configuration.hpp"
#include "StationList.hpp"
#include "Transceiver.hpp"
#include "TransceiverFactory.hpp"
#include "WFPalette.hpp"

#include "FrequencyLineEdit.hpp"
#include "FrequencyDeltaLineEdit.hpp"
#include "IARURegions.hpp"

namespace
{
  // JTDX-VU: Qt 6 has no qRegisterMetaTypeStreamOperators; it finds a type's
  // operator<< / operator>> by itself. The name still has to be registered:
  // QSettings stores a value as @Variant(<type name> ...), and the ini files
  // written by the Qt 5 builds use these names.
  template<typename T>
  void register_stream_operators (char const * name)
  {
#if QT_VERSION >= QT_VERSION_CHECK (6, 0, 0)
    qRegisterMetaType<T> (name);
#else
    register_stream_operators<T> (name);
#endif
  }
}

QItemEditorFactory * item_editor_factory ()
{
  static QItemEditorFactory * our_item_editor_factory = new QItemEditorFactory;
  return our_item_editor_factory;
}

void register_types ()
{
  // Radio namespace
  auto frequency_type_id = qRegisterMetaType<Radio::Frequency> ("Frequency");
  qRegisterMetaType<Radio::Frequencies> ("Frequencies");

  // This is required to preserve v1.5 "frequencies" setting for
  // backwards compatibility, without it the setting gets trashed by
  // later versions.
  register_stream_operators<Radio::Frequencies> ("Frequencies");

 item_editor_factory ()->registerEditor (frequency_type_id, new QStandardItemEditorCreator<FrequencyLineEdit> ());
  auto frequency_delta_type_id = qRegisterMetaType<Radio::FrequencyDelta> ("FrequencyDelta");
  item_editor_factory ()->registerEditor (frequency_delta_type_id, new QStandardItemEditorCreator<FrequencyDeltaLineEdit> ());

  // Frequency list model
  qRegisterMetaType<FrequencyList_v2::Item> ("Item_v2");
  register_stream_operators<FrequencyList_v2::Item> ("Item_v2");
  qRegisterMetaType<FrequencyList_v2::FrequencyItems> ("FrequencyItems_v2");
  register_stream_operators<FrequencyList_v2::FrequencyItems> ("FrequencyItems_v2");

  // defunct old versions
  qRegisterMetaType<FrequencyList::Item> ("Item");
  register_stream_operators<FrequencyList::Item> ("Item");
  qRegisterMetaType<FrequencyList::FrequencyItems> ("FrequencyItems");
  register_stream_operators<FrequencyList::FrequencyItems> ("FrequencyItems");

  // Audio device
  qRegisterMetaType<AudioDevice::Channel> ("AudioDevice::Channel");

  // Configuration
  qRegisterMetaType<Configuration::DataMode> ("Configuration::DataMode");
  register_stream_operators<Configuration::DataMode> ("Configuration::DataMode");
  qRegisterMetaType<Configuration::Type2MsgGen> ("Configuration::Type2MsgGen");
  register_stream_operators<Configuration::Type2MsgGen> ("Configuration::Type2MsgGen");

  // Station details
  qRegisterMetaType<StationList::Station> ("Station");
  register_stream_operators<StationList::Station> ("Station");
  qRegisterMetaType<StationList::Stations> ("Stations");
  register_stream_operators<StationList::Stations> ("Stations");

  // Transceiver
  qRegisterMetaType<Transceiver::TransceiverState> ("Transceiver::TransceiverState");
  qRegisterMetaType<Transceiver::MODE> ("Transceiver::MODE");

  // Transceiver factory
  qRegisterMetaType<TransceiverFactory::DataBits> ("TransceiverFactory::DataBits");
  register_stream_operators<TransceiverFactory::DataBits> ("TransceiverFactory::DataBits");
  qRegisterMetaType<TransceiverFactory::StopBits> ("TransceiverFactory::StopBits");
  register_stream_operators<TransceiverFactory::StopBits> ("TransceiverFactory::StopBits");
  qRegisterMetaType<TransceiverFactory::Handshake> ("TransceiverFactory::Handshake");
  register_stream_operators<TransceiverFactory::Handshake> ("TransceiverFactory::Handshake");
  qRegisterMetaType<TransceiverFactory::PTTMethod> ("TransceiverFactory::PTTMethod");
  register_stream_operators<TransceiverFactory::PTTMethod> ("TransceiverFactory::PTTMethod");
  qRegisterMetaType<TransceiverFactory::TXAudioSource> ("TransceiverFactory::TXAudioSource");
  register_stream_operators<TransceiverFactory::TXAudioSource> ("TransceiverFactory::TXAudioSource");
  qRegisterMetaType<TransceiverFactory::SplitMode> ("TransceiverFactory::SplitMode");
  register_stream_operators<TransceiverFactory::SplitMode> ("TransceiverFactory::SplitMode");

  // Waterfall palette
#if QT_VERSION >= QT_VERSION_CHECK (6, 0, 0)
  // Qt 6 saves a value under the name registered here. The ini (and Qt 5,
  // where the "Colours" name never took effect) uses WFPalette::Colours.
  register_stream_operators<WFPalette::Colours> ("WFPalette::Colours");
#else
  register_stream_operators<WFPalette::Colours> ("Colours");
#endif

 // IARURegions
  register_stream_operators<IARURegions::Region> ("IARURegions::Region");
}
