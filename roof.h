#pragma once
// The emitter is vehicle-local. Project each puff from world space every frame.
namespace roof {
int texture=-1;
float aspect=16.f/9;
void prepare(){
 if(texture!=-1)return;
 constexpr int n=96;
 static uint32_t pixels[n*n];
 for(int j=0;j<n;++j)for(int i=0;i<n;++i){
    float x=(2*i+1.f)/n-1,y=(2*j+1.f)/n-1;
    float wave=.10f*sinf(8*x+5*y)+.07f*cosf(12*y-3*x)+.04f*sinf(25*x-9*y);
    float edge=std::max(0.f,1-x*x-y*y);
    float cloud=edge*edge*std::clamp(.80f+wave*1.6f-.15f*y,0.f,1.f);
    unsigned a=unsigned(255*cloud);
    unsigned c=unsigned(a*(.83f+wave*.3f));
    pixels[j*n+i]=(a<<24)|(c<<16)|(c<<8)|(c+a/24);
 }
 texture=createTextureFromPixels(pixels,n,n);
 logLine(texture>=0?"MethDistribution: roof plume ready":"MethDistribution: texture unavailable");
 if(texture<0)texture=-2;
}
void shutdown(){
 if(texture>=0)releaseTexture(texture);
 texture=-1;
}
void render(){
 if(!run.active||!run.cooking||!live(rv))return;
 auto age=Time(MISC::GET_GAME_TIMER())-run.startedAt;
 if(age>=finish||GET_ENTITY_SPEED(rv)>=.25f)return;
 prepare();
 if(texture<0)return;
 static ULONGLONG check=0;
 if(GetTickCount64()>=check){
    check=GetTickCount64()+1000;
    HWND w=GetForegroundWindow();DWORD pid=0;RECT r{};
    if(w&&GetWindowThreadProcessId(w,&pid)&&pid==GetCurrentProcessId()&&
       GetClientRect(w,&r)&&r.bottom>0&&r.right>0)aspect=float(r.right)/r.bottom;
 }
 V vent=GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(rv,{.18f,-1.10f,2.55f});
 V cam=CAM::GET_GAMEPLAY_CAM_COORD();
 float fov=CAM::GET_FINAL_RENDERED_CAM_FOV();
 if(!(fov>10&&fov<150))fov=55;
 float lens=.5f/tanf(fov*.00872664626f);
 constexpr Time spacing=145,life=spacing*24;
 for(int i=23;i>=0;--i){
    Time elapsed=age%spacing+i*spacing;
    if(elapsed>age)continue;
    float t=float(elapsed)/life,phase=float((age-elapsed)/spacing)*2.39996f;
    float r=t*(.15f+.38f*t);
    V q=vent;
    q.x+=.65f*t*t+r*sinf(phase+3*t);
    q.y+=.18f*t+r*cosf(phase+4*t);
    q.z+=3.45f*t+.15f*t*sinf(phase);
    float distance=distance3(q,cam);
    if(!(distance>1.5f&&distance<100))continue;
    alignas(16) float u[4]{},v[4]{};
    if(!GRAPHICS::GET_SCREEN_COORD_FROM_WORLD_COORD(q,Any(u),Any(v)))continue;
    float h=std::min(.4f,lens*(.48f+t*(2.3f+.25f*sinf(phase)))/distance);
    float width=h/aspect;
    float opacity=.39f*std::min(1.f,t*18.f)*(1-t)*(1-t);
    drawImage(texture,u[0]-width*.5f,v[0]-h*.5f,width,h,opacity);
 }
}
}
