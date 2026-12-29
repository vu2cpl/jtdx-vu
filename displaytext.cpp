#include "displaytext.h"
#include <QRegularExpression>
#include <QTextBlock>
#include "logbook/usstates.h"

#include <QtGlobal>
#include <functional>
#include <QApplication>
#include <QMouseEvent>
#include <QContextMenuEvent>
#include <QMenu>
#include <QScopedPointer>
#include <QTextCharFormat>
#include <QFont>
#include <QTextCursor>
#include <QTextBlockFormat>
#include <QFontMetricsF>
#include <cmath>

#include "Configuration.hpp"
#include "qt_helpers.hpp"

#include "moc_displaytext.cpp"

DisplayText::DisplayText(QWidget *parent) :
    QTextEdit(parent)
{
    setReadOnly (true);
    viewport ()->setCursor (Qt::ArrowCursor);
    setWordWrapMode (QTextOption::NoWrap);
    setStyleSheet ("");
    // max lines to limit heap usage
    document ()->setMaximumBlockCount (10000);
}

void DisplayText::setConfiguration(Configuration const * config)
{
  scroll_ = config->scroll();
  useDarkStyle_ = config->useDarkStyle();
  displayCountryName_ = config->countryName();
  displayCountryPrefix_ = config->countryPrefix();
  displayUSState_ = config->usState();
  displayNewCQZ_ = config->newCQZ();
  displayNewCQZBand_ = config->newCQZBand();
  displayNewCQZBandMode_ = config->newCQZBandMode();
  displayNewITUZ_ = config->newITUZ();
  displayNewITUZBand_ = config->newITUZBand();
  displayNewITUZBandMode_ = config->newITUZBandMode();
  displayNewDXCC_ = config->newDXCC();
  displayNewDXCCBand_ = config->newDXCCBand();
  displayNewDXCCBandMode_ = config->newDXCCBandMode();
  displayNewGrid_ = config->newGrid();
  displayNewGridBand_ = config->newGridBand();
  displayNewGridBandMode_ = config->newGridBandMode();
  displayNewPx_ = config->newPx();
  displayNewPxBand_ = config->newPxBand();
  displayNewPxBandMode_ = config->newPxBandMode();
  displayNewCall_ = config->newCall();
  displayNewCallBand_ = config->newCallBand();
  displayNewCallBandMode_ = config->newCallBandMode();
  displayPotential_ = config->newPotential();
  displayTxtColor_ = config->txtColor();
  displayBackground_ = config->highlightBackground();
  displayWorkedColor_ = config->workedColor();
  displayWorkedStriked_ = config->workedStriked();
  displayWorkedUnderlined_ = config->workedUnderlined();
  displayWorkedDontShow_ = config->workedDontShow();
  beepOnNewCQZ_ = config->beepOnNewCQZ();
  beepOnNewITUZ_ = config->beepOnNewITUZ();
  beepOnNewDXCC_ = config->beepOnNewDXCC();
  beepOnNewGrid_ = config->beepOnNewGrid();
  beepOnNewPx_ = config->beepOnNewPx();
  beepOnNewCall_ = config->beepOnNewCall();
  beepOnMyCall_ = config->beepOnMyCall();
  RR73Marker_ = config->RR73Marker();
  otherMessagesMarker_ = config->otherMessagesMarker();
  enableCountryFilter_ = config->enableCountryFilter();
  enableCallsignFilter_ = config->enableCallsignFilter();
  hidefree_ = config->hidefree();
  enableMyConinentFilter_ = config->hideOwnContinent();
  showcq_ = config->showcq();
  showcqrrr73_ = config->showcqrrr73();
  showcq73_ = config->showcq73();
  redMarker_ = config->redMarker();
  blueMarker_ = config->blueMarker();
  hidehintMarker_ = config->hidehintMarker();
  hide_TX_messages_ = config->hide_TX_messages();
  color_MyCall_ = config->color_MyCall().name();
  color_CQ_ = config->color_CQ().name();
  color_StandardCall_ = config->color_StandardCall().name();
  color_WorkedCall_ = config->color_WorkedCall().name();
  color_NewCQZ_ = config->color_NewCQZ().name();
  color_NewCQZBand_ = config->color_NewCQZBand().name();
  color_NewITUZ_ = config->color_NewITUZ().name();
  color_NewITUZBand_ = config->color_NewITUZBand().name();
  color_NewDXCC_ = config->color_NewDXCC().name();
  color_NewDXCCBand_ = config->color_NewDXCCBand().name();
  color_NewDXCCMode_ = config->color_NewDXCCMode().name();
  color_NewGrid_ = config->color_NewGrid().name();
  color_NewGridBand_ = config->color_NewGridBand().name();
  color_NewPx_ = config->color_NewPx().name();
  color_NewPxBand_ = config->color_NewPxBand().name();
  color_NewCall_ = config->color_NewCall().name();
  color_NewCallBand_ = config->color_NewCallBand().name();
  hideContinents_ = config->hideContinents();
  countries_ = config->countries();
  callsigns_ = config->callsigns();
  myCall_ = config->my_callsign();   
}

void DisplayText::setMyContinent(QString const& mycontinet)
{
    myContinent_ = mycontinet;
}

void DisplayText::setContentFont(QFont const& font)
{
//  setFont (font);
  m_charFormat.setFont (font);
  bold_ = font.bold();
  m_charFormat.setFontItalic(false);
  // JTDX-VU: the country column goes to a tab stop past the widest the decode
  // can be drawn. Some fonts (Windows' fallback for the default "Courier"
  // among them) draw bold wider than regular, and the CQ / 73 lines are bold,
  // so space-padding alone left their country column further right.
  charWidth_ = 0.;
  for (auto weight : {QFont::Normal, QFont::Bold, QFont::Black})
    for (bool italic : {false, true})
      {
        QFont f {font};
        f.setWeight (weight);
        f.setItalic (italic);
        charWidth_ = qMax (charWidth_, QFontMetricsF {f}.horizontalAdvance (QString (10, 'W')) / 10.);
      }
//  selectAll ();
/*
  auto cursor = textCursor ();
  cursor.select(QTextCursor::Document);
  cursor.mergeCharFormat (m_charFormat);
  cursor.clearSelection ();
  cursor.movePosition (QTextCursor::End);

  // position so viewport scrolled to left
  cursor.movePosition (QTextCursor::Up);
  cursor.movePosition (QTextCursor::StartOfLine);

  setTextCursor (cursor);
  ensureCursorVisible (); */
}

void DisplayText::mouseDoubleClickEvent(QMouseEvent *e)
{
  bool ctrl = (e->modifiers() & Qt::ControlModifier);
  bool alt = (e->modifiers() & Qt::AltModifier);
  QTextEdit::mouseDoubleClickEvent(e);
  emit(selectCallsign(alt,ctrl));
}

// JTDX-VU: right-click a decode to queue its station for AutoSeq (called
// the next time it is decoded, or only when he is free: CQ, RRR, RR73 or 73), or take
// it off the queue; or to ignore it
// (AutoSeq never answers it)
void DisplayText::contextMenuEvent (QContextMenuEvent * e)
{
  QScopedPointer<QMenu> menu {createStandardContextMenu (e->pos ())};
  auto const meta = dynamic_cast<LineMeta *> (cursorForPosition (e->pos ()).block ().userData ());
  if (queue_ && meta && !meta->call.isEmpty ())
    {
      QString const call = meta->call;
      menu->setToolTipsVisible (true);
      bool const in = queue_->contains (call);
      auto * first = menu->actions ().value (0);
      auto * act = new QAction {in ? tr ("Remove %1 from queue").arg (call) : tr ("Call %1 now").arg (call), menu.data ()};
      connect (act, &QAction::triggered, this, [this, call] {emit queueToggled (call);});
      menu->insertAction (first, act);
      if (!in)
        {
          auto * wa = new QAction {tr ("Queue %1").arg (call), menu.data ()};
          wa->setToolTip (tr ("Call him when he is free: after his CQ, RRR, RR73 or 73."));
          connect (wa, &QAction::triggered, this, [this, call] {emit queueWaitRequested (call);});
          menu->insertAction (first, wa);
        }
      if (ignored_)
        {
          bool const ign = ignored_->contains (call);
          auto * ia = new QAction {ign ? tr ("Stop ignoring %1").arg (call) : tr ("Ignore %1").arg (call), menu.data ()};
          if (!ign) ia->setToolTip (tr ("Never answer him."));
          connect (ia, &QAction::triggered, this, [this, call] {emit ignoreToggled (call);});
          menu->insertAction (first, ia);
        }
      // JTDX-VU (Manoj, 15-12-2026): work a DX whose clock is off (D2UY at
      // +2.5 s) by moving JTDX's own time - RX and TX - to his DT, as the
      // Sync button does with the band's average DT.  Reset: right-click
      // Sync, band or mode change, or quit.
      if (timeShift_ && meta->hasDt && qAbs (meta->dt) >= 0.05f)
        {
          float const dt = meta->dt;
          auto * ta = new QAction {tr ("Shift my time to %1's DT (%2 s)").arg (call)
                                   .arg ((dt > 0 ? "+" : "") + QString::number (dt, 'f', 1)), menu.data ()};
          connect (ta, &QAction::triggered, this, [this, call, dt] {emit timeShiftRequested (call, dt);});
          menu->insertAction (first, ta);
        }
      menu->insertSeparator (first);
    }
  menu->exec (e->globalPos ());
}

