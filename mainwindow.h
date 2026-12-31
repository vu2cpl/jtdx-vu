
// -*- Mode: C++ -*-
#ifndef MAINWINDOW_H
#define MAINWINDOW_H
#ifdef QT5
#include <QtWidgets>
#else
#include <QtGui>
#endif
#include <QThread>
#include <QTimer>
#include <QList>
#include <QStringList>
#include <QAudioDeviceInfo>
#include <QScopedPointer>
#include <QDir>
#include <QProgressDialog>
#include <QAbstractSocket>
#include <QHostAddress>
#include <QPointer>
#include <QSet>
#include <QFuture>
#include <QFutureWatcher>
#include <QFileSystemWatcher>
#include <QClipboard>

#include "NonInheritingProcess.hpp"
#include "AudioDevice.hpp"
#include "commons.h"
#include "Radio.hpp"
#include "Modes.hpp"
#include "Configuration.hpp"
#include "WSPRBandHopping.hpp"
#include "Transceiver.hpp"
#include "DisplayManual.hpp"
#include "psk_reporter.h"
#include "logbook/logbook.h"
#include "decodedtext.h"
#include "JTDXMessageBox.hpp"
#include "qsohistory.h"
#include "JTDXDateTime.h"


//--------------------------------------------------------------- MainWindow
namespace Ui {
  class MainWindow;
}

class QProcessEnvironment;
class QSettings;
class QNetworkAccessManager;
class QLineEdit;
class QBoxLayout;
class QFont;
class QHostInfo;
class WideGraph;
class LogQSO;
class Transceiver;
class MessageClient;
class QTime;
class WSPRBandHopping;
class HelpTextWindow;
class EQSL;
class ClubLog;
class UpdateCheck;
class BandModeSwitcher;
class JttyPanel;
class FlexPanel;
class JttyHeardList;
class QListWidget;
class QSlider;
class QAction;
#include <QTextBlock>
#include <QDateTime>
#include <QColor>
#include <QVector>

// JTDX-VU: JTTY decode lines, keyed by the decoder's message id
struct JttyDecodeLine
{
  qint64 messageId {0};
  float frequency {0.f};
  QString text;
  float sequenceStart {0.f};
  QDateTime messageStartUtc;
  bool complete {false};
  bool written {false};
  QStringList heardCalls;     // calls already passed to the calls-heard list
};
struct JttyQsoLine
{
  qint64 messageId {0};
  float frequency {0.f};
  QString text;
  float sequenceStart {0.f};
  QDateTime messageStartUtc;
};
class WSPRNet;
class SoundOutput;
class Modulator;
class SoundInput;
class Detector;
class SampleDownloader;
class DecodedText;
class MainWindow : public QMainWindow
{
  Q_OBJECT;

public:
  using Frequency = Radio::Frequency;
  using FrequencyDelta = Radio::FrequencyDelta;
  using Mode = Modes::Mode;
  qint32  m_exitCode;

