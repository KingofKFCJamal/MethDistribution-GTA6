#pragma once
namespace pager {
enum Notice { Heat, Move, Rivals, Spotted, Drop, Dry };
struct Page {Notice type; Time start; int area,price; bool sounded=false;};
void chirp(Notice type){
 if(!options.sounds)return;
 auto path=modFile(type==Rivals?L"MethDistribution-Gang.wav":
                   type>=Drop?L"MethDistribution-Market.wav":L"MethDistribution-Police.wav");
 static int sound=0;
 if(sound>0&&audioPlaying(sound)==1)audioStop(sound);
 sound=audioPlay(path.c_str(),.39f,FALSE);
 if(!sound){
    char error[256]{};
    audioError(error,sizeof error);
    logLine((std::string("MethDistribution pager audio: ")+error).c_str());
 }
}
Page current{},waiting[4]{};
unsigned count=0;
bool showing=false,announced=false;
void reset(){showing=announced=false;count=0;}
void push(Page page){
 if(!showing){current=page;showing=true;return;}
 if(page.type<Drop&&current.type>=Drop){
    std::swap(page,current);
 }
 if(count==4)--count;
 unsigned at=count++;
 while(at&&page.type<Drop&&waiting[at-1].type>=Drop){
    waiting[at]=waiting[at-1];--at;
 }
 waiting[at]=page;
}
void alert(Notice type,Time t){push({type,t,0,0});}
void marketAlert(int area,int price,bool dry,Time t){
 push({dry?Dry:Drop,t,area,price});
}
void drawPage(Time t){
 if(!showing)return;
 Time age=t-current.start;
 if(age>=4600){
    if(!count){showing=false;return;}
    current=waiting[0];current.start=t;age=0;
    --count;
    for(unsigned i=0;i<count;++i)waiting[i]=waiting[i+1];
 }
 if(!current.sounded){current.sounded=true;
    logLine(current.type==Rivals?"MethDistribution: rival pager shown":current.type>=Drop?"MethDistribution: market pager shown":"MethDistribution: police pager shown");
    chirp(current.type);}
 bool market=current.type>=Drop;
 bool gang=current.type==Rivals;
 float fade=std::min({1.f,age/240.f,(4600-age)/420.f});
 float left=.026f-.27f*powf(1-fade,3.f),top=.205f;
 unsigned led=market?0x62edd6ff:gang?0xff475aff:0xffbb57ff;
 unsigned lcd=market?0x9cebd7ff:gang?0xffb6a6ff:0xffdf95ff;
 constexpr unsigned dark=0x251f24ff;
 auto rect=[=](float x,float y,float w,float h,unsigned c){drawRect(left+x,top+y,w,h,c);};
 rect(.003f,.006f,.224f,.134f,0x03081085);
 rect(-.0007f,-.0012f,.2254f,.1364f,0x748292ff);
 rect(0,0,.224f,.134f,0x151d2aff);
 rect(.001f,.002f,.222f,.029f,0x283348ff);
 rect(.009f,.011f,.006f,.010f,age<1500&&age%360>200?0x566170ff:led);
 drawTextFont("PAGER",left+.021f,top+.006f,.016f,0xfffbf5ff,0,2);
 drawText(market?"MARKET UPDATE":gang?"RIVAL ALERT":"POLICE SCANNER",left+.179f,top+.007f,.013f,led,2);
 for(int i=0;i<4;i++)rect(.189f+i*.006f,.018f-.004f*i,.0038f,.005f+.004f*i,led);
 rect(.008f,.037f,.208f,.076f,0x080f18ff);
 rect(.010f,.040f,.204f,.070f,lcd);
 drawTextFont(market?"MARKET FLOODED":gang?"RIVALS INBOUND":"HEAT ADDED",left+.018f,top+.044f,.025f,dark,0,2);
 const char* line=gang?"Watch the red arrows.":current.type==Move?"Police alerted. Move 150 m.":"Police alerted near the RV.";
 char note[80];
 if(market){
    if(current.type==Dry)sprintf_s(note,"%s demand gone. Relocate.",zones[current.area].name);
    else sprintf_s(note,"%s prices fell to $%d - $%d.",zones[current.area].name,current.price-current.price/5,current.price+current.price/5);
    line=note;
 }else if(current.type==Spotted)line="Officer within 20 m of the RV.";
 drawText(line,left+.018f,top+.079f,.016f,dark,0);
 rect(.011f,.120f,.158f,.004f,0x3c495aff);
 rect(.011f,.120f,.158f*(1-age/4600.f),.004f,led);
 for(int k=0;k<3;k++)rect(.182f+k*.012f,.118f,.008f,.008f,0x8491a4ff);
}
void markers(){
 if(!announced||!live(rv))return;
 V here=pos(rv);
 for(auto& unit:teams)for(Ped e:unit.crew){
    if(!live(e)||!IS_ENTITY_VISIBLE(e))continue;
    V root=pos(e);
    float d=distance3(here,root);
    if(!(d<=80))continue;
    bool seated=IS_PED_IN_ANY_VEHICLE(e,0,0,0)!=FALSE;
    if(!seated&&(!IS_ENTITY_ON_SCREEN(e)||(nativeExists(0x7B9BA9DBEBFE7717ull)&&IS_ENTITY_OCCLUDED(e))))continue;
    V point=root;point.z+=seated?1.f:1.25f;
    if(!seated&&nativeExists(0xBF1794B1E83F8039ull)&&nativeExists(0x41A551CEC0BD72F7ull)&&GET_PED_BONE_INDEX(e,0x796E)>=0){
       V head=GET_PED_BONE_COORDS(e,0x796E,V{});
       if(distance3(root,head)<2.2f&&head.z>root.z+.15f){point=head;point.z+=.28f;}
    }
    alignas(16) float u[4]{},v[4]{};
    if(!GRAPHICS::GET_SCREEN_COORD_FROM_WORLD_COORD(point,Any(u),Any(v)))continue;
    float x=u[0],y=v[0];
    if(!(x>.015f&&x<.985f&&y>.035f&&y<.99f))continue;
    float h=.026f-.009f*d/80.f,w=h*.53f/roof::aspect;
    auto triangle=[&](float scale,float offset,unsigned color){
       float tip=y-h*offset;
       float pts[]={x-w*scale,tip-h*scale,x+w*scale,tip-h*scale,x,tip};
       drawPoly(pts,3,color);
    };
    triangle(1,0,0x300a13ff);triangle(.73f,.18f,0xff263aff);
 }
}
}





