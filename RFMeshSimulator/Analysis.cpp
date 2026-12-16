#include "Analysis.h"
#include <afxdlgs.h>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace {
using namespace Gdiplus;
using namespace ui;
using std::to_wstring;
std::wstring number(double value,int places=1) {
    std::wostringstream out;
    out<<std::fixed<<std::setprecision(places)<<value;
    return out.str();
}

class Analysis : public CDialog {
    const rf::Results& data;
    const std::array<rf::Packet,3>& race;
public:
    Analysis(CWnd* owner,const rf::Results& results,const std::array<rf::Packet,3>& packets)
        :CDialog(102,owner),data(results),race(packets) {}
    BOOL OnInitDialog() override {
        CDialog::OnInitDialog();
        SetWindowPos(nullptr,0,0,1050,665,SWP_NOMOVE|SWP_NOZORDER);
        CenterWindow();
        GetDlgItem(601)->MoveWindow(565,580,165,31);
        GetDlgItem(602)->MoveWindow(740,580,165,31);
        GetDlgItem(IDOK)->MoveWindow(918,580,100,31);
        for (int id : {601,602}) GetDlgItem(id)->EnableWindow(!data.trials.empty());
        return TRUE;
    }
    BOOL OnCommand(WPARAM w,LPARAM l) override {
        int id=LOWORD(w);
        if (id!=601 && id!=602) return CDialog::OnCommand(w,l);
        bool raw=id==602;
        CFileDialog save(FALSE,L"csv",raw?L"rf_trials.csv":L"rf_summary.csv",
            OFN_OVERWRITEPROMPT|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR,L"CSV files (*.csv)|*.csv||",this);
        if (save.DoModal()==IDOK) {
            std::ofstream out(std::filesystem::path(save.GetPathName().GetString()));
            data.csv(out,raw);
            out.close();
            if (!out) MessageBox(L"Could not write the entire CSV. Check the location and free space.",L"Export",MB_ICONERROR);
        }
        return TRUE;
    }
    void bars(Graphics& g,int x,bool rates) {
        text(g,x,58,rates?L"Delivery success (%)":L"Mean successful latency (ms)",15,ink,true);
        double limit=rates?100:4;
        if (!rates) for (auto& a : data.stats) limit=std::max(limit,a.mean*1.15);
        Pen grid(Color(204,215,228));
        for (int j=0;j<=4;++j) {
            int y=245-35*j;
            g.DrawLine(&grid,x+43,y,x+254,y);
            text(g,x+18,y-8,number(limit*j/4,0),11,muted,false,true);
        }
        for (int i=0;i<3;++i) {
            int cx=x+77+70*i;
            auto& a=data.stats[i];
            text(g,cx,250,names[i],12,colors[i],true,true);
            if (!rates && !a.delivered) { text(g,cx,205,L"N/A",13,muted,true,true); continue; }
            double value=rates?a.rate:a.mean;
            int h=int(140*value/limit);
            SolidBrush brush(colors[i]);
            g.FillRectangle(&brush,cx-19,245-h,38,h);
            int labelY=245-h;
            if (rates) {
                Pen interval(ink,1.5f);
                int top=245-int(1.4*a.high), bottom=245-int(1.4*a.low);
                g.DrawLine(&interval,cx,top,cx,bottom);
                for (int y : {top,bottom}) g.DrawLine(&interval,cx-6,y,cx+6,y);
                labelY=top;
            }
            text(g,cx,labelY-20,number(value),12,ink,true,true);
        }
    }
    void history(Graphics& g) {
        text(g,18,306,L"Last live race   /   Cumulative simulated latency (ms)",16,ink,true);
        if (race[0].times.empty()) {
            text(g,18,350,L"Finish a live race to plot the successful hops.",14,muted);
            return;
        }
        text(g,18,332,L"Source "+to_wstring(race[0].source)+L"   →   "+to_wstring(race[0].target)+
            L"      Points include waiting and retry time.",12,muted);
        int hops=1,limit=4;
        for (auto& p : race) {
            hops=std::max(hops,p.hops());
            limit=std::max(limit,p.times.back());
        }
        Pen grid(Color(204,215,228));
        for (int j=0;j<=4;++j) {
            int y=510-j*35;
            text(g,37,y-8,number(limit*j/4.,0),12,muted,false,true);
            g.DrawLine(&grid,68,y,536,y);
        }
        int tick=(hops+11)/12;
        for (int j=0;j<=hops;++j) if (j==hops || (j%tick==0 && hops-j>=tick))
            text(g,68+j*468/hops,515,to_wstring(j),12,muted,false,true);
        text(g,300,535,L"Successful hop index",13,ink,true,true);
        for (int i=0;i<3;++i) {
            auto& p=race[i];
            Pen stroke(colors[i],float(5-2*i));
            if (i==1) stroke.SetDashStyle(DashStyleDash);
            SolidBrush brush(colors[i]);
            int x=68,y=510;
            for (int j=0;j<=p.hops();++j) {
                int nextX=68+j*468/hops, nextY=510-p.times[j]*140/limit;
                if (j) g.DrawLine(&stroke,x,y,nextX,nextY);
                int r=6-2*i;
                g.FillEllipse(&brush,nextX-r,nextY-r,2*r,2*r);
                x=nextX;
                y=nextY;
            }
            text(g,18+178*i,565,std::wstring(names[i])+L"  ·  "+states[int(p.state)],13,colors[i],true);
            text(g,18+178*i,586,to_wstring(p.hops())+L" hops   /   "+to_wstring(p.age)+L" ms",12,muted);
        }
    }
    void table(Graphics& g) {
        text(g,565,57,L"Comparison",16,ink,true);
        for (int i=0;i<3;++i) text(g,783+92*i,60,names[i],13,colors[i],true,true);
        int y=85;
        SolidBrush stripe(pale);
        auto row=[&](const wchar_t* label,auto format) {
            if ((y-85)%42==0) g.FillRectangle(&stripe,560,y,461,21);
            text(g,566,y+1,label,13);
            for (int i=0;i<3;++i) text(g,783+92*i,y+1,format(data.stats[i]),13,ink,false,true);
            y+=21;
        };
        row(L"Successes (latency n)",[](auto& a){return to_wstring(a.delivered);});
        row(L"Failures",[&](auto& a){return to_wstring(data.trials.size()-a.delivered);});
        row(L"Success (%)",[](auto& a){return number(a.rate,2);});
        row(L"Wilson 95% CI (%)",[](auto& a){return number(a.low)+L"–"+number(a.high);});
        row(L"Mean (ms)",[](auto& a){return a.delivered?number(a.mean):L"N/A";});
        row(L"Median (ms)",[](auto& a){return a.delivered?number(a.median):L"N/A";});
        row(L"Std. deviation (ms)",[](auto& a){return a.delivered?number(a.sd):L"N/A";});
        row(L"95th percentile (ms)",[](auto& a){return a.delivered?number(a.p95):L"N/A";});
        row(L"Mean successful hops",[](auto& a){return number(a.hops,2);});
        row(L"Mean attempts",[](auto& a){return number(a.attempts,2);});
        row(L"Mean failed attempts",[](auto& a){return number(a.failed,2);});
        row(L"Mean retransmissions",[](auto& a){return number(a.rtx,2);});
        row(L"Mean replans",[](auto& a){return number(a.replans,2);});
        row(L"Mean search CPU (µs)",[](auto& a){return number(a.cpu,2);});
        row(L"Mean expanded",[](auto& a){return number(a.expanded);});
        row(L"Mean examined edges",[](auto& a){return number(a.examined);});
        row(L"Outright wins",[](auto& a){return to_wstring(a.wins);});
        row(L"Win % of all trials",[](auto& a){return number(a.winRate,2);});
        row(L"Tied first",[](auto& a){return to_wstring(a.ties);});
        row(L"TTL exhausted",[](auto& a){return to_wstring(a.exhausted);});
        row(L"Lifetime expired",[](auto& a){return to_wstring(a.expired);});
        text(g,565,542,L"Tied races  "+to_wstring(data.tied)+L"       All failed  "+to_wstring(data.allFailed),13,ink,true);
    }
    afx_msg void OnPaint() {
        CPaintDC dc(this);
        Graphics g(dc.GetSafeHdc());
        g.Clear(Color(255,255,255));
        g.SetSmoothingMode(SmoothingModeAntiAlias);
        g.SetTextRenderingHint(TextRenderingHintClearTypeGridFit);
        if (data.trials.empty()) text(g,18,16,L"Run a benchmark for comparison statistics and CSV export.",16,muted);
        else {
            const wchar_t* mode[]={L"Deterministic baseline",L"Static stochastic",L"Dynamic stochastic"};
            auto& o=data.options;
            std::wstring pair=o.randomPair ? L"random pairs":to_wstring(o.source)+L" → "+to_wstring(o.target);
            text(g,18,13,std::wstring(mode[o.mode])+L"    /    "+to_wstring(data.trials.size())+
                L" trials    /    "+pair+L"    /    Seed "+to_wstring(data.config.seed)+
                (o.randomLayout?L"    /    New layouts":L"    /    Snapshot "+to_wstring(data.snapshot)+L" ms"),17,ink,true);
            bars(g,14,false);
            bars(g,282,true);
            text(g,18,275,L"Lower latency is faster. Higher delivery is better. Whiskers show Wilson 95% intervals.",12,muted);
            table(g);
        }
        history(g);
    }
    DECLARE_MESSAGE_MAP()
};
BEGIN_MESSAGE_MAP(Analysis,CDialog)
    ON_WM_PAINT()
END_MESSAGE_MAP()
}
void showResults(CWnd* owner,const rf::Results& results,const std::array<rf::Packet,3>& race) {
    Analysis(owner,results,race).DoModal();
}
