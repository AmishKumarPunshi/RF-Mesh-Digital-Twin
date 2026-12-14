#include "Drawing.h"
#include <algorithm>
namespace ui {
using namespace Gdiplus;
using std::to_wstring;

void text(Graphics& g,int x,int y,const std::wstring& label,int size,Color color,bool bold,bool centre) {
    Font font(L"Segoe UI",float(size),bold ? FontStyleBold : FontStyleRegular,UnitPixel);
    SolidBrush brush(color);
    StringFormat format;
    if (centre) format.SetAlignment(StringAlignmentCenter);
    g.DrawString(label.c_str(),-1,&font,PointF(float(x),float(y)),&format,&brush);
}
int Display::pick(const rf::Simulation& s,Map m,CPoint mouse) const {
    int best=-1;
    double nearest=13;
    for (auto& n : s.world.nodes) {
        if (n.tower && !s.config.towers) continue;
        auto p=m.pixel(n.pos);
        double d=std::hypot(p.X-mouse.x,p.Y-mouse.y);
        if (d<nearest) { best=n.id; nearest=d; }
    }
    return best;
}

static Color reliability(double p) {
    return p>=.8 ? Color(28,155,101) : p>=.4 ? Color(211,146,13) : Color(215,55,61);
}
static void circle(Graphics& g,PointF p,float r,Color color) {
    SolidBrush brush(color);
    g.FillEllipse(&brush,p.X-r,p.Y-r,2*r,2*r);
}
static PointF mix(PointF a,PointF b,float t) {
    return {a.X+(b.X-a.X)*t,a.Y+(b.Y-a.Y)*t};
}

static Color gradient(double p,BYTE opacity) {
    return Color(opacity,BYTE(235*std::min(1.,2-2*p)),BYTE(195*std::min(1.,2*p)),40);
}
void Display::updateCoverage(const rf::Simulation& s) {
    if (!heat || (overlay && (s.config.frozen || s.now-sampled<500))) return;
    constexpr int cells=48;
    overlay=std::make_unique<Bitmap>(cells,cells,PixelFormat32bppARGB);
    for (int y=0;y<cells;++y) for (int x=0;x<cells;++x) {
        rf::Point p{(x+.5)*rf::side/cells,rf::side-(y+.5)*rf::side/cells};
        overlay->SetPixel(x,y,gradient(rf::coverage(p,s.world,s.config),opacity));
    }
    sampled=s.now;
}

void Display::campus(Graphics& g,const rf::Simulation& s,Map m) const {
    SolidBrush ground(Color(253,254,255)), grey(Color(110,147,161,179));
    Pen grid(Color(219,227,236)), outline(Color(130,146,167));
    g.FillRectangle(&ground,m.x,m.y,m.size,m.size);
    if (heat && overlay) {
        g.DrawImage(overlay.get(),m.x,m.y,m.size,m.size);
        int x=m.x+m.size-155;
        text(g,x,10,L"Best outgoing link",12,ink,true);
        for (int i=0;i<=150;++i) {
            Pen pen(gradient(i/150.,opacity));
            g.DrawLine(&pen,x+i,28,x+i,37);
        }
        text(g,x,38,L"0%             50%           100%",11);
    }
    for (int i=0;i<=1000;i+=100) {
        g.DrawLine(&grid,m.X(i),m.y,m.X(i),m.y+m.size);
        g.DrawLine(&grid,m.x,m.Y(i),m.x+m.size,m.Y(i));
    }
    for (auto& b : rf::campus) {
        Rect box(m.X(b.left),m.Y(b.high),m.X(b.right)-m.X(b.left),m.Y(b.low)-m.Y(b.high));
        g.FillRectangle(&grey,box);
        g.DrawRectangle(&outline,box);
        text(g,box.X+box.Width/2,box.GetBottom(),b.name,12,ink,true,true);
    }
    auto pos=[&](int id){ return m.pixel(s.world.nodes[id].pos); };
    if (links) {
        for (auto& list : s.radio.graph) for (auto& e : list) {
            auto a=pos(e.from), b=pos(e.to);
            auto col=reliability(e.p);
            Pen line(Color(84,col.GetR(),col.GetG(),col.GetB()));
            // Each half is coloured from its transmitter to the midpoint.
            g.DrawLine(&line,a,mix(a,b,.5f));
        }
    }
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    for (auto& n : s.world.nodes) {
        if (n.tower && !s.config.towers) continue;
        auto p=pos(n.id);
        if (n.id==source || n.id==target) {
            bool src=n.id==source;
            Color c=src ? Color(0,211,244) : Color(247,40,178);
            circle(g,p,17,Color(66,c.GetR(),c.GetG(),c.GetB()));
            circle(g,p,11,c);
            text(g,int(p.X),int(p.Y)+(src?-32:13),(src?L"S ":L"D ")+to_wstring(n.id),13,ink,true,true);
        }
        if (n.tower) {
            PointF pts[]={{p.X,p.Y-9},{p.X-8,p.Y+6},{p.X+8,p.Y+6}};
            SolidBrush gold(Color(250,178,23));
            Pen edge(Color(120,75,10),1.5f);
            g.FillPolygon(&gold,pts,3);
            g.DrawPolygon(&edge,pts,3);
        } else {
            circle(g,p,5,Color(255,255,255));
            circle(g,p,4,muted);
        }
    }
    for (auto& p : s.packets) {
        if (p.state==rf::State::Idle) continue;
        auto i=p.algorithm;
        auto at=[&](int id) {
            auto a=pos(id);
            a.X+=4*(int(i)-1);
            a.Y+=5*(int(i)-1);
            return a;
        };
        Pen trail(colors[i],2.6f), future(colors[i],1.6f);
        future.SetDashStyle(DashStyleDash);
        auto path=[&](const auto& nodes,Pen& pen) {
            for (size_t j=1;j<nodes.size();++j) g.DrawLine(&pen,at(nodes[j-1]),at(nodes[j]));
        };
        if (actual) path(p.visited,trail);
        if (planned && p.active()) path(p.plan,future);
        auto age=s.now-s.start;
        auto marker=at(p.current);
        if (p.hops()>0 && age-p.times.back()<30) {
            float r=6+float(age-p.times.back())*.45f;
            g.DrawEllipse(&trail,marker.X-r,marker.Y-r,r*2,r*2);
        }
        if (age-p.flash<35) {
            Pen red(Color(242,37,54),4);
            g.DrawLine(&red,at(p.failedFrom),at(p.failedTo));
        }
        if (p.sending()) {
            float t=float(p.age-p.sent)/(p.due-p.sent);
            marker=mix(marker,at(p.plan[1]),p.success?t:std::min(.65f,t));
        }
        circle(g,marker,5.5f,Color(255,255,255));
        circle(g,marker,4.3f,colors[i]);
    }
    int y=m.y+m.size+9;
    text(g,m.x,y,L"▲ Towers",12,Color(147,91,0),true);
    text(g,m.x+79,y,L"From node to midpoint",12);
    text(g,m.x+222,y,L"<40%",12,reliability(.1),true);
    text(g,m.x+272,y,L"40–79%",12,reliability(.6),true);
    text(g,m.x+338,y,L"≥80%",12,reliability(.9),true);
    text(g,m.x,y+19,L"Solid = travelled     Dashed = plan     Red flash = failed attempt",12,muted);
}

void Display::stats(Graphics& g,const rf::Simulation& s,int x) const {
    text(g,x,251,L"Live race",17,ink,true);
    const int offsets[]={0,72,144,179,211,242,278,316,354,402};
    const wchar_t* labels[]={L"Search",L"Status",L"ID",L"TTL",L"Hop",L"Try",L"RTX",L"Plan+",L"ms",L"CPU µs"};
    for (int j=0;j<10;++j) text(g,x+offsets[j],276,labels[j],12,muted,true);
    for (int i=0;i<3;++i) {
        auto& p=s.packets[i];
        int y=295+i*38;
        text(g,x,y,names[i],13,colors[i],true);
        text(g,x+72,y,states[int(p.state)],12);
        if (p.state==rf::State::Idle) continue;
        const int values[]={p.current,p.ttl,p.hops(),p.attempts,p.retransmissions,p.replans(),p.age,int(std::round(p.cpu))};
        for (int j=0;j<8;++j) text(g,x+offsets[j+2],y,to_wstring(values[j]),12);
        std::wstring log=L"Expanded "+to_wstring(p.expanded)+L"   Edges "+to_wstring(p.examined)+L"     Route ";
        size_t first=p.visited.size()>9?p.visited.size()-9:0;
        if (first) log+=L"… ";
        for (size_t j=first;j<p.visited.size();++j) log+=to_wstring(p.visited[j])+L" ";
        text(g,x+72,y+16,log,11,muted);
    }
    auto& node=s.world.nodes[hover<0?source:hover];
    CString line;
    line.Format(L"%s %d    (%.1f, %.1f) m    %s    %zu outgoing links",node.tower?L"Tower":L"Pager",node.id,
        node.pos.x,node.pos.y,node.indoor?L"Indoors":L"Outdoors",s.radio.graph[node.id].size());
    text(g,x,419,line.GetString(),13,ink,true);
    line.Format(L"Tx %.2g dBm    Gain %.2g dBi    |    Seed %u    |    %d pagers    |    TTL %d",
        node.power,node.gain,s.config.seed,s.config.population,s.config.ttl);
    text(g,x,440,line.GetString(),12,muted);
}
}