void DisplayText::mouseReleaseEvent(QMouseEvent *e)
{
  QTextEdit::mouseReleaseEvent(e);
  if (e->button() == Qt::LeftButton && e->modifiers() == Qt::NoModifier) emit(leftClickReleased());
}

void DisplayText::insertLineSpacer(QString const& line)
{
    appendText (line, Radio::convert_dark("#d3d3d3",useDarkStyle_), Radio::convert_dark("#000000",useDarkStyle_), 0, " ", Radio::convert_dark("#000000",useDarkStyle_), " ", true);
}

// JTDX-VU (Manoj, 2026-12-10): our own Tx line ("hhmmss  Tx      1500 ~ ...")
namespace {
  bool isTxLine (QString const& t)
  {
    static QRegularExpression const re {"^\\d{4}(\\d\\d)?  Tx "};
    return re.match (t).hasMatch ();
  }
  // seconds of day of a line's leading hhmmss (or hhmm), -1 if none
  int lineSecs (QString const& t)
  {
    bool ok = false;
    bool const six = t.size () > 6 && t.at (4).isDigit () && t.at (5).isDigit ();
    int const v = t.left (six ? 6 : 4).toInt (&ok);
    if (!ok) return -1;
    return six ? v / 10000 * 3600 + v / 100 % 100 * 60 + v % 100 : v / 100 * 3600 + v % 100 * 60;
  }
}

void DisplayText::appendText(QString const& text, QString const& bg_in, QString const& color_in, int std_type, QString const& servis, QString const& servis_color_in, QString const& cntry, bool forceBold, bool strikethrough, bool underlined, bool DXped, bool overwrite, bool wanted)
{
    QString servbg, s;
    QString bg = bg_in, color = color_in, servis_color = servis_color_in;
    if (std_type == 2) servbg = Radio::convert_dark("#ff0000",useDarkStyle_);
    else if (std_type == 5) servbg = Radio::convert_dark("#0000ff",useDarkStyle_);
    else if (servis == "?") servbg = Radio::convert_dark("#ffff00",useDarkStyle_);
    else if (std_type == 3 && servis.length()>1) servbg = servis.mid(1);
    else servbg = Radio::convert_dark("#ffffff",useDarkStyle_);
    if (!displayBackground_) {
        // JTDX-VU: Background highlight off means no coloured background
        // anywhere - also our own Tx lines, QSY lines and the marker cell
        // before the country. Their colour goes on the text instead (decode
        // lines arrive already converted by displayDecodedText).
        QString const plain = Radio::convert_dark("#ffffff",useDarkStyle_);
        auto readable = [this] (QString const& name) {
            QColor c {name};
            if (useDarkStyle_ && c.isValid() && c.lightness() < 150) c.setHsl(c.hslHue(), c.hslSaturation(), 150);
            return c.name();
        };
        if (bg != plain) { color = readable (bg); bg = plain; }
        if (servbg != plain) { servis_color = readable (servbg); servbg = plain; }
    }
    auto cursor = textCursor ();
    if (scroll_) {
        if (document ()->blockCount() == 10000) {
            cursor.movePosition(QTextCursor::Down, QTextCursor::MoveAnchor, 9998);
            cursor.select(QTextCursor::LineUnderCursor);
            cursor.removeSelectedText();
            cursor.deleteChar();
        }
        cursor.movePosition (QTextCursor::Start);
        if (overwrite) {
            cursor.select(QTextCursor::LineUnderCursor);
            cursor.removeSelectedText();
        }
    } else {
        cursor.movePosition (QTextCursor::End);
        if (0 == cursor.position ())
            cursor.setCharFormat (m_charFormat);
        else if (overwrite) {
            cursor.select(QTextCursor::LineUnderCursor);
            cursor.removeSelectedText();
        } else
            cursor.insertText ("\n");
    }    
    if (forceBold) {
        if (bold_) { 
            m_charFormat.setFontWeight(QFont::Black);
        } else {
            m_charFormat.setFontWeight(QFont::Bold);
        }
    } else {
        if (bold_) { 
            m_charFormat.setFontWeight(QFont::Bold);
        } else {
            m_charFormat.setFontWeight(QFont::Normal);
        }
    }
    m_charFormat.setForeground(QColor(color));
    m_charFormat.setBackground (QColor(bg));
    if (text.length() < 50) {
        int ft = 23; 
        if (text.mid(4,1) == " ") ft = 21;
        // JTDX-VU (Manoj, 15-12-2026): on a decode line the DT figure is
        // amber beyond 0.5 s and red beyond 1.0 s (a cell of its own when
        // background highlight is on), so a station whose
        // clock (or ours) is off shows at a glance; right-click > shift my
        // time to his DT then puts it right.
        static QRegularExpression const dtRe {R"(^\d{4,6}\s+[-+]?\d+\s+(-?\d+\.\d+))"};
        auto const dm = pendingMeta_ && dtColour_ ? dtRe.match (text.left(ft)) : QRegularExpressionMatch {};
        if (dm.hasMatch ()) {
            float const dt = std::fabs (dm.captured (1).toFloat ());
            QString const dtColor = dt > 1.0f ? (useDarkStyle_ ? "#ff5050" : "#d00000")
                                  : dt > 0.5f ? (useDarkStyle_ ? "#ffb000" : "#b86e00") : QString {};
            if (!dtColor.isEmpty ()) {
                int const s = dm.capturedStart (1), e = dm.capturedEnd (1);
                cursor.insertText (text.left(s),m_charFormat);
                auto dtFormat = m_charFormat;
                if (bg != Radio::convert_dark("#ffffff",useDarkStyle_)) {
                    // background highlight on: a cell of its own, readable
                    // on any line colour (white on red, black on amber)
                    dtFormat.setBackground (QColor {dt > 1.0f ? "#d00000" : "#ffb000"});
                    dtFormat.setForeground (QColor {dt > 1.0f ? "#ffffff" : "#000000"});
                } else dtFormat.setForeground (QColor {dtColor});
                dtFormat.setFontWeight (QFont::Black);
                cursor.insertText (text.mid(s,e-s),dtFormat);
                cursor.insertText (text.mid(e,ft-e),m_charFormat);
            } else if (bg == Radio::convert_dark("#ffffff",useDarkStyle_)
                       && QColor {color} != QColor {Radio::convert_dark("#000000",useDarkStyle_)}) {
                // JTDX-VU (Manoj 29-12-2026): DT within 0.5 s on a coloured line
                // (calling me in red, CQ, wanted...) in the plain text colour:
                // its colour comes from the DT only, not from the line
                int const s = dm.capturedStart (1), e = dm.capturedEnd (1);
                cursor.insertText (text.left(s),m_charFormat);
                auto dtFormat = m_charFormat;
                dtFormat.setForeground (QColor {Radio::convert_dark("#000000",useDarkStyle_)});
                cursor.insertText (text.mid(s,e-s),dtFormat);
                cursor.insertText (text.mid(e,ft-e),m_charFormat);
            } else cursor.insertText (text.left(ft),m_charFormat);
        } else cursor.insertText (text.left(ft),m_charFormat);
        m_charFormat.setFontStrikeOut(strikethrough);
        if (DXped) {
            if (underlined)  m_charFormat.setUnderlineStyle(QTextCharFormat::WaveUnderline);
            else  m_charFormat.setUnderlineStyle(QTextCharFormat::DashUnderline);
        } 
        else if (underlined) m_charFormat.setUnderlineStyle(QTextCharFormat::SingleUnderline);
        else m_charFormat.setUnderlineStyle(QTextCharFormat::NoUnderline);
        if (wanted) {
            m_charFormat.setFontItalic(true); m_charFormat.setForeground(QColor(color_MyCall_)); m_charFormat.setFontOverline(true);
            if (!underlined && !DXped) m_charFormat.setFontUnderline(true);
            }
        cursor.insertText (text.mid(ft,26),m_charFormat);
        if (wanted) {
            m_charFormat.setFontItalic(false); m_charFormat.setFontOverline(false);
            if (!underlined && !DXped) m_charFormat.setFontUnderline(false);
            }
        m_charFormat.setFontStrikeOut(false);
        m_charFormat.setUnderlineStyle(QTextCharFormat::NoUnderline);
        if (charWidth_ > 0.) {   // JTDX-VU: line the country column up whatever the weight (see setContentFont)
          QTextBlockFormat bf;
          bf.setTabPositions ({QTextOption::Tab {std::ceil (charWidth_ * (ft + 26)) + 2., QTextOption::LeftTab}});
          cursor.mergeBlockFormat (bf);
          cursor.insertText ("\t", m_charFormat);
        }
        m_charFormat.setBackground (QColor(servbg));
        m_charFormat.setForeground(QColor(servis_color));
        cursor.insertText (servis.left(1),m_charFormat);
        m_charFormat.setBackground (QColor(Radio::convert_dark("#ffffff",useDarkStyle_)));
        m_charFormat.setForeground(QColor(Radio::convert_dark("#000000",useDarkStyle_)));
        cursor.insertText (cntry,m_charFormat);
    } else {
        cursor.insertText (text.trimmed(),m_charFormat);
    }
    lastBlock_ = cursor.block ();
    if (pendingMeta_) {                 // JTDX-VU: tag decode lines for re-filtering
        lastBlock_.setUserData (pendingMeta_);
        pendingMeta_ = nullptr;
    }
    if (scroll_ && !overwrite) cursor.insertText ("\n");
    else cursor.movePosition (QTextCursor::StartOfLine);
    setTextCursor (cursor);
    ensureCursorVisible ();
    document ()->setMaximumBlockCount (document ()->maximumBlockCount ());
}

