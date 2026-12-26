#include <windows.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>
#include "main.h"
#include "natives.h"
#include "RunnerApi.h"
#include "model.h"
#include "MenuVisibility.h"
#include "rules.h"
#include "fleet.h"
#include "rivals.h"
#include "wallet.h"
using namespace ENTITY;
using namespace PED;
using namespace VEHICLE;
using namespace distribution;
using V=Vector3;
#include "regions.h"
Border border;
static_assert(std::size(zones)==areas);
Fleet fleet;
int district(V p){
 int id=0;float best=1e30f;
 for(int j=0;j<int(std::size(zones));++j){
    float x=p.x-zones[j].x,y=p.y-zones[j].y,d=x*x+y*y;
    if(d<best){best=d;id=j;}
 }
 return id;
}
bool exists(Entity e){return e.valid()&&DOES_ENTITY_EXIST(e);}
bool live(Entity e){return exists(e)&&!IS_ENTITY_DEAD(e);}
V pos(Entity e){return GET_ENTITY_COORDS(e,FALSE);}
float distance3(V a,V b){return std::hypot(a.x-b.x,a.y-b.y,a.z-b.z);}
uint64_t model(Entity e){return vh::invoke<uint64_t>(0x6DEF2C9A2589560Cull,e);}
volatile LONG key;
#include "settings.h"
Settings options;
Service run;
Market markets[areas];
int mustLeave=-1;
bool flooded(int id){return options.relocation&&options.saturation&&(id==mustLeave||markets[id].pressure>=10);}
Vehicle rv;
struct Unit {Vehicle car{};Ped crew[2]{};Time arrival{};bool attacking{};};
Unit teams[maxTeams];
static_assert(std::size(rosters)==areas);
Rotation rotation[areas];
int pendingTeams,origin,nextTeam;
Time dispatched;
bool rival(Ped e){
 for(auto& unit:teams)for(auto member:unit.crew)if(e==member)return true;
 return false;
}
Ped buyer;
int offer=0;
struct Recent {Ped ped;Time start,duration;};
Recent recent[32]{};
unsigned cursor;
Time approached,scanned;
V stop;
bool blocked;
char statusLine[160]{};
#include "roof.h"
#include "pager.h"
Restart restart;
bool handing=false,rerouted=false;
Time handAt,progressAt;
float closest;

V departure;
float side=1;

