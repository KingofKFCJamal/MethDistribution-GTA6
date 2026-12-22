#pragma once
namespace overlay {
using Color=unsigned;
constexpr Color ice=0x61ead1ff, pink=0xff87b4ff, white=0xf7faffff, muted=0xbfccdaff,
 ink=0x101725ff, amber=0xffc574ff, danger=0xff777fff;
constexpr float right=.976f,top=.205f,w=.234f,x=right-w;
bool visible,starting;
Time began,now;
float moved;
int earnings;
void fit(const char* label,float left,float y,float size,float space,Color c){
 float width=getTextWidth(label,size);
 drawText(label,left,y,width>space?size*space/width:size,c,0);
}
void card(float l,float y,float width,float height,Color c){
 drawRect(l+.002f,y+.004f,width,height,0x04091372);
 drawRect(l-.0006f,y-.001f,width+.0012f,height+.002f,0xb7d0e451);
 drawRect(l,y,width,height,0x101725f4);
 drawRect(l,y,.0024f,height,c);
}
enum Icon {Van,Flask,Box,Cash,Checkmark,Arrow};
void icon(Icon type,float left,float y,float h,Color c){
 auto line=[=](float a,float b,float d,float e){
    drawLine(left+a*h*.05625f,y+b*h*.1f,left+d*h*.05625f,y+e*h*.1f,h*.085f,c);
 };
 auto rect=[=](float a,float b,float d,float e,Color color){
    drawRect(left+a*h*.05625f,y+b*h*.1f,d*h*.05625f,e*h*.1f,color);
 };
 switch(type){
 case Van:
    rect(0,1,8,7,c);rect(8,4,3,4,c);rect(8,3,2,1,c);
    rect(1,2,3,2,ink);rect(5,2,2,5,ink);rect(8,4,2,1,ink);
    rect(1,7,2,2.5f,c);rect(8,7,2,2.5f,c);break;
 case Flask:
    line(3,1,7,1);line(4,1,4,4);line(6,1,6,4);line(4,4,1,9);
    line(6,4,9,9);line(.7f,9,9.3f,9);line(2.5f,6.5f,7.5f,6.5f);break;
 case Box:
    line(0,3,5,1);line(5,1,10,3);line(0,3,5,5);line(5,5,10,3);
    line(.3f,3,.3f,8);line(9.7f,3,9.7f,8);line(5,5,5,10);
    line(0,8,5,10);line(5,10,10,8);break;
 case Cash:
    rect(0,2,11,6,c);rect(1,3,9,4,ink);rect(4,3,3,4,c);rect(1,9,9,1,c);break;
 case Checkmark:
    line(0,5,4,9);line(3.5f,9,10,1);break;
 case Arrow:
    line(0,5,10,5);line(6,1,10,5);line(6,9,10,5);break;
 }
}
void tab(bool active){
 float width=active?.114f:.207f,l=right-width,y=active?top+.215f:top;
 float h=active?.041f:.072f,k=active?.018f:.026f,mid=y+h/2;
 unsigned delay=active?0:restart.seconds(Time(MISC::GET_GAME_TIMER()));
 Color keyColor=delay?amber:ice;
 card(l,y,width,h,keyColor);
 drawRect(l+.010f,mid-k*.8f+.003f,k,k*1.6f,0x276e70ff);
 drawRect(l+.010f,mid-k*.8f,k,k*1.6f,keyColor);
 float font=active?.017f:.023f;
 drawText("M",l+.010f+k/2,mid-font*.59f,font,ink,1);
 if(active)fit("End service",l+.036f,mid-.010f,.017f,width-.043f,white);
 else{
    fit("Meth Distribution",l+.045f,y+.010f,.022f,width-.077f,white);
    char wait[40];sprintf_s(wait,"Ready in %u s",delay);
    fit(delay?wait:run.stock?"Resume service":"Start service",l+.045f,y+.039f,.017f,width-.077f,delay?amber:muted);
    icon(Van,right-.027f,mid-.014f,.028f,ice);
 }
}
void banner(Time age){
 float a=std::min({1.f,age/220.f,(2500-age)/550.f});
 auto tint=[=](Color c){return (c&0xffffff00u)|unsigned((c&255)*a);};
 float y=.46f+.013f*(1-a);
 drawRect(0,0,1,1,tint(0x070b1752));
 drawRect(0,y-.092f,1,.208f,tint(0x080f1cda));
 drawRect(.385f,y-.052f,.052f,.0016f,tint(ice));
 drawRect(.563f,y-.052f,.052f,.0016f,tint(ice));
 drawText("SERVICE STARTED",.5f,y-.064f,.020f,tint(ice),1);
 drawTextFont("METH DISTRIBUTION",.502f,y-.028f,.072f,tint(0x000000b0),1,2);
 drawTextFont("METH DISTRIBUTION",.5f,y-.032f,.072f,tint(white),1,2);
 drawRect(.468f,y+.054f,.064f,.003f,tint(pink));
 drawText("WALTER WHITE MOD",.5f,y+.070f,.018f,tint(muted),1);
}
bool summary=false;
Time ended;
int totalCash,totalSales;
void endSession(){
 totalCash=earnings;totalSales=run.sales;
 ended=Time(MISC::GET_GAME_TIMER());restart.begin(ended);summary=true;starting=false;
 char report[128];
 sprintf_s(report,"MethDistribution: session closed, %d %s, $%d",totalSales,totalSales==1?"sale":"sales",totalCash);
 logLine(report);
}
void receipt(Time age){
 float a=std::min({1.f,age/230.f,(5500-age)/650.f});
 auto tint=[=](Color c){return (c&0xffffff00u)|unsigned((c&255)*a);};
 float y=.372f+.014f*(1-a);
 drawRect(0,0,1,1,tint(0x070b1740));
 drawRect(0,y,1,.248f,tint(0x080f1ce2));
 drawRect(.47f,y,.060f,.003f,tint(pink));
 drawText("SERVICE ENDED",.5f,y+.019f,.018f,tint(pink),1);
 drawTextFont("METH DISTRIBUTION",.5f,y+.044f,.048f,tint(white),1,2);
 drawRect(.365f,y+.108f,.270f,.0014f,tint(0x61788fa8));
 drawRect(.5f,y+.13f,.0008f,.086f,tint(0x61788fa8));
 char money[40],count[32];
 sprintf_s(money,"$%d",totalCash);sprintf_s(count,"%d",totalSales);
 drawText("CASH EARNED",.428f,y+.132f,.016f,tint(muted),1);
 drawText(totalSales==1?"SALE":"SALES",.572f,y+.132f,.016f,tint(muted),1);
 drawTextFont(money,.428f,y+.158f,.047f,tint(ice),1,2);
 drawTextFont(count,.572f,y+.158f,.047f,tint(white),1,2);
}
void paint(){
 if(summary){
    Time age=Time(MISC::GET_GAME_TIMER())-ended;
    if(age<5500){receipt(age);if(visible)tab(false);return;}
    summary=false;
 }
 if(!visible)return;
 if(!run.active){tab(false);return;}
 if(starting&&now-began<2500){banner(now-began);return;}
 starting=false;
 const auto &z=zones[run.region];
 bool dry=flooded(run.region);
 int base=markets[run.region].price(z.price);
 bool hot=dry||run.relocate||(run.cooking&&run.warned);
 Color accent=hot||blocked?danger:ice;
 card(x,top,w,.208f,accent);
 drawRect(x+.0024f,top,w-.0024f,.044f,0x202e42ff);
 icon(Van,x+.011f,top+.009f,.026f,accent);
 fit("Meth Distribution",x+.033f,top+.009f,.021f,.136f,white);
 drawText(z.name,right-.011f,top+.013f,.016f,muted,2);
 char buf[80];
 const char* phase=dry||run.relocate?"RELOCATE":run.cooking?"COOKING":run.stock?"SELLING":"PREPARE";
 icon(dry||run.relocate?Arrow:run.stock?Box:Flask,x+.012f,top+.056f,.020f,accent);
 drawText(phase,x+.031f,top+.055f,.017f,accent,0);
 float fill=0;
 if(dry||run.relocate){
    fill=run.relocate?std::clamp(moved/150.f,0.f,1.f):0.f;
    sprintf_s(buf,"%s border  %.0f m",zones[border.region].name,std::ceil(border.meters));
 }else if(run.cooking){
    fill=std::min(1.f,float(now-run.startedAt)/finish);
    sprintf_s(buf,"00:%02u",(finish-std::min(finish,now-run.startedAt)+999)/1000);
 }else{
    fill=float(run.stock)/batch;
    if(buyer.valid())sprintf_s(buf,"Offer $%d",offer);
    else sprintf_s(buf,"$%d - $%d",base-base/5,base+base/5);
 }
 drawText(buf,right-.011f,top+.054f,.018f,white,2);
 drawRect(x+.012f,top+.083f,w-.023f,.005f,0x344359ff);
 if(fill>0)drawRect(x+.012f,top+.083f,(w-.023f)*fill,.005f,accent);
 fit(statusLine,x+.012f,top+.099f,.018f,w-.023f,white);
 drawRect(x+.012f,top+.131f,w-.023f,.001f,0x47546aff);
 for(int j=0;j<3;j++){
    float l=x+.012f+j*.073f;
    icon(j==0?Box:j==1?Cash:Checkmark,l,top+.144f,.017f,j==0?muted:j==1?ice:pink);
    drawText(j==0?"STOCK":j==1?"CASH":"SALES",l+.015f,top+.144f,.014f,muted,0);
    if(!j)sprintf_s(buf,"%d / %d",run.stock,batch);
    else if(j==1)sprintf_s(buf,"$%d",earnings);
    else sprintf_s(buf,"%d",run.sales);
    fit(buf,l,top+.167f,.021f,.065f,white);
 }
 tab(true);
}
}
void draw(){
 HudVisibility hud;
 for(;;){WAIT(0);if(hud.gameplay()){roof::render();if(overlay::visible)fuel::gauge();pager::markers();overlay::paint();pager::drawPage(Time(MISC::GET_GAME_TIMER()));}}
}









