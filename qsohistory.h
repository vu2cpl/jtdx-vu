/*
 * maintains QSO Histories and autoselect
 * Created by Arvo ES1JA 
 */

#ifndef __QSOHISTORY_H
#define __QSOHISTORY_H

#include <QList>
#include <QString>
#include <QStringList>
#include <QHash>
#include <QSet>
#include "Radio.hpp"
#include <QRegularExpression>
#include <QtMath>
#include "JTDXDateTime.h"
class QsoHistory
{
 public:
//                  0     1    2    3      4      5        6        7         8         9   10   11     12     13   14   15   16
	enum Status {NONE, RFIN, RCQ, SCQ, RCALL, SCALL, RREPORT, SREPORT, RRREPORT, SRREPORT, RRR, SRR, RRR73, SRR73, R73, S73, FIN};
	void init();
	void setQueue (QStringList const& calls);   // JTDX-VU
	void setIgnored (QStringList const& calls); // JTDX-VU: right-click > Ignore, never autoselected
	void setAnswerSpan (unsigned secs) {_ansSpan = secs;}   // JTDX-VU: see missed ()
	void message(QString const& callsign, Status status, int priority, QString const& param, QString const& tyyp, QString const& continent, QString const& mpx, unsigned time, QString const& rep, int freq,  QString const& mode, int wanted = -1);
	void rx(QString const& callsign, int freq);
	void time(unsigned time);
	unsigned lastTime () const {return max_r_time;}   // JTDX-VU: time of the latest decode period, s of day
	void owndata (QString const& mycontinent, QString const& myprefix, QString const& mygrid, bool strictdirCQ);
	Status status(QString const& callsign, QString &grid);
	Status autoseq(QString &callsign, QString &grid, QString &rep, int &rx, int &tx, unsigned &time, int &count, int &prio, QString &mode);
	Status log_data(QString const& callsign, unsigned &time, QString &rrep, QString &srep);
	int remove(QString const& callsign);		
	int blacklist(QString const& callsign);
	void calllist(QString const& callsign,int level, unsigned time);
	int reset_count(QString const& callsign,Status status = NONE);
	// JTDX-VU: Special Message - the best caller waiting (latest decode or the
	// missed-caller span), nothing from us yet, other than `except`; his report in rep
	QString nextCaller (QString const& except, QString &rep) const;
	JTDXDateTime * jtdxtime;
 private:
 	QRegularExpression _gridRe = QRegularExpression("^[A-R]{2,2}[0-9]{2,2}[A-R]{0,2}[0-9]{0,2}[A-R]{0,2}");

 	struct latlng {
 	  double lat;
 	  double lng;
 	};

 	struct QSO
 	{
	  QString	call,grid,r_rep,s_rep,tyyp,continent,mpx,mode;
	  Status	status,srx_c,srx_p,stx_c,stx_p;
	  unsigned	b_time,time;
	  int		distance,rx,tx,count,priority;
	  int		wanted = 0;	// JTDX-VU: 3 new DXCC, 2 new band, 1 new mode (our log)
	  unsigned	c_time = 0, h_time = 0;	// JTDX-VU: his last call to us / last message heard from him (missed ())
	   	
 	};

 	struct CALLED
 	{
	  int rep;
	  unsigned time;
 	};

	QHash<QString, QSO> _data;
	QHash<QString, int> _blackdata;
	QHash<QString, CALLED> _calldata;
	bool _working = false;
	bool as_active = false;
	bool _strictdirCQ = false;
	QSO _CQ;
	// JTDX-VU: queued calls (right-click > Queue), earliest first, rank above
	// everything; then wanted stations (new DXCC > band > mode); then JTDX's own
	QHash<QString, int> _queue;     // base call -> rank (higher = earlier)
	QSet<QString> _ignored;         // JTDX-VU: base calls AutoSeq never picks
	// JTDX-VU: a caller heard in the last _ansSpan s (Manoj: the two decodes
	// before the latest) whom we never sent anything: AutoSeq still answers him
	// when nobody called in the latest decode (callers who call once or twice
	// and stop were missed)
	unsigned _ansSpan = 0;
	bool missed (QSO const& q) const;
	int black (QString const& key) const {return _blackdata.value (key, 0) + (_ignored.contains (key) ? 1 : 0);}
	bool queued (QSO const& q) const {return _queue.contains (Radio::base_callsign (q.call));}
	// JTDX-VU: how far a caller's QSO with us is: 1 = he sent his report
	// (or later), 0 = he called. Equal scores: the further one first.
	static int stage (QSO const& q) {return q.status == RREPORT || q.status == RRREPORT || q.status == RRR || q.status == RRR73 ? 1 : 0;}
	int score (QSO const& q) const {
	  int r = _queue.value (Radio::base_callsign (q.call), 0);
	  if (r) return 100000 + 1000 * r;
	  return q.wanted > 0 ? 100 * q.wanted + q.priority : q.priority;}
	latlng _mylatlng;
	int a_init = 0;
	int b_init = 0;
	int dist = 0;
	unsigned max_r_time = 0, algo = 0;
	QString myprefix_="" ,mycontinent_="" ,mygrid_="" ,Rrep = "-60" ; 

        double rad_3 = M_PI/180.0; 
        double rad_0 = 20.0 * rad_3;
        double rad_1 = 10.0 * rad_3;
        double rad_2 = 2.0 * rad_3;
        double rad_4 = rad_3 / 12.0;
        double rad_5 = rad_3 / 24.0;
        double rad_6 = rad_3 / 120.0;
        double rad_7 = rad_3 / 240.0;
        double rad_8 = rad_3 / 2880.0;
        double rad_9 = rad_3 / 5760.0;
         
 	latlng fromQth(QString const& qth);
 	int Distance(latlng latlng1,latlng latlng2);
};

#endif


