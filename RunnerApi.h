#pragma once
// Optional ViceHook exports vary across runner packages.
inline int compat_worldGetAll(int kind, Entity* out, int cap) {
    static auto fn = reinterpret_cast<decltype(&::worldGetAll)>(GetProcAddress(GetModuleHandleW(L"ViceHook.dll"), "worldGetAll"));
    if (fn) return fn(kind,out,cap);
    return -1;
}
#define worldGetAll compat_worldGetAll
inline float compat_getTextWidth(const char* utf8, float size) {
    static auto fn = reinterpret_cast<decltype(&::getTextWidth)>(GetProcAddress(GetModuleHandleW(L"ViceHook.dll"), "getTextWidth"));
    if (fn) return fn(utf8,size);
    return utf8 ? float(lstrlenA(utf8))*size*0.52f : 0;
}
#define getTextWidth compat_getTextWidth
inline void compat_drawTextFont(const char* utf8, float x, float y, float size, uint32_t rgba, int align, int font) {
    static auto fn = reinterpret_cast<decltype(&::drawTextFont)>(GetProcAddress(GetModuleHandleW(L"ViceHook.dll"), "drawTextFont"));
    if (fn) return fn(utf8,x,y,size,rgba,align,font);
    return drawText(utf8,x,y,size,rgba,align);
}
#define drawTextFont compat_drawTextFont
inline int compat_audioError(char* out, int cap) {
    static auto fn = reinterpret_cast<decltype(&::audioError)>(GetProcAddress(GetModuleHandleW(L"ViceHook.dll"), "audioError"));
    if (fn) return fn(out,cap);
    return 0;
}
#define audioError compat_audioError
inline int compat_audioPlay(const wchar_t* path, float volume, BOOL loop) {
    static auto fn = reinterpret_cast<decltype(&::audioPlay)>(GetProcAddress(GetModuleHandleW(L"ViceHook.dll"), "audioPlay"));
    if (fn) return fn(path,volume,loop);
    return 0;
}
#define audioPlay compat_audioPlay
inline int compat_audioPlaying(int id) {
    static auto fn = reinterpret_cast<decltype(&::audioPlaying)>(GetProcAddress(GetModuleHandleW(L"ViceHook.dll"), "audioPlaying"));
    if (fn) return fn(id);
    return 0;
}
#define audioPlaying compat_audioPlaying
inline BOOL compat_audioStop(int id) {
    static auto fn = reinterpret_cast<decltype(&::audioStop)>(GetProcAddress(GetModuleHandleW(L"ViceHook.dll"), "audioStop"));
    if (fn) return fn(id);
    return FALSE;
}
#define audioStop compat_audioStop
inline int compat_createTextureFromPixels(const uint32_t* bgra, int width, int height) {
    static auto fn = reinterpret_cast<decltype(&::createTextureFromPixels)>(GetProcAddress(GetModuleHandleW(L"ViceHook.dll"), "createTextureFromPixels"));
    if (fn) return fn(bgra,width,height);
    return 0;
}
#define createTextureFromPixels compat_createTextureFromPixels
inline void compat_releaseTexture(int texture) {
    static auto fn = reinterpret_cast<decltype(&::releaseTexture)>(GetProcAddress(GetModuleHandleW(L"ViceHook.dll"), "releaseTexture"));
    if (fn) return fn(texture);
    return ;
}
#define releaseTexture compat_releaseTexture
inline void compat_drawLine(float x1, float y1, float x2, float y2, float width, uint32_t rgba) {
    static auto fn = reinterpret_cast<decltype(&::drawLine)>(GetProcAddress(GetModuleHandleW(L"ViceHook.dll"), "drawLine"));
    if (fn) return fn(x1,y1,x2,y2,width,rgba);
    return ;
}
#define drawLine compat_drawLine
inline void compat_drawPoly(const float* xy, int n, uint32_t rgba) {
    static auto fn = reinterpret_cast<decltype(&::drawPoly)>(GetProcAddress(GetModuleHandleW(L"ViceHook.dll"), "drawPoly"));
    if (fn) return fn(xy,n,rgba);
    return ;
}
#define drawPoly compat_drawPoly
inline void compat_unloadHandlerRegister(HMODULE module, void (*handler)()) {
    static auto fn = reinterpret_cast<decltype(&::unloadHandlerRegister)>(GetProcAddress(GetModuleHandleW(L"ViceHook.dll"), "unloadHandlerRegister"));
    if (fn) return fn(module,handler);
    return ;
}
#define unloadHandlerRegister compat_unloadHandlerRegister
