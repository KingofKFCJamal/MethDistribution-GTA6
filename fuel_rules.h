#pragma once
#include <algorithm>
#include <cmath>
namespace fuel {
constexpr float stationRadius=10.f;
// Complete pump props in the active ViceHook model catalog. Exclude loose hoses and handles.
constexpr unsigned long long pumpModels[]={
 0x7DB8C4D4A2163E56ull, // prop_am_marina_gaspump_01a
 0x6A61E4423A0A6A79ull, // prop_am_gaspump_01a
 0x71B4F0705E39AEE7ull, // prop_am_gaspump_247_01a
 0x9BE05F1D13C82519ull, // prop_am_gaspump_arrow_01a
 0xAE20043B2591D6B2ull, // prop_am_gaspump_globe_01a
 0x8333F4B84AE5634Eull, // prop_am_gaspump_ltd_01a
 0xF2556000A1AAB612ull, // prop_am_gaspump_ron_01a
 0x21CBA98B08AC645Full, // prop_am_gaspump_vintage_01a
 0xC3A5C99056006201ull, // prop_am_gaspump_vintage_02a
 0x7B264D1A2B57EC04ull, // prop_am_gaspump_xero_01a
};
constexpr bool fuelPump(unsigned long long id){
 for(auto key:pumpModels)if(id==key||id==static_cast<unsigned>(key))return true;
 return false;
}
inline float refuelGap(float mapped,float pump){
 return pump>=0.f&&std::isfinite(pump)?std::min(mapped,pump):mapped;
}
inline bool refuelAllowed(float speed,float stationGap){
 return speed>=0&&speed<.5f&&stationGap>=0&&stationGap<=stationRadius;
}
inline float fuelFraction(float capacity,float level){
 if(!std::isfinite(capacity)||!std::isfinite(level)||capacity<=0||level<0||level>capacity*1.01f)return -1.f;
 return std::min(1.f,level/capacity);
}
inline bool tankFull(float capacity,float level){return capacity>0&&std::isfinite(capacity)&&level>=capacity*.995f&&level<=capacity*1.01f;}
}
