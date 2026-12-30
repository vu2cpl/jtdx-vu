#ifndef FLEX_TRANSCEIVER_HPP__
#define FLEX_TRANSCEIVER_HPP__

// JTDX-VU: native FlexRadio VITA-49 rig - SmartSDR control over TCP, DAX
// receive audio in and DAX transmit audio out over VITA-49 UDP, straight off
// a FLEX-6000/8000 with no SmartSDR, DAX driver or TCI bridge in the path.
// Ported from the MSHV-Mac backend (network.cpp, "flex native vita-49",
// Copyright (C) 2026 Manoj Ramawarrier VU2CPL, layout agreed with LZ2HV),
// shaped like TCITransceiver so the rest of JTDX-VU sees "a network rig with
// its own audio": the TCI audio tick, tciframeswritten / tci_mod_active and
// the reconnect loop all apply unchanged.
//
// Wire format, measured on a FLEX-6600 (MSHV-Mac, 2026-09-04):
//   RX  radio -> us   type 3, class 0x534C03E3, 24 kHz stereo float32 BE, L==R
//   TX  us -> radio   type 1, class 0x534C0123, 24 kHz MONO int16 BE, 284 bytes

#include <memory>
#include <string>
#include <QString>
#include <QStringList>
#include <QHash>
#include <QList>
#include <QMap>
#include <QByteArray>
#include <QElapsedTimer>
#include <functional>
#include "TransceiverFactory.hpp"
#include "PollingTransceiver.hpp"
#include "AudioDevice.hpp"   // vu_rx_sample

class QTcpSocket;
class QUdpSocket;
class QTimer;
class QEventLoop;
class JTDXDateTime;