  // Multiple instances: call MainWindow() with *thekey
  explicit MainWindow(bool multiple, QSettings *, QSharedMemory *shdmem,
                      unsigned downSampleFactor, QNetworkAccessManager * network_manager,
                      QProcessEnvironment const&, QWidget *parent = 0);
  ~MainWindow();

public slots:
  void showSoundInError(const QString& errorMsg);
  void showSoundOutError(const QString& errorMsg);
  void showStatusMessage(const QString& statusMsg, int timeout = 0);
  void dataSink(qint64 frames);
  void tci_mod_active(bool on) {m_tci_mod_active = on;}
  void setTciAudio ();   // JTDX-VU
  void setPeriods ();
  void diskDat();
  void freezeDecode(int n);
  void guiUpdate();
  void doubleClickOnCall(bool alt, bool ctrl);
  void doubleClickOnCall2(bool alt, bool ctrl);
  void readFromStdout();
  void process_Auto();
  void p1ReadFromStdout();
  void setXIT(int n, Frequency base = 0u);
  void setFreq4(int rxFreq, int txFreq);
  void setRxFreq4(int rxFreq);
  void filter_on();
  void toggle_filter();
  void escapeHalt();

protected:
  virtual void keyPressEvent( QKeyEvent *e );
  void  closeEvent(QCloseEvent*);
  void childEvent(QChildEvent *) override;
  virtual bool eventFilter(QObject *object, QEvent *event);
  virtual void resizeEvent(QResizeEvent *event);
  virtual void mousePressEvent(QMouseEvent *event);

private slots:
  void on_tx1_editingFinished();
  void on_tx2_editingFinished();
  void on_tx3_editingFinished();
  void on_tx4_editingFinished();
  void on_tx5_currentTextChanged (QString const&);
  void on_tx5_currentIndexChanged(int index);
  void on_tx6_editingFinished();
  void on_wantedCall_textChanged(const QString &arg1);
  void on_wantedCountry_textChanged(const QString &arg1);
  void on_wantedPrefix_textChanged(const QString &arg1);
  void on_wantedGrid_textChanged(const QString &arg1);
  void on_directionLineEdit_textChanged(const QString &arg1);
  void on_direction1LineEdit_textChanged(const QString &arg1);
  void on_spotLineEdit_textChanged(const QString &text);
  void on_propLineEdit_textChanged(const QString &text);
  void on_actionSettings_triggered();
  void jttyModeSelected();  // JTDX-VU
  void ft2ModeSelected();   // JTDX-VU
  void on_monitorButton_clicked (bool);
  void on_swlButton_clicked (bool);
  void on_filterButton_clicked (bool);
  void on_AGCcButton_clicked (bool);
  void on_actionAbout_triggered();
  void on_enableTxButton_clicked (bool);
  void on_stopTxButton_clicked();
  void on_stopButton_clicked();
  void on_AnsB4Button_clicked (bool);
  void on_singleQSOButton_clicked (bool);
  void on_bypassButton_clicked (bool);
  void on_pbSpotDXCall_clicked ();  
  void on_actionJTDX_Web_Site_triggered();
  void on_actionJTDX_Forum_triggered();
//  void on_actionLocal_User_Guide_triggered();
  void on_actionWide_Waterfall_triggered();
  void on_actionOpen_triggered();
  void on_actionOpen_next_in_directory_triggered();
  void on_actionDecode_remaining_files_in_directory_triggered();
  void on_actionDelete_all_wav_files_in_SaveDir_triggered();
  void on_actionOpen_log_directory_triggered ();
  void on_actionNone_triggered();
  void on_actionSave_all_triggered();
  void on_actionEnglish_triggered();
  void on_actionEstonian_triggered();
  void on_actionRussian_triggered();
  void on_actionPolish_triggered();
  void on_actionPortuguese_triggered();
  void on_actionPortuguese_BR_triggered();
  void on_actionCatalan_triggered();
  void on_actionCroatian_triggered();
  void on_actionDanish_triggered();
  void on_actionDutch_triggered();
  void on_actionHungarian_triggered();
  void on_actionSpanish_triggered();
  void on_actionSwedish_triggered();
  void on_actionFrench_triggered();
  void on_actionItalian_triggered();
  void on_actionLatvian_triggered();
  void on_actionChinese_simplified_triggered();
  void on_actionChinese_traditional_triggered();
  void on_actionJapanese_triggered();
  void on_actionCallNone_toggled(bool checked);
  void on_actionCallFirst_toggled(bool checked);
  void on_actionCallMid_toggled(bool checked);
  void on_actionCallEnd_toggled(bool checked);
  void on_actionCallPriorityAndSearchCQ_toggled(bool checked);
  void on_actionMaxDistance_toggled(bool checked);
  void on_actionAnswerWorkedB4_toggled(bool checked);
  void on_actionCallWorkedB4_toggled(bool checked);
  void on_actionCallHigherNewCall_toggled(bool checked);
  void on_actionSingleShot_toggled(bool checked);
  void on_actionAutoFilter_toggled(bool checked);
  void on_actionEnable_hound_mode_toggled(bool checked);
  void on_actionUse_TX_frequency_jumps_triggered(bool checked);
  void on_actionMTAuto_triggered();
  void on_actionMT1_triggered();
  void on_actionMT2_triggered();
  void on_actionMT3_triggered();
  void on_actionMT4_triggered();
  void on_actionMT5_triggered();
  void on_actionMT6_triggered();
  void on_actionMT7_triggered();
  void on_actionMT8_triggered();
  void on_actionMT9_triggered();
  void on_actionMT10_triggered();
  void on_actionMT11_triggered();
  void on_actionMT12_triggered();
  void on_actionMT13_triggered();
  void on_actionMT14_triggered();
  void on_actionMT15_triggered();
  void on_actionMT16_triggered();
  void on_actionMT17_triggered();
  void on_actionMT18_triggered();
  void on_actionMT19_triggered();
  void on_actionMT20_triggered();
  void on_actionMT21_triggered();
  void on_actionMT22_triggered();
  void on_actionMT23_triggered();
  void on_actionMT24_triggered();
  void on_actionAcceptUDPCQ_triggered();
  void on_actionAcceptUDPCQ73_triggered();
  void on_actionAcceptUDPAny_triggered();
  void on_actionDisableTx73_toggled(bool checked);
  void on_actionShow_tooltips_main_window_toggled(bool checked);
  void on_actionColor_Tx_message_buttons_toggled(bool checked);
  void on_actionCallsign_to_clipboard_toggled(bool checked);
  void on_actionCrossband_160m_JA_toggled(bool checked);
  void on_actionCrossband_160m_HL_toggled(bool checked);
  void on_actionCrossband_160m_VU_toggled(bool checked);   // JTDX-VU
  void on_actionShow_messages_decoded_from_harmonics_toggled(bool checked);
  void on_actionMyCallRXFwindow_toggled(bool checked);
  void on_actionWantedCallRXFwindow_toggled(bool checked);
  void on_actionFT8SensMin_toggled(bool checked);
  void on_actionlowFT8thresholds_toggled(bool checked);
  void on_actionFT8subpass_toggled(bool checked);
  void on_actionFT8EarlyStart_toggled(bool checked);
  void on_actionFT8WidebandDXCallSearch_toggled(bool checked);
  void on_actionBypass_text_filters_on_RX_frequency_toggled(bool checked);
  void on_actionBypass_all_text_filters_toggled(bool checked);
  void on_actionEnable_main_window_popup_toggled(bool checked);
  void on_actionAutoErase_toggled(bool checked);
  void on_actionEraseWindowsAtBandChange_toggled(bool checked);
  void on_actionReport_message_priority_toggled(bool checked);
  void on_actionKeyboard_shortcuts_triggered();
  void on_actionSpecial_mouse_commands_triggered();
  void on_actionCopyright_Notice_triggered();
  void on_DecodeButton_clicked (bool);
  void decode();
  void decodeBusy(bool b);
  void on_EraseButton_clicked();
  void on_ClearDxButton_clicked();
  void on_txb1_clicked();
  void on_TxMinuteButton_clicked(bool checked);
  void on_rrrCheckBox_stateChanged(int arg1);
  void on_rrr1CheckBox_stateChanged(int arg1);
  void set_ntx(int n);
  void on_txb2_clicked();
  void on_txb3_clicked();
  void on_txb4_clicked();
  void on_txb5_clicked();
  void on_txb6_clicked();
  void on_lookupButton_clicked();
  void on_addButton_clicked();
  void on_dxCallEntry_textChanged(const QString &arg1);
  void on_dxGridEntry_textChanged(const QString &arg1);
  void on_genStdMsgsPushButton_clicked();
  void on_logQSOButton_clicked();
  void on_actionJT9_triggered();
  void on_actionT10_triggered();
  void on_actionFT4_triggered();
  void on_actionFT8_triggered();
  void on_actionJT65_triggered();
  void on_actionJT9_JT65_triggered();
  void on_TxFreqSpinBox_valueChanged(int arg1);
  void on_actionSave_decoded_triggered();
  void on_actionQuickDecode_triggered();
  void on_actionMediumDecode_triggered();
  void on_actionDeepestDecode_triggered();
  void on_actionDecFT8cycles1_triggered();
  void on_actionDecFT8cycles2_triggered();
  void on_actionDecFT8cycles3_triggered();
  void on_actionDecFT8SWLcycles1_triggered();
  void on_actionDecFT8SWLcycles2_triggered();
  void on_actionDecFT8SWLcycles3_triggered();
  void on_actionRXfLow_triggered();
  void on_actionRXfMedium_triggered();
  void on_actionRXfHigh_triggered();
  void on_actionFT4fast_triggered();
  void on_actionFT4medium_triggered();
  void on_actionFT4deep_triggered();
  void on_actionSwitch_Filter_OFF_at_sending_73_triggered(bool checked);
  void on_actionSwitch_Filter_OFF_at_getting_73_triggered(bool checked);
  void bumpFqso(int n);
  void on_actionErase_ALL_TXT_triggered();
  void on_actionErase_wsjtx_log_adi_triggered();
  void on_actionOpen_wsjtx_log_adi_triggered();
  void startTx2();
  void stopTx();
  void stopTx2();
  void on_pbCallCQ_clicked();
  void on_pbAnswerCaller_clicked();
  void on_pbSendRRR_clicked();
  void on_pbAnswerCQ_clicked();
  void on_pbSendReport_clicked();
  void on_pbSend73_clicked();
  void on_rbGenMsg_clicked(bool checked);
  void on_rbFreeText_clicked(bool checked);
  void on_freeTextMsg_currentTextChanged (QString const&);
  void on_freeTextMsg_currentIndexChanged(int index);
  void on_rptSpinBox_valueChanged(int n);
  void killFile();
  void set_language(QString const& lang);
  void on_tuneButton_clicked (bool);
  void on_pbR2T_clicked();
  void on_pbT2R_clicked();
  void acceptQSO2(QDateTime const&, QString const& call, QString const& grid
                  , Frequency dial_freq, QString const& mode
                  , QString const& rpt_sent, QString const& rpt_received
                  , QString const& tx_power, QString const& comments
                  , QString const& name, QDateTime const&, QString const& eqslcomments
                  , QByteArray const& myadif2);
  void on_bandComboBox_currentIndexChanged (int index);
  void on_bandComboBox_activated (int index);
  void on_readFreq_clicked();
  void on_pbTxMode_clicked();
  void on_RxFreqSpinBox_valueChanged(int n);
  void on_candListSpinBox_valueChanged(int n);
  void on_pbTxLock_clicked(bool);
  void on_skipTx1_clicked(bool checked);
  void on_skipGrid_clicked(bool checked);
  void on_outAttenuation_valueChanged (int);
  void rigOpen ();
  void handle_transceiver_update (Transceiver::TransceiverState const&);
  void handle_transceiver_failure (QString const& reason);
  void on_actionShort_list_of_add_on_prefixes_and_suffixes_triggered();
  void band_changed (Frequency);
  void monitor (bool);
  void stop_tuning ();
  void stopTuneATU();
  void enableTx_mode(bool);
  void enableTxButton_off();
  void on_hintButton_clicked(bool);
  void on_HoundButton_clicked(bool);
  void on_AutoTxButton_clicked(bool);
  void on_AutoSeqButton_clicked(bool);
  void networkError (QString const&);
  void statusUpdate () const;
  void add_child_to_event_filter (QObject *);
  void remove_child_from_event_filter (QObject *);
  void txwatchdog (bool triggered);
  void update_watchdog_label ();
  void on_cbMenus_toggled(bool b);
  void on_cbShowWanted_toggled(bool b);
  void profileMenuSetup ();            // JTDX-VU: profiles (one settings set per rig)
  void profileMenuFill ();
  void profileSwitch (QString const& name);
  void profileNew ();
  void profileDelete (QString const& name);
  QString profileName () const;
  QString profileIni (QString const& name) const;
  QString profileData (QString const& name) const;
  QStringList profileNames () const;
  void on_cbShowSpot_toggled(bool b);
  void dynamicButtonsInit();
  void on_actionWSPR_2_triggered();
  void on_TxPowerComboBox_currentIndexChanged(const QString &arg1);
  void on_sbTxPercent_valueChanged(int n);
  void on_cbUploadWSPR_Spots_toggled(bool b);
  void WSPR_config(bool b);
  void uploadSpots();
  void TxAgain();
  void RxQSY();
  void uploadResponse(QString response);
  void on_WSPRfreqSpinBox_valueChanged(int n);
  void on_pbTxNext_clicked(bool b);
  void set_scheduler(QString const& band,bool mixed);
  void haltTx(QString reason);
  void haltTxTuneTimer();
  void logChanged();
  bool stdCall(QString const& w);
  void ScrollBarPosition(int n);
  void on_S_meter_button_clicked(bool checked);

private:
  Q_SIGNAL void initializeAudioOutputStream (QAudioDeviceInfo,
      unsigned channels, unsigned msBuffered) const;
  Q_SIGNAL void stopAudioOutputStream () const;
  Q_SIGNAL void startAudioInputStream (QAudioDeviceInfo const&,
      int framesPerBuffer, AudioDevice * sink,
      unsigned downSampleFactor, AudioDevice::Channel) const;
  Q_SIGNAL void suspendAudioInputStream () const;
  Q_SIGNAL void resumeAudioInputStream () const;
  Q_SIGNAL void startDetector (AudioDevice::Channel) const;
  Q_SIGNAL void FFTSize (unsigned) const;
  Q_SIGNAL void detectorClose () const;
  Q_SIGNAL void finished () const;
  Q_SIGNAL void transmitFrequency (double) const;
  Q_SIGNAL void endTransmitMessage (bool quick = false) const;
  Q_SIGNAL void tune (bool = true) const;
  Q_SIGNAL void sendMessage (unsigned symbolsLength, double framesPerSymbol,
      double frequency, double toneSpacing,
      SoundOutput *, AudioDevice::Channel = AudioDevice::Mono,
      bool synchronize = true, double dBSNR = 99., int TRperiod=60) const;
  Q_SIGNAL void outAttenuationChanged (qreal) const;
  Q_SIGNAL void toggleShorthand () const;

private:
  void hideMenus (bool b);

