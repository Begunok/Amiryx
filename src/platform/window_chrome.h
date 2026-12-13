#pragma once
#include <SDL.h>
#include <SDL_syswm.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>

namespace AmiryxWindow {
inline SDL_HitTestResult Hit(int x,int y,int w,int h,int bar,int dragLeft,int dragRight,bool maximized) {
    if(x<0 || y<0 || x>=w || y>=h) return SDL_HITTEST_NORMAL;
    constexpr int edge=6;
    if(!maximized) {
        const bool left=x<edge, right=x>=w-edge, top=y<edge, bottom=y>=h-edge;
        if(top) return left?SDL_HITTEST_RESIZE_TOPLEFT:right?SDL_HITTEST_RESIZE_TOPRIGHT:SDL_HITTEST_RESIZE_TOP;
        if(bottom) return left?SDL_HITTEST_RESIZE_BOTTOMLEFT:right?SDL_HITTEST_RESIZE_BOTTOMRIGHT:SDL_HITTEST_RESIZE_BOTTOM;
        if(left) return SDL_HITTEST_RESIZE_LEFT;
        if(right) return SDL_HITTEST_RESIZE_RIGHT;
    }
    return y<bar && x>=dragLeft && x<dragRight ? SDL_HITTEST_DRAGGABLE : SDL_HITTEST_NORMAL;
}
class Chrome {
public:
    bool enable(SDL_Window* window) {
        SDL_SysWMinfo info;
        SDL_VERSION(&info.version);
        if(!SDL_GetWindowWMInfo(window,&info)) return false;
#ifdef _WIN32
        if(info.subsystem!=SDL_SYSWM_WINDOWS || !info.info.win.window) return false;
        win_=info.info.win.window;
#elif defined(SDL_VIDEO_DRIVER_X11)
        if(info.subsystem!=SDL_SYSWM_X11) return false;
        lib_=SDL_LoadObject("libXext.so.6");
        if(!lib_) return false;
        using Query=Bool(*)(Display*,int*,int*);
        auto query=reinterpret_cast<Query>(SDL_LoadFunction(lib_,"XShapeQueryExtension"));
        rectangles_=reinterpret_cast<Rectangles>(SDL_LoadFunction(lib_,"XShapeCombineRectangles"));
        mask_=reinterpret_cast<Mask>(SDL_LoadFunction(lib_,"XShapeCombineMask"));
        int event=0,error=0;
        if(!query || !rectangles_ || !mask_ || !query(info.info.x11.display,&event,&error)) {
            SDL_UnloadObject(lib_);lib_=nullptr;return false;
        }
        display_=info.info.x11.display;
        xid_=info.info.x11.window;
#else
        return false;
#endif
        if(SDL_SetWindowHitTest(window,&Chrome::hit,this)<0) {
            close();
            return false;
        }
        window_=window;
        SDL_SetWindowBordered(window_,SDL_FALSE);
        update();
        return true;
    }

    bool active() const { return window_!=nullptr; }
    void dragZone(int bar,int left,int right) { bar_=bar; left_=left; right_=right; }

    void update() {
        if(!active()) return;
        int w=0,h=0;SDL_GetWindowSize(window_,&w,&h);
        const bool square=(SDL_GetWindowFlags(window_)&(SDL_WINDOW_MAXIMIZED|SDL_WINDOW_FULLSCREEN))!=0;
        if(w==width_ && h==height_ && square==square_) return;
        width_=w;height_=h;square_=square;
#ifdef _WIN32
        if(square) { SetWindowRgn(win_,nullptr,TRUE); return; }
        RECT r{};
        if(!GetWindowRect(win_,&r))return;
        using Dpi=UINT(WINAPI*)(HWND);
        const HMODULE user=GetModuleHandleW(L"user32.dll");
        const auto address=user?GetProcAddress(user,"GetDpiForWindow"):nullptr;
        // Byte-copy FARPROC to avoid incompatible function-type casts under MinGW -Werror.
        Dpi dpi{};static_assert(sizeof dpi==sizeof address,"Windows pointer sizes");std::memcpy(&dpi,&address,sizeof dpi);
        const float scale=dpi ? dpi(win_)/96.f : 1.f;
        const int corners=std::max(2,int(24*scale));
        HRGN region=CreateRoundRectRgn(0,0,r.right-r.left+1,r.bottom-r.top+1,corners,corners);
        if(region && !SetWindowRgn(win_,region,TRUE))DeleteObject(region);
#elif defined(SDL_VIDEO_DRIVER_X11)
        // X Shape extension: ShapeBounding=0, ShapeSet=0, Unsorted=0.
        constexpr int radius=12;
        if(square || w<2*radius || h<2*radius || w>30000 || h>30000) {
            mask_(display_,xid_,0,0,0,0,0);
            return;
        }
        std::array<XRectangle,2*radius+1> rects{};
        auto rectangle=[](int x,int y,int width,int height) {
            return XRectangle{short(x),short(y),static_cast<unsigned short>(width),static_cast<unsigned short>(height)};
        };
        for(int y=0;y<radius;++y) {
            const float dy=radius-y-.5f;
            const int inset=int(std::ceil(radius-std::sqrt(radius*radius-dy*dy)));
            rects[size_t(y)]=rectangle(inset,y,w-2*inset,1);
            rects[size_t(radius+1+y)]=rectangle(inset,h-y-1,w-2*inset,1);
        }
        rects[radius]=rectangle(0,radius,w,h-2*radius);
        rectangles_(display_,xid_,0,0,0,rects.data(),int(rects.size()),0,0);
#endif
    }

    void close() {
        if(window_) SDL_SetWindowHitTest(window_,nullptr,nullptr);
        window_=nullptr;
#if !defined(_WIN32) && defined(SDL_VIDEO_DRIVER_X11)
        if(lib_) SDL_UnloadObject(lib_);
        lib_=nullptr;
#endif
    }

private:
    static SDL_HitTestResult SDLCALL hit(SDL_Window* window,const SDL_Point* p,void* context) {
        const auto& chrome=*static_cast<const Chrome*>(context);
        int w=0,h=0;SDL_GetWindowSize(window,&w,&h);
        return Hit(p->x,p->y,w,h,chrome.bar_,chrome.left_,chrome.right_,
                   (SDL_GetWindowFlags(window)&(SDL_WINDOW_MAXIMIZED|SDL_WINDOW_FULLSCREEN))!=0);
    }
    SDL_Window* window_=nullptr;
    int width_=0,height_=0,bar_=0,left_=0,right_=0;
    bool square_=false;
#ifdef _WIN32
    HWND win_=nullptr;
#elif defined(SDL_VIDEO_DRIVER_X11)
    using Rectangles=void(*)(Display*,Window,int,int,int,XRectangle*,int,int,int);
    using Mask=void(*)(Display*,Window,int,int,int,Pixmap,int);
    void* lib_=nullptr;
    Display* display_=nullptr;
    Window xid_=0;
    Rectangles rectangles_=nullptr;
    Mask mask_=nullptr;
#endif
};
} // namespace AmiryxWindow
