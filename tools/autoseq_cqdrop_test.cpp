// JTDX-VU: a station's report to us that we never answered ends with his CQ
// (EP2AES 15-12-2026: answered 2 min late with R-04, ignored). A QSO we did
// take part in keeps stock JTDX's 5-minute rule for MSHV multi-answer
// stations. Build as tools/qsoseq_test.cpp says.
#include <QCoreApplication>
#include <cstdio>
#include "qsohistory.h"
static int fails=0;
static void check(bool ok,const char*w){std::printf("%s  %s\n",ok?"ok  ":"FAIL",w); if(!ok)++fails;}
struct H{QsoHistory h; H(){h.init();h.owndata("AS","VU","MK83",false);}
 void cq(unsigned t){h.time(t);h.message("VU2CPL",QsoHistory::SCQ,0,"MK83","","","",t,"",759,"FT8");}
 void rep(const char*c,unsigned t){h.time(t);h.message(c,QsoHistory::RREPORT,0,"-01","","AS","EP",t,"-13",1239,"FT8");}
 void hiscq(const char*c,unsigned t){h.time(t);h.message(c,QsoHistory::RCQ,0,"LM55","","AS","EP",t,"-10",2015,"FT8");}
 void we(const char*c,QsoHistory::Status s,const char*p,unsigned t){h.message(c,s,0,p,"","","",t,"",759,"FT8");}
 QsoHistory::Status st(const char*c){QString g; return h.status(c,g);}};
int main(int a,char**v){QCoreApplication app{a,v};unsigned t=11400;
 {H x;x.cq(t);x.rep("EP2AES",t+15);x.rep("EP2AES",t+45);x.hiscq("EP2AES",t+75);
  check(x.st("EP2AES")==QsoHistory::RCQ,"unanswered report, then his CQ: QSO over (RCQ)");}
 {H x;x.cq(t);x.rep("EP2AES",t+15);x.hiscq("EP2AES",t+15+15);   // same decode period pair, later message
  check(x.st("EP2AES")==QsoHistory::RCQ,"unanswered report, CQ next period: QSO over");}
 {H x;x.we("EP2AES",QsoHistory::SRR73,"",t-3000);x.cq(t);x.rep("EP2AES",t+15);x.hiscq("EP2AES",t+75);
  check(x.st("EP2AES")==QsoHistory::RCQ,"worked before (old RR73), unanswered report, his CQ: QSO over");}
 {H x;x.cq(t);x.we("EP2AES",QsoHistory::SCALL,"MK83",t+30);x.rep("EP2AES",t+45);x.hiscq("EP2AES",t+105);
  check(x.st("EP2AES")==QsoHistory::RREPORT,"we called him, his report, his CQ < 5 min: kept (multi-answer rule)");}
 {H x;x.cq(t);x.rep("EP2AES",t+15);x.we("EP2AES",QsoHistory::SRREPORT,"R-04",t+30);x.hiscq("EP2AES",t+75);
  check(x.st("EP2AES")==QsoHistory::SRREPORT,"we answered with R-report, his CQ < 5 min: kept (multi-answer rule)");}
 return fails?1:0;}
