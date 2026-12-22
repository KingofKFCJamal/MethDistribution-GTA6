#pragma once
#include <cstdint>
namespace distribution {
using Time = std::uint32_t; // milliseconds, unsigned for clock rollover
constexpr std::uint64_t journey = 0x21D5061307A28EDCULL;
constexpr int batch = 10;
constexpr Time settle = 3000, finish = 45000;
constexpr int customerRadius=25;
constexpr bool withinReach(float distance,float vertical){
    return distance>=0 && distance<=customerRadius && vertical>=-3 && vertical<=3;
}
struct Restart {
    Time stopped{};
    bool waiting{};
    void begin(Time t){stopped=t;waiting=true;}
    unsigned seconds(Time t){
        Time age=t-stopped;
        if(age>=5000)waiting=false;
        return waiting?(5000-age+999)/1000:0;
    }
};
struct Market {
    int pressure=0;
    Time changed=0;
    void recover(Time now){
        unsigned steps=(now-changed)/60000u;
        if(!steps||!pressure)return;
        pressure=steps>=unsigned(pressure)?0:pressure-int(steps);
        changed+=steps*60000u;
    }
    void sold(Time now){
        recover(now);
        if(pressure<10)++pressure;
        changed=now;
    }
    int price(int base)const{return (base*(100-8*pressure)+50)/100;}
};
struct Input {
    Time now;
    int region;
    bool drivingJourney, parked, toggle, buyerAtWindow;
    int regionalPrice;
    float distanceFromSaleStop;
    bool officer=false, depleted=false, forceMove=true, crewBlocked=false;
};
struct Events {
    bool police{}, rivals{};
    int cash{};
    int gangRoll=-1, saleRoll=-1;
    bool cookStarted=false,gangArmed=false;
};
constexpr int maxTeams=5;
constexpr int intensity(int sales){return sales>=40?maxTeams:1+sales/10;}
constexpr int policeTarget(int sales,bool scaling){return scaling?intensity(sales):1;}
struct Service {
    bool active{}, stationary{}, cooking{}, warned{}, relocate{}, ambushed{};
    int stock{}, region{},sales{};
    Time seed=1, alarmAt{}, gangDelay{}, lastPolice{};
    bool alerted{},gangStarted{};
    unsigned roll(unsigned n){
        seed=1664525u*seed+1013904223u;
        return (seed>>8)%n;
    }
    int quote(int base){
        int spread=base/5;
        return base-spread+int(roll(2*spread+1));
    }
    void resetArea(Time now){
        gangStarted=ambushed=false;
        enteredAt=gangDelay=0;
    }
    Time stoppedAt{}, startedAt{}, enteredAt{};
    Events tick(Input i) {
        Events e{};
        if (!i.drivingJourney || (active && i.toggle)) {
            active = stationary = cooking = false;
            return e; // keep inventory and relocation requirement
        }
        if (!active) {
            if (!i.toggle) return e;
            active = true;
            sales=0;
            region = i.region;
            resetArea(i.now);
        }
        if (region != i.region) {
            region = i.region;
            // Keep the existing deadline, including any retry after a missed roll.
            ambushed=false;
        }
        if(!i.forceMove){relocate=false;i.depleted=false;}
        bool canAlert=!alerted||i.now-lastPolice>=60000;
        if(gangStarted && !i.depleted && !ambushed && i.parked && stock && !relocate && !i.buyerAtWindow &&
           !i.crewBlocked && i.now-enteredAt>=gangDelay){
            enteredAt=i.now;
            gangDelay=30000+roll(30001);
            e.gangRoll=int(roll(100));
            if(e.gangRoll<30)e.rivals=ambushed=true;
        }
        if (relocate && i.distanceFromSaleStop >= 150.f) {
            relocate = false;
            
        }
        if (!i.parked || relocate || i.depleted) {
            stationary = cooking = false;
            return e;
        }
        if (!stationary) {
            stationary = true;
            stoppedAt = i.now;
        }
        if (i.now - stoppedAt < settle) return e;
        if (!stock) {
            if (!cooking) {
                e.cookStarted=cooking=true;
                warned = false;
                alarmAt=roll(100)<20?18000+roll(23001):0;
                startedAt = i.now;
            }
            if (!warned && (i.officer || (alarmAt && canAlert && i.now - startedAt >= alarmAt)))
                e.police = warned = true;
            if (i.now - startedAt >= finish) {
                stock = batch;
                cooking = stationary = false;
            }
        } else if (i.buyerAtWindow) { // one pulse per completed purchase
            --stock;
            ++sales;
            if(!gangStarted){
                e.gangArmed=gangStarted=true;
                enteredAt=i.now;
                gangDelay=90000+roll(60001);
            }else if(sales%10==0&&ambushed){
                e.gangArmed=true;
                ambushed=false;
                enteredAt=i.now;
                gangDelay=60000+roll(30001);
            }
            e.cash = i.regionalPrice < 1 ? 1 : i.regionalPrice > 360 ? 360 : i.regionalPrice;
            if(canAlert)e.saleRoll=int(roll(100));
            if(e.saleRoll>=0 && e.saleRoll<20){e.police=true;relocate=i.forceMove;}
        }
        if(e.police){alerted=true;lastPolice=i.now;}
        return e;
    }
};
}