int DisplayText::displayDecodedText(DecodedText* decodedText, QString myCall, QString hisCall, QString hisGrid,
                            bool once_notified, LogBook logBook, QsoHistory& qsoHistory,
                            QsoHistory& qsoHistory2, double dialFreq, const QString app_mode,
                            bool bypassRxfFilters,bool bypassAllFilters, int rx_frq,
                            QStringList wantedCallList, QStringList wantedPrefixList, QStringList wantedGridList, 
                            QStringList wantedCountryList, bool windowPopup, QWidget* window)
{
    dialFreq = Radio::qo100_uplink (Radio::Frequency (dialFreq));   // JTDX-VU: QO-100 QSOs are logged on 13cm
    QString bgColor = Radio::convert_dark("#ffffff",useDarkStyle_);
    QString txtColor = Radio::convert_dark("#000000",useDarkStyle_);
    QString swpColor = "";
    QString servisColor = Radio::convert_dark("#000000",useDarkStyle_);
    QString messageText;
    bool forceBold = false;
    bool strikethrough = false;
    bool underlined = false;
    bool beep = false;
    bool actwind = false;
    bool show_line = true;
    bool jt65bc = false;
    bool notified = false;
    bool new_marker = false;
    int inotified = 0;
    int std_type = 0;
    bool bwantedCall = false;
    bool bwantedPrefix = false;
    bool bwantedGrid = false;
    bool bwantedCountry = false;
    if (app_mode.startsWith("FT")) messageText = decodedText->string().left(49);
    else if (app_mode == "WSPR-2") messageText = decodedText->string().trimmed();
    else messageText = decodedText->string().left(40);
    QString servis = " ";
    QString cntry = " ";
    QString checkCall;
    QString checkCall2;
    QString grid;
    QString tyyp="";
    QString countryName;
    QString countryName2;
    QString mpx="";
    QString lotw="";
    QsoHistory::Status status = QsoHistory::NONE;
    QsoHistory::Status dummy = QsoHistory::NONE;
    int priority = 0;
    QString param;
    QString report;
    QString checkMode;
    QString rep_type;
    unsigned c_time = 0;
    if (!decodedText->isDebug() && app_mode != "WSPR-2") {
        c_time = decodedText->timeInSeconds();
        if (c_time != 0 && c_time != max_r_time) {
            max_r_time = c_time;
            qsoHistory.time(max_r_time);
            if (!hisCall.isEmpty ()) {
                mystatus_ = qsoHistory2.status(hisCall,mygrid_);
                if (mygrid_.isEmpty ()) mygrid_ = hisGrid;
                myhisCall_ = hisCall;
                }
        }
        QStringList parts = decodedText->message().split (' ', SkipEmptyParts);
        if (!hisCall.isEmpty () && messageText.contains(Radio::base_callsign (hisCall))) txtColor = color_StandardCall_;
        checkCall = decodedText->CQersCall(grid,tyyp);
        checkCall2 = decodedText->call();
        if(!app_mode.startsWith("FT") && (messageText.contains("2nd-h") || messageText.contains("3rd-h"))) jt65bc = true;
        if (!checkCall.isEmpty ()) {
            if (grid.isEmpty ()) dummy = qsoHistory2.status(checkCall,grid);
            if (grid.isEmpty () && Radio::base_callsign (checkCall) == hisCall) grid = hisGrid;
            if (decodedText->message().left(3) == "DE "){
                tyyp = "";
                if (qAbs(rx_frq - decodedText->frequencyOffset()) < 10 ) {
                    std_type = 2;
                    txtColor = color_MyCall_;
                     
                    if (!grid.isEmpty () && grid != "RR73" && hisCall.isEmpty ()) {
                        status = QsoHistory::RCALL;
                        param = grid;
                    }
                    else if (hisCall.isEmpty () && decodedText->message().right(4) == checkCall) {
                        status = QsoHistory::RCALL;
                    }
                    else if (checkCall.contains(hisCall)  && mystatus_ > QsoHistory::SCQ  && mystatus_ != QsoHistory::FIN) {
                        if (decodedText->report(myCall,Radio::base_callsign (checkCall),report,rep_type) && !report.isEmpty ()) {
                            if (rep_type == "R")
                                status = QsoHistory::RRREPORT;
                            else
                                status = QsoHistory::RREPORT;
                            param = report;
                        }
                        else if (decodedText->message().contains(" RRR") && mystatus_ > QsoHistory::SREPORT) {
                            status = QsoHistory::RRR;
                        }
                        else if (decodedText->message().contains("RR73") && mystatus_ > QsoHistory::SREPORT) {
                            status = QsoHistory::RRR73;
                        }
                        else if (decodedText->message().contains(" 73") && mystatus_ >= QsoHistory::RRR && mystatus_ != QsoHistory::FIN) { // DE call 73 case
                            status = QsoHistory::R73;
                        }
                        else {
                            std_type = 3;
                            txtColor = Radio::convert_dark("#000000",useDarkStyle_);
                        }
                    } else {
                        std_type = 3;
                        txtColor = Radio::convert_dark("#000000",useDarkStyle_);
                    }
                } else {
                    std_type = 3;
                }
            } else {
                std_type = 1;
                txtColor = color_CQ_;
                status = QsoHistory::RCQ;
                param = grid;
            }
        }
        else if (!myCall.isEmpty () && Radio::base_callsign (checkCall2) == myCall) {
                std_type = 2;
                txtColor = color_MyCall_;
                actwind = true;
                if (beepOnMyCall_) {
                    beep = true;
                }
                decodedText->deCallAndGrid(checkCall, grid);
                if (!grid.isEmpty () || (!checkCall.isEmpty () && parts.length() == 2)) {
                    status = QsoHistory::RCALL;
                    if (grid.isEmpty ()) dummy = qsoHistory2.status(checkCall,grid);
                    if (grid.isEmpty () && Radio::base_callsign (checkCall) == hisCall) grid = hisGrid;
                    param = grid;
                }
                else {
                    if (grid.isEmpty ()) dummy = qsoHistory2.status(checkCall,grid);
                    if (grid.isEmpty () && Radio::base_callsign (checkCall) == hisCall) grid = hisGrid;
                    if (decodedText->report(myCall,Radio::base_callsign (checkCall),report,rep_type)) {
                        if (!checkCall.isEmpty ()) {
                            if (!report.isEmpty ()) {
                                if (rep_type == "R")
                                    status = QsoHistory::RRREPORT;
                                else
                                    status = QsoHistory::RREPORT;
                                param = report;
                            }
                            else if (decodedText->message().contains(" RRR")) {
                                status = QsoHistory::RRR;
                            }
                            else if (decodedText->message().contains("RR73")) {
                                status = QsoHistory::RRR73;
                            }
                            else if (decodedText->message().contains(" 73")) {
                                status = QsoHistory::R73;
                            }
                            else {
                                status = QsoHistory::RCALL;
                            }
                        }
                    }            
                    else if (decodedText->message().contains("73") && !hisCall.isEmpty () && mystatus_ >= QsoHistory::RRR && mystatus_ != QsoHistory::FIN) { // nonstandard73 with myCall
                        status = QsoHistory::R73;
                        checkCall = hisCall;
                    }
                    if (!checkCall.isEmpty ()) {
                        if (hisCall.isEmpty () && (myhisCall_.isEmpty () || !checkCall.contains(myhisCall_))) {
                            mystatus_ = qsoHistory2.status(Radio::base_callsign (checkCall),mygrid_);
                            myhisCall_ = Radio::base_callsign (checkCall);
                        }
                        if ((!hisCall.isEmpty () && checkCall.contains(hisCall)) || (!myhisCall_.isEmpty () && checkCall.contains(myhisCall_))) {
                            mystatus_ = status;
                            if (grid.isEmpty () && !mygrid_.isEmpty ()) {
                                grid = mygrid_;
                            }
                        }
                    }
                }
        }
        else {
                decodedText->deCallAndGrid(checkCall, grid);
                if (!checkCall.isEmpty ()) {
                    if (grid.isEmpty ()) dummy = qsoHistory2.status(checkCall,grid);
                    if (grid.isEmpty () && Radio::base_callsign (checkCall) == hisCall) grid = hisGrid;
                    if (!decodedText->isNonStd1() && !decodedText->isNonStd2()) { 
                        std_type = 3;
                        if (!grid.isEmpty ()) param = grid;
                        if (!hisCall.isEmpty () && checkCall.contains(hisCall)) qsoHistory.rx(checkCall,decodedText->frequencyOffset());
                    } else if (!hisCall.isEmpty () && checkCall.contains(hisCall) && qAbs(rx_frq - decodedText->frequencyOffset()) < 10 && decodedText->message().contains("73") && mystatus_ >= QsoHistory::RRR && mystatus_ != QsoHistory::FIN) { //nonstandard73 with hisCall
                        std_type = 2;
                        txtColor = color_MyCall_;
                        status = QsoHistory::R73;
                        mystatus_ = status;
                    } else if (!hisCall.isEmpty () && checkCall.contains(hisCall)) {
                        qsoHistory.rx(checkCall,decodedText->frequencyOffset());
                        checkCall = "";
                    } else if (!decodedText->isNonStd2()) {
                        std_type = 3;
                        if (!grid.isEmpty ()) param = grid;
                        if (!hisCall.isEmpty () && checkCall.contains(hisCall)) qsoHistory.rx(checkCall,decodedText->frequencyOffset());
                    } else {
                        checkCall = "";
                    }
                    // JTDX-VU: a queued station's RR73/73 to someone else always counts (Halt and
                    // queue waits for it), even with the RR73/73 marker off; the marker keeps
                    // deciding the colour and whether other stations' RR73/73 count
                    // (ZF2OO, 2026-11-21: RR73 to WJ6R not picked, marker off)
                    // JTDX-VU: his RRR counts too for a queued station (KK4CDK 2026-12-09: "after
                    // a 73 or rrr or rr73"), with the marker on or off
                    bool queuedSt = false;
                    if (!checkCall.isEmpty () && queue_ && std_type == 3) {
                        auto const base = Radio::base_callsign (checkCall);
                        for (auto const& c : *queue_) if (Radio::base_callsign (c) == base) {queuedSt = true; break;}
                    }
                    bool const queuedFin = queuedSt && !RR73Marker_;
                    if (!checkCall.isEmpty () && ((RR73Marker_ || queuedFin) && (decodedText->message().contains("RR73") || decodedText->message().contains(" 73"))
                                                  || (queuedSt && decodedText->message().trimmed().endsWith(" RRR")))) {
                        if (RR73Marker_) {std_type = 4; txtColor = color_CQ_;}   // queuedFin: line looks as before
                        status = QsoHistory::RFIN;
                    }
                } else if (std_type == 0 && !hisCall.isEmpty () && qAbs(rx_frq - decodedText->frequencyOffset()) < 10 && decodedText->message().contains("73") && mystatus_ >= QsoHistory::RRR && mystatus_ != QsoHistory::FIN) { // nonstandard 73 in my rx
                    std_type = 2;
                    txtColor = color_MyCall_;
                    checkCall = hisCall;
                    status = QsoHistory::R73;
                    mystatus_ = status;
                }
        }
    } else checkCall = "";
    if (!checkCall.isEmpty ()) {

        bool cqzB4 = true;
        bool ituzB4 = true;
        bool countryB4 = true;
        bool pxB4 = true;
        bool callB4 = true;
        bool cqzB4BandMode = true;
        bool ituzB4BandMode = true;
        bool countryB4BandMode = true;
        bool dxccBandB4 = true;   // JTDX-VU: worked on this band
        bool dxccModeB4 = true;   // JTDX-VU: worked in this mode's DXCC group (CW/Phone/Data), any band
        bool pxB4BandMode = true;
        bool callB4BandMode = true;
        bool gridB4 = true;
        bool gridB4BandMode = true;
        logBook.getLOTW(/*in*/ checkCall, /*out*/ lotw);
        if (!lotw.isEmpty ()) {
            priority = 1;
        }
        if (displayPotential_ && std_type == 3) {
            txtColor = color_StandardCall_;
        }
        if (app_mode == "JT9+JT65") {
            if (decodedText->isJT9()) {
                checkMode = "JT9";
            } else if (decodedText->isJT65()) { // TODO: is this if-condition necessary?
                checkMode = "JT65";
            }
        } else {
            checkMode = app_mode;
        }
        if (!jt65bc && (displayCountryName_ || displayNewCQZ_ || displayNewITUZ_ || displayNewDXCC_ || displayNewCall_ || displayNewGrid_ || displayNewPx_)) {
            if (!displayNewCQZ_ && !displayNewITUZ_ && !displayNewDXCC_ && displayCountryName_ && !displayNewCall_ && !displayNewPx_) {
                        logBook.getDXCC(/*in*/ checkCall, /*out*/ countryName);
                    }
            if (displayNewCQZ_) {
                if (displayNewCQZBand_ || displayNewCQZBandMode_) {
                    if (displayNewCQZBand_ && displayNewCQZBandMode_) {
                        logBook.matchCQZ(/*in*/checkCall,/*out*/countryName,cqzB4,cqzB4BandMode,/*in*/dialFreq,checkMode);
                    } else if (displayNewCQZBand_){
                        logBook.matchCQZ(/*in*/checkCall,/*out*/countryName,cqzB4,cqzB4BandMode,/*in*/dialFreq);
                    } else {
                        logBook.matchCQZ(/*in*/checkCall,/*out*/countryName,cqzB4,cqzB4BandMode,/*in*/0,checkMode);
                    }
                } else {
                    logBook.matchCQZ(/*in*/ checkCall, /*out*/ countryName, cqzB4 ,cqzB4BandMode);
                }
            }
            if (displayNewITUZ_) {
                if (displayNewITUZBand_ || displayNewITUZBandMode_) {
                    if (displayNewITUZBand_ && displayNewITUZBandMode_) {
                        logBook.matchITUZ(/*in*/checkCall,/*out*/countryName,ituzB4,ituzB4BandMode,/*in*/dialFreq,checkMode);
                    } else if (displayNewITUZBand_){
                        logBook.matchITUZ(/*in*/checkCall,/*out*/countryName,ituzB4,ituzB4BandMode,/*in*/dialFreq);
                    } else {
                        logBook.matchITUZ(/*in*/checkCall,/*out*/countryName,ituzB4,ituzB4BandMode,/*in*/0,checkMode);
                    }
                } else {
                    logBook.matchITUZ(/*in*/ checkCall, /*out*/ countryName, ituzB4 ,ituzB4BandMode);
                }
            }
            if (displayNewDXCC_) {
                // JTDX-VU, as MSHV: band and mode are independent checks -
                // "per band" = DXCC not worked on this band, "per mode" =
                // not worked in this mode's DXCC group (CW / Phone / Data) on
                // any band, so RTTY covers FT8 (no band+mode slot)
                logBook.matchDXCC(/*in*/ checkCall, /*out*/ countryName, countryB4 ,countryB4BandMode);
                if (countryB4 && displayNewDXCCBand_) {
                    bool w = true;
                    logBook.matchDXCC(/*in*/checkCall,/*out*/countryName,w,dxccBandB4,/*in*/dialFreq);
                }
                if (countryB4 && displayNewDXCCBandMode_) {
                    bool w = true;
                    logBook.matchDXCCModeGroup(/*in*/checkCall,/*out*/countryName,w,dxccModeB4,/*in*/checkMode);
                }
            }
            if (displayNewGrid_) {
                if (displayNewGridBand_ || displayNewGridBandMode_) {
                    if (displayNewGridBand_ && displayNewGridBandMode_) {
                        logBook.matchGrid(/*in*/grid.trimmed(),/*out*/gridB4,gridB4BandMode,/*in*/dialFreq,checkMode);
                    } else if (displayNewGridBand_) {
                        logBook.matchGrid(/*in*/grid.trimmed(),/*out*/gridB4,gridB4BandMode,/*in*/dialFreq);
                    } else {
                        logBook.matchGrid(/*in*/grid.trimmed(),/*out*/gridB4,gridB4BandMode,/*in*/0,checkMode);
                    }
                } else {
                    logBook.matchGrid(/*in*/ grid.trimmed(), /*out*/ gridB4 ,gridB4BandMode);
                }
            }
            if (displayNewPx_) {
                if (displayNewPxBand_ || displayNewPxBandMode_) {
                    if (displayNewPxBand_ && displayNewPxBandMode_) {
                        logBook.matchPX(/*in*/checkCall,/*out*/countryName,pxB4,pxB4BandMode,/*in*/dialFreq,checkMode);
                    } else if (displayNewPxBand_) {
                        logBook.matchPX(/*in*/checkCall,/*out*/countryName,pxB4,pxB4BandMode,/*in*/dialFreq);
                    } else {
                        logBook.matchPX(/*in*/checkCall,/*out*/countryName,pxB4,pxB4BandMode,/*in*/0,checkMode);
                    }
                } else {
                    logBook.matchPX(/*in*/ checkCall, /*out*/ countryName, pxB4 ,pxB4BandMode);
                }
            }
            if (displayNewCall_) {
                if (displayNewCallBand_ || displayNewCallBandMode_) {
                    if (displayNewCallBand_ && displayNewCallBandMode_) {
                        logBook.matchCall(/*in*/checkCall,/*out*/countryName,callB4,callB4BandMode,/*in*/dialFreq,checkMode);
                    } else if (displayNewCallBand_) {
                        logBook.matchCall(/*in*/checkCall,/*out*/countryName,callB4,callB4BandMode,/*in*/dialFreq);
                    } else {
                        logBook.matchCall(/*in*/checkCall,/*out*/countryName,callB4,callB4BandMode,/*in*/0,checkMode);
                    }
                } else {
                    logBook.matchCall(/*in*/ checkCall, /*out*/ countryName, callB4 ,callB4BandMode);
                }
            }

            if (displayNewCQZ_ || displayNewITUZ_ || displayNewDXCC_ || displayNewCall_ || displayNewGrid_ || displayNewPx_) {
//Worked
                if ((displayPotential_ && std_type == 3) || (std_type != 3)) {
                    if (displayWorkedColor_) {
                        bgColor = color_WorkedCall_;
                    }
                    if (displayWorkedStriked_) {
                        strikethrough = true;
                    } else if (displayWorkedUnderlined_) {
                        underlined = true;
                    }
                } else if (displayWorkedColor_ && otherMessagesMarker_) servis += color_WorkedCall_;

                if (displayNewCQZ_ && !cqzB4) {
                    if ((displayPotential_ && std_type == 3) || std_type != 3) {
                        forceBold = true;
                        bgColor = color_NewCQZ_;
                        if (!lotw.isEmpty ()) priority = 31;
                        else priority = 30;
                        strikethrough = false;
                        underlined = false;
                        actwind = true;
                        if (beepOnNewCQZ_) {
                            beep = true;
                        }
                    }
                    else if (otherMessagesMarker_) {
                        servis = servis.left(1) + color_NewCQZ_;
                        if (!lotw.isEmpty ()) priority = 31;
                        else priority = 30;
                        new_marker = true;
                    }
                } else if ((displayNewCQZBand_ || displayNewCQZBandMode_) && !cqzB4BandMode) {
                    if ((displayPotential_ && std_type == 3) || std_type != 3) {
                        forceBold = true;
                        bgColor = color_NewCQZBand_;
                        if (!lotw.isEmpty ()) priority = 29;
                        else priority = 28;
                        strikethrough = false;
                        underlined = false;
                        actwind = true;
                        if (beepOnNewCQZ_) {
                            beep = true;
                        }
                    }
                    else if (otherMessagesMarker_) {
                        servis = servis.left(1) + color_NewCQZBand_;
                        if (!lotw.isEmpty ()) priority = 29;
                        else priority = 28;
                        new_marker = true;
                    }
                } else if (displayNewITUZ_ && !ituzB4) {
                    if ((displayPotential_ && std_type == 3) || std_type != 3) {
                        forceBold = true;
                        bgColor = color_NewITUZ_;
                        if (!lotw.isEmpty ()) priority = 27;
                        else priority = 26;
                        strikethrough = false;
                        underlined = false;
                        actwind = true;
                        if (beepOnNewITUZ_) {
                            beep = true;
                        }
                    }
                    else if (otherMessagesMarker_) {
                        servis = servis.left(1) + color_NewITUZ_;
                        if (!lotw.isEmpty ()) priority = 27;
                        else priority = 26;
                        new_marker = true;
                    }
                } else if ((displayNewITUZBand_ || displayNewITUZBandMode_) && !ituzB4BandMode) {
                    if ((displayPotential_ && std_type == 3) || std_type != 3) {
                        forceBold = true;
                        bgColor = color_NewITUZBand_;
                        if (!lotw.isEmpty ()) priority = 25;
                        else priority = 24;
                        strikethrough = false;
                        underlined = false;
                        actwind = true;
                        if (beepOnNewITUZ_) {
                            beep = true;
                        }
                    }
                    else if (otherMessagesMarker_) {
                        servis = servis.left(1) + color_NewITUZBand_;
                        if (!lotw.isEmpty ()) priority = 25;
                        else priority = 24;
                        new_marker = true;
                    }
                } else if (displayNewDXCC_ && !countryB4) {
                    if ((displayPotential_ && std_type == 3) || std_type != 3) {
                        forceBold = true;
                        bgColor = color_NewDXCC_;
                        if (!lotw.isEmpty ()) priority = 23;
                        else priority = 22;
                        strikethrough = false;
                        underlined = false;
                        actwind = true;
                        if (beepOnNewDXCC_) {
                            beep = true;
                        }
                    }
                    else if (otherMessagesMarker_) {
                        servis = servis.left(1) + color_NewDXCC_;
                        if (!lotw.isEmpty ()) priority = 23;
                        else priority = 22;
                        new_marker = true;
                    }
                } else if ((displayNewDXCCBand_ && !dxccBandB4) || (displayNewDXCCBandMode_ && !dxccModeB4)) {
                    auto const& dxccColor = (displayNewDXCCBand_ && !dxccBandB4) ? color_NewDXCCBand_ : color_NewDXCCMode_;
                    if ((displayPotential_ && std_type == 3) || std_type != 3) {
                        forceBold = true;
                        bgColor = dxccColor;
                        if (!lotw.isEmpty ()) priority = 21;
                        else priority = 20;
                        strikethrough = false;
                        underlined = false;
                        actwind = true;
                        if (beepOnNewDXCC_) {
                            beep = true;
                        }
                    }
                    else if (otherMessagesMarker_) {
                        servis = servis.left(1) + dxccColor;
                        if (!lotw.isEmpty ()) priority = 21;
                        else priority = 20;
                        new_marker = true;
                    }
                } else if (displayNewGrid_ && !gridB4) {
                    if ((displayPotential_ && std_type == 3) || std_type != 3) {
                        forceBold = true;
                        bgColor = color_NewGrid_;
                        if (!lotw.isEmpty ()) priority = 16;
                        else priority = 15;
                        strikethrough = false;
                        underlined = false;
                        actwind = true;
                        if (beepOnNewGrid_) {
                            beep = true;
                        }
                    }
                    else  if (otherMessagesMarker_) {
                        servis = servis.left(1) + color_NewGrid_;
                        if (!lotw.isEmpty ()) priority = 16;
                        else priority = 15;
                        new_marker = true;
                    }
                } else if ((displayNewGridBand_ || displayNewGridBandMode_) && !gridB4BandMode) {
                    if ((displayPotential_ && std_type == 3) || std_type != 3) {
                        forceBold = true;
                        bgColor = color_NewGridBand_;
                        if (!lotw.isEmpty ()) priority = 14;
                        else priority = 13;
                        strikethrough = false;
                        underlined = false;
                        actwind = true;
                        if (beepOnNewGrid_) {
                            beep = true;
                        }
                    }
                    else if (otherMessagesMarker_) {
                        servis = servis.left(1) + color_NewGridBand_;
                        if (!lotw.isEmpty ()) priority = 14;
                        else priority = 13;
                        new_marker = true;
                    }
                } else  if (displayNewPx_ && !pxB4) {
                    if ((displayPotential_ && std_type == 3) || std_type != 3) {
                        forceBold = true;
                        bgColor = color_NewPx_;
                        if (!lotw.isEmpty ()) priority = 12;
                        else priority = 11;
                        strikethrough = false;
                        underlined = false;
                        actwind = true;
                        if (beepOnNewPx_) {
                            beep = true;
                        }
                    }
                    else  if (otherMessagesMarker_) {
                        servis = servis.left(1) + color_NewPx_;
                        if (!lotw.isEmpty ()) priority = 12;
                        else priority = 11;
                        new_marker = true;
                    }
                } else if ((displayNewPxBand_ || displayNewPxBandMode_) && !pxB4BandMode) {
                    if ((displayPotential_ && std_type == 3) || std_type != 3) {
                        forceBold = true;
                        bgColor = color_NewPxBand_;
                        if (!lotw.isEmpty ()) priority = 10;
                        else priority = 9;
                        strikethrough = false;
                        underlined = false;
                        actwind = true;
                        if (beepOnNewPx_) {
                            beep = true;
                        }
                    }
                    else  if (otherMessagesMarker_) {
                        servis = servis.left(1) + color_NewPxBand_;
                        if (!lotw.isEmpty ()) priority = 10;
                        else priority = 9;
                        new_marker = true;
                    }
                } else  if (displayNewCall_ && !callB4) {
                    if ((displayPotential_ && std_type == 3) || std_type != 3) {
                        forceBold = true;
                        bgColor = color_NewCall_;
                        if (!lotw.isEmpty ()) priority = 8;
                        else priority = 7;
                        strikethrough = false;
                        underlined = false;
                        actwind = true;
                        if (beepOnNewCall_) {
                            beep = true;
                        }
                    }
                    else  if (otherMessagesMarker_) {
                        servis = servis.left(1) + color_NewCall_;
                        if (!lotw.isEmpty ()) priority = 8;
                        else priority = 7;
                        new_marker = true;
                    }
                } else if ((displayNewCallBand_ || displayNewCallBandMode_) && !callB4BandMode) {
                    if ((displayPotential_ && std_type == 3) || std_type != 3) {
                        forceBold = true;
                        bgColor = color_NewCallBand_;
                        if (!lotw.isEmpty ()) priority = 6;
                        else priority = 5;
                        strikethrough = false;
                        underlined = false;
                        actwind = true;
                        if (beepOnNewCall_) {
                            beep = true;
                        }
                    }
                    else  if (otherMessagesMarker_) {
                        servis = servis.left(1) + color_NewCallBand_;
                        if (!lotw.isEmpty ()) priority = 6;
                        else priority = 5;
                        new_marker = true;
                    }
                } 
                if (displayWorkedDontShow_ && std_type != 2 && ((!forceBold && ((displayPotential_ && std_type == 3) || std_type != 3)) || (!new_marker && otherMessagesMarker_ && std_type == 3))) {
                    show_line = false;
                }
            }
        } else {
            logBook.getDXCC(/*in*/ checkCall, /*out*/ countryName);
        }

        QStringList items = countryName.split(',');
        mpx = items[1];

        if (!wantedCallList.isEmpty() && (wantedCallList.indexOf(Radio::base_callsign (checkCall)) >= 0 || wantedCallList.indexOf(checkCall) >= 0)) {
            bwantedCall = true; show_line = true;
        }
        for (int i=0; i<wantedPrefixList.size(); i++) {
            if (wantedPrefixList.at(i).size() > 1 && checkCall.startsWith(wantedPrefixList.at(i))) {
                bwantedPrefix = true;
                break;
            }
        }
        for (int i=0; i<wantedGridList.size(); i++) {
            if (wantedGridList.at(i).size() > 0 && wantedGridList.at(i).left(4) == grid.left(4)) {
                bwantedGrid = true;
                break;
            }
        }
        for (int i=0; i<wantedCountryList.size(); i++) {
            if (wantedCountryList.at(i).size() > 0 && wantedCountryList.at(i) == mpx.toUpper()) {
                bwantedCountry = true;
                break;
            }
        }
        if (bwantedCall && priority < 5) {
            priority = 4;
            beep = true;
        } else if ((bwantedPrefix || bwantedGrid) && priority < 5) {
            priority = 3;
//            beep = true;
        } else if (bwantedCountry && priority < 5) {
            priority = 2;
//            beep = true;
        } else if (bwantedCall && priority < 20) {
            priority = 19;
            beep = true;
        } else if ((bwantedPrefix || bwantedGrid) && priority < 20) {
            priority = 18;
            beep = true;
        } else if (bwantedCountry && priority < 20) {
            priority = 17;
            beep = true;
        }
         
            
        if (!displayBackground_) {
            // JTDX-VU: background highlight off - the pane's own background,
            // and the colour that would have filled it goes on the text
            // (kept light enough to read on a dark pane)
            QString const plain = Radio::convert_dark("#ffffff",useDarkStyle_);
            if (bgColor != plain) txtColor = bgColor;
            bgColor = plain;
            if (useDarkStyle_) {
                QColor c {txtColor};
                if (c.isValid() && c.lightness() < 150) {
                    c.setHsl(c.hslHue(), c.hslSaturation(), 150);
                    txtColor = c.name();
                }
            }
        } else if (displayTxtColor_ && (displayPotential_ || std_type != 3)) {
            swpColor = bgColor;
            bgColor = txtColor;
            txtColor = swpColor;
        }
        if (displayCountryName_) {
            if (displayCountryPrefix_) {
                cntry = items[1];
                
            } else {
                // do some obvious abbreviations, don't care if we using just prefixes here, not big deal to run some replace's
                cntry = items[2];
            }
            // JTDX-VU: Show US State - U.S.A.:FL, from the grid in the
            // message first, else the call's FCC licence state
            // and Canada:ON from the grid, else the callsign's prefix
            if (displayUSState_ && (items[1] == "K" || items[1] == "VE")) {
                static UsStates usStates;
                QString const st = items[1] == "K" ? usStates.find(checkCall, grid)
                                                   : usStates.findCanada(checkCall, grid);
                if (!st.isEmpty()) cntry += ":" + st;
            }
        }
        if (!bwantedCall && !bwantedPrefix && !bwantedGrid && !bwantedCountry) {
            if (hideContinents_.contains(items[0]) && std_type != 2 && !jt65bc) {
                show_line = false;
            } else if (enableCountryFilter_ && std_type != 2 && !jt65bc) {
                QStringList countries = countries_.split(',');
                if (countries.contains(items[1].toUpper()))
                    show_line = false;
            }
            if (show_line && enableCallsignFilter_ && std_type != 2 && !jt65bc) {
                QStringList callsigns = callsigns_.split(',');
                if (callsigns.contains(Radio::base_callsign (checkCall)))
                    show_line = false;
            }
        }
        else if (!bwantedCall && enableCallsignFilter_ && std_type != 2 && !jt65bc) {
            QStringList callsigns = callsigns_.split(',');
            if (callsigns.contains(Radio::base_callsign (checkCall)))
                show_line = false;
        }
        if (enableMyConinentFilter_ && std_type != 2 && !jt65bc) {
            logBook.getDXCC(/*in*/ checkCall2, /*out*/ countryName2);
            QString continent2 =  countryName2.split(',')[0];
            if (continent2 == "  ") continent2 = myContinent_;
            if ((std_type == 1 && myContinent_ == items[0]) || (continent2 == myContinent_ && (items[0] == myContinent_ || items[0] == "  ")) || (continent2 != myContinent_ && items[0] != myContinent_)) show_line = false;
        }
    } else if (enableMyConinentFilter_ && !jt65bc) {
        logBook.getDXCC(/*in*/ checkCall2, /*out*/ countryName2);
        QString continent2 =  countryName2.split(',')[0];
        if (continent2 == "  ") continent2 = myContinent_;
        if (continent2 == myContinent_) show_line = false;
    }
    
    if (show_line && decodedText->isNonStd2() && hidefree_ && !decodedText->message().contains(myCall) && std_type != 1 && !jt65bc) {
        show_line = false;
    } else if (show_line && showcq_ && std_type != 1 && std_type != 2 && qAbs(rx_frq-decodedText->frequencyOffset()) >10 && !jt65bc) {
        show_line = false;
    } else if (show_line && showcqrrr73_ && std_type != 1 && std_type != 2 && !decodedText->isEnd() && qAbs(rx_frq-decodedText->frequencyOffset()) >10 && !jt65bc) {
        show_line = false;
    } else if (show_line && showcq73_ && std_type != 1 && std_type != 2 && !decodedText->isFin() && qAbs(rx_frq-decodedText->frequencyOffset()) >10 && !jt65bc) {
        show_line = false;
    } else if (!hidehintMarker_ && decodedText->isHint()) {
        if(lotw.isEmpty ())
            servis = "*" + servis.mid(1); // hinted decode
        else
            servis = "°" + servis.mid(1); // lotw hinted decode
    } else if (decodedText->isWrong()) {
        servis = "?" + servis.mid(1); // error decode
    } else if (!lotw.isEmpty ()) {
        servis = "•" + servis.mid(1); // lotw 
    }
    // JTDX-VU "show only new" filter: hide decodes whose DXCC is already
    // worked (per Club Log when enabled) at the chosen level.  QSO traffic
    // with my call (std_type 2) and my current QSO partner always shows.
    // Like MSHV the line is always kept, tagged, and only HIDDEN, so
    // changing the filter re-applies to everything already on screen
    // (setNewOnly / refilter).  QSO traffic with my call (std_type 2) and
    // my current QSO partner always shows.
    lastLogBook_ = logBook;
    LineMeta meta;
    meta.call = checkCall;
    meta.dialFreq = dialFreq;
    meta.mode = checkMode.isEmpty () ? app_mode : checkMode;
    meta.grid = grid.trimmed ();
    meta.hasDt = true;
    meta.dt = decodedText->dt ();
    // A Wanted Call always shows (and beeps), as stock JTDX shows it
    // even when worked before.
    // "Bypass all text filters" (the Bypass button) bypasses stock JTDX's
    // filters only, not New only or the receiver choice: those are asked for
    // on purpose (Manoj, 2026-12-03: both "not working" with Bypass on)
    meta.alwaysShow = std_type == 2 || jt65bc || bypassRxfFilters || bwantedCall
      || (!hisCall.isEmpty () && !checkCall.isEmpty () && checkCall.contains (hisCall));
    bool vu_hidden = newOnly_ > 0 && !meta.alwaysShow && !needed (logBook, meta);
    if (bypassAllFilters || bypassRxfFilters) {
            show_line = true;
    }
    if (show_line && !vu_hidden) {
        if (actwind) {
            if (windowPopup && window != NULL) {
                // JTDX-VU: never steal focus from the app being worked in;
                // ask for attention instead (Dock bounce on macOS)
                QApplication::alert(window);
			}
		}
        if (beep && !once_notified) {
            QApplication::beep();
			notified = true;
        }
    }
    if (jt65bc) {
        bgColor = Radio::convert_dark("#ffffff",useDarkStyle_);
        txtColor = Radio::convert_dark("#000000",useDarkStyle_);
    }
    if (show_line) {
        if (!checkCall.isEmpty () && (std_type == 1 || std_type == 2 || std_type == 4 || (std_type == 3 && (!param.isEmpty() || status == QsoHistory::RFIN)))) {
            qsoHistory.message(checkCall,status,priority,param,tyyp,countryName.left(2),mpx,c_time,decodedText->report(),decodedText->frequencyOffset(),checkMode,
                               jt65bc ? 0 : wanted (logBook, checkCall, dialFreq, meta.mode));  // JTDX-VU: auto-seq picks wanted first
        } 
        if (std_type == 2) {
            if(!redMarker_) std_type = 0;
            else if(blueMarker_ && !hisCall.isEmpty () && checkCall.contains(hisCall)) std_type = 5;
        }
        pendingMeta_ = new LineMeta {meta};
        appendText(messageText, bgColor, txtColor, std_type, servis, servisColor, cntry, forceBold, strikethrough, underlined, decodedText->isDXped(), false, bwantedCall||bwantedGrid||bwantedPrefix||bwantedCountry);
        if (vu_hidden) hide_last_block ();
        wastx_ = false;
    }
        if (notified) inotified |= 1;
        if (show_line && !vu_hidden) inotified |= 2;
        if (bwantedCall) inotified |= 8;
        if (bwantedPrefix) inotified |= 16;
        if (bwantedGrid) inotified |= 32;
        if (bwantedCountry) inotified |= 64;
	return inotified;
}