  JTDXDateTime * m_jtdxtime;
  QProcessEnvironment const& m_env;
  QDir m_dataDir;
  bool m_valid;
  QString m_revision;
  bool m_multiple;
  QSettings * m_settings;

  QScopedPointer<Ui::MainWindow> ui;

  // other windows
  Configuration m_config;
  WSPRBandHopping m_WSPR_band_hopping;
  bool m_WSPR_tx_next;
  JTDXMessageBox m_rigErrorMessageBox;
  QScopedPointer<SampleDownloader> m_sampleDownloader;

  QScopedPointer<WideGraph> m_wideGraph;
  QScopedPointer<LogQSO> m_logDlg;
  QScopedPointer<HelpTextWindow> m_shortcuts;
  QScopedPointer<HelpTextWindow> m_prefixes;
  QScopedPointer<HelpTextWindow> m_mouseCmnds;

  Transceiver::TransceiverState m_rigState;
  Frequency  m_lastDialFreq;
  QString m_lastBand;
  Frequency  m_callingFrequency;
  Frequency  m_dialFreqRxWSPR;  // best guess at WSPR QRG

  Detector * m_detector;
  unsigned m_FFTSize;
  SoundInput * m_soundInput;
  Modulator * m_modulator;
  SoundOutput * m_soundOutput;
  int m_rx_audio_buffer_frames;
  int m_tx_audio_buffer_frames;
  int m_outAttenuation = 225;
  QThread m_audioThread;
  QClipboard *clipboard = QGuiApplication::clipboard();

