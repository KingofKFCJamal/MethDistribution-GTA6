#pragma once
#include "rules.h"
namespace distribution {
struct Roster {const char* gang; unsigned count; const char* names[6];};
constexpr Roster rosters[]={
 {"kingfishers",4,{"g_f_m_kingfishers_00","g_m_m_kingfishers_00","g_m_m_kingfishers_grd_00","g_m_m_kingfishers_ldr_00"}},
 {"cashcity",2,{"g_f_m_cashcity_00","g_m_m_cashcity_00"}},
 {"m7mara",5,{"g_f_m_m7mara_00","g_m_m_m7mara_00","g_m_m_m7mara_01","g_m_m_m7mara_grd_00","g_m_m_m7mara_ldr_00"}},
 {"polillanegra",6,{"g_f_m_polillanegra_00","g_m_m_polillanegra_00","g_m_m_polillanegra_01","g_m_m_polillanegra_02","g_m_m_polillanegra_grd_00","g_m_m_polillanegra_ldr_00"}},
 {"finalchapter",4,{"g_f_m_finalchapter_00","g_m_m_finalchapter_00","g_m_m_finalchapter_grd_00","g_m_m_finalchapter_ldr_00"}},
 {"guardia",4,{"g_f_m_guardia_00","g_m_m_guardia_00","g_m_m_guardia_grd_00","g_m_m_guardia_ldr_00"}},
 {"san4san",5,{"g_f_m_san4san_00","g_m_m_san4san_00","g_m_m_san4san_cooks_00","g_m_m_san4san_grd_00","g_m_m_san4san_ldr_00"}},
};
struct Rotation {
 unsigned order[6]{},left{};
 unsigned take(Service& s,unsigned n){
    if(!left){
       for(unsigned i=0;i<n;i++)order[i]=i;
       left=n;
    }
    unsigned j=s.roll(left);
    unsigned chosen=order[j];
    order[j]=order[--left];
    return chosen;
 }
};
}
