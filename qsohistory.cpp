/*
 * maintains QSO Histories and autoselect
 * Created by Arvo ES1JA
 */

#include "qsohistory.h"
void QsoHistory::setQueue (QStringList const& calls)
{
  _queue.clear ();
  for (int i = 0; i < calls.size (); ++i) _queue.insert (Radio::base_callsign (calls[i]), calls.size () - i);
}

void QsoHistory::setIgnored (QStringList const& calls)
{
  _ignored.clear ();
  for (auto const& c : calls) _ignored.insert (Radio::base_callsign (c));
}

void QsoHistory::init()
{
    _data.clear();
    _blackdata.clear();
    _calldata.clear();
    _working = true;
    _CQ.call = "";    
    _CQ.status = NONE;
    _CQ.srx_c = NONE;
    _CQ.srx_p = NONE;
    _CQ.stx_c = NONE;
    _CQ.stx_p = NONE;
    _CQ.count = 0;
    _CQ.b_time = 0;
    _CQ.time = 0;
    _CQ.rx = 0;
    _CQ.distance = 0;
    _CQ.mode = "";
}

QsoHistory::latlng QsoHistory::fromQth(QString const& qth) {
    latlng mylatlng;
    mylatlng.lat=0;
    mylatlng.lng=0;
    QString myqth;
    auto qthLen = qth.size();
    if (qthLen < 4)  myqth = qth.left(2).toUpper() + "55LL55LL";
    else if (qthLen < 6)  myqth = qth.left(4).toUpper() + "LL55LL";
    else if (qthLen < 8)  myqth = qth.left(6).toUpper() + "55LL";
    else if (qthLen < 10) myqth+= qth.left(8).toUpper() + "LL";
    else myqth = qth.toUpper();
    if (_gridRe.match(myqth).hasMatch()) {
      int l [10];
      for(int i=0; i < myqth.length(); i++) l[i] = myqth.at(i).toLatin1() - 65; 
      l[2] += 17; 
      l[3] += 17;
      l[6] += 17; 
      l[7] += 17;
      mylatlng.lng = (l[0]*rad_0 + l[2]*rad_2 + l[4]*rad_4 + l[6]*rad_6 + (l[8]+0.5)*rad_8 - M_PI);
      mylatlng.lat = (l[1]*rad_1 + l[3]*rad_3 + l[5]*rad_5 + l[7]*rad_7 + (l[9]+0.5)*rad_9 - M_PI_2);
    }    
    return mylatlng;
}

int QsoHistory::Distance(latlng latlng1,latlng latlng2) {
    if ((latlng1.lat == 0 && latlng1.lng  == 0) || (latlng2.lat == 0 && latlng2.lng  == 0)) return 0;
    else {
        double dlon = latlng2.lng - latlng1.lng;
        double dlat = latlng2.lat - latlng1.lat;
        double a = qSin(dlat / 2.0) * qSin(dlat / 2.0) + qCos(latlng1.lat) *
                  qCos(latlng2.lat) * qSin(dlon / 2.0) * qSin(dlon / 2.0);
        double c = 2.0 * qAtan2(qSqrt(a), qSqrt(1.0 - a));
        return 6378.137 * c;
    }
}


int QsoHistory::remove(QString const& callsign)
{
  int ret=0;
  if (_working) {
    ret=_blackdata.remove(Radio::base_callsign (callsign));
    ret=_calldata.remove(Radio::base_callsign (callsign));
    ret=_data.remove(Radio::base_callsign (callsign));
  }
  return ret;
}

int QsoHistory::blacklist(QString const& callsign)
{
  int ret=0;
  if (_working) {
    ret = _blackdata.value(Radio::base_callsign (callsign),ret);
    ret += 1;
    _blackdata.insert(Radio::base_callsign (callsign),ret);
  }
  return ret;
}

void QsoHistory::calllist(QString const& callsign, int level=-35, unsigned time=0)
{
  CALLED ret;
  ret.rep=-35;
  ret.time=0;
  if (_working) {
    ret = _calldata.value(Radio::base_callsign (callsign),ret);
    if(ret.rep < level || ret.time < time || ret.time - time > 43200) {
      ret.rep=level;
      ret.time=time;
      _calldata.insert(Radio::base_callsign (callsign),ret);
    }
  }
}