V sill(float sign){return GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(rv,{sign*2.05f,-.55f,0});}
float nearer(V at){return distance3(at,sill(-1))<distance3(at,sill(1))?-1.f:1.f;}
struct Leaving {
 Ped ped{};
 bool lit{},retry{};
 V start{};
 Time since{};
 float flank{};
 void release(){
    if(exists(ped)){
       if(live(ped)&&!IS_PED_A_PLAYER(ped)&&!IS_ENTITY_A_MISSION_ENTITY(ped)){
          SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(ped,FALSE);
          if(lit&&!IS_PED_FLEEING(ped)&&!IS_PED_IN_COMBAT(ped,PLAYER::PLAYER_PED_ID())&&
             IS_PED_USING_ANY_SCENARIO(ped,FALSE))TASK::CLEAR_PED_TASKS(ped,FALSE,FALSE);
       }

    }
    *this={};
 }
 void walk(){
    V goal=GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(rv,{flank*(retry?7.f:9.f),retry?-7.f:5.f,0});
    alignas(16) V safe{};
    if(PATHFIND::GET_SAFE_COORD_FOR_PED(goal,TRUE,Any(&safe),0)&&distance3(goal,safe)<4&&
       distance3(start,safe)>5&&nearer(safe)==flank)goal=safe;
    TASK::TASK_GO_TO_COORD_ANY_MEANS(ped,goal,1.5f,{},FALSE,0,0.f);
 }
 void update(Time t,Ped player){
    if(!ped.valid())return;
    if(!live(ped)||IS_PED_A_PLAYER(ped)||IS_ENTITY_A_MISSION_ENTITY(ped)||
       IS_PED_FLEEING(ped)||IS_PED_IN_COMBAT(ped,player)||IS_PED_IN_ANY_VEHICLE(ped,0,0,0)){
       release();return;
    }
    Time age=t-since;
    if(lit){if(age>=10500)release();return;}
    auto at=pos(ped);
    if(distance3(start,at)>=5&&distance3(pos(rv),at)>=6){
       TASK::CLEAR_PED_TASKS(ped,TRUE,FALSE);
       // Stand Smoke (Female, Male), Kerosene animations_data.inc
       TASK::TASK_START_SCENARIO_IN_PLACE_HASH(ped,0x53C5566Fu,10000,TRUE,0,-1.f,FALSE);
       since=t;lit=true;
       logLine("MethDistribution: away from RV, standing smoke requested");
    }else if(age>=15000)release();
    else if(age>=5500&&!retry&&distance3(start,at)<2){retry=true;walk();}
 }
} leaving[6];
void sendOff(){
 if(!live(buyer))return;
 for(auto& slot:leaving)if(!slot.ped.valid()){
    slot={buyer,false,false,pos(buyer),Time(MISC::GET_GAME_TIMER()),side};
    recent[cursor++%32]={buyer,slot.since,90000};
    TASK::CLEAR_PED_TASKS(buyer,FALSE,FALSE);
    slot.walk();
    buyer={};handing=rerouted=false;
    return;
 }
}
void dismiss(){
 if(!buyer.valid())return;
 recent[cursor++%32]={buyer,Time(MISC::GET_GAME_TIMER()),15000};
 if(live(buyer)&&!IS_PED_A_PLAYER(buyer)){
    if(!IS_ENTITY_A_MISSION_ENTITY(buyer)){
       SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(buyer,FALSE);
       if(!IS_PED_FLEEING(buyer)&&!IS_PED_IN_ANY_VEHICLE(buyer,0,0,0)&&!IS_PED_IN_COMBAT(buyer,PLAYER::PLAYER_PED_ID())){
          TASK::CLEAR_PED_TASKS(buyer,FALSE,FALSE);
          if(handing){
             TASK::TASK_GO_TO_COORD_ANY_MEANS(buyer,departure,1.5f,{},FALSE,0,0.f);
             SET_PED_KEEP_TASK(buyer,TRUE);
          }
       }
    }
 }

 buyer={};handing=rerouted=false;
 scanned=MISC::GET_GAME_TIMER();
}
void releaseUnit(Unit& unit){
 auto& car=unit.car;
 auto& crew=unit.crew;
 for(auto &e:crew){
    if(exists(e)){alignas(16) Ped ref=e; SET_PED_AS_NO_LONGER_NEEDED(Any(&ref));}
    e={};
 }
 if(exists(car)){alignas(16) Vehicle ref=car;SET_VEHICLE_AS_NO_LONGER_NEEDED(Any(&ref));}
 unit={};
}
void releaseCrew(){
 for(auto& unit:teams)releaseUnit(unit);
 pendingTeams=0;pager::announced=false;
}
void cleanup(){pager::reset();dismiss();for(auto& slot:leaving)slot.release();releaseCrew();rv={};}
void dispatch(Ped player,int index){
 auto& unit=teams[index];
 auto& crew=unit.crew;
 auto& car=unit.car;
 auto& z=zones[origin];
 const auto& roster=rosters[origin];
 alignas(16) V node{};
 alignas(16) float heading[4]{};
 constexpr V probes[]={{0,-55,0},{0,55,0},{60,0,0},{-60,0,0},{0,-90,0}};
 bool found=false;
 for(int j=0;j<5&&!found;++j){
    V probe=GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(rv,probes[(index+j)%5]);
    if(!PATHFIND::GET_CLOSEST_VEHICLE_NODE_WITH_HEADING(probe,Any(&node),Any(heading),1,3.f,0)
       ||distance3(node,pos(rv))<25)continue;
    found=true;
    for(auto& other:teams)if(live(other.car)&&distance3(node,pos(other.car))<10)found=false;
 }
 if(!found){logLine("MethDistribution: no available rival road position");return;}
 uint64_t keyCar=0;
 for(int attempt=0;attempt<3;++attempt){
    const char* ride=fleet.pick(run,origin);
    keyCar=modelKey(ride);
    if(spawnVehicle(keyCar,node,heading[0],&car)&&live(car)){
       logLine((std::string("MethDistribution: rival vehicle ")+ride+" in "+z.name).c_str());
       break;
    }
    releaseUnit(unit);
 }
 if(!live(car)||!live(player)||!live(rv)){releaseUnit(unit);return;}
 unsigned previous=roster.count;
 for(int j=0;j<2;j++){
    auto& bag=rotation[origin];
    unsigned pick=bag.take(run,roster.count);
    if(pick==previous)pick=bag.take(run,roster.count);
    previous=pick;
    const char* name=roster.names[pick];
    V at=node;at.x+=j?3.f:-3.f;
    if(!spawnPed(modelKey(name),at,heading[0],&crew[j])||!live(crew[j]))break;
    giveWeapon(crew[j],0x63701876);
    if(!live(car)||!live(crew[j]))break;
    SET_PED_INTO_VEHICLE(crew[j],car,j-1);
 }
 if(!live(crew[0])||!live(player)||!live(car)||GET_PED_IN_VEHICLE_SEAT(car,-1)!=crew[0]){releaseUnit(unit);return;}
 TASK::TASK_VEHICLE_DRIVE_TO_COORD(crew[0],car,pos(player),18.f,0,Hash(keyCar),786603,7.f,0.f);
 unit.arrival=Time(MISC::GET_GAME_TIMER());
 if(!pager::announced)pager::alert(pager::Rivals,unit.arrival);
 pager::announced=true;
 logLine((std::string("MethDistribution: dispatched ")+roster.gang+" crew").c_str());
}
bool busy(){
 if(pendingTeams)return true;
 for(auto& unit:teams)if(unit.car.valid())return true;
 return false;
}
void pursuit(Ped player,Time now){
 for(auto& unit:teams){
    auto& car=unit.car;
    if(!car.valid())continue;
    if(!live(car)||now-unit.arrival>90000||distance3(pos(player),pos(car))>220||
       (!live(unit.crew[0])&&!live(unit.crew[1]))){releaseUnit(unit);continue;}
    if(!unit.attacking&&(distance3(pos(player),pos(car))<16||now-unit.arrival>16000)){
       for(auto e:unit.crew)if(live(e)){
          SET_PED_COMBAT_ATTRIBUTES(e,5,TRUE);
          SET_PED_KEEP_TASK(e,TRUE);
          TASK::TASK_COMBAT_PED(e,player,0,16,0,0);
       }
       unit.attacking=true;
    }
 }
 if(origin!=run.region)pendingTeams=0;
 if(!busy())pager::announced=false;
}
void sendNext(Ped player){
 if(!pendingTeams)return;
 --pendingTeams;
 dispatch(player,nextTeam++);
 dispatched=Time(MISC::GET_GAME_TIMER());
 if(!busy()&&!pager::announced){
    run.ambushed=false;
    run.enteredAt=dispatched;
    run.gangDelay=10000;
    logLine("MethDistribution: dispatch failed, next gang check in 10 seconds");
 }
}
bool officer(Ped e){
 constexpr Hash cop=0xA49E591Cu;
 static const bool current=nativeExists(0x9D26A0FB82422FB7ull);
 static const bool original=nativeExists(0xE84E1C71BD022F0Full);
 return (current&&GET_PED_RELATIONSHIP_GROUP_HASH(e)==cop)||
        (original&&GET_PED_RELATIONSHIP_GROUP_DEFAULT_HASH(e)==cop);
}
// Use the nearby-ped native when a runner lacks the world pool service.
static int nearbyPool(Ped player, Entity* out, int cap){
 int n=worldGetAll(VH_WORLD_PEDS,out,cap);
 if(n>=0)return std::min(n,cap);
 if(!nativeExists(0x8173B594DC070A03ull)||cap<=0)return 0;
 alignas(16) Any result[8]{};
 GET_PED_NEARBY_PEDS(player,Any(result),-1);
 uint64_t base=result[0],count=0;
 if(!base||base>UINT64_MAX-40||!wallet::peek(base+16,&count,8)||!count||count>512)return 0;
 int size=std::min(cap,int(count));
 return wallet::peek(base+40,out,size*sizeof(Entity))?size:0;
}
bool policeNear(Ped player,V center,Time now){
 static Time checked;
 if(run.cooking&&now-checked<200)return false;
 checked=now;
 static Entity peds[2048];
 int n=std::min(2048,nearbyPool(player,peds,2048));
 for(int j=0;j<n;++j){
    auto e=peds[j];
    if(e!=player&&exists(e)&&distance3(pos(e),center)<=20.f&&!IS_ENTITY_DEAD(e)&&officer(e))return true;
 }
 return false;
}
bool eligible(Ped e,Ped player){
 return live(e)&&e!=player&&!rival(e)&&!officer(e)&&!IS_PED_A_PLAYER(e)&&IS_PED_HUMAN(e)
    &&!IS_ENTITY_A_MISSION_ENTITY(e)&&!IS_PED_IN_ANY_VEHICLE(e,0,0,0)
    &&!IS_PED_FLEEING(e)&&!IS_PED_IN_COMBAT(e,player)&&!IS_PED_RAGDOLL(e)
    &&!IS_PED_IN_MELEE_COMBAT(e)&&!(nativeExists(0xF5C1568E3496F097ull)&&WEAPON::IS_PED_ARMED(e,7));
}
bool customer(Ped player,Time now,int base){
 V window=sill(side);
 if(buyer.valid()){
    auto fail=[&](){logLine("MethDistribution: approach cancelled");dismiss();return false;};
    if(!eligible(buyer,player))return fail();
    V at=pos(buyer);
    if(!handing){
       float flank=nearer(at);
       if(distance3(at,sill(flank))<2.2f){side=flank;window=sill(side);}
    }
    float d=std::hypot(at.x-window.x,at.y-window.y);
    if(handing){
       if(d>2.4f||fabsf(at.z-window.z)>2.f)return fail();
       Time age=now-handAt;
       if(age>=500&&age<1500&&nativeExists(0x903113263CD8863Eull)){
          // Ease the right hand toward the sill, hold briefly and withdraw.
          float t=std::min({1.f,(age-500)/350.f,(1500-age)/300.f});
          float reach=t*t*(3-2*t);
          SET_IK_TARGET(buyer,4,rv,-1,{side*(1.77f-.63f*reach),-.55f,.35f+.65f*reach},0,120,220);
       }
       return age>=1550;
    }
    if(d<1.85f&&fabsf(at.z-window.z)<2.f){
       handing=true;handAt=now;
       TASK::TASK_TURN_PED_TO_FACE_ENTITY(buyer,rv,2100,0,0,0);
       if(nativeExists(0xEC4B37BE93C4B292ull))SET_PED_CAN_ARM_IK(buyer,TRUE);
       logLine("MethDistribution: window handoff");
       return false;
    }
    if(d<closest-.45f){closest=d;progressAt=now;}
    if(now-approached>23000)return fail();
    if(now-progressAt>3400){
       if(rerouted)return fail();
       rerouted=true;progressAt=now;
       side=nearer(at);
       TASK::TASK_GO_TO_COORD_ANY_MEANS(buyer,sill(side),1.65f,{},FALSE,0,0.f);
    }
    return false;
 }
 if(now-scanned<1200)return false;
 scanned=now;
 static Entity pool[2048];
 int count=std::min(2048,nearbyPool(player,pool,2048));
 const V center=pos(rv);
 float best=customerRadius+1.f;
 for(int j=0;j<count;++j){
    auto e=pool[j];
    if(!exists(e))continue;
    V at=pos(e);
    float d=distance3(at,center);
    if(d>=best||!withinReach(d,at.z-center.z)||!eligible(e,player))continue;
    bool skip=false;
    for(const auto& entry:recent)
       if(entry.ped==e && now-entry.start<entry.duration){skip=true;break;}
    for(const auto& slot:leaving)if(slot.ped==e)skip=true;
    if(!skip){best=d;buyer=e;}
 }
 if(!buyer.valid())return false;
 offer=run.quote(base);
 departure=pos(buyer);
 side=nearer(departure);
 window=sill(side);
 closest=distance3(departure,window);
 if(closest<5)departure=GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(rv,{side*5,9,0});
 approached=progressAt=MISC::GET_GAME_TIMER();
 SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(buyer,TRUE);
 TASK::TASK_GO_TO_COORD_ANY_MEANS(buyer,window,1.6f,{},FALSE,0,0.f);
 logLine("MethDistribution: passerby approaching");
 return false;
}
#include "fuel.h"
#include "gauge.h"
#include "hud.h"
void script(){
 options.read(modFile(L"MethDistribution.ini"));
 run.seed=DWORD(GetTickCount64())^GetCurrentProcessId();
 char configLine[150];
 sprintf_s(configLine,"MethDistribution: MarketSaturation=%d PoliceProximity=%d PagerSounds=%d Relocation=%d PoliceStarScaling=%d",options.saturation,options.proximity,options.sounds,options.relocation,options.starScaling);
 logLine(configLine);
 HudVisibility hud;
 Time messageAt=0;
 bool message=false;
 for(;;){
    WAIT(0);
    bool toggle=InterlockedExchange(&key,0)!=0;

    if(!hud.gameplay()){InterlockedExchange(&fuel::fuelKey,0);overlay::visible=false;continue;}
    Ped p=PLAYER::PLAYER_PED_ID();
    Vehicle v=live(p)&&IS_PED_IN_ANY_VEHICLE(p,0,0,0)?GET_VEHICLE_PED_IS_USING(p,FALSE):Vehicle{};
    bool driving=live(v)&&GET_PED_IN_VEHICLE_SEAT(v,-1)==p&&model(v)==journey;
    if(!driving||(run.active&&v!=rv)){
       if(run.active){overlay::endSession();cleanup();run.tick({});}
       fuel::hide();overlay::visible=false;message=false;continue;
    }
    fuel::tank.update(v);
    overlay::visible=true;
    if(!run.active&&(!toggle||restart.seconds(Time(MISC::GET_GAME_TIMER()))))continue;
    rv=v;
    Time now=MISC::GET_GAME_TIMER();
    for(auto& slot:leaving)slot.update(now,p);
    V here=pos(rv);
    int id=district(here);
    auto &z=zones[id];
    bool parked=GET_ENTITY_SPEED(rv)<.25f;
    float moved=run.relocate?distance3(here,stop):0;
    if(id!=mustLeave)mustLeave=-1;
    auto& local=markets[id];
    if(options.saturation)local.recover(now);
    bool depleted=flooded(id);
    bool ready=!depleted&&id==run.region&&run.active&&!toggle&&parked&&run.stock&&!run.relocate&&run.stationary&&now-run.stoppedAt>=settle;
    if(!ready)dismiss();
    bool paid=false;
    if(ready&&!blocked&&customer(p,now,local.price(z.price))){
       int credited=0;
       auto result=wallet::cash(offer,[](){return true;},[](){},credited);
       paid=result==wallet::Result::Ok&&credited>0;
       blocked=result==wallet::Result::Unconfirmed||result==wallet::Result::Faulted;
       
       logLine((std::string("MethDistribution: payment ")+wallet::text(result)).c_str());
       if(paid){overlay::earnings+=credited;}
       if(paid)sprintf_s(statusLine,"Sale complete   +$%d",credited);
       else {
          const char* reason="Payment unavailable.";
          switch(result){
             case wallet::Result::AtLimit: reason="Wallet full. The limit is $20,000.";break;
             case wallet::Result::Unsupported: reason="Payments unavailable on this build.";break;
             case wallet::Result::Refused: reason="Payment declined.";break;
             case wallet::Result::NotReady: reason="Inventory unavailable. Try again.";break;
             case wallet::Result::NoCashItem: reason="Your wallet is empty.";break;
             case wallet::Result::NoOwnWallet: reason="This character has no wallet.";break;
             default: break;
          }
          strcpy_s(statusLine,reason);
       }
       if(paid)sendOff();
       dismiss();scanned=messageAt=Time(MISC::GET_GAME_TIMER());now=scanned;message=true;
    }
    bool nearCop=options.proximity&&!toggle&&!depleted&&parked&&!run.stock&&!run.relocate&&run.stationary&&
       now-run.stoppedAt>=settle&&(!run.cooking||!run.warned)&&policeNear(p,here,now);
    auto e=run.tick({now,id,true,parked,toggle,paid,offer,moved,nearCop,depleted,options.relocation,buyer.valid()||busy()});
    char trace[180]{};
    if(e.cookStarted){
       sprintf_s(trace,"MethDistribution: cook police delay %u ms (0 = no random alert)",run.alarmAt);
       logLine(trace);
    }
    if(e.cash){
       sprintf_s(trace,"MethDistribution: %s sale %d, police roll %d (under 20 triggers, -1 cooldown)",z.name,run.sales,e.saleRoll);
       logLine(trace);
    }
    if(e.gangArmed||e.gangRoll>=0){
       sprintf_s(trace,"MethDistribution: %s gang check %d (-1 armed, under 30 triggers), delay %u ms",z.name,e.gangRoll,run.gangDelay);
       logLine(trace);
    }
    static Time verifyAt;
    static bool verifyHeat=false;
    if(verifyHeat&&now-verifyAt>=1500){
       sprintf_s(trace,"MethDistribution: wanted level after alert %d",PLAYER::GET_PLAYER_WANTED_LEVEL(p));
       logLine(trace);verifyHeat=false;
    }
    if(options.saturation&&e.cash){
       local.sold(now);
       if(options.relocation&&local.pressure==10)mustLeave=id;
    }
    if(run.relocate||flooded(id))border=nearestBorder(id,here.x,here.y);
    overlay::now=now;
    overlay::moved=moved;
    if(toggle&&run.active){overlay::summary=false;overlay::began=now;overlay::starting=true;overlay::earnings=0;}
    if(e.police&&run.relocate)overlay::moved=0;
    if(!run.active){overlay::endSession();cleanup();message=false;continue;}

    if(e.police){
       int stars=std::min(policeTarget(run.sales,options.starScaling),PLAYER::GET_MAX_WANTED_LEVEL());
       sprintf_s(trace,"MethDistribution: police source=%s before=%d target=%d cap=%d",nearCop?"officer":e.cash?"sale":"cook",PLAYER::GET_PLAYER_WANTED_LEVEL(p),stars,PLAYER::GET_MAX_WANTED_LEVEL());
       logLine(trace);
       if(stars>0)PLAYER::VI_RAISE_PLAYER_WANTED_LEVEL(p,stars);
       verifyAt=now;verifyHeat=true;
       pager::alert(run.relocate?pager::Move:nearCop?pager::Spotted:pager::Heat,now);
       if(run.relocate)stop=here;
       strcpy_s(statusLine,"Police alerted!");message=true;messageAt=now;
    }
    if(options.saturation&&e.cash&&(local.pressure==1||local.pressure==5||(options.relocation&&local.pressure==10)))
       pager::marketAlert(id,local.price(z.price),local.pressure==10,now);
    if(flooded(id)&&run.relocate)sprintf_s(statusLine,"Change regions. Police distance left: %.0f m",ceilf(150.f-moved));
    else if(flooded(id))strcpy_s(statusLine,id==mustLeave?"Market flooded. Cross the border.":"No demand. Try another region.");
    else if(run.relocate)sprintf_s(statusLine,"Police alerted! Move another %.0f m",150.f-moved);
    else if(blocked)strcpy_s(statusLine,"Payment uncertain. Sales suspended.");
    else if(!message||now-messageAt>2600){
       message=false;
       if(run.cooking)strcpy_s(statusLine,run.warned?"Police alerted. Stay parked to finish.":"Stay parked to finish the batch.");
       else if(!parked||!run.stationary||now-run.stoppedAt<settle)
          strcpy_s(statusLine,run.stock?"Park near pedestrians to sell":"Stay parked to start cooking");
       else if(buyer.valid())strcpy_s(statusLine,handing?"Receiving cash...":"Customer approaching");
       else sprintf_s(statusLine,"Waiting for pedestrians within %d m",customerRadius);
    }
    pursuit(p,now);
    if(e.rivals){
       {
          origin=run.region;nextTeam=0;
          pendingTeams=intensity(run.sales);
          sendNext(p);
       }
    }else if(pendingTeams&&now-dispatched>=3500)sendNext(p);
 }
}
void onKey(DWORD k,WORD,BYTE,BOOL,BOOL,BOOL was,BOOL up){
 if(!was&&!up&&k=='R')InterlockedCompareExchange(&fuel::fuelKey,2,1);
 if(!was&&!up&&k=='M')InterlockedExchange(&key,1);
}
BOOL WINAPI DllMain(HMODULE m,DWORD reason,LPVOID){
 if(reason==DLL_PROCESS_ATTACH){
    DisableThreadLibraryCalls(m);
    keyboardHandlerRegister(onKey);
    unloadHandlerRegister(m,[](){cleanup();roof::shutdown();});
    scriptRegister(m, [](){
        // Some hosts start fibers before the native table is populated.
        // Bound the delay for hosts without this particular timer hash.
        for (int tries=0; tries<120 && !nativeExists(0x582C0998B0981713ull); ++tries)
            scriptWait(0);
        logLine("MethDistribution: runner preview entering script");
        script();
    });
    scriptRegister(m, [](){
        // Some hosts start fibers before the native table is populated.
        // Bound the delay for hosts without this particular timer hash.
        for (int tries=0; tries<120 && !nativeExists(0x582C0998B0981713ull); ++tries)
            scriptWait(0);
        logLine("MethDistribution: runner preview entering draw");
        draw();
    });
 }
 if(reason==DLL_PROCESS_DETACH){scriptUnregister(m);keyboardHandlerUnregister(onKey);}
 return TRUE;
}






















