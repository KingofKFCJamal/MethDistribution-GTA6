#pragma once
#include "rules.h"
namespace distribution {
// Each row matches the corresponding zone in plugin.cpp.
constexpr const char* rides[][6]={
 {"cypher","drafter","paragon","jugular","reblagts","toros"}, // Beach
 {"buffalo","sultan","schafter3","tailgater2","vstr","baller8"}, // City
 {"emperor","primo","tulip","impaler5","buccaneer","cavalcade3"}, // South
 {"bison","rancher","mesa","bobcatxl","kamacho","caracara4x4"}, // Keys
 {"allander","dominator","phoenix","gauntlet4","granger","yosemite"}, // West
 {"sandking_4dr","contender","riata","rebel","bison1800","walton"}, // North
 {"stanier","intruder","dubsta","landstalker2","dorado","granger3600lx"} // County
};
constexpr unsigned areas=sizeof(rides)/sizeof(rides[0]);
constexpr unsigned perArea=sizeof(rides[0])/sizeof(rides[0][0]);
constexpr unsigned fleetSize=areas*perArea;
struct Fleet {
 unsigned last=fleetSize;
 const char* pick(Service& s,unsigned area){
    bool local=s.roll(3)!=0;
    unsigned base=local?area*perArea:0;
    unsigned count=local?perArea:fleetSize;
    bool skip=last>=base&&last<base+count;
    unsigned next=base+s.roll(count-unsigned(skip));
    if(skip&&next>=last)++next;
    last=next;
    return rides[next/perArea][next%perArea];
 }
};
}