void DisplayText::displayTransmittedText(QString text, QString myCall, QString hisCall, QString skip_tx1, QString modeTx, qint32 txFreq,
                                         QColor color_TxMsg, QsoHistory& qsoHistory)
{
    QsoHistory::Status status = QsoHistory::S73;
    QString bg=color_TxMsg.name();
    QString t;
    QString t1=" @ ";
    QString t2;
    QString tyyp = "";
    unsigned ttime=0;
    t = text;
    int dxped = t.indexOf("; ");
    if (dxped >0) {
        auto next_ws = t.indexOf(' ',dxped+2);
        t2 = t.mid(next_ws,t.indexOf(' ',next_ws+1)-next_ws);
        next_ws = t.indexOf(' ',1);
        t =  t.left(next_ws) + t2 + t.mid(next_ws,32);
    }
    t2 = QString::asprintf("%4d",txFreq);
    if(modeTx=="FT8") t1=" ~ ";
    else if(modeTx=="FT4" || modeTx=="FT2") t1=" : ";
    else if(modeTx=="JT65") t1=" # ";
    else if(modeTx=="T10") t1=" + ";
    
    QStringList txs = t.split ("; ");
    for (int i=0; i<txs.size(); i++) {
        if(modeTx.startsWith("FT")) {
          t = QDateTime::currentDateTimeUtc().toString("hhmmss") + \
            "  Tx      " + t2 + t1 + txs.at(i).left(24);
          t = t.leftJustified(49,' ');
        } else {
          t = QDateTime::currentDateTimeUtc().toString("hhmm") + \
            "  Tx      " + t2 + t1 + txs.at(i).left(19);
        }
        ttime = 3600 * t.mid (0, 2).toUInt () + 60 * t.mid (2, 2).toUInt();
        if (t.mid (4, 2) != "  ") ttime += t.mid (4, 2).toUInt();        

        QStringList parts = txs.at(i).split (' ', SkipEmptyParts);
        if (parts.size () > 1) 
          {
            QString param="";
            QString call=parts[0];
            if (call == "DE ") call = hisCall;
            if (parts.size () > 2)
              {
                if (parts[0] == "CQ")
                  {
                    status = QsoHistory::SCQ;
                    if (parts.size () > 3) {
                        tyyp = parts [1];
                        if (tyyp == "908") tyyp = "JA";
                        call=parts[2];
                        param=parts[3];
                    } else {
                        call=parts[1];
                        param=parts[2];
                    }
                  }            
                else if (parts[2].size() == 4)
                  {
                    if (parts[2] == "RR73")
                      status = QsoHistory::SRR73;
                    else if (parts[2].left(2) == "R+" || parts[2].left(2) == "R-") {
                      param = parts[2].mid(1,3);
                      status = QsoHistory::SRREPORT;
                      tyyp = skip_tx1;
                    }
                    else
                      status = QsoHistory::SCALL;
                  }
                else if (parts[2].size() == 3)
                  {
                    if (parts[2] == "RRR")
                      status = QsoHistory::SRR;
                    else if (parts[2].left(1) == "+" || parts[2].left(1) == "-") {
                      param = parts[2].left(3);
                      status = QsoHistory::SREPORT;
                      tyyp = skip_tx1;
                     }
                   }
                else if (parts[2] == "73" || parts[1] == "73" || parts[0] == "73"
                      || parts[2] == "TNX" || parts[1] == "TNX" || parts[0] == "TNX"
                      || parts[2] == "TKS" || parts[1] == "TKS" || parts[0] == "TKS"
                      || parts[2] == "TU" || parts[1] == "TU" || parts[0] == "TU"
                      || (parts.size() == 4 && (parts[3] == "73" || parts[3] == "TNX" || parts[3] == "TKS" || parts[3] == "TU")))
                   {
                    call = hisCall;
                     status = QsoHistory::S73;
                   }
              }  
            if (parts.size () == 2)
               {
                if (parts[0] == "CQ")
                  {
                    status = QsoHistory::SCQ;
                    call=parts[1];
                  }            
                else if (!myCall.isEmpty () && Radio::base_callsign (parts[1]) == myCall && call != "73" && call != "TNX" && call != "TKS" && call != "TU")  // 
                  {
                    status = QsoHistory::SCALL;
                  }
                else if (call == "73" || parts[1] == "73" || call == "TNX" || parts[1] == "TNX" || call == "TKS" || parts[1] == "TKS" || call == "TU" || parts[1] == "TU")
                  {
                    call = hisCall;
                    status = QsoHistory::S73;
                  }
               }
            mystatus_ = status;
            qsoHistory.message(call,status,0,param,tyyp,"","",ttime,"",txFreq,modeTx);
          }
        // JTDX-VU: a Special Message ("A RR73; B <ME> -06") is booked as two
        // messages above but shown as one Tx line, after the loop (Manoj 2026-12-10)
        if (txs.size () > 1) continue;
        if (replaceTxInPeriod (t, modeTx)) continue;
        if (wastx_ && ttime - last_tx < 2 && hide_TX_messages_)
            appendText(t,bg,Radio::convert_dark("#000000",useDarkStyle_),0," ",Radio::convert_dark("#000000",useDarkStyle_)," ",false,false,false,false,true);
        else
            appendText(t,bg,Radio::convert_dark("#000000",useDarkStyle_),0," ",Radio::convert_dark("#000000",useDarkStyle_));
    }
    if (txs.size () > 1) {
        t = QDateTime::currentDateTimeUtc().toString(modeTx.startsWith("FT") ? "hhmmss" : "hhmm")
          + "  Tx      " + QString::asprintf("%4d",txFreq) + t1 + text.trimmed ();
        bool const repeat = wastx_ && ttime - last_tx < 2 && hide_TX_messages_;
        if (!replaceTxInPeriod (t, modeTx))
        appendText(t,bg,Radio::convert_dark("#000000",useDarkStyle_),0," ",Radio::convert_dark("#000000",useDarkStyle_)," ",false,false,false,false,repeat);
    }
    wastx_ = true;
    last_tx = ttime;
}