int QsoHistory::reset_count(QString const& callsign,Status status)
{
  int ret=0;
  if (_working) {
        QSO t;
        t = _data.value(Radio::base_callsign (callsign),t);
        if (t.call == callsign) {
            t.count = 0;
            if (status != NONE) t.status = status;
            _data.insert(Radio::base_callsign (callsign),t);
            ret = 1;
        }
  }
  return ret;
}

QsoHistory::Status QsoHistory::autoseq(QString &callsign, QString &grid, QString &rep, int &rx, int &tx, unsigned &time, int &count, int &prio, QString &mode)
{
    QsoHistory::Status ret = NONE;
    if (_working)
    {
      bool myas_active = as_active;
      int on_black = 0;
      if (callsign.length() > 2)
        {
          int hound = count;
          QSO t;
          t.status = NONE;
          t.rx = 0;
          t.tx = 0;
          t.s_rep = "";
          t.priority = 0;
          t = _data.value(Radio::base_callsign (callsign),t);
          if (t.status > NONE || t.rx > 0) {
            ret = t.status;
            prio = t.priority;
            mode = t.mode;
            if (hound == -1) {
              if(t.stx_c == SCALL && ret == RREPORT) count = 1;
              else count = t.count + 1;
            } else if(((t.tyyp.size () == 2 && t.tyyp != mycontinent_ && t.tyyp != _CQ.call.left(2) && t.tyyp != myprefix_ && (t.tyyp != "DX" || t.continent == mycontinent_)) || 
                    (t.tyyp.size () == 1 && t.tyyp != _CQ.call.left(1) && t.tyyp != myprefix_)) && (!_strictdirCQ || (t.priority < 20 && t.status != RCQ))) {
              count = 1;    
            } else count = t.count;
            if (t.grid.length() >3) grid = t.grid;
            if (!t.s_rep.isEmpty ()) rep = t.s_rep;
            if (t.rx >0) rx = t.rx;
            if ((ret == SRR73 || ret >= S73) && t.tx == _CQ.tx) tx = 1;
            else if (t.tx >0) tx = t.tx;
            time = t.b_time;
            if (hound == -1 && ret == RRR73) {
              t.status = FIN;
              _data.insert(Radio::base_callsign (callsign),t);
            }
          } else {
            rep = "";
            rx = 0;
            tx = 0;
            prio = 0;
          }
          myas_active = false;
//          as_active = false;
          return ret;
        }
      else
        { 
          algo=time;
          dist = 0;
          if (algo & 128) a_init=-1;
          else a_init=4;
          if (algo & 64) b_init=-1;
          else if (algo & 256) b_init=8;
          else b_init=4;
          // JTDX-VU: pass 0 is stock (callers in the latest decode); pass 1 also takes
          // callers missed in the decodes before it (missed ()), only if pass 0 found none
          for (int pass = 0; pass < (_ansSpan ? 2 : 1); ++pass) {
          bool const wide = pass == 1;
          if ((myas_active || wide) && _data.size() > 0) { //my CQ answers && _CQ.count > 0 
            QSO tt,t;
            int priority = a_init;
            rep = "-60";
            dist = 0;
            Rrep = "-60";
            bool mycall = false;
            bool lastcalled = false;
            int bstage = -1;   // JTDX-VU: stage () of the station picked so far
            foreach(QString key,_data.keys()) {
              on_black=black(key);
              tt=_data[key];
              if (on_black == 0 && (tt.time == max_r_time || (wide && missed (tt))) && !tt.continent.isEmpty() && (!lastcalled || tt.time == tt.b_time) &&
                  (tt.status == RCALL || tt.status == RREPORT || tt.status == RRREPORT || tt.status == RRR || tt.status == RRR73 || 
                    ((tt.status == RCQ || tt.status == RFIN) && (queued (tt) || (!mycall && tt.priority > 16 && tt.priority < 20))))) {
                if (!lastcalled && tt.time == tt.b_time) priority = a_init;
                // JTDX-VU (Manoj, 15-12-2026, EP2AES): at the same score (queue, wanted,
                // how new he is), a station that has sent us his report comes before
                // a new caller, then distance or SNR as set: his QSO is half done,
                // and if he waits he drops us
                if (score (tt) > priority || 
                      (priority > a_init && ((priority < 100000 && (tt.status == RCALL || tt.status == RREPORT || tt.status == RRREPORT) && !mycall) || (score (tt) == priority &&
                        (stage (tt) > bstage || (stage (tt) == bstage &&
                         ((!(algo & 32) && ((!(algo & 16) && !tt.s_rep.isEmpty () && tt.s_rep.toInt() > rep.toInt())
                                            || (algo & 16 && ((tt.status == RCALL && !tt.s_rep.isEmpty () && tt.s_rep.toInt() > rep.toInt() && Rrep == "-60")
                                                              ||(tt.status == RREPORT && !tt.s_rep.isEmpty () && tt.s_rep.toInt() > Rrep.toInt()))))) 
                          || (algo & 32 && tt.distance > dist)))))))) {
                  if(_CQ.tyyp.isEmpty () || (_strictdirCQ && (tt.priority > 16 || (tt.priority > 1 && tt.priority < 5))) || _CQ.tyyp == tt.continent || _CQ.tyyp == tt.mpx || tt.call.startsWith(_CQ.tyyp) || (_CQ.tyyp == "DX" && tt.continent != mycontinent_)) {
                    t = tt;
                    if (tt.time == tt.b_time) lastcalled = true;
                    if (tt.status == RCALL || tt.status == RREPORT) mycall = true;
                    priority = score (tt);
                    bstage = stage (tt);
                    prio = tt.priority;
                    ret = tt.status;
                    callsign = tt.call;
                    count = tt.count;
                    dist = tt.distance;
//                    if (tt.grid.length() >3) grid = tt.grid;
                    grid = tt.grid;
                    mode = tt.mode;
                    if (!tt.s_rep.isEmpty ()) {
                      if (tt.status == RREPORT && (algo & 16)) Rrep = tt.s_rep;
                      rep = tt.s_rep;
                    }
                    if (tt.rx >0) rx = tt.rx;
                    if (tt.tx >0) tx = tt.tx;
                    time = tt.b_time;
                    myas_active = false;
                    as_active = false;
                  }
                }
              }
            }
            if (!myas_active) {
              return ret;    
            }
          }
          if ((myas_active || wide) && _data.size() > 0) { //my CQ answers not answered 1-st time 
            QSO tt,t;
            int priority = a_init;
            rep = "-60";
            dist = 0;
            Rrep = "-60";
            bool mycall = false;
            bool lastcalled = false;
            int bstage = -1;   // JTDX-VU: stage () of the station picked so far
            foreach(QString key,_data.keys()) {
              on_black=black(key);
              tt=_data[key];
              if (on_black == 0 && (tt.time == max_r_time || (wide && missed (tt))) && ((tt.time - _CQ.time < 300 && tt.time >= 300) || (tt.time < 300 && tt.time - (_CQ.time - 86100) < 300))  && !tt.continent.isEmpty() && (!lastcalled || tt.time == tt.b_time) &&
                  (tt.status == RCALL || tt.status == RREPORT || tt.status == RRREPORT || tt.status == RRR || tt.status == RRR73 || 
                    ((tt.status == RCQ || tt.status == RFIN) && (queued (tt) || (!mycall && tt.priority > 16 && tt.priority < 20))))) {
                if (!lastcalled && tt.time == tt.b_time) priority = a_init;
                // JTDX-VU (Manoj, 15-12-2026, EP2AES): at the same score (queue, wanted,
                // how new he is), a station that has sent us his report comes before
                // a new caller, then distance or SNR as set: his QSO is half done,
                // and if he waits he drops us
                if (score (tt) > priority || 
                      (priority > a_init && ((priority < 100000 && (tt.status == RCALL || tt.status == RREPORT || tt.status == RRREPORT) && !mycall) || (score (tt) == priority &&
                        (stage (tt) > bstage || (stage (tt) == bstage &&
                         ((!(algo & 32) && ((!(algo & 16) && !tt.s_rep.isEmpty () && tt.s_rep.toInt() > rep.toInt())
                                            || (algo & 16 && ((tt.status == RCALL && !tt.s_rep.isEmpty () && tt.s_rep.toInt() > rep.toInt() && Rrep == "-60")
                                                              ||(tt.status == RREPORT && !tt.s_rep.isEmpty () && tt.s_rep.toInt() > Rrep.toInt()))))) 
                          || (algo & 32 && tt.distance > dist)))))))) {
                  if(_CQ.tyyp.isEmpty () || (_strictdirCQ && (tt.priority > 16 || (tt.priority > 1 && tt.priority < 5))) || _CQ.tyyp == tt.continent || _CQ.tyyp == tt.mpx || tt.call.startsWith(_CQ.tyyp) || (_CQ.tyyp == "DX" && tt.continent != mycontinent_)) {
                    t = tt;
                    if (tt.time == tt.b_time) lastcalled = true;
                    if (tt.status == RCALL || tt.status == RREPORT) mycall = true;
                    priority = score (tt);
                    bstage = stage (tt);
                    prio = tt.priority;
                    ret = tt.status;
                    callsign = tt.call;
                    count = tt.count;
                    dist = tt.distance;
//                    if (tt.grid.length() >3) grid = tt.grid;
                    grid = tt.grid;
                    mode = tt.mode;
                    if (!tt.s_rep.isEmpty ()) {
                      if (tt.status == RREPORT && (algo & 16)) Rrep = tt.s_rep;
                      rep = tt.s_rep;
                    }
                    if (tt.rx >0) rx = tt.rx;
                    if (tt.tx >0) tx = tt.tx;
                    time = tt.b_time;
                    myas_active = false;
                    as_active = false;
                  }
                }
              }
            }
            if (!myas_active) {
              return ret;    
            }
          }

          }   // JTDX-VU: passes
          if ((algo&1 || !_queue.isEmpty ()) && myas_active && _data.size() > 0){ // their CQ answers
            QSO tt,t;
            int priority = b_init;
            rep = "-60";
            dist = 0;
            CALLED is_called;
            foreach(QString key,_data.keys()) {
              on_black=black(key);
              is_called.rep=-35;
              is_called.time=0;
              is_called=_calldata.value(key,is_called);
              tt=_data[key];
              if ((is_called.rep == -35 || is_called.rep < tt.s_rep.toInt() || (tt.b_time > 300 && tt.b_time - is_called.time > 300) || (tt.b_time <= 300 && is_called.time - tt.b_time < 86100)) && on_black == 0 && tt.time == max_r_time && (algo & 1 || queued (tt)) && (tt.status == RCQ || (tt.status == RFIN && (tt.priority > 0 || queued (tt)))) && !tt.continent.isEmpty()) {
//                printf("autosel:%s %d %d (%d,%d,%s,%d)\n",tt.call.toStdString().c_str(),ret,algo,tt.status,tt.priority,tt.s_rep.toStdString().c_str(),tt.distance);
                if (score (tt) > priority || 
                    (priority > b_init && score (tt) == priority && 
                    ((!(algo & 32) && !tt.s_rep.isEmpty () && tt.s_rep.toInt() > rep.toInt())
                    || (algo & 32 && tt.distance > dist)))) {
//                  printf("1\n");
                  if ((tt.tyyp.isEmpty () || tt.tyyp.size () > 2 || (_strictdirCQ && tt.priority > 19) || tt.tyyp == mycontinent_ || _CQ.call.startsWith(tt.tyyp) || tt.tyyp == myprefix_ || (tt.tyyp == "DX" && tt.continent != mycontinent_))
                      && (_CQ.tyyp.isEmpty () || _CQ.tyyp == tt.continent || (_strictdirCQ && (tt.priority > 16 || (tt.priority > 1 && tt.priority < 5))) || tt.call.startsWith(_CQ.tyyp) || (_CQ.tyyp == "DX" && tt.continent != mycontinent_))) {
//                    printf("selected\n");
                    t = tt;
                    priority = score (tt);
                    prio = tt.priority;
                    ret = tt.status;
                    callsign = tt.call;
                    count = tt.count;
                    dist = tt.distance;
//                    if (tt.grid.length() >3) grid = tt.grid;
                    grid = tt.grid;
                    mode = tt.mode;
                    if (!tt.s_rep.isEmpty ()) rep = tt.s_rep;
                    if (tt.rx >0) rx = tt.rx;
                    if (tt.tx >0) tx = tt.tx;
                    time = tt.b_time;
                  }
                }
              }
            }
            myas_active = false;
            as_active = false;
            return ret;    
            
          }
        }
    }
as_active = false;
return NONE;
}

