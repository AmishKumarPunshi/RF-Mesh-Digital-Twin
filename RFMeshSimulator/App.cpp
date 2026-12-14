#include "Drawing.h"
#include "Settings.h"
#include <algorithm>
#pragma comment(lib,"gdiplus.lib")
#pragma comment(linker,"/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")
using namespace Gdiplus;
using ui::text;

enum Control { Source=300, Target, Random, Race, Pause, Clear, Reset, SettingsID,
               Freeze, Towers, Links, Planned, Actual, Heat, Rate, Last };
class Main : public CDialog {
public:
    Main() : CDialog(100) {}
    rf::Simulation sim;
    ui::Display view;
    std::mt19937 endpoints{71};
    bool paused=false, modal=false;
    int selecting=0;
    CButton buttons[Rate-Source];
    CComboBox rate;
    ULONGLONG last=0;
    double remainder=0;
    int panel=0;
    ui::Map map{};
    CButton& button(int id) { return buttons[id-Source]; }
    void place(int id,int x,int y,int width,int height=28) {
        GetDlgItem(id)->MoveWindow(panel+x,y,width,height);
    }
    void layout() {
        CRect r;
        GetClientRect(r);
        panel=r.Width()-480;
        int side=std::max(1,std::min(panel-53,r.Height()-128));
        map={(panel-16-side)/2,60+(r.Height()-128-side)/2,side};
        for (int i=0;i<8;++i) place(Source+i,(i%4)*116,60+34*(i/4),110);
        for (int i=0;i<6;++i) place(Freeze+i,(i%3)*155,144+30*(i/3),150);
        place(Rate,146,212,144,160);
        Invalidate(FALSE);
    }
    void sync() {
        bool busy=sim.racing();
        for (int id : {Source,Target,Random,Race,Reset,SettingsID,Freeze,Towers})
            button(id).EnableWindow(!busy);
        button(Pause).SetWindowText(paused?L"Resume":L"Pause");
        button(Freeze).SetCheck(sim.config.frozen);
        button(Towers).SetCheck(sim.config.towers);
        button(Links).SetCheck(view.links);
        button(Planned).SetCheck(view.planned);
        button(Actual).SetCheck(view.actual);
        button(Heat).SetCheck(view.heat);
        Invalidate(FALSE);
    }
    BOOL OnInitDialog() override {
        CDialog::OnInitDialog();
        const wchar_t* titles[]={L"Select source",L"Select dest.",L"Random pair",L"Start race",
            L"Pause",L"Clear race",L"Reset campus",L"Settings…",
            L"Freeze motion",L"Relay towers",L"RF links",L"Planned routes",L"Travelled routes",L"Heatmap"};
        for (int id=Source;id<Rate;++id) {
            button(id).Create(titles[id-Source],WS_CHILD|WS_VISIBLE|WS_TABSTOP|
                (id>=Freeze?BS_AUTOCHECKBOX:BS_PUSHBUTTON),CRect(),this,id);
            button(id).SetFont(GetFont());
        }
        rate.Create(WS_CHILD|WS_VISIBLE|WS_TABSTOP|CBS_DROPDOWNLIST,CRect(),this,Rate);
        rate.SetFont(GetFont());
        for (auto label : {L"0.05×  Slow",L"0.1×  Demo",L"0.5×",L"1×  Real time",L"4×  Fast"}) rate.AddString(label);
        rate.SetCurSel(1);
        SetWindowPos(nullptr,0,0,1150,720,SWP_NOMOVE|SWP_NOZORDER);
        CenterWindow();
        layout();
        sync();
        last=GetTickCount64();
        SetTimer(1,25,nullptr);
        return TRUE;
    }
    void OnOK() override {}
    afx_msg void OnGetMinMaxInfo(MINMAXINFO* info) {
        info->ptMinTrackSize={975,675};
    }
    afx_msg void OnSize(UINT type,int w,int h) {
        CDialog::OnSize(type,w,h);
        if (rate.GetSafeHwnd() && type!=SIZE_MINIMIZED) layout();
    }
    void clearRace() {
        sim.cancel();
        sim.packets={};
    }
    void validatePair() {
        int count=sim.config.population+(sim.config.towers?3:0);
        if (view.source>=count) view.source=0;
        if (view.target>=count || view.source==view.target) view.target=(view.source+1)%count;
        view.hover=-1;
    }
    BOOL OnCommand(WPARAM w,LPARAM l) override {
        int id=LOWORD(w);
        if (id<Source || id>=Last) return CDialog::OnCommand(w,l);
        auto& c=sim.config;
        if (id!=Rate) selecting=0;
        switch (id) {
        case Source: case Target: selecting=id; break;
        case Random: {
            clearRace();
            int count=c.population+(c.towers?3:0);
            std::uniform_int_distribution<int> pick(0,count-1);
            view.source=pick(endpoints);
            do { view.target=pick(endpoints); } while (view.source==view.target);
            break;
        }
        case Race: sim.race(view.source,view.target); paused=false; break;
        case Pause: paused=!paused; break;
        case Clear: clearRace(); break;
        case SettingsID:
            modal=true;
            if (settings(this,c)) { sim=rf::Simulation(c); validatePair(); }
            modal=false;
            break;
        case Reset: sim=rf::Simulation(c); validatePair(); break;
        case Freeze: c.frozen=!c.frozen; break;
        case Towers:
            clearRace();
            c.towers=!c.towers;
            validatePair();
            sim.radio.refresh(sim.world,c,false);
            break;
        case Links: view.links=!view.links; break;
        case Planned: view.planned=!view.planned; break;
        case Actual: view.actual=!view.actual; break;
        case Heat: view.heat=!view.heat; break;
        }
        if (id==Towers || id==Reset || id==SettingsID || id==Heat || id==Freeze) view.overlay.reset();
        view.updateCoverage(sim);
        last=GetTickCount64();
        sync();
        return TRUE;
    }
    afx_msg void OnMouseMove(UINT,CPoint pt) {
        int hover=view.pick(sim,map,pt);
        if (hover!=view.hover) { view.hover=hover; Invalidate(FALSE); }
    }
    afx_msg void OnLButtonDown(UINT,CPoint pt) {
        int id=view.pick(sim,map,pt);
        if (id<0 || !selecting) return;
        if (id==(selecting==Source?view.target:view.source)) {
            MessageBeep(MB_ICONWARNING);
            return;
        }
        clearRace();
        (selecting==Source?view.source:view.target)=id;
        selecting=0;
        sync();
    }
    afx_msg void OnTimer(UINT_PTR) {
        auto now=GetTickCount64();
        int delta=int(std::min<ULONGLONG>(now-last,150));
        last=now;
        if (paused || modal) return;
        const double speed[]={.05,.1,.5,1,4};
        remainder+=delta*speed[std::max(0,rate.GetCurSel())];
        bool active=sim.racing();
        sim.advance(int(remainder));
        if (!IsIconic()) view.updateCoverage(sim);
        remainder-=int(remainder);
        if (active && !sim.racing()) sync();
        if (!IsIconic()) Invalidate(FALSE);
    }
    afx_msg BOOL OnEraseBkgnd(CDC*) { return TRUE; }
    void draw(Graphics& g) {
        g.Clear(ui::pale);
        g.SetTextRenderingHint(TextRenderingHintClearTypeGridFit);
        SolidBrush white(Color(255,255,255));
        g.FillRectangle(&white,panel-16,0,496,4000);
        text(g,map.x,10,L"RF Mesh   /   Campus",21,ui::ink,true);
        text(g,map.x,37,L"1 km × 1 km    •    100 m grid    •    "+std::to_wstring(sim.now)+L" ms"+(paused?L"    PAUSED":L""),13,ui::muted);
        view.campus(g,sim,map);
        text(g,panel,10,L"Source  "+std::to_wstring(view.source),17,Color(0,123,151),true);
        text(g,panel+151,10,L"Destination  "+std::to_wstring(view.target),17,Color(180,20,121),true);
        text(g,panel,35,selecting==Source?L"Click a source on the map.":selecting==Target?
            L"Click a destination on the map.":L"Hover over a pager or tower to inspect it.",13,ui::muted);
        text(g,panel,214,L"Animation speed",13,ui::ink,true);
        view.stats(g,sim,panel);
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
        {
            Graphics g(dc.GetSafeHdc());
            draw(g);
        }
        screen.BitBlt(0,0,r.Width(),r.Height(),&dc,0,0,SRCCOPY);
        dc.SelectObject(old);
    }
    DECLARE_MESSAGE_MAP()
};
BEGIN_MESSAGE_MAP(Main,CDialog)
    ON_WM_SIZE()
    ON_WM_GETMINMAXINFO()
    ON_WM_MOUSEMOVE()
    ON_WM_LBUTTONDOWN()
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