// JTDX-VU (Manoj 2026-12-10): a Tx started again in the same period
// (the message changed mid-Tx after a late decode) replaces the Tx line of that
// period, decodes printed in between or not: only the message sent last shows.
bool DisplayText::replaceTxInPeriod (QString const& t, QString const& modeTx)
{
  int const half = modeTx == "FT8" ? 30 : modeTx == "FT4" ? 15 : modeTx == "FT2" ? 8 : 120;   // period, half-seconds
  int const now = lineSecs (t);
  if (now < 0) return false;
  auto doc = document ();
  int n = 0;
  for (auto b = scroll_ ? doc->begin () : doc->lastBlock (); b.isValid () && n < 80; b = scroll_ ? b.next () : b.previous (), ++n) {
    if (!isTxLine (b.text ())) continue;
    int const then = lineSecs (b.text ());
    if (then < 0 || now < then || now * 2 / half != then * 2 / half) return false;   // the newest Tx line: another period
    QTextCursor c {b};
    c.movePosition (QTextCursor::NextCharacter);
    auto const fmt = c.charFormat ();   // the line's own colours
    c.setPosition (b.position ());
    c.movePosition (QTextCursor::EndOfBlock, QTextCursor::KeepAnchor);
    c.insertText (t, fmt);
    return true;
  }
  return false;
}