QsoHistory::Status QsoHistory::log_data(QString const& callsign, unsigned &time, QString &rrep, QString &srep)
{
    if (_working)
    {
        QSO t;
        t.call = callsign;
        t.status = NONE;
        t.b_time = 0;
        t.r_rep = "";
        t.s_rep ="";
        t = _data.value(Radio::base_callsign (callsign),t);
        time = t.b_time;
        rrep = t.r_rep;
        srep = t.s_rep;        
        return t.status;
    } else return NONE;
}

// JTDX-VU: called us (or sent us a report) within _ansSpan s before the
// latest decode, never answered (nothing sent to him yet), nothing else heard from him since
// JTDX-VU (Special Message, Manoj 2026-12-10): the station a run would
// answer next, so "DX RR73; HIM <MYCALL> rpt" sends RR73 and his report in one
QString QsoHistory::nextCaller (QString const& except, QString &rep) const
{
  QString best;
  int bscore = -1, bsnr = -99;
  auto const ex = Radio::base_callsign (except);
  for (auto it = _data.constBegin (); it != _data.constEnd (); ++it) {
    auto const& q = it.value ();
    // as MSHV's SM (MultiAnswerModW::DecodeMacros): a waiting caller - his
    // last message to us a call with grid or a report, nothing from us yet -
    // heard in the latest decode or within the missed-caller span before it
    if (it.key () == ex || black (it.key ()) || (q.status != RCALL && q.status != RREPORT) || q.stx_c != NONE
        || !(q.time == max_r_time || missed (q)) || q.continent.isEmpty ()) continue;
    if (!_CQ.tyyp.isEmpty () && _CQ.tyyp != q.continent && _CQ.tyyp != q.mpx && !q.call.startsWith (_CQ.tyyp)
        && !(_CQ.tyyp == "DX" && q.continent != mycontinent_)) continue;   // directed CQ: not for him
    int const sc = score (q), snr = q.s_rep.isEmpty () ? -10 : q.s_rep.toInt ();   // MSHV: -10 when unknown
    if (sc > bscore || (sc == bscore && snr > bsnr)) {best = q.call; bscore = sc; bsnr = snr; rep = QString::number (snr);}
  }
  return best;
}