  double  m_TRperiod;

  qint64  m_msErase;
  qint64  m_secBandChanged;
  qint64  m_secTxStopped;
  qint64  m_msDecStarted;
  Frequency m_freqNominal;
  Frequency m_freqTxNominal;
  quint64  m_lastDisplayFreq;
  quint64  m_mslastTX;
  quint64  m_mslastMon;

  qint32  m_waterfallAvg;
  qint32  m_ntx;
  qint32  m_addtx;
  qint32  m_nlasttx;
  qint32  m_lapmyc;
  qint32  m_delay;
  qint32  m_timeout;
  qint32  m_XIT;
  qint32  m_ndepth;
  qint32  m_ncandthin;
  qint32  m_nFT8Cycles;
  qint32  m_nFT8SWLCycles;
  qint32  m_nFT8RXfSens;
  qint32  m_nFT4depth;
  qint32  m_sec0;
  qint32  m_RxLog;
  qint32  m_nutc0;
  qint32  m_ntr;
  qint32  m_tx;
  qint32  m_hsym;
  qint32  m_nsps;
  qint32  m_hsymStop;
  qint32  m_ncw;
  qint32  m_secID;
  qint32  m_dBm;
  qint32  m_pctx;
  qint32  m_nseq;
  qint32  m_nWSPRdecodes;
  qint32  m_used_freq;
  qint32  m_nguardfreq;
  qint32  m_idleMinutes;
  qint32  m_oldTx5Index;
  qint32  m_oldFreeMsgIndex;
  qint32  m_ft8threads;
  qint32  m_acceptUDP;
  qint32  m_lastCallingFreq;
  qint32  m_saveWav;
  qint32  m_callMode;
  qint32  m_ft8Sensitivity;
  qint32  m_position;
  qint32  m_nsecBandChanged;
  qint32  m_nDecodes;
  qint32  m_ncand;
    
