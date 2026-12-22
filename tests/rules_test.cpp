#include "../rules.h"
#include "../fleet.h"
#include "../rivals.h"
#include <string>
#include "../settings.h"
#include "../fuel_rules.h"
#include "../regions.h"
#define CHECK(x) if(!(x))return __LINE__
using namespace distribution;
int main(){
 CHECK(fuel::refuelAllowed(0,10)&&!fuel::refuelAllowed(.5f,5));
 CHECK(!fuel::refuelAllowed(0,10.01f)&&!fuel::refuelAllowed(0,-1));
 CHECK(fuel::refuelGap(32,4)==4&&fuel::refuelGap(8,-1)==8);
 CHECK(fuel::fuelFraction(80,40)==.5f&&fuel::fuelFraction(0,0)<0);
 CHECK(fuel::tankFull(100,99.5f)&&!fuel::tankFull(100,99));
 for(auto key:fuel::pumpModels){CHECK(fuel::fuelPump(key));}
 for(int i=0;i<int(std::size(zones));++i){
    auto a=zones[i];auto edge=nearestBorder(i,a.x,a.y);
    CHECK(edge.region>=0&&edge.region!=i&&edge.meters>0);
    auto b=zones[edge.region];
    double x=(a.x+b.x)*.5,y=(a.y+b.y)*.5;
    CHECK(nearestBorder(i,x,y).meters<.001);
    CHECK(nearestBorder(edge.region,x,y).meters<.001);
 }
 auto city=nearestBorder(1,250,75);
 CHECK(city.region==0&&std::abs(city.meters-std::hypot(450.,75.))<.001);
 wchar_t dir[MAX_PATH]{},file[MAX_PATH]{};
 CHECK(GetCurrentDirectoryW(MAX_PATH,dir)&&GetTempFileNameW(dir,L"MDT",0,file));
 Settings settings;
 settings.read(file);
 CHECK(settings.saturation&&settings.proximity&&settings.sounds&&settings.relocation&&settings.starScaling);
 for(int mask=0;mask<32;++mask){
    CHECK(WritePrivateProfileStringW(L"MethDistribution",L"MarketSaturation",mask&1?L"1":L"0",file));
    CHECK(WritePrivateProfileStringW(L"MethDistribution",L"PoliceProximity",mask&2?L"1":L"0",file));
    CHECK(WritePrivateProfileStringW(L"MethDistribution",L"PagerSounds",mask&4?L"1":L"0",file));
    CHECK(WritePrivateProfileStringW(L"MethDistribution",L"Relocation",mask&8?L"1":L"0",file));
    CHECK(WritePrivateProfileStringW(L"MethDistribution",L"PoliceStarScaling",mask&16?L"1":L"0",file));
    settings.read(file);
    CHECK(settings.starScaling==bool(mask&16));
    CHECK(settings.saturation==bool(mask&1)&&settings.proximity==bool(mask&2)&&settings.sounds==bool(mask&4)&&settings.relocation==bool(mask&8));
 }
 CHECK(DeleteFileW(file));
 Service freeSale;
 Input freeInput{0,0,true,true,true,false,24,0,false,true,false};
 freeSale.stock=10;
 freeSale.tick(freeInput);freeInput.toggle=false;freeInput.buyerAtWindow=true;
 bool alerted=false;
 for(int n=1;n<=100;n++){
    freeSale.stock=10;freeInput.now+=61000;
    auto saleEvent=freeSale.tick(freeInput);
    CHECK(saleEvent.cash==24&&!freeSale.relocate);
    alerted|=saleEvent.police;
 }
 CHECK(alerted);
 Market a,b;
 for(int n=1;n<=10;++n){
    a.sold(1000*n);
    CHECK(a.price(300)==300-24*n && b.price(300)==300);
 }
 a.recover(69999);CHECK(a.pressure==10);
 a.recover(70000);CHECK(a.pressure==9);
 a.recover(610000);CHECK(a.price(300)==300);
 Service cops;
 Input cookTest{0,1,true,true,true,false,0,0};
 cops.tick(cookTest);cookTest.toggle=false;
 cops.alerted=true;cops.lastPolice=2000;
 cookTest.officer=true;cookTest.now=2999;CHECK(!cops.tick(cookTest).police);
 cookTest.now=3000;CHECK(cops.tick(cookTest).police);
 cookTest.now=3200;CHECK(!cops.tick(cookTest).police);
 Service idle;idle.stock=10;
 Input waiting{0,0,true,true,true,false,27,0};
 idle.tick(waiting);waiting.toggle=false;
 waiting.now=900000;CHECK(!idle.tick(waiting).rivals&&!idle.gangStarted);
 waiting.buyerAtWindow=true;waiting.depleted=true;CHECK(!idle.tick(waiting).cash);
 waiting.depleted=false;idle.tick(waiting);waiting.now+=3000;
 CHECK(idle.tick(waiting).cash==27 && idle.gangStarted && idle.enteredAt==waiting.now);
 auto start=idle.enteredAt,delay=idle.gangDelay;
 waiting.forceMove=false;waiting.region=1;waiting.buyerAtWindow=false;waiting.now+=30000;
 CHECK(idle.tick(waiting).gangRoll==-1 && idle.gangStarted);
 waiting.region=2;waiting.now=start+delay-1;
 CHECK(idle.tick(waiting).gangRoll==-1 && idle.enteredAt==start && idle.gangDelay==delay);
 waiting.now++;CHECK(idle.tick(waiting).gangRoll>=0 && idle.region==2);
 idle.ambushed=false;
 auto retry=idle.gangDelay;
 waiting.region=3;waiting.now+=1000;
 CHECK(idle.tick(waiting).gangRoll==-1 && idle.gangDelay==retry && idle.enteredAt==start+delay);
 waiting.toggle=true;idle.tick(waiting);idle.tick(waiting);
 CHECK(!idle.gangStarted);
 for(int price:{300,255,195,225,165,120,180}){
    Service market;
    int low=price-price/5,high=price+price/5;
    bool sawLow=false,sawHigh=false;
    for(int j=0;j<5000;++j){
       int amount=market.quote(price);
       CHECK(amount>=low && amount<=high);
       sawLow|=amount==low;sawHigh|=amount==high;
    }
    CHECK(sawLow && sawHigh);
    for(int amount:{low,price,high}){
    Service test;test.stock=1;
    Input request{0,0,true,true,true,false,amount,0};
    test.tick(request);request.toggle=false;request.buyerAtWindow=true;request.now=settle;
    CHECK(test.tick(request).cash==amount);
    }
 }
 Fleet fleet;
 Service random;
 for(const auto& gang:rosters){
    Rotation bag;
    bool seen[6]{};
    for(unsigned i=0;i<gang.count;++i){
       unsigned slot=bag.take(random,gang.count);
       CHECK(slot<gang.count && !seen[slot]);
       seen[slot]=true;
       CHECK(std::string(gang.names[slot]).find(gang.gang)!=std::string::npos);
    }
 }
 Service overlap;
 overlap.active=overlap.gangStarted=overlap.alerted=true;
 overlap.stock=5;overlap.region=1;overlap.lastPolice=99000;
 overlap.enteredAt=1000;overlap.gangDelay=90000;overlap.seed=1;
 Input traffic{100000,1,true,true,false,false,200,0};
 traffic.crewBlocked=true;
 CHECK(overlap.tick(traffic).gangRoll==-1 && overlap.enteredAt==1000);
 traffic.crewBlocked=false;traffic.now+=100;
 CHECK(overlap.tick(traffic).gangRoll>=0);
 CHECK(overlap.tick(traffic).gangRoll==-1);
 Service session;
 Input order{100,1,true,true,true,false,210,0};
 session.tick(order);order.toggle=false;
 for(int n=1;n<=60;++n){
    session.stock=1;session.ambushed=true;session.relocate=false;
    order.buyerAtWindow=true;order.now+=4000;
    CHECK(session.tick(order).cash==210 && session.sales==n);
    CHECK(policeTarget(n,false)==1&&policeTarget(n,true)==intensity(n));
    CHECK(intensity(session.sales)==(n>=40?5:1+n/10));
    CHECK(session.ambushed==(n%10!=0));
 }
 order.toggle=true;order.buyerAtWindow=false;
 session.tick(order);session.tick(order);
 CHECK(session.sales==0 && intensity(session.sales)==1);
 for(unsigned region=0;region<areas;++region){
    bool seen[fleetSize]{};
    unsigned local=0;
    for(int i=0;i<2000;++i){
       unsigned prev=fleet.last;
       auto ride=fleet.pick(random,region);
       CHECK(ride && fleet.last<fleetSize && prev!=fleet.last);
       seen[fleet.last]=true;
       if(fleet.last/perArea==region)++local;
    }
    CHECK(local>1200 && local<1700);
    for(bool found:seen){CHECK(found);}
 }
 CHECK(withinReach(25,0)&&withinReach(1,-1)&&!withinReach(25.01f,0));
 CHECK(!withinReach(8,3.1f)&&!withinReach(8,-4));
 Restart gate;
 CHECK(!gate.seconds(0));gate.begin(100);
 CHECK(gate.seconds(100)==5 && gate.seconds(1100)==4);
 CHECK(gate.seconds(5099)==1 && !gate.seconds(5100));
 gate.begin(0xffffff00u);CHECK(gate.seconds(744)==4 && !gate.seconds(4744));
 unsigned cook=0,sale=0,gang=0;
 for(unsigned seed=1;seed<=1000;++seed){
    Service s;s.seed=seed;
    Input i{0,1,true,true,true,false,255,0};
    auto tick=[&](Time t){i.now=t;return s.tick(i);};
    tick(0);i.toggle=false;
    tick(2999);CHECK(!s.cooking);tick(3000);CHECK(s.cooking);
    CHECK(!tick(20999).police);
    cook+=tick(44000).police;
    CHECK(!tick(48000).police&&s.stock==10);
    tick(49000);i.buyerAtWindow=true;
    auto first=tick(53000);CHECK(first.cash==255&&s.stock==9);
    sale+=first.police;
    if(first.police){
       CHECK(!tick(54000).cash&&s.relocate);
       i.distanceFromSaleStop=150;tick(55000);CHECK(!s.relocate);
       CHECK(!tick(59000).police);
    }
    i.buyerAtWindow=false;
    CHECK(!tick(142999).rivals);
    auto visit=tick(203000);gang+=visit.rivals;
    CHECK(!tick(203001).rivals);
    i.region=3;CHECK(!tick(204000).rivals);
    i.drivingJourney=false;tick(205000);CHECK(!s.active);
 }
 CHECK(cook>100&&cook<300&&sale>70&&sale<260&&gang>200&&gang<400);
}