void DisplayText::displayQSY(QString text)
{
  QString t = QDateTime::currentDateTimeUtc().toString("hhmmss") + "            " + text;
  QString bg=Radio::convert_dark("#ff69b4",useDarkStyle_);
  appendText(t,bg,Radio::convert_dark("#000000",useDarkStyle_),0," ",Radio::convert_dark("#000000",useDarkStyle_));
}

// ---- JTDX-VU: live "show only new" filter --------------------------------

// The main window's "New only" tick (Manoj, 2026-10-04): a decode stays when
// it gets a "new" colour from Settings > Notifications - the same categories
// and the same log checks as the colouring in displayDecodedText().  Re-run
// on every refilter, so a station drops out as soon as it is worked.
bool DisplayText::needed (LogBook & logBook, LineMeta const& m) const
{
  if (m.call.isEmpty ()) return false;
  QString country;
  double const f = m.dialFreq;
  QString const& md = m.mode;
  // the zone / prefix / call checks: never worked, or (with the band / mode
  // ticks) not in that slot - band only, mode only (any band), or both
  typedef std::function<void (bool &, bool &, double, QString const&)> Match;
  auto slot = [&] (bool on, bool band, bool mode, Match const& match) {
      if (!on) return false;
      bool b4 = true, slotB4 = true;
      if (band && mode) match (b4, slotB4, f, md);
      else if (band) match (b4, slotB4, f, QString {});
      else if (mode) match (b4, slotB4, 0, md);
      else match (b4, slotB4, 0, QString {});
      return !b4 || ((band || mode) && !slotB4);
    };
  if (slot (displayNewCQZ_, displayNewCQZBand_, displayNewCQZBandMode_, [&] (bool & a, bool & s, double fr, QString const& mo) {
        if (fr || !mo.isEmpty ()) logBook.matchCQZ (m.call, country, a, s, fr, mo); else logBook.matchCQZ (m.call, country, a, s);}))
    return true;
  if (slot (displayNewITUZ_, displayNewITUZBand_, displayNewITUZBandMode_, [&] (bool & a, bool & s, double fr, QString const& mo) {
        if (fr || !mo.isEmpty ()) logBook.matchITUZ (m.call, country, a, s, fr, mo); else logBook.matchITUZ (m.call, country, a, s);}))
    return true;
  if (displayNewDXCC_)
    {
      bool worked = true, slotB4 = true;
      logBook.matchDXCC (m.call, country, worked, slotB4);
      bool const known = !country.isEmpty () && !country.startsWith ("  ,?,");
      if (known && !worked) return true;
      if (known && displayNewDXCCBand_)
        {
          bool w = true, b = true;
          logBook.matchDXCC (m.call, country, w, b, f);
          if (!b) return true;
        }
      if (known && displayNewDXCCBandMode_)
        {
          bool w = true, b = true;
          logBook.matchDXCCModeGroup (m.call, country, w, b, md);
          if (!b) return true;
        }
    }
  if (!m.grid.isEmpty () && slot (displayNewGrid_, displayNewGridBand_, displayNewGridBandMode_, [&] (bool & a, bool & s, double fr, QString const& mo) {
        if (fr || !mo.isEmpty ()) logBook.matchGrid (m.grid, a, s, fr, mo); else logBook.matchGrid (m.grid, a, s);}))
    return true;
  if (slot (displayNewPx_, displayNewPxBand_, displayNewPxBandMode_, [&] (bool & a, bool & s, double fr, QString const& mo) {
        if (fr || !mo.isEmpty ()) logBook.matchPX (m.call, country, a, s, fr, mo); else logBook.matchPX (m.call, country, a, s);}))
    return true;
  if (slot (displayNewCall_, displayNewCallBand_, displayNewCallBandMode_, [&] (bool & a, bool & s, double fr, QString const& mo) {
        if (fr || !mo.isEmpty ()) logBook.matchCall (m.call, country, a, s, fr, mo); else logBook.matchCall (m.call, country, a, s);}))
    return true;
  return false;
}