class FlexTransceiver final
  : public PollingTransceiver
{
  Q_OBJECT;

public:
  static void register_transceivers (TransceiverFactory::Transceivers *, unsigned first_id);
  static int slices_offered ();
  // slice: 0 = A .. 7 = H (the letter chosen in Settings); address host[:port]
  explicit FlexTransceiver (int slice, QString const& address, bool use_for_ptt,
                            int poll_interval, QObject * parent = nullptr);
  ~FlexTransceiver ();

private slots:
  void on_connected ();
  void on_disconnected ();
  void on_error ();
  void on_ready_read ();
  void on_audio ();
  void on_tx_tick ();
  void on_panel_commands ();          // the Flex panel's commands, from FlexShared
  void on_relay ();                   // station's GUI copy: a joined copy's TX packets

signals:
  void flex_done ();

protected:
  int do_start (JTDXDateTime*) override;
  void do_stop () override;
  void do_frequency (Frequency, MODE, bool no_ignore) override;
  void do_tx_frequency (Frequency, MODE, bool no_ignore) override;
  void do_mode (MODE) override;
  void do_ptt (bool on) override;
  void do_poll () override;
  void do_audio (bool on) override;
  void do_tune (bool on) override;
  void do_period (double period) override;
  void do_blocksize (qint32 blocksize) override;
  void do_spread (double spread) override {m_fSpread = spread;}
  void do_nsym (int nsym) override {m_symbolsLength = nsym;}
  void do_trfrequency (double f) override {m_trfrequency = f;}
  void do_txvolume (qreal volume) override;
  void do_modulator_start (unsigned symbolsLength, double framesPerSymbol, double frequency,
                           double toneSpacing, bool synchronize = true, double dBSNR = 99., double TRperiod = 60.0) override;
  void do_modulator_stop (bool quick = false) override;
  bool in_nested_wait () const override {return nested_waits_ > 0;}
  void abort_waits () override;

private:
  // ---- control session
  int send (QString const& cmd);                 // -> sequence number, or -1
  bool wait_reply (int seq, int ms);             // nested wait for R<seq>|
  void wait_ms (int ms);                         // nested wait, plain
  void handle_line (QString const& line);
  void parse_slice_line (int slice, QString const& line);
  int owned_slice_by_letter (int letter) const;
  int owned_slice () const;
  bool slice_exists (int n) const;
  QString slice_status (int n) const;            // the last status line of slice n, lower case ('' if none)
  QString handle_hex () const;
  void udp_register ();
  bool start_session ();                         // the whole start-up, or error_
  void release (bool tell_radio);
  QString map_mode (MODE) const;
  MODE unmap_mode (QString const&) const;

  // ---- audio (mirrors TCITransceiver)
  quint32 writeAudioData (float * data, qint32 maxSize);
  quint16 readAudioData (float * data, qint32 maxSize);
  qint16 postProcessSample (qint16 sample) const;
  void store (float * source, size_t numFrames, qint16 * dest);
  float * load (qint16 sample, float * dest)
  {
    static constexpr float K1 = 0.999 / 0x7FFF;
    float const value = K1 * static_cast<float> (sample);
    *dest++ = value;
    *dest++ = value;
    return dest;
  }
  void tx_audio (bool keyed);
  enum ModulatorState {Synchronizing, Active, Idle};

  int slice_letter_;                 // what Settings asked for, 0 = A
  QString host_;
  quint16 port_;
  bool use_for_ptt_;
  bool do_snr_;
  bool do_pwr_;
  bool tci_audio_;      // rig audio in either direction
  bool tci_rx_audio_;   // JTDX-VU: receive audio from the rig
  bool tci_tx_audio_;   // JTDX-VU: transmit audio to the rig
  int radio_rfpower_ {-1}, radio_tunepower_ {-1};   // as the radio reports them, -1 = not yet                   // JTDX-VU's "TCI audio" tick: we are the sound card
  QString error_;

  QTcpSocket * socket_;
  QUdpSocket * audio_;
  QTimer * tx_timer_;
  QTimer * wait_timer_;               // unused since 2026-10-07 (one loop per wait now)
  QEventLoop * wait_loop_;
  QList<QEventLoop *> loops_;         // every wait in progress, innermost last
  void wake ();                       // end every wait so it re-checks its condition
  int nested_waits_ {0};
  int key_failures_ {0};   // key-ups in a row the radio did not confirm
  // what JTDX-VU asked for that is not on the radio yet: set while connecting
  // or while another command is in progress, applied as soon as possible
  Frequency pending_frequency_ {0};
  MODE pending_mode_ {UNK};
  bool apply_mode (MODE m);           // send "slice set n mode=", true if the radio took it
  bool stop_aborting_wait_ {false};

  QByteArray rx_buf_;
  int seq_;
  QMap<int, QPair<quint32, QString>> replies_;   // seq -> code, body
  QStringList status_log_;
  QString last_slice_line_;
  quint32 handle_;
  quint32 bound_handle_ {0};         // JTDX-VU: we joined this GUI client's station as a non-GUI client (0 = we are a GUI client)
  QString client_id_;                // our client id, sent with "client gui" as SmartSDR does, so others can bind to us
  QString owner_hex () const;        // "client_handle=0x..." of whoever owns our slice: the GUI client we joined, else us
  bool bind_to_gui_client ();        // the radio's two-GUI-client limit: join an existing GUI client's station
  void drop_stale_session ();        // close our previous session if the radio still holds it
  bool connected_;
  bool ready_;
  QString model_;

  int slice_;                        // the slice in use, -1 none
  bool slice_created_;
  int dax_ch_;
  quint32 rx_stream_;
  quint32 tx_stream_;
  bool tx_dax_;
  // JTDX-VU: a station has one DAX TX stream (KK4CDK, 2026-10-18). A copy that
  // joined a station and could not create its own sends on the station's
  bool tx_borrowed_ {false};         // tx_stream_ is the station's, not ours: never remove it
  bool tx_refused_ {false};          // JTDX-VU: the radio refused "dax audio set N tx=1" (a joined copy on a FLEX-6700, KK4CDK)
  QMap<quint32, quint32> dax_tx_streams_;   // every dax_tx stream the radio reported -> its client handle
  QHash<quint32, QString> client_station_;  // client handle -> station= from its client status
  quint32 station_tx_stream () const;       // the joined station's dax_tx stream, 0 = none
  void use_tx_stream ();             // transmit set dax=1 and route our DAX channel's TX to our slice
  // JTDX-VU TX relay (KK4CDK's third and fourth copies, FLEX-6700): the radio
  // takes DAX TX audio only from a station's GUI client, so a copy that joined
  // a station sends its TX packets over localhost to the JTDX-VU copy that is
  // that GUI client, which sends them on to the radio on its own stream.  The
  // GUI copy names its relay port in a file in the temp folder, one per
  // client handle; the joined copy looks it up at start and at each key-up.
  QUdpSocket * relay_in_ {nullptr};  // GUI copy: where joined copies send
  QString relay_file_;               // GUI copy: the file naming relay_in_'s port
  quint16 relay_to_ {0};             // joined copy: the GUI copy's relay port, 0 = none
  qint64 relay_last_ms_ {0};
  quint32 relay_packets_ {0};
  qint64 rf_start_ms_ {0};           // meter: when FWDPWR went over 1 W, 0 = not on air
  double rf_peak_w_ {0.};
  QString relay_path (quint32 handle) const;
  void relay_open ();
  void relay_close ();
  void relay_lookup (bool at_start = false);

  Frequency frequency_;              // from the radio
  Frequency last_set_frequency_;
  MODE mode_;
  QString mode_str_;
  bool PTT_;
  bool busy_;
  qint64 last_rx_audio_ms_ {0};
  qint64 last_udp_register_ms_ {0};

  // ---- RX decimation into the decoder
  JTDXDateTime * m_jtdxtime;
  double m_period = 15.0;
  unsigned m_downSampleFactor;
  qint32 m_samplesPerFFT;
  static size_t const max_buffer_size {7 * 512};
  QScopedArrayPointer<short> m_buffer;
  unsigned m_bufferPos;
  bool audio_on_;
  static size_t const bytesPerFrame = 2;
  QByteArray rx_floats_;             // 48 kHz stereo frames made from the 24 kHz mono stream

  // ---- modulator (as TCITransceiver)
  bool m_quickClose = false;
  unsigned m_symbolsLength;
  static double constexpr m_twoPi = 2.0 * 3.141592653589793238462;
  unsigned m_nspd = 2048 + 512;
  double m_phi, m_dphi, m_amp, m_nsps, m_trfrequency, m_frequency0, m_snr, m_fac, m_toneSpacing, m_fSpread, m_TRperiod;
  qint64 m_silentFrames;
  qint16 m_ramp;
  ModulatorState m_state;
  bool m_tuning;
  bool m_periodFree {false};
  bool m_addNoise;
  bool m_cwLevel;
  unsigned m_ic;
  unsigned m_isym0;
  int m_j0;
  double m_toneFrequency0;
  quint32 audioSampleRate;

  // ---- DAX TX pacing
  bool tx_keyed_;
  quint8 tx_packet_count_;
  QElapsedTimer tx_clock_;
  qint64 tx_sent_frames_;
  float tx_gain_;
  QByteArray tx_scratch_;
  std::string debug_file_;
  // ---- Flex panel / meters (MSHV's panel, fed through FlexShared)
  struct MeterDef {QString src, nam, unit; int num {-1};};
  QHash<int, MeterDef> meter_defs_;
  int meter_fwd_ {-1}, meter_ref_ {-1}, meter_swr_ {-1};
  double level_dbm_ {-200}, fwd_w_ {0}, swr_ {0};
  QHash<int, std::function<void (quint32)>> on_reply_;   // seq -> what to do with its code
  QTimer * cmd_timer_ {nullptr};
  void parse_panel_status (QString const& line);
  void parse_meters (char const * buf, int len);
  void publish_status ();
  // trace of every command, reply, status line and wait (flex_trace.txt in the
  // profile's data folder, restarted at each connect) - for on-air debugging
  void trace (QString const& what);
  FILE * trace_ {nullptr};
  QElapsedTimer trace_clock_;
};

#endif
