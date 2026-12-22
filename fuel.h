#pragma once
#include "fuel_rules.h"
namespace fuel {
volatile LONG fuelKey;
constexpr V stations[]={
 {-3275.1f,-2962.3f,8.9f}, // Leonida Truckstop
 {-1095.4f,733.f,4.7f}, // Emilio's Auto
 {-3153.32f,6972.54f,139.9f}, // Redshaw's General Store
 {1807.16f,313.49f,4.00f}, // 24/7
 {-6357.00f,3531.60f,7.10f}, // 24/7
 {-2232.46f,-3188.05f,10.10f}, // 24/7
 {-4484.30f,231.00f,10.50f}, // 24/7
 {-2005.40f,-5353.80f,8.00f}, // 24/7
 {-431.26f,1629.84f,3.90f}, // 24/7
 {-1798.17f,2701.85f,18.90f}, // 24/7
 {-305.35f,4236.73f,5.40f}, // 24/7
 {-4042.25f,7178.81f,65.90f}, // 24/7
 {-3371.22f,2815.17f,12.80f}, // 24/7 Gas
 {-5308.76f,1098.07f,57.70f}, // Xero Gas
 {-4096.80f,-2372.60f,25.00f}, // Xero Gas
 {-74.60f,1937.40f,4.00f}, // RON Station
 {-708.50f,1150.11f,3.20f}, // Xero Gas
 {-762.60f,663.00f,2.00f}, // Globe Oil
 {-625.77f,1913.64f,3.30f}, // Xero Gas
 {-1296.00f,1004.20f,4.00f}, // Xero Gas
 {-1979.54f,176.87f,3.70f}, // RON Station
 {-1709.20f,-1772.56f,6.00f}, // RON Station
 {-2584.20f,-3047.60f,11.00f}, // LTD Gas
 {-2817.20f,-3421.60f,4.00f}, // Globe Oil
 {-6850.20f,543.00f,3.00f}, // LTD Gas
 {-1108.00f,-886.60f,5.40f}, // Xero Gas
 {-2750.00f,918.00f,4.00f}, // RON Station
 {-2067.71f,1145.20f,7.00f}, // RON Station
 {-6227.78f,-776.74f,7.80f}, // Xero Gas
 {936.40f,2907.60f,6.00f}, // Xero 24/7
 {1643.80f,1732.60f,4.00f}, // RON Station
 {1608.34f,125.04f,3.70f}, // LTD Gas
 {-883.70f,890.50f,3.60f}, // Hugo's Quick Mart
 {-1053.40f,212.00f,3.00f}, // RON Station
 {-1572.00f,-87.00f,4.00f}, // Xero Gas
 {-2661.80f,4155.50f,23.70f}, // Xero Gas
 {-6533.40f,-188.40f,9.75f}, // Xero Gas
 {-4846.22f,-3381.46f,5.97f}, // Randy's Big Gas
 {-2939.06f,-4127.22f,2.70f}, // Gasoline General Store
 {-1670.80f,-2185.20f,5.00f}, // Xero Gas
 {-5281.33f,3579.35f,65.30f}, // Alpha Gas
 {-1426.26f,6359.42f,41.40f}, // 24/7 Gas
 {-5759.80f,6615.90f,14.90f}, // Huck's Pump N Go
 {-3559.93f,830.93f,21.92f}, // Xero Gas
 {-1275.95f,6350.77f,40.40f}, // Xero Gas
 {-1423.80f,2517.08f,14.90f}, // Xero Gas
 {-793.71f,2937.94f,8.50f}, // Alpha Gas
 {-4450.22f,-3748.61f,10.93f}, // Globe Oil
 {-3627.41f,740.55f,4.30f}, // Xero Gas
 {160.48f,4033.89f,4.70f}, // Xero Gas
 {-6383.65f,-6400.38f,4.64f}, // Xero Gas
 {-8378.66f,2287.33f,2.70f}, // Xero Gas
 {-8463.45f,1992.28f,2.70f}, // Arrow Gasoline
};
float nearbyPump(V here){
 constexpr uint64_t closest=0xB6C9BC961EBC05DDull,pumpTest=0x0BE8DEC0405B71D0ull;
 const bool canFind=nativeExists(closest),canTest=nativeExists(pumpTest);
 float best=1e9f;
 for(auto id:pumpModels){
    if(canFind){
       auto obj=vh::invoke<Entity>(closest,here,60.f,id,FALSE,FALSE,FALSE);
       if(exists(obj)&&fuelPump(model(obj))){
          V at=pos(obj);
          if(fabsf(here.z-at.z)<5.f)
             best=std::min(best,std::hypot(here.x-at.x,here.y-at.y));
       }
    }
    // Fixed map objects may be detectable without an entity handle.
    if(best>stationRadius&&canTest&&vh::invoke<BOOL>(pumpTest,here,stationRadius,id,FALSE))
       best=stationRadius;
 }
 return best<1e9f?best:-1.f;
}
struct DutyFuel {
 Vehicle ride{};
 unsigned sampled=0,sent=0,posted=0;
 float fraction=-1,gap=1e9f;
 bool pending=false,full=false,ready=false;
 const char* message=nullptr;
 void show(const char* text,unsigned t){message=text;posted=t;}
 void update(Vehicle service){
    bool changed=ride!=service;
    if(changed){*this={};ride=service;}
    bool press=InterlockedExchange(&fuelKey,1)==2&&!changed;
    unsigned t=MISC::GET_GAME_TIMER();
    if(changed||press||t-sampled>=(pending?100u:500u)){
       sampled=t;
       V here=pos(ride);
       gap=1e9f;
       for(const auto& site:stations)if(fabsf(here.z-site.z)<15.f)
          gap=std::min(gap,std::hypot(here.x-site.x,here.y-site.y));
       if(!pending){
          float mapped=gap,pump=nearbyPump(here);
          gap=refuelGap(mapped,pump);
          if(press){
             char info[200];
             sprintf_s(info,"MethDistribution: refuel at %.2f %.2f %.2f mapped=%.1f pump=%.1f speed=%.2f",
                here.x,here.y,here.z,mapped,pump,GET_ENTITY_SPEED(ride));
             logLine(info);
          }
       }
       alignas(16) float capacity[4]{},level[4]{};
       if(nativeExists(0x9D3825FF88C2ACF0ull))
          VEHICLE::_0x9D3825FF88C2ACF0(ride,Any(capacity),Any(level));
       fraction=fuelFraction(capacity[0],level[0]);
       full=tankFull(capacity[0],level[0]);
    }
    float speed=GET_ENTITY_SPEED(ride);
    ready=refuelAllowed(speed,gap);
    if(pending){
       if(full||t-sent>=1500){
          pending=false;
          show(full?"Tank filled":"Refill unconfirmed",t);
       }
    }else if(press){
       if(fraction<0)show("Fuel reading unavailable",t);
       else if(full)show("Tank already full",t);
       else if(gap>stationRadius)show("Refuel at a gas station",t);
       else if(!ready)show("Stop to refuel",t);
       else if(!nativeExists(0x27AF2B2CB362AC7Bull))show("Refueling unavailable",t);
       else{
          vh::invoke<void>(0x27AF2B2CB362AC7Bull,ride,1.f);
          pending=true;sent=t;
       }
    }
    if(message&&t-posted>=2600)message=nullptr;

 }
} tank;
void hide(){InterlockedExchange(&fuelKey,0);tank={};}
}