// JTDX-VU: how much our log wants this station, for auto-seq (always on,
// whatever the colour settings): 3 = new DXCC, 2 = DXCC new on this band,
// 1 = DXCC new in this mode's DXCC group (CW / Phone / Data, any band),
// 0 = not wanted / unknown entity.
// On QO-100 the band is the 13cm uplink the QSOs are logged on.
int DisplayText::wanted (LogBook & logBook, QString const& call, double dialFreq, QString const& mode)
{
  if (call.isEmpty ()) return 0;
  QString country;
  bool worked = true, workedSlot = true;
  logBook.matchDXCC (call, country, worked, workedSlot);
  if (country.isEmpty () || country.startsWith ("  ,?,")) return 0;
  if (!worked) return 3;
  dialFreq = Radio::qo100_uplink (Radio::Frequency (dialFreq));   // QO-100 QSOs are logged on 13cm, not the 3cm downlink
  logBook.matchDXCC (call, country, worked, workedSlot, dialFreq);
  if (!workedSlot) return 2;
  logBook.matchDXCCModeGroup (call, country, worked, workedSlot, mode);
  return workedSlot ? 0 : 1;
}

void DisplayText::hide_last_block ()
{
  if (!lastBlock_.isValid ()) return;
  lastBlock_.setVisible (false);
  document ()->markContentsDirty (lastBlock_.position (), lastBlock_.length ());
}

void DisplayText::setNewOnly (int level)
{
  newOnly_ = level;
  refilter ();
}

void DisplayText::refilter (LogBook const& logBook)
{
  lastLogBook_ = logBook;
  refilter ();
}

// Re-apply the filter to every decode line already in the pane, against the
// latest worked-before data - instant when the selection changes, and after
// a QSO is logged or Club Log is refreshed.
void DisplayText::refilter ()
{
  auto doc = document ();
  bool changed = false;
  for (auto b = doc->begin (); b != doc->end (); b = b.next ())
    {
      auto meta = dynamic_cast<LineMeta *> (b.userData ());
      if (!meta) continue;                                  // spacers, Tx lines
      bool visible = newOnly_ == 0 || meta->alwaysShow || needed (lastLogBook_, *meta);
      if (b.isVisible () != visible)
        {
          b.setVisible (visible);
          changed = true;
        }
    }
  if (changed)
    {
      doc->markContentsDirty (0, doc->characterCount ());
      viewport ()->update ();
      ensureCursorVisible ();
    }
}