  bool    m_btxok;		//True if OK to transmit
  bool    m_diskData;
  bool    m_loopall;
  bool    m_decoderBusy;
  bool    m_txFirst;
  bool    m_txGenerated;
  bool    m_rrr;
  bool    m_enableTx;
  bool    m_restart;
  bool    m_startAnother;
  bool    m_showHarmonics;
  bool	  m_showMyCallMsgRxWindow;
  bool    m_showWantedCallRxWindow;
  bool    m_FT8EarlyStart;
  bool    m_bypassRxfFilters;
  bool    m_bypassAllFilters;
  bool    m_windowPopup;
  bool    m_autoErase;
  bool    m_autoEraseBC;
  bool    m_rprtPriority;
  bool    m_call3Modified;
  bool    m_dataAvailable;
  bool    m_killAll;
  bool    m_bDecoded;
  bool    m_noSuffix;
  bool    m_blankLine;
  bool    m_notified;
  bool    m_start;
  bool    m_start2;
  bool    m_decodedText2;
  bool    m_freeText;
  bool    m_sentFirst73;
  bool    m_reply_me;
  bool	  m_reply_other;
  bool	  m_reply_CQ73;
  bool	  m_tci_mod_active;
  bool    m_tci;     // rig audio in either direction
  bool    m_tciRx;   // JTDX-VU: receive audio from the rig, else the sound card
  bool    m_tciTx;   // JTDX-VU: transmit audio to the rig, else the sound card
  qint32  m_counter;
  qint32  m_currentMessageType;
  QString m_currentMessage;
  QString m_curMsgTx;
  qint32  m_lastMessageType;
  QString m_lastMessageSent;
  bool    m_lockTxFreq;
  bool    m_skipTx1;
  bool    m_swl;
  bool    m_filter;
  bool    m_agcc;
  bool    m_hint;
  bool    m_disable_TX_on_73;
  bool    m_showTooltips;
  bool    m_autoTx;
  bool    m_autoseq;
  bool    m_wasAutoSeq;
  bool    m_Tx5setAutoSeqOff;
  bool    m_FTsetAutoSeqOff;
  bool    m_uploadSpots;
  bool    m_uploading;
  bool    m_txNext;
  bool    m_grid6;
  bool    m_tuneup;
  bool    m_bTxTime;
  bool    m_rxDone;
  bool    m_bSimplex; // not using split even if it is available
  bool	  m_logqso73;
  bool	  m_processAuto_done;
  bool    m_haltTrans;
  bool	  m_crossbandOptionEnabled;
  bool	  m_crossbandHLOptionEnabled;
  bool	  m_crossbandVUOptionEnabled {false};   // JTDX-VU: 160m crossband with India (1808 / 1840)
  QString m_repliedCQ;
  QString m_dxbcallTxHalted;
  QString m_currentQSOcallsign;
  bool m_callPrioCQ;
  bool m_callFirst73;
  QString m_dblClickCall;       // JTDX-VU: DX call picked by double-click: keep calling it even while it works others
  QHash<QString, QString> m_queueHeard;   // JTDX-VU: queued base call -> his decode line, this decode
  QSet<QString> m_queueWait;     // JTDX-VU: base calls queued by Halt and queue: wait for his CQ, RRR, RR73 or 73
  QString m_freePickCall;        // JTDX-VU: base call picked from the queue only because he was free (his CQ, RRR, RR73, 73)
  QString m_freeBusyCall;        // JTDX-VU: that station seen working someone else in this decode
  bool m_haltKeepHistory {false}; // JTDX-VU: Halt and queue keeps his AutoSeq history (he may call back)
  // JTDX-VU auto queue (Manoj, 2026-12-10): in a CQ run, a station who calls
  // us 4 times unanswered is queued and called with his report after a decode
  // with no callers; his QSO can be logged without RR73 / 73
  struct AutoQ {QString call; QString line; QSet<QString> periods; qint64 lastMs {0}; qint64 queuedMs {0};};
  QHash<QString, AutoQ> m_autoQ;         // base call
  QAction * m_autoQAction {nullptr};
  QAction * m_autoQLogAction {nullptr};
  QAction * m_specialMsgAction {nullptr};
  QAction * m_superFoxAction {nullptr};   // JTDX-VU: Hound, the Fox is a SuperFox
  QString m_autoQCall;                   // base call of the auto-queued station being called
  qint64 m_autoQSince {0};
  bool m_autoQAnswered {false};
  bool m_forceAutoLog {false};           // the next Log QSO goes in without the dialog (auto queue)
  bool runMode () const;
  void autoQNote (QString const& deCall, DecodedText & decoded);
  void autoQCheck ();
  bool hisPeriodDecoded () const;
  QString autoQNext ();
  bool autoQLogDrop (int status, int count);
  void smTakeover ();
  bool smNextAfter (QString const& dx) const;   // JTDX-VU: the Special Message's next station answered: work him
  QString specialMsg ();
  void specialMsgApply (bool atTx = false);
  bool m_dxHeard {false};         // JTDX-VU: the DX call was decoded in this decode
  int m_dxMissed {0};             // JTDX-VU: our Rx periods in a row without a decode of m_dxMissedCall
  bool m_callerHeard {false};     // JTDX-VU: someone else called us in this decode (fadeCheck)
  bool m_callersWhileMissed {false}; // JTDX-VU: someone else called us during the missed periods
  QString m_dxMissedCall;
  QString m_houndPauseCall;       // JTDX-VU: Hound mode, Tx paused for this faded-out Fox (DX call kept)
  qint64 m_houndPauseUntil {0};   // JTDX-VU: when the Hound pause gives up (ms since epoch)
  QString m_fadeWaitCall;         // JTDX-VU: station halted and queued by fadeCheck: Enable Tx shows "Waiting CALL"
  int m_fadeWaitMin {2};          // JTDX-VU: AutoSeq > Faded-out DX wait, minutes (0 = no limit)
  QTimer m_fadeTimeoutTimer;      // JTDX-VU: checks m_fadeDeadline every few seconds
  QHash<QString, qint64> m_fadeDeadline; // JTDX-VU: faded-out call -> when he leaves the queue (ms since epoch)
  QHash<QString, bool> m_fadeFromCq; // JTDX-VU: base call -> his QSO answered our CQ (first fade)
  struct QsoResume {int progress; QString rpt;};
  QHash<QString, QsoResume> m_qsoResume; // JTDX-VU: queued base call -> where his QSO stood when Tx stopped for him
  QString m_enableTxText;         // JTDX-VU: the Enable Tx button's own text, put back after "Waiting CALL"
  bool m_maxDistance;
  bool m_answerWorkedB4;
  bool m_callWorkedB4;
  bool m_callHigherNewCall;
  bool m_singleshot;
  bool m_autofilter;
  bool m_houndMode;
  bool m_commonFT8b;
  bool m_houndTXfreqJumps;
  bool m_spotDXsummit;
  qint32 m_FilterState;
  bool m_manualDecode;
  bool m_haltTxWritten;
  bool m_strictdirCQ;
  bool m_colorTxMsgButtons;
  bool m_txbColorSet;
  bool m_bMyCallStd;
  bool m_bHisCallStd;
  bool m_callNotif;
  bool m_gridNotif;
  bool m_qsoLogged;
  bool m_logInitNeeded;
  bool m_wantedchkd;
  bool m_menus;
  bool m_wasSkipTx1;
  bool m_modeChanged;
  bool m_FT8WideDxCallSearch;
  bool m_multInst;
  bool m_myCallCompound;
  bool m_hisCallCompound;
  bool m_callToClipboard;
  bool m_rigOk;
  bool m_bandChanged;
  bool m_useDarkStyle;
  bool m_lostaudio;
  bool m_lasthint;
  bool m_monitoroff;
  bool m_savedRRR;
  QString m_lang;
  QString m_lastloggedcall;
  QString m_cqdir;
  QString m_lastMode;
  QString m_callsign;
  QString m_grid;
  QString m_name;
  QString m_timeFrom;
  QString m_m_prefix;
  QString m_m_continent;
  QString m_spotText;
  QDateTime m_lastloggedtime;
  enum QSOProgress
    {
      CALLING,
      REPLYING,
      REPORT,
      ROGER_REPORT,
      ROGERS,
      SIGNOFF
    };
  QSOProgress m_QSOProgress;
  QSOProgress m_transmittedQSOProgress;
  char    m_msg[100][80];

  // labels in status bar
  QLabel * tx_status_label;
  QLabel * mode_label;
  QLabel * last_tx_label;
  void update_rig_mode_indicator (Transceiver::TransceiverState const&);   // JTDX-VU
  void set_rig_status_style (char const * colour);                          // JTDX-VU
  QLabel * txwatchdog_label;
  QProgressBar* progressBar;
  QLabel * date_label;
  QLabel * lastlogged_label;
  QLabel * qso_count_label;

  JTDXMessageBox msgBox0;

  QFuture<void> m_wav_future;
  QFutureWatcher<void> m_wav_future_watcher;
  QFutureWatcher<QString> m_saveWAVWatcher;

