#include "Drawing.h"
#include "Settings.h"
#include "Analysis.h"
#include <future>
#include <algorithm>
#include <chrono>
#pragma comment(lib,"gdiplus.lib")
#pragma comment(linker,"/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")
using namespace Gdiplus;
using ui::text;

enum Control { Source=300, Target, Random, Race, Pause, Clear, Reset, SettingsID,
               Freeze, Towers, Links, Planned, Actual, Heat, Rate, Opacity, Last };
enum BenchControl { ModeID=400, CountID, PairID, LayoutID, RunID, StopID, ResultsID };
class Main : public CDialog {
public:
    Main() : CDialog(100) {}
    rf::Simulation sim;
    ui::Display view;
    std::mt19937 endpoints{sim.config.seed ^ 0xbac12545};
    bool paused=false, modal=false;
    int selecting=0;
    CButton buttons[Rate-Source];
    CComboBox rate;
    CComboBox opacity;
    CComboBox modes;
    CEdit trialCount;
    CButton benchButtons[5];
    rf::Progress progress;
    std::future<rf::Results> worker;
    rf::Results results;
    std::array<rf::Packet,3> history;
    int requested=0;
    bool cancelled=false;
    ~Main() override {
        progress.stop=true;
        if (worker.valid()) worker.wait();
    }
    ULONGLONG last=0;
    double remainder=0;
    int panel=0;
    ui::Map map{};
    CButton& button(int id) { return buttons[id-Source]; }
    void place(int id,int x,int y,int width,int height=28) {
        GetDlgItem(id)->SetWindowPos(nullptr,panel+x,y,width,height,
            SWP_NOZORDER|SWP_NOACTIVATE|SWP_NOCOPYBITS|SWP_NOREDRAW);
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
        place(Opacity,389,212,69,110);
        place(ModeID,0,493,203,140);
        place(CountID,277,493,90,24);
        place(PairID,0,523,180);
        place(LayoutID,198,523,231);
        place(RunID,0,557,145);
        place(StopID,154,557,107);
        place(ResultsID,270,557,188);
        RedrawWindow(nullptr,nullptr,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN);
    }
    void sync() {
        bool running=worker.valid();
        bool busy=sim.racing() || running;
        for (int id=Source;id<Last;++id) GetDlgItem(id)->EnableWindow(!running);
        for (int id=ModeID;id<=RunID;++id) GetDlgItem(id)->EnableWindow(!busy);
        GetDlgItem(StopID)->EnableWindow(running && !progress.stop);
        GetDlgItem(ResultsID)->EnableWindow(!busy && (!results.trials.empty() || !history[0].times.empty()));
        for (int id : {Source,Target,Random,Race,Reset,SettingsID,Freeze,Towers})
            button(id).EnableWindow(!busy);
        button(Pause).SetWindowText(paused?L"Resume":L"Pause");
        button(Freeze).SetCheck(sim.config.frozen);
        button(Towers).SetCheck(sim.config.towers);
        button(Links).SetCheck(view.links);
        button(Planned).SetCheck(view.planned);
        button(Actual).SetCheck(view.actual);
        button(Heat).SetCheck(view.heat);
        opacity.EnableWindow(view.heat && !running);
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
        DWORD style=WS_CHILD|WS_VISIBLE|WS_TABSTOP;
        modes.Create(style|CBS_DROPDOWNLIST,CRect(),this,ModeID);
        for (auto label : {L"Deterministic baseline",L"Static stochastic",L"Dynamic stochastic"}) modes.AddString(label);
        modes.SetCurSel(2);
        modes.SetFont(GetFont());
        trialCount.Create(style|ES_NUMBER|WS_BORDER|ES_AUTOHSCROLL,CRect(),this,CountID);
        trialCount.SetFont(GetFont());
        trialCount.SetWindowText(L"1000");
        const wchar_t* labels[]={L"Random endpoints",L"Random initial positions",L"Run benchmark",L"Cancel",L"Results and CSV…"};
        for (int id=PairID;id<=ResultsID;++id) {
            auto& b=benchButtons[id-PairID];
            b.Create(labels[id-PairID],style|(id<RunID?BS_AUTOCHECKBOX:BS_PUSHBUTTON),CRect(),this,id);
            b.SetFont(GetFont());
        }
        rate.Create(style|CBS_DROPDOWNLIST,CRect(),this,Rate);
        rate.SetFont(GetFont());
        for (auto label : {L"0.05×  Slow",L"0.1×  Demo",L"0.5×",L"1×  Real time",L"4×  Fast"}) rate.AddString(label);
        rate.SetCurSel(1);
        opacity.Create(style|CBS_DROPDOWNLIST,CRect(),this,Opacity);
        opacity.SetFont(GetFont());
        for (auto label : {L"25%",L"50%",L"75%"}) opacity.AddString(label);
        opacity.SetCurSel(1);
        SetWindowPos(nullptr,0,0,1150,720,SWP_NOMOVE|SWP_NOZORDER);
        CenterWindow();
        layout();
        sync();
        last=GetTickCount64();
        SetTimer(1,25,nullptr);
        return TRUE;
    }
    void OnOK() override {}
    void OnCancel() override {
        progress.stop=true;
        KillTimer(1);
        CDialog::OnCancel();
    }
    void runBenchmark() {
        double n;
        modal=true;
        bool valid=readNumber(*this,CountID,1,100000,true,n);
        modal=false;
        if (!valid) return;
        selecting=0;
        requested=int(n);
        progress.completed=0;
        progress.stop=false;
        cancelled=false;
        rf::Experiment options{requested,view.source,view.target,rf::Mode(modes.GetCurSel()),
            benchButtons[0].GetCheck()!=0,benchButtons[1].GetCheck()!=0};
        try {
            worker=std::async(std::launch::async,rf::benchmark,sim,options,std::ref(progress));
        } catch (const std::exception&) {
            MessageBox(L"Could not start the worker thread.",L"Benchmark",MB_ICONERROR);
        }
        sync();
    }
    void pollBenchmark() {
        if (worker.wait_for(std::chrono::seconds(0))==std::future_status::ready) {
            try {
                auto outcome=worker.get();
                cancelled=progress.stop;
                if (!cancelled) results=std::move(outcome);
            } catch (const std::exception&) {
                MessageBox(L"Experiment interrupted. Previous results retained.",L"Benchmark",MB_ICONERROR);
            }
            sync();
        }
        Invalidate(FALSE);
    }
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
    void resetCampus() {
        sim=rf::Simulation(sim.config);
        endpoints.seed(sim.config.seed ^ 0xbac12545);
        remainder=0;
        validatePair();
    }
    BOOL OnCommand(WPARAM w,LPARAM l) override {
        int id=LOWORD(w);
        // Focus and dropdown notifications must not perform an action or
        // re-enter sync() when the worker disables a focused control.
        if (id==Rate || id==Opacity) {
            if (HIWORD(w)!=CBN_SELCHANGE) return TRUE;
        } else if (HIWORD(w)!=BN_CLICKED) return CDialog::OnCommand(w,l);
        if (id==StopID) { progress.stop=true; sync(); return TRUE; }
        if (id==RunID && !worker.valid()) { runBenchmark(); return TRUE; }
        if (id==ResultsID) {
            modal=true;
            showResults(this,results,history);
            modal=false;
            last=GetTickCount64();
            return TRUE;
        }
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
            if (settings(this,c)) resetCampus();
            modal=false;
            break;
        case Reset: resetCampus(); break;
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
        case Opacity:
            view.opacity=BYTE(64*(1+opacity.GetCurSel()));
            view.resetCoverage();
            break;
        }
        if (id==Towers || id==Reset || id==SettingsID || id==Heat || id==Freeze) view.resetCoverage();
        last=GetTickCount64();
        sync();
        return TRUE;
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
    afx_msg void OnTimer(UINT_PTR timer) {
        if (timer!=1) { CDialog::OnTimer(timer); return; }
        auto now=GetTickCount64();
        int delta=int(std::min<ULONGLONG>(now-last,150));
        last=now;
        if (worker.valid()) { pollBenchmark(); return; }
        if (modal) return;
        if (!paused) {
            const double speed[]={.05,.1,.5,1,4};
            remainder+=delta*speed[std::max(0,rate.GetCurSel())];
            bool active=sim.racing();
            // A slow graph rebuild must not cause a bigger catch-up burst
            // on every tick. Slow playback under load, never skip events.
            auto deadline=std::chrono::steady_clock::now()+std::chrono::milliseconds(12);
            while (remainder>=1) {
                int step=std::min({int(remainder),10,sim.untilRefresh});
                sim.advance(step);
                remainder-=step;
                if (std::chrono::steady_clock::now()>=deadline) {
                    remainder-=int(remainder);
                    break;
                }
            }
            if (active && !sim.racing()) { history=sim.packets; sync(); }
        }
        if (IsIconic()) return;
        CPoint pt;
        int hover=-1;
        if (::GetCursorPos(&pt) && ::WindowFromPoint(pt)==m_hWnd) {
            ScreenToClient(&pt);
            hover=view.pick(sim,map,pt);
        }
        bool refreshed=view.updateCoverage(sim);
        if (!paused || refreshed || hover!=view.hover) Invalidate(FALSE);
        view.hover=hover;
    }
    afx_msg BOOL OnEraseBkgnd(CDC*) { return TRUE; }
    void draw(Graphics& g) {
        g.Clear(ui::pale);
        g.SetTextRenderingHint(TextRenderingHintClearTypeGridFit);
        SolidBrush white(Color(255,255,255));
        g.FillRectangle(&white,panel-16,0,496,4000);
        text(g,map.x,10,L"RF Mesh   /   Campus",21,ui::ink,true);
        text(g,map.x,37,L"1 km × 1 km    •    100 m grid    •    "+std::to_wstring(sim.now)+L" ms"+(paused?L"    PAUSED":L""),13,ui::muted);
        if (worker.valid()) {
            int done=progress.completed;
            int width=map.size-52, x=map.x+26,y=map.y+map.size/2-52;
            text(g,x,y,progress.stop?L"Cancelling…":L"Running benchmark",23,ui::ink,true);
            SolidBrush track(Color(206,220,233)),fill(ui::colors[0]);
            g.FillRectangle(&track,x,y+48,width,9);
            g.FillRectangle(&fill,x,y+48,width*done/requested,9);
            text(g,x,y+74,std::to_wstring(done)+L" / "+std::to_wstring(requested)+L" trials    •    "+
                std::to_wstring(100*done/requested)+L"%    •    Campus paused",15);
        } else view.campus(g,sim,map);
        text(g,panel,10,L"Source  "+std::to_wstring(view.source),17,Color(0,123,151),true);
        text(g,panel+151,10,L"Destination  "+std::to_wstring(view.target),17,Color(180,20,121),true);
        text(g,panel,35,selecting==Source?L"Click a source on the map.":selecting==Target?
            L"Click a destination on the map.":L"Hover over a pager or tower to inspect it.",13,ui::muted);
        text(g,panel,214,L"Animation speed",13,ui::ink,true);
        text(g,panel+307,214,L"Heat opacity",12,ui::muted);
        view.stats(g,sim,panel);
        text(g,panel,466,L"Monte Carlo benchmark",17,ui::ink,true);
        text(g,panel+216,495,L"Trials",13);
        text(g,panel,595,worker.valid()?L"Calculating trials. Cancel to return to the live campus.":
            cancelled?L"Cancelled. Previous results retained.":
            !results.trials.empty()?std::to_wstring(results.trials.size())+L" trials complete. Open results to view charts or export.":
            L"Uses the current pair and layout unless randomized.",12,ui::muted);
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
