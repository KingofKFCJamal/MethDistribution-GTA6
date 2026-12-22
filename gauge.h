#pragma once
namespace fuel {
void gauge(){
 if(!tank.ride.valid())return;
 static float ratio=16.f/9,needle=0;
 static Vehicle previous;
 static Time last=0,checked=0;
 Time t=MISC::GET_GAME_TIMER();
 if(!checked||t-checked>=1000){
    checked=t;
    HWND w=GetForegroundWindow();DWORD pid=0;RECT r{};
    if(w&&GetWindowThreadProcessId(w,&pid)&&pid==GetCurrentProcessId()&&
       GetClientRect(w,&r)&&r.bottom>0&&r.right>0)ratio=float(r.right)/r.bottom;
 }
 const float s=.00094f,dx=s/ratio,cx=.976f-102*dx,cy=.856f;
 auto X=[=](float x){return cx+x*dx;};
 auto Y=[=](float y){return cy+y*s;};
 auto line=[&](float a,float b,float c,float d,float weight,unsigned color){
    drawLine(X(a),Y(b),X(c),Y(d),weight*s,color);
 };
 auto rect=[&](float x,float y,float w,float h,unsigned color){drawRect(X(x),Y(y),dx*w,s*h,color);};
 auto disc=[&](float x,float y,float radius,unsigned color){
    float xy[96];
    for(int i=0;i<48;++i){
       float a=i*.130899694f;
       xy[2*i]=X(x+radius*cosf(a));xy[2*i+1]=Y(y+radius*sinf(a));
    }
    drawPoly(xy,48,color);
 };
 constexpr unsigned mint=0x67f2d5ff,white=0xf4faffff,red=0xff656aff,gold=0xffc369ff,dim=0xa2b5caff,ink=0x101824ff;
 bool valid=tank.fraction>=0;
 unsigned accent=!valid?dim:tank.fraction<=.10f?red:tank.fraction<=.20f?gold:mint;
 if(previous!=tank.ride||t-last>1000)needle=std::max(0.f,tank.fraction);
 else if(valid)needle+=(tank.fraction-needle)*(1-expf(-float(t-last)/150.f));
 previous=tank.ride;last=t;
 disc(2,4,98,0x02050b77);disc(0,0,97,0x71859bdf);disc(0,0,95,0x0f1724f5);
 disc(0,0,89,0x243348ff);disc(0,0,87,0x111d2dff);
 auto angle=[](float f){return 3.14159265f*(.91f+1.18f*f);};
 for(int i=0;i<40;++i){
    float a=angle(i/40.f),b=angle((i+1)/40.f);
    unsigned color=i<4?red:i<8?gold:valid&&i<needle*40?mint:0x415369ff;
    line(81*cosf(a),81*sinf(a),81*cosf(b),81*sinf(b),4,color);
    if(i%2==0){
       float r=i%10==0?63.f:70.f;
       line(r*cosf(a),r*sinf(a),75*cosf(a),75*sinf(a),i%10==0?2.6f:1.5f,i<8?gold:white);
    }
 }
 float end=angle(1);
 line(63*cosf(end),63*sinf(end),75*cosf(end),75*sinf(end),2.6f,white);
 drawTextFont("E",X(-62),Y(24),s*17,red,1,2);
 drawTextFont("F",X(62),Y(24),s*17,white,1,2);
 drawTextFont("1/2",cx,Y(-58),s*12,dim,1,2);
 // Pump body, glass, hose and nozzle.
 rect(-11,-35,16,20,accent);rect(-8,-32,10,7,ink);rect(-13,-16,20,3,accent);
 line(5,-26,9,-24,2,accent);line(9,-24,9,-18,2,accent);line(9,-18,14,-18,2,accent);
 line(14,-18,14,-29,2,accent);line(14,-29,9,-34,3,accent);
 if(valid){
    float a=angle(needle),u=cosf(a),v=sinf(a);
    line(-10*u,-10*v,71*u,71*v,5,0x00000088);
    float pts[]={X(-9*u-3*v),Y(-9*v+3*u),X(74*u),Y(74*v),X(-9*u+3*v),Y(-9*v-3*u)};
    drawPoly(pts,3,0xff825eff);
 }
 disc(0,0,8,ink);disc(0,0,6,white);disc(0,0,3,0x38485cff);
 char number[24]="--";
 if(valid)sprintf_s(number,"%.0f%%",100*tank.fraction);
 drawTextFont(number,cx,Y(12),s*29,white,1,2);
 drawText(valid&&tank.fraction<=.10f?"CRITICAL":valid&&tank.fraction<=.2f?"LOW FUEL":"FUEL",cx,Y(44),s*13,accent,1);
 char text[72]{};
 bool prompt=tank.ready&&!tank.pending&&!tank.full&&valid&&!tank.message;
 if(tank.pending)strcpy_s(text,"Refueling...");
 else if(tank.message)strcpy_s(text,tank.message);
 else if(!valid)strcpy_s(text,"Fuel unavailable");
 else if(tank.full)strcpy_s(text,"Tank full");
 else if(prompt)strcpy_s(text,"Refuel");
 else if(tank.gap<=stationRadius)strcpy_s(text,"Stop to refuel");
 else if(tank.gap>=1e9f)strcpy_s(text,"Find a station");
 else sprintf_s(text,"Station  %.0f m",tank.gap);
 rect(-95,68,190,35,0x060d17ff);rect(-94,69,188,32,prompt?mint:0x1d2b3fff);
 if(prompt){
    rect(-81,74,23,22,ink);drawText("R",X(-69.5f),Y(75),s*16,mint,1);
 }else{
    disc(-71,82,6,accent);disc(-71,82,2.6f,ink);
    float pin[]={X(-76),Y(85),X(-66),Y(85),X(-71),Y(94)};
    drawPoly(pin,3,accent);
 }
 float font=s*16,wide=getTextWidth(text,font);
 if(wide>142*dx)font*=142*dx/wide;
 drawText(text,X(12),Y(85)-font*.59f,font,prompt?ink:white,1);
}
}