  QFileSystemWatcher *fsWatcher;

  NonInheritingProcess proc_jtdxjt9;
  NonInheritingProcess p1;
  NonInheritingProcess p3;

  WSPRNet *wsprNet;
  EQSL *Eqsl;
  ClubLog *m_clubLog {nullptr};  // JTDX-VU
  class CtyUpdate *m_ctyUpdate {nullptr};  // JTDX-VU
  UpdateCheck *m_updateCheck {nullptr};  // JTDX-VU: Help > Check for Updates..., automatic daily check
  BandModeSwitcher *m_switcher {nullptr};  // JTDX-VU
  bool m_nonstop {false};  // JTDX-VU Non-stop (Tx watchdog still applies)
  QStringList m_queue;          // JTDX-VU: right-click queue, called by AutoSeq when next decoded
  struct BandQueue { QStringList queue; QSet<QString> wait; };
  QHash<QString, BandQueue> m_bandQueues;   // JTDX-VU: the queue of each band we left, back when we return
  QString m_queueBand;          // JTDX-VU: the band m_queue belongs to
  QWidget * m_queueBox {nullptr};
  QListWidget * m_queueList {nullptr};
  QStringList m_ignored;        // JTDX-VU: right-click > Ignore, never answered by AutoSeq (kept per profile)
  QListWidget * m_ignoreList {nullptr};
  QLabel * m_queueLabel {nullptr};
  QLabel * m_ignoreLabel {nullptr};
  QString m_lastLoggedKey;      // JTDX-VU: base call|band|mode of the last QSO logged
  QSlider * m_rxGainSlider {nullptr};   // JTDX-VU: RX gain
  int m_wantedShow {15};                // JTDX-VU: which wanted filters show (call 1, prefix 2, grid 4, country 8)
  QList<QAction *> m_wantedShowActions;
  QMenu *m_profileMenu {nullptr};       // JTDX-VU: profiles
  bool m_stopAfterQso {false};  // JTDX-VU: 1 QSO pressed during Auto CQ - stop after this QSO
  bool m_cqRunQso {false}; // JTDX-VU: this QSO answers our CQ - only then does Non-stop continue
  JttyPanel *m_jttyPanel {nullptr};   // JTDX-VU JTTY
  FlexPanel *m_flexPanel {nullptr};   // JTDX-VU FlexRadio VITA-49 panel
  QAction *m_actionJTTY {nullptr};
  QAction *m_actionFT2 {nullptr};
  QVector<JttyDecodeLine> m_jttyAllFreqLines;
  QVector<JttyQsoLine> m_jttyQsoLines;
  QTextBlock m_jttyAllFreqsGroupStart;
  QTextBlock m_jttyQsoGroupStart;
  QTextBlock m_jttyQsoGroupEnd;
  int m_jttyQsoGroupEndPosition {-1};
  int m_jttyLastAllFreqsK {-1};
  int m_jttyNsym {0};                   // symbols of the wave now in foxcom_.wave
  qint64 m_jttyTxRequestedUntil {0};    // ms epoch: Send requested, waiting for PTT + modulator
  qint64 m_jttyTxEndMs {0};             // ms epoch: latest end of the playing wave (0 = not started)
  int m_jttyTxLineSeq {0};
  // JTDX-VU: JTTY Auto CQ (Settings > JTTY)
  bool m_jttyAutoCq {false};
  bool m_jttyAutoCqSending {false};     // the send in progress is Auto CQ's own
  int m_jttyAutoCqCount {0};
  qint64 m_jttyAutoCqStartMs {0};       // when Auto CQ was switched on (time limit)
  QTimer * m_jttyAutoCqTimer {nullptr};
  int m_jttyStackIndex {-1};            // page of controls_stack_widget holding the JTTY panel
  // JTDX-VU: JTTY screen layout (mainwindow_jtty.cpp)
  bool m_jttyLayout {false};            // the FT-only controls are hidden for JTTY
  QLineEdit * m_jttyRstSent {nullptr};  // QSO fields in place of Report / CL / Hound ...
  QLineEdit * m_jttyRstRcvd {nullptr};
  QLineEdit * m_jttyName {nullptr};
  QWidget * m_jttyQsoFields {nullptr};  // "S" + RST sent
  QWidget * m_jttyRcvdField {nullptr};  // "R" + RST received
  JttyHeardList * m_jttyHeard {nullptr}; // in place of the wanted-call filters
  QString m_jttyHeardBand;
  QString m_jttyFieldsCall;             // the DX call the QSO fields belong to
  QString m_jttyLoggedCall;             // the JTTY QSO already logged (cleared by a new DX call)
  bool m_jttyAutoLog {false};           // %LOG: the next Log QSO goes in without the dialog
  QStringList m_jttyTxQueue;            // type-ahead: sent as soon as the current message ends
  bool m_jttyDequeuing {false};         // jttySendQueued is sending the queue's head
  QHash<QBoxLayout *, QVector<int>> m_jttyStretchSaved; // the FT modes' stretch of the layouts JTTY changes

  QTimer m_guiTimer;
  QTimer ptt1Timer;                 //StartTx delay
  QTimer ptt0Timer;                 //StopTx delay
  QTimer logQSOTimer;
  QTimer m_tciRetryTimer;           // JTDX-VU: TCI auto-reconnect
  bool m_tciReconnecting {false};
  bool m_tciNoAudio {false};        // JTDX-VU: dropped for lack of TCI audio, until audio arrives
  int m_flexNoAudioCount {0};       // JTDX-VU: Flex reconnects in a row that brought no audio
  bool m_flexAudioSeen {false};     // JTDX-VU: audio arrived on this Flex connection
  bool m_flexTxWarned {false};      // JTDX-VU: "no DAX TX stream" shown for the current lack of one
  bool m_flexTxWarnPtt {false};     // JTDX-VU: PTT at the last update, to warn again at each key-up
  QTimer killFileTimer;
  QTimer tuneButtonTimer;
  QTimer cqButtonTimer;
  QTimer enableTxButtonTimer;
  QTimer tx73ButtonTimer;
  QTimer logClearDXTimer;
  QTimer dxbcallTxHaltedClearTimer;
  QTimer uploadTimer;
  QTimer tuneATU_Timer;
  QTimer TxAgainTimer;
  QTimer StopTuneTimer;
  QTimer minuteTimer;
  QTimer RxQSYTimer;

