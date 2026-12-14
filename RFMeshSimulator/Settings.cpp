#include "Settings.h"
#include <type_traits>
#include <charconv>

bool readNumber(CWnd& dialog,int id,double low,double high,bool integer,double& value) {
    CString text;
    dialog.GetDlgItemText(id,text);
    text.Trim();
    wchar_t* end=nullptr;
    value=wcstod(text,&end);
    if (text.IsEmpty() || *end || !std::isfinite(value) || value<low || value>high ||
        (integer && std::floor(value)!=value)) {
        CString msg;
        msg.Format(L"Enter %s from %.12g to %.12g.",integer?L"a whole number":L"a number",low,high);
        dialog.MessageBox(msg,L"Check parameter",MB_ICONWARNING);
        dialog.GetDlgItem(id)->SetFocus();
        return false;
    }
    return true;
}

class Settings : public CDialog {
public:
    rf::Config draft;
    Settings(CWnd* parent,const rf::Config& c):CDialog(101,parent),draft(c) {}
    bool exchange(bool save) {
        auto field=[&](int id,auto& v,double lo,double hi) {
            using T=std::decay_t<decltype(v)>;
            if (save) {
                double number;
                if (!readNumber(*this,id,lo,hi,std::is_integral_v<T>,number)) return false;
                v=static_cast<T>(number);
            } else {
                // Shortest exact round trip, including a threshold just below 1.
                char digits[64]{};
                std::to_chars(digits,digits+sizeof(digits)-1,v);
                SetDlgItemText(id,CString(digits));
            }
            return true;
        };
        return field(200,draft.population,2,150) &&
               field(201,draft.seed,0,4294967295) &&
               field(202,draft.speed,0.1,100) &&
               field(203,draft.ttl,1,100) &&
               field(204,draft.success,1,5000) &&
               field(205,draft.timeout,1,5000) &&
               field(206,draft.retries,1,50) &&
               field(207,draft.blacklist,1,60000) &&
               field(208,draft.lifetime,1,120000) &&
               field(209,draft.refresh,10,5000) &&
               field(210,draft.pagerPower,-50,60) &&
               field(211,draft.relayPower,-50,60) &&
               field(212,draft.pagerGain,-20,30) &&
               field(213,draft.relayGain,-20,30) &&
               field(214,draft.d0,0.01,100) &&
               field(215,draft.loss0,0,150) &&
               field(216,draft.exponent,0.1,10) &&
               field(217,draft.wall,0,100) &&
               field(218,draft.interior,0,20) &&
               field(219,draft.threshold,-200,0) &&
               field(220,draft.width,0.01,100) &&
               field(221,draft.sigma,0,50) &&
               field(222,draft.rho,-1,1) &&
               field(223,draft.minimum,0.000001,1);
    }
    BOOL OnInitDialog() override {
        CDialog::OnInitDialog();
        exchange(false);
        return TRUE;
    }
    BOOL OnCommand(WPARAM w,LPARAM l) override {
        if (LOWORD(w)==500) {
            draft=rf::Config{};
            exchange(false);
            return TRUE;
        }
        return CDialog::OnCommand(w,l);
    }
    void OnOK() override { if (exchange(true)) CDialog::OnOK(); }
};
bool settings(CWnd* owner,rf::Config& c) {
    Settings window(owner,c);
    if (window.DoModal()!=IDOK) return false;
    c=window.draft;
    return true;
}
