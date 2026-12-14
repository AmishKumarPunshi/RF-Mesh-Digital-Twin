#pragma once
#include <afxwin.h>
#include <gdiplus.h>
#include "Simulation.h"
#include <string>
#include <memory>
#include <optional>

namespace ui {
using Gdiplus::Color;
using Gdiplus::Graphics;
using Gdiplus::PointF;
inline const Color ink(25,47,72), muted(71,94,119), pale(239,244,249);
inline const Color colors[]={Color(18,104,235),Color(213,91,0),Color(0,137,91)};
inline const wchar_t* names[]={L"Dijkstra",L"Greedy",L"Widest"};
inline const wchar_t* states[]={L"Idle",L"Planning",L"Sending",L"Retrying",L"Waiting",L"Delivered",L"TTL limit",L"Timed out",L"Cancelled"};
void text(Graphics& g,int x,int y,const std::wstring& label,int size=13,
          Color color=ink,bool bold=false,bool centre=false);
struct Map {
    int x, y, size;
    int X(double v) const { return x+int(v*size/rf::side); }
    int Y(double v) const { return y+size-int(v*size/rf::side); }
    PointF pixel(rf::Point p) const { return {float(X(p.x)),float(Y(p.y))}; }
};
struct Display {
    int source=0,target=20,hover=-1;
    bool links=false,planned=true,actual=true;
    bool heat=false;
    BYTE opacity=128;
    std::unique_ptr<Gdiplus::Bitmap> overlay,pending;
    std::optional<rf::Campus> snapshot;
    int nextRow=0;
    int64_t sampled=0;
    void resetCoverage();
    bool updateCoverage(const rf::Simulation& sim);
    int pick(const rf::Simulation& s,Map m,CPoint mouse) const;
    void campus(Graphics& g,const rf::Simulation& s,Map m) const;
    void stats(Graphics& g,const rf::Simulation& s,int x) const;
};
}