  QString m_path;
  QString m_baseCall;
  QString m_hisCall;
  QString m_hisGrid;
  QString m_wantedCall;
  QString m_wantedCountry;
  QString m_wantedPrefix;
  QString m_wantedGrid;
  QStringList m_wantedCallList;
  QStringList m_wantedCountryList;
  QStringList m_wantedPrefixList;
  QStringList m_wantedGridList;
  QString m_appDir;
  QString m_palette;
//  QString m_dateTime;
  QString m_mode;
  QString m_oldmode;
  QString m_modeTx;
  QString m_fnameWE; // save path without extension
  QString m_rpt;
  QString m_rptSent;
  QString m_rptRcvd;
  QString m_cmnd;
  QString m_msgSent0;
  QString m_fileToKill;
  QString m_fileToSave;
  QString m_calls;

  QSet<QString> m_pfx;
  QSet<QString> m_sfx;

  QDateTime m_dateTimeQSOOn;
  QsoHistory::Status m_status;

  QSharedMemory *mem_jtdxjt9;
  LogBook m_logBook;
  QsoHistory m_qsoHistory;
  QsoHistory m_qsoHistory2;
  QString m_QSOText {""};
  unsigned m_downSampleFactor;
  QThread::Priority m_audioThreadPriority;
  bool m_bandEdited;
  bool m_splitMode;
  bool m_monitoring;
  bool m_tx_when_ready;
  bool m_transmitting;
  bool m_tune;
  bool m_txwatchdog;
  bool m_block_pwr_tooltip;
  bool m_txMshvScale {false};   // JTDX-VU: TX slider on MSHV's 0...100 scale (TCI)
  void setTxSliderScale (bool mshv);
  bool m_PwrBandSetOK;
  bool m_okToPost;
  Frequency m_lastMonitoredFrequency;
  double m_toneSpacing;
  qint32 m_geometry_restored;
  qint32 m_firstDecode;
  QProgressDialog m_optimizingProgress;
  QTimer m_heartbeat;
  MessageClient * m_messageClient;
  PSK_Reporter *psk_Reporter;
  DisplayManual m_manual;
  QHash<QString, QVariant> m_pwrBandTxMemory; // Remembers power level by band
  QHash<QString, QVariant> m_pwrBandTuneMemory; // Remembers power level by band for tuning
  QHash<QString, QVariant> m_rxBandMemory;   // JTDX-VU: RX slider (dB) by band+mode
  bool m_rxBandRecalling {false};
  void rxBandRecall (QString const& key);
  QByteArray m_geometry;
  qint32 m_ft8Freq[15] = {1810,1840,1908,3573,5357,7074,10136,14074,18100,21074,24915,28074,40680,50313,70154};