bool QsoHistory::missed (QSO const& q) const
{
  if (q.stx_c != NONE || (q.status != RCALL && q.status != RREPORT)) return false;
  // his call to us is the last thing heard from him: a CQ or 73 since (which
  // can leave the status at RCALL, RA5BB 2026-11-21) means he has moved on
  if (q.c_time == 0 || q.h_time != q.c_time) return false;
  unsigned const age = (max_r_time + 86400 - q.c_time) % 86400;
  return age > 0 && age <= _ansSpan;
}

void QsoHistory::time(unsigned time)
{
    if (_working) {
        max_r_time = time;
    }
}

QsoHistory::Status QsoHistory::status(QString const& callsign, QString &grid)
{
    if (_working)
    {
        QSO t;
        t.call = callsign;
        t.status = NONE;
        t.grid = "";
        t = _data.value(Radio::base_callsign (callsign),t);
        grid = t.grid;
        return t.status;
    } else return NONE;
}

void QsoHistory::owndata(QString const& mycontinent, QString const& myprefix, QString const& mygrid, bool strictdirCQ)
{
    if (_working)
    {
        _strictdirCQ = !strictdirCQ;
        mycontinent_=mycontinent.trimmed();
        myprefix_ = myprefix;
        _mylatlng = fromQth(mygrid);
    }
}

