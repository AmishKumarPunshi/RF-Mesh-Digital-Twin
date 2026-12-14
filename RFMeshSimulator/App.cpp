#include <afxwin.h>
#include <gdiplus.h>
#include "Campus.h"
#pragma comment(lib,"gdiplus.lib")
using namespace Gdiplus;

struct Map {
    int x, y, size;
    int X(double v) const { return x+int(v*size/rf::side); }
    int Y(double v) const { return y+size-int(v*size/rf::side); }
};

class Main : public CDialog {
public:
    Main() : CDialog(100) {}
    rf::Config config;
    rf::Campus world{config};
    BOOL OnInitDialog() override {
        CDialog::OnInitDialog();
        SetTimer(1,30,nullptr);
        return TRUE;
    }
    afx_msg void OnTimer(UINT_PTR) {
        world.move(.03);
        Invalidate(FALSE);
    }
    afx_msg BOOL OnEraseBkgnd(CDC*) { return TRUE; }
    void draw(Graphics& g, Map m) {
        g.Clear(Color(241,245,249));
        SolidBrush ground(Color(253,254,255)), ink(Color(37,55,80)), grey(Color(115,161,171,187));
        Pen grid(Color(219,227,236)), outline(Color(130,146,167));
        g.FillRectangle(&ground,m.x,m.y,m.size,m.size);
        for (int i=0;i<=1000;i+=100) {
            g.DrawLine(&grid,m.X(i),m.y,m.X(i),m.y+m.size);
            g.DrawLine(&grid,m.x,m.Y(i),m.x+m.size,m.Y(i));
        }
        Font font(L"Segoe UI",12,FontStyleBold,UnitPixel);
        for (auto& b : rf::campus) {
            Rect box(m.X(b.left),m.Y(b.high),m.X(b.right)-m.X(b.left),m.Y(b.low)-m.Y(b.high));
            g.FillRectangle(&grey,box);
            g.DrawRectangle(&outline,box);
            g.DrawString(b.name,-1,&font,PointF(float(box.X),float(box.GetBottom())),&ink);
        }
        g.SetSmoothingMode(SmoothingModeAntiAlias);
        SolidBrush gold(Color(238,162,21));
        for (auto& n : world.nodes) {
            int x=m.X(n.pos.x), y=m.Y(n.pos.y);
            if (n.tower) g.FillRectangle(&gold,x-6,y-6,12,12);
            else g.FillEllipse(&ink,x-4,y-4,8,8);
        }
    }
    afx_msg void OnPaint() {
        CPaintDC screen(this);
        CRect r;
        GetClientRect(r);
        if (r.IsRectEmpty()) return;
        CDC dc;
        dc.CreateCompatibleDC(&screen);
        CBitmap bitmap;
        bitmap.CreateCompatibleBitmap(&screen,r.Width(),r.Height());
        auto old=dc.SelectObject(&bitmap);
        int side=std::min(r.Width(),r.Height())-24;
        {
            Graphics g(dc.GetSafeHdc());
            draw(g,{(r.Width()-side)/2,12,side});
        }
        screen.BitBlt(0,0,r.Width(),r.Height(),&dc,0,0,SRCCOPY);
        dc.SelectObject(old);
    }
    DECLARE_MESSAGE_MAP()
};
BEGIN_MESSAGE_MAP(Main,CDialog)
    ON_WM_TIMER()
    ON_WM_PAINT()
    ON_WM_ERASEBKGND()
END_MESSAGE_MAP()

class Application : public CWinApp {
    BOOL InitInstance() override {
        CWinApp::InitInstance();
        ULONG_PTR token{};
        GdiplusStartupInput input;
        if (GdiplusStartup(&token,&input,nullptr)!=Ok) return FALSE;
        {
            Main window;
            m_pMainWnd=&window;
            window.DoModal();
            m_pMainWnd=nullptr;
        }
        GdiplusShutdown(token);
        return FALSE;
    }
} application;
