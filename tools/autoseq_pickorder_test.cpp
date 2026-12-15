// JTDX-VU: AutoSeq's pick at equal score (queue, wanted, how new he is): a
// station that sent us his report comes before a new caller, then distance
// or SNR (EP2AES 15-12-2026: BD1ANI, farther, was picked and EP2AES dropped
// us). Build as tools/qsoseq_test.cpp says.
#include <QCoreApplication>
#include <cstdio>
#include "qsohistory.h"
static int fails=0;
static void check(bool ok,const char*w){std::printf("%s  %s\n",ok?"ok  ":"FAIL",w); if(!ok)++fails;}
struct H{QsoHistory h; H(){h.init();h.owndata("AS","VU","MK83",false);}
 void cq(unsigned t){h.time(t);h.message("VU2CPL",QsoHistory::SCQ,0,"MK83","","","",t,"",759,"FT8");}
 // a fresh caller with his grid, and a station sending us his report
 void call(const char*c,const char*g,int pr,const char*snr,unsigned t){h.time(t);h.message(c,QsoHistory::RCALL,pr,g,"","AS","BY",t,snr,2359,"FT8");}
 void rep(const char*c,int pr,const char*snr,unsigned t){h.time(t);h.message(c,QsoHistory::RREPORT,pr,"-01","","AS","EP",t,snr,1239,"FT8");}
 QString pick(unsigned algo){QString c,g,r;int rx=0,tx=0,cnt=0,pr=0;unsigned tm=algo;QString m;h.autoseq(c,g,r,rx,tx,tm,cnt,pr,m);return c;}};
int main(int a,char**v){QCoreApplication app{a,v};unsigned t=11400; unsigned const dist=128|64|32, snr=128|64;
 {H x;x.cq(t);x.call("BD1ANI","ON80",1,"-18",t+15);x.rep("EP2AES",1,"-13",t+15);
  check(x.pick(dist)=="EP2AES","max distance: his report beats a farther new caller (EP2AES)");}
 {H x;x.cq(t);x.rep("EP2AES",1,"-13",t+15);x.call("BD1ANI","ON80",1,"-18",t+15);
  check(x.pick(dist)=="EP2AES","same, other order");}
 {H x;x.cq(t);x.call("BD1ANI","ON80",1,"+05",t+15);x.rep("EP2AES",1,"-13",t+15);
  check(x.pick(snr)=="EP2AES","best SNR: his report beats a stronger new caller");}
 {H x;x.cq(t);x.call("BD1ANI","ON80",22,"-18",t+15);x.rep("EP2AES",1,"-13",t+15);
  check(x.pick(dist)=="BD1ANI","a new DXCC caller still beats a worked-before report");}
 {H x;x.cq(t);x.call("BD1ANI","ON80",1,"-18",t+15);x.call("JA1XYZ","PM95",1,"-20",t+15);
  check(x.pick(dist)=="JA1XYZ","two new callers: the farther one (distance unchanged)");}
 {H x;x.cq(t);x.rep("EP2AES",1,"-13",t+15);x.rep("UN8DSW",1,"-05",t+15);
  check(x.pick(snr)=="UN8DSW","two reports, best SNR: the stronger one (SNR unchanged)");}
 return fails?1:0;}