void QsoHistory::rx(QString const& callsign,int freq)
{
    if (_working)
    {
        QSO t;
        t.call = callsign;
        t.status = NONE;
        t.rx = 0;
        t.time = 0;
        t = _data.value(Radio::base_callsign (callsign),t);
        if (t.time != max_r_time && t.rx != freq && freq > 0) {
            t.rx = freq;
            _data.insert(Radio::base_callsign (callsign),t);
        }
    }
}

void QsoHistory::message(QString const& callsign, Status status, int priority, QString const& param, QString const& tyyp, QString const& continent, QString const& mpx, unsigned time, QString const& rep, int freq, QString const& mode, int wanted)
{
    if (_working)
    {
      if (status == SCQ)
        {
          _CQ.call = callsign;
          _CQ.status = status;
          _CQ.stx_p = _CQ.stx_c;
          _CQ.stx_c = status;
          _CQ.grid = param;
          _CQ.tyyp = tyyp;
          _CQ.continent = mycontinent_;
          _CQ.mpx = myprefix_;
          _CQ.time = _CQ.b_time = time;
          _CQ.tx = freq;
          _CQ.priority = priority;
          _CQ.count += 1;
          _CQ.mode = mode;
        }
      else
        {
          Status old_status = NONE;
          QSO t;
          t.status = NONE;
          t.srx_c = NONE;
          t.srx_p = NONE;
          t.stx_c = NONE;
          t.stx_p = NONE;
          t.count = 0;
          t.priority = 0;
          t.tx = 0;
          t.rx = 0;
          t.b_time = 0;
          t.call = callsign;
          t.time = 0;
          t.tyyp = "";
          t.continent = "";
          t.mpx = "";
          t.grid = "";
          t.r_rep = "";
          t.s_rep = "";
          t.distance = 0;
          t.mode = "";
          t = _data.value(Radio::base_callsign (callsign),t);
          if (wanted >= 0) t.wanted = wanted;   // JTDX-VU
          // JTDX-VU: anything heard from him (not our own Tx), for missed ()
          if (status != SCALL && status != SREPORT && status != SRREPORT && status != SRR && status != SRR73 && status != S73)
            t.h_time = time;
          if (time >= t.time || time == 0 || status >= t.status || status == RREPORT) {
            if (status > NONE) {
              t.time = time;
              if(_CQ.time == 0) _CQ.time = time;
              if (status == SCALL || status == SREPORT || status == SRREPORT || status == SRR || status == SRR73 || status == S73) {
                  if (t.status == NONE && (status == SCALL || (status == SREPORT && tyyp == "S"))) {
                    t.status = RCQ;
                    t.srx_c = RCQ;
                  }
                  if (status == t.stx_c) { if (t.tx == freq) t.count += 1;}
                  else {
                    t.count = 1;
                  }
                  _CQ.count = 0;
              } else if (status > RCQ && status != t.srx_c) {
                t.count = 0;
              }
            }
            if (status == RCQ || status == RCALL || (t.call.length() < callsign.length() && callsign.contains(t.call)))
              {
                t.call=callsign;
              }
            t.mode = mode;
            switch (status)
            {
              case NONE:
                {
                  if (!param.isEmpty()) {
                    t.grid = param;
                    t.distance=Distance(_mylatlng,fromQth(param));
                  }
                  break;
                }
              case RFIN:
                {
                  t.srx_p = t.srx_c;
                  t.srx_c = status;
  //                if (t.status <= SREPORT)
                  // JTDX-VU: a station that called us and got our report is still in QSO with us when it
                  // sends 73 to someone else, so keep sending the report rather than calling it again (issue #6)
                  if (t.status <= SCQ || t.status == SCALL || (t.status == SREPORT && t.srx_p < RREPORT && t.srx_p != RCALL) ||
                      (t.status == RCALL && t.time != time) ||
                      (t.status > SCQ && t.status < SRR73 && ((t.time > 300 && t.time - t.b_time > 300) || (t.time <= 300 && t.b_time - t.time < 86100)))) // an attempt to support CQ and any other message reception from MSHV multislot operation mode
                    {
                      old_status = t.status;
                      t.status = status;
                      if (priority > t.priority) t.priority = priority;
                      if (t.continent == "") t.tyyp = tyyp;
                      if (t.continent == "") t.continent = continent.trimmed();
                      if (t.mpx == "") t.mpx = mpx;
                      t.b_time = time;
                      t.s_rep = rep;
                      t.rx = freq;
                    }  
  //                max_r_time = time;
                  as_active = true;
                  break;
                }
              case RCQ:
                {
                  t.srx_p = t.srx_c;
                  t.srx_c = status;
  //                if (t.status <= SREPORT)
                  if (t.status <= SCQ || t.status == SCALL || (t.status == SREPORT && t.srx_p < RREPORT) || 
                      (t.status == RCALL && t.time != time) ||
                      // JTDX-VU (Manoj, 15-12-2026, EP2AES): his report to us that we never
                      // answered (nothing sent to him since, or only an earlier QSO's
                      // RR73 / 73) ends with his CQ, as an unanswered call does. The
                      // 5-minute rule below is for MSHV multi-answer stations we are in
                      // QSO with; EP2AES had dropped us and ignored a late R-report.
                      (t.status == RREPORT && t.b_time != time && (t.stx_c == NONE || t.stx_c >= SRR73)) ||
                      (t.status > SCQ && t.status < SRR73 && ((t.time > 300 && t.time - t.b_time > 300) || (t.time <= 300 && t.b_time - t.time < 86100)))) // an attempt to support CQ and any other message reception from MSHV multislot operation mode
                    {
                      old_status = t.status;
                      t.status = status;
                      if (priority > t.priority) t.priority = priority;
                      if (!param.isEmpty()) {
                        t.grid = param;
                        t.distance=Distance(_mylatlng,fromQth(param));
                      }
                      t.tyyp = tyyp;
                      t.continent = continent.trimmed();
                      t.mpx = mpx;
                      t.b_time = time;
                      t.s_rep = rep;
                      t.rx = freq;
                    }  
  //                max_r_time = time;
                  as_active = true;
                  break;
                }
              case RCALL:
                {
                  t.srx_p = t.srx_c;
                  t.srx_c = status;
                  old_status = t.status;
                  t.status = status;
                  t.priority = priority;
                  if (!param.isEmpty()) {
                    t.grid = param;
                    t.distance=Distance(_mylatlng,fromQth(param));
                  }
                  t.continent = continent.trimmed();
                  t.mpx = mpx; 
                  t.b_time = time;
                  t.c_time = time;   // JTDX-VU
                  t.s_rep = rep;
                  t.rx = freq;
  //                max_r_time = time;
                  as_active = true;
                  break;
                }
              case SCALL:
                {
                  t.stx_p = t.stx_c;
                  t.stx_c = status;
  //                if (t.status <= SCALL ) {
                    old_status = t.status;
                    t.status = status;
                    t.b_time = time;
                    t.tx = freq;
  //                }
                  break;
                            }
              case RREPORT:
                {
                  t.srx_p = t.srx_c;
                  t.srx_c = status;
                  if (t.status < FIN) {
                      t.s_rep = rep;
                      old_status = t.status;
                      if (t.status == SREPORT)
                        t.status = RRREPORT;
                      else
                        t.status = status;
                      if (priority > t.priority) t.priority = priority;
                      if (t.continent.isEmpty ()) t.continent = continent.trimmed();
                      if (t.mpx.isEmpty ()) t.mpx = mpx;
                      t.r_rep = param;
                      t.c_time = time;   // JTDX-VU
                      if (old_status < SCQ || t.stx_c == NONE) t.b_time = time;
                      t.rx = freq;
      //                max_r_time = time;
                      as_active = true;
                  }
                  break;
                }
              case SREPORT:
                {
                  t.stx_p = t.stx_c;
                  t.stx_c = status;
                  if (t.status <= SREPORT ) {
                    t.s_rep = param;
                    old_status = t.status;
                    t.status = status;
                    t.tx = freq;
                    if (old_status < SCQ || tyyp == "S") t.b_time = time;
                  }
                  break;
                }
              case RRREPORT:
                {
                  t.srx_p = t.srx_c;
                  t.srx_c = status;
                  if (t.status < FIN && t.stx_c >= SREPORT) {
                      old_status = t.status;
                      t.status = status;
                      if (priority > t.priority) t.priority = priority;
                      if (t.continent.isEmpty ()) t.continent = continent.trimmed();
                      if (t.mpx.isEmpty ()) t.mpx = mpx;
                      t.r_rep = param;
                      if (old_status < SCQ || t.stx_c == NONE) t.b_time = time;
                      t.rx = freq;
      //                max_r_time = time;
                      as_active = true;
                  }
                  break;
                }
              case SRREPORT:
                {
                  t.stx_p = t.stx_c;
                  t.stx_c = status;
                  if(t.status <= SRREPORT) {
                    t.s_rep = param;
                    old_status = t.status;
                    t.status = status;
                    t.tx = freq;
                    if (old_status < SCQ) t.b_time = time;
                  }
                  break;
                }
              case RRR:
                {
                  t.srx_p = t.srx_c;
                  t.srx_c = status;
                  if (!t.r_rep.isEmpty () && !t.s_rep.isEmpty () && t.status < FIN)
                    {
                      old_status = t.status;
                      t.status = status;
                      t.rx = freq;
                    }
  //                max_r_time = time;
                  break;
                }
              case SRR:
                {
                  t.stx_p = t.stx_c;
                  t.stx_c = status;
                  if (t.status <= SRR ) {
                    old_status = t.status;
                    t.status = status;
                    t.tx = freq;
                  }
                  break;
                }
              case RRR73:
                {
                  t.srx_p = t.srx_c;
                  t.srx_c = status;
                  if(!t.r_rep.isEmpty () && !t.s_rep.isEmpty () && t.status >= SREPORT)
                    {
                      if (t.status == SRR73 || (t.srx_p != RRR73 && t.status == FIN))
                        {
                          old_status = t.status;
                          t.status = FIN;
                          t.priority = 0;
                          t.wanted = 0;
                        }
                      else 
                        {
                          old_status = t.status;
                          t.status = status;
                        }
                      t.rx = freq;
                    }
  //                max_r_time = time;
                  break;
                }
              case SRR73:
                {
                  t.stx_p = t.stx_c;
                  t.stx_c = status;
                  if (t.status == RRR73 || t.status == R73 || t.status == FIN)
                    {
                      old_status = t.status;
                      t.status = FIN;
                      t.priority = 0;
                      t.wanted = 0;
                    }
                  else
                    {
                      old_status = t.status;
                      t.status = status;
                    }
                  t.tx = freq;
                  break;
                }
              case R73:
                {
                  t.srx_p = t.srx_c;
                  t.srx_c = status;
                  if(!t.r_rep.isEmpty () && !t.s_rep.isEmpty () && t.status >= SREPORT)
                    {
                      if (t.status == SRR73 || t.status == S73 || t.status == FIN)
                        {
                          old_status = t.status;
                          t.status = FIN;
                          t.priority = 0;
                          t.wanted = 0;
                        }
                      else
                        {
                          old_status = t.status;
                          t.status = status;
                        }
                      t.rx = freq;
                    }
  //                max_r_time = time;
                  break;
                }
              case S73:
                {
                  t.stx_p = t.stx_c;
                  t.stx_c = status;
                  if (t.status == RRR73 || t.status == R73 || t.status == FIN)
                    {
                      old_status = t.status;
                      t.status = FIN;
                      t.priority = 0;
                      t.wanted = 0;
                    }
                  else
                    {
                      old_status = t.status;
                      t.status = status;
                    }
                  t.tx = freq;
                  break;
                }
              default:
                {
                  old_status = t.status;
                  t.status = status;
                  break;
                }
            }
            _data.insert(Radio::base_callsign (callsign),t);
          }
          
        }
    }
      
}     
      

