#pragma once
#include <cmath>
#include <iterator>
struct Zone {float x,y; int price; const char *name,*gang;};
constexpr Zone zones[]={
 {1600,300,300,"Beach","kingfishers"}, {-200,0,255,"City","cashcity"},
 {-3200,-3000,195,"South","m7mara"}, {-2250,-5300,225,"Keys","polillanegra"},
 {-6200,4000,165,"West","finalchapter"}, {-3150,6970,120,"North","guardia"},
 {-180,4000,180,"County","san4san"}};
struct Border {int region=-1;double meters=1e30;};
inline Border nearestBorder(int current,double x,double y){
 Border best;
 const auto& a=zones[current];
 for(int i=0;i<int(std::size(zones));++i){
    if(i==current)continue;
    const auto& b=zones[i];
    double dx=b.x-a.x,dy=b.y-a.y;
    double span=std::hypot(dx,dy);
    if(span==0)continue;
    // Distance to the perpendicular bisector of the two region centers.
    double gap=span*.5-((x-a.x)*dx+(y-a.y)*dy)/span;
    if(gap<best.meters)best={i,gap>0?gap:0};
 }
 return best;
}