  //---------------------------------------------------- private functions
  void readSettings();
  void setDecodedTextFont (QFont const&);
  void setStopHSym();
  void setClockStyle(bool reset);
  void setAutoSeqButtonStyle(bool checked);
  void setMinButton();
  void autoStopTx(QString reason);
  void writeHaltTxEvent(QString reason);
  void writeSettings();
  void createStatusBar();
  void msgBox(QString t);
  void genCQMsg();
  void genStdMsgs(QString rpt);
  void clearDX (QString reason);
  void clearDXfields (QString reason);
  void logClearDX ();
  void countQSOs ();
  void autoFilter (bool);
  void enableTab1TXRB(bool);
  void dxbcallTxHaltedClear ();
  void lookup();
  void ba2msg(QByteArray ba, char* message);
  void msgtype(QString t, QLineEdit* tx);
  void stub();
  void statusChanged();
  void styleChanged();
  bool gridOK(QString g);
  bool gridRR73(QString g);
  bool reportRCVD(QStringList msg);
  bool rReportRCVD(QStringList msg);
  bool shortList(QString callsign);
  bool isAutoSeq73(QString const& text);
  void enableHoundAccess(bool b);
  void setHoundAppearance(bool hound);
  void setLastLogdLabel();
  void writeToALLTXT(QString const& text);
  void setTxMsgBtnColor();
  void resetTxMsgBtnColor();
  void transmit (double snr = 99.);
  void rigFailure (QString const& reason, QString const& detail);
  void pskSetLocal ();
  void displayDialFrequency ();
  void transmitDisplay (bool);
  void processMessage(QString const& messages, qint32 position, bool alt, bool ctrl);
  void replyToUDP (QTime, qint32 snr, float delta_time, quint32 delta_frequency, QString const& mode, QString const& message_text, bool low_confidence, quint8 modifiers);
  void replayDecodes ();
  void postDecode (bool is_new, QString const& message);
  void postWSPRDecode (bool is_new, QStringList message_parts);
  void enable_DXCC_entity ();
  void init_logbook ();  // JTDX-VU: (re)load worked-before data, Club Log aware
  void switch_to_band (QString const& band);  // JTDX-VU band button
  bool nonstop_continue ();  // JTDX-VU Non-stop: keep going after a logged QSO
  int watchdog_minutes () const;  // JTDX-VU: the Auto CQ time limit while Non-stop, else Settings
  void queueSetupUi ();        // JTDX-VU: the AutoSeq queue list by the Rx pane
  void queueToggle (QString const& call);
  void openPskReporterMap ();   // JTDX-VU: View > PSK Reporter
  void queueWaitFor (QString const& call);
  void queueFreeBusyCheck ();   // JTDX-VU: a call-when-free pick works someone else: wait for him again
  void haltAndQueue (QString const call);   // JTDX-VU: right-click Halt Tx > Halt and queue
  void setTimeOffset (float offset, QString const& why);   // JTDX-VU: JTDX's own time offset (Sync, decode menu)
  void updateSyncLabel ();                  // JTDX-VU: Sync button shows the offset while one is set
  void checkOffsetReset ();                 // JTDX-VU: a time shift ends when its QSO is over
  QString m_offsetResetCall;                // JTDX-VU: base call of the logged QSO a shift waits on; empty = none
  void ignoreToggle (QString const& call);   // JTDX-VU
  void queueChanged ();
  bool queued (QString const& call) const;
  void queuePickHeard ();
  void fadeCheck ();
  void setFadeWaiting (QString const& call);
  void fadeTimeoutStart (QString const& call);
  void houndFadeCheck ();
  void houndPauseEnd ();
  void fadeWaitEndByHand ();
  QAction * m_dtColourAction {nullptr};   // JTDX-VU: View > Colour off-time DT
  void fadeTimeout ();
  void qsoResumeSave (QString const& call);
  void qsoResume (QString const& call);
  void band_change_reset (bool modeChange = false, QString const& oldBand = {}, QString const& newBand = {});
  QString queueBandSwitch (QString const& oldBand, QString const& newBand);  // JTDX-VU: one queue per band  // JTDX-VU: Auto CQ and Enable Tx off on a new band / mode
  bool nonstop_active () const;  // JTDX-VU: Non-stop on and not in Hound mode
  bool watchdog_counts (qint64 sec) const;  // JTDX-VU: does the Tx watchdog count the minute ending at 'sec'
  bool singleshot_now () const;  // JTDX-VU: 1 QSO, or Non-stop with a QSO we answered
  void enableTxArmStyle ();       // JTDX-VU: orange Enable Tx border when Tx can come on by itself
  bool sendingTo (QString const& call) const;
  bool m_txRepeat = false;       // JTDX-VU: this Tx sends the same message as the last one
  QString m_smNextFull;          // JTDX-VU: his call in full (UY5QB/A); the Special Message carries base calls only
  QString m_smNext;              // JTDX-VU: the next station of the last Special Message sent
  int m_smNextRpt = 0;
  qint64 m_smNextMs = 0;
  QString m_smDx;                // JTDX-VU: the DX (base call) that last Special Message sent RR73 to
  // JTDX-VU JTTY (mainwindow_jtty.cpp)
  bool jtty_decode (int k);
  void openWavFile (QString const&);   // JTDX-VU: File > Open body, also JTDXVU_OPEN_WAV
  void flushJttyDecodeLines ();
  void jttyRefreshDisplay ();
  void renderJttyAllFreqLines ();
  void renderJttyQsoLines ();
  void jtty_tx (QString message);       // encode + generate wave, then let guiUpdate key up
  void jttyMacro (int key);             // F1..F8: expand %M %H %Q %E, then jtty_tx
  bool jttyAlreadyLogged () const;      // the DX call's QSO is in the log (%LOG / Log QSO / TU)
  void jttyHalt ();
  void jttyClearTx ();                  // JTTY part of a halt: Auto CQ off, Tx state cleared
  void jttyAutoCqToggled (bool on);
  void jttyAutoCqFire ();
  void jttyAutoCqAfterTx ();
  void jttyAutoCqStop (QString const& why);
  void jttyAutoCqCheckDecode (QString const& text);
  void updateCnsButton ();              // Auto CQ: FT-mode non-stop, or JTTY Auto CQ in JTTY
  void updateCnsCountdown ();           // the time left on the Auto CQ button, once a second
  QPushButton * m_cnsButton {nullptr};
  // JTDX-VU Sparse CQ (FT modes), as conceptualised by Gerry G3WIP /
  // VP8DPD: with Auto CQ on, after N unanswered CQs Tx holds the CQ
  // and only tests the band every few minutes; any answer is a normal QSO
  enum SparseState {SparseNormal, SparseWaiting, SparseTesting};
  bool m_sparseCq {false};              // AutoSeq > Sparse CQ
  SparseState m_sparseState {SparseNormal};
  int m_sparseUnanswered {0};           // CQs sent in a row in normal Auto CQ
  int m_sparseTestLeft {0};             // CQs still to send in this test
  qint64 m_sparseNextMs {0};            // when the wait ends
  qint64 m_sparsePeriod {-1};           // Tx period the hold was last decided for
  bool m_sparseHeld {false};            // that decision
  bool sparse_active () const;
  bool nextTxIsCq () const;
  bool sparseHoldTx ();                 // true: don't start this CQ
  void sparseTxStarted (QString const& msg);
  void sparseSetState (SparseState, QString const& why);
  bool jttyPickCall (QTextCursor cursor, bool quiet);   // word or selection -> DX Call
  void jttyClickOnCall (bool secondPane);
  bool jttyModulatorActive () const;
  bool jttyTxBusy () const;             // a Send is pending or playing
  bool jttyUpdateTxState ();            // guiUpdate's m_bTxTime for JTTY
  void jttySetupUi ();                  // the QSO fields and calls-heard list, built once
  void jttyApplyLayout ();              // hide / restore the FT-only controls for the mode
  void evenSplit ();                    // decode panes about half each, never below a side's minimum
  void jttyDxCallChanged ();            // new DX call: fresh RST, name from the log
  void jttyHeardFromLine (JttyDecodeLine & line);
  void jttyRestyleHeard ();             // the log changed: recolour the calls heard
  void jttyHeardStatus (QString const& call, QColor & background, QString & status, QString & country);
  void jttySendQueued ();               // next type-ahead message, if any
  void switch_mode (Mode);
  void commonActions();
  void WSPR_scheduling ();
  void setRig ();
  void WSPR_history(Frequency dialFreq, int ndecodes);
  QString WSPR_hhmm(int n);
  QString save_wave_file (QString const& name
                          , short const * data
                          , int seconds
                          , QString const& my_callsign
                          , QString const& my_grid
                          , QString const& mode
                          , Frequency frequency
                          , QString const& his_call
                          , QString const& his_grid
                          , JTDXDateTime * jtdxtime) const;
  void read_wav_file (QString const& fname);
  bool subProcessFailed (QProcess *, int exit_code, QProcess::ExitStatus);
  void subProcessError (QProcess *, QProcess::ProcessError);
  void on_the_minute ();
  void toggle_skipTx1();
};

extern int killbyname(const char* progName);
extern void getDev(int* numDevices,char hostAPI_DeviceName[][50],
                   int minChan[], int maxChan[],
                   int minSpeed[], int maxSpeed[]);
extern int next_tx_state(int pctx);

#endif // MAINWINDOW_H
