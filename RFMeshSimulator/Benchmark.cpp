#include "Benchmark.h"
#include <algorithm>
#include <numeric>
#include <ostream>
#include <iomanip>
#include <limits>
namespace rf {
void Trial::rank() {
    first=0;
    int fastest=std::numeric_limits<int>::max();
    for (int i=0;i<3;++i) {
        auto& r=rows[i];
        if (!r.delivered() || r.ms>fastest) continue;
        if (r.ms<fastest) first=0;
        fastest=r.ms;
        first|=1<<i;
    }
}

Results benchmark(const Simulation& live,Experiment options,Progress& progress) {
    progress.completed=0;
    Results results;
    results.options=options;
    results.config=live.config;
    results.snapshot=live.now;
    for (int n=0;n<options.trials && !progress.stop;++n) {
        Config c=live.config;
        Trial trial{};
        c.seed+=0x9e3779b9u*unsigned(n+1);
        trial.seed=c.seed;
        Simulation s=live;
        // Copy positions and headings only as initial conditions. Every trial
        // starts on a complete movement/graph period with a local packet clock.
        s.now=0;
        s.untilRefresh=c.refresh;
        s.config.seed=c.seed;
        s.mode=options.mode;
        s.config.frozen=options.mode!=Dynamic;
        if (options.randomLayout) s.world=Campus(c);
        else s.world.motion.seed(c.seed ^ 0xbeef1234);
        // A baseline preserves snapshot shadowing, but positions may have
        // moved since the last graph refresh. Always evaluate the actual layout.
        if (options.randomLayout || options.mode!=Baseline) s.radio=Radio(c);
        s.radio.refresh(s.world,c,false);
        trial.source=options.source;
        trial.target=options.target;
        if (options.randomPair) {
            std::mt19937 rng(c.seed ^ 0xbac12545);
            std::uniform_int_distribution<int> pick(0,c.population+(c.towers?3:0)-1);
            trial.source=pick(rng);
            do { trial.target=pick(rng); } while (trial.source==trial.target);
        }
        s.race(trial.source,trial.target);
        while (s.racing()) {
            if (progress.stop) return results;
            int step=std::min(100,s.untilRefresh);
            for (auto& p : s.packets) if (p.active())
                step=std::min(step,std::min(p.due,c.lifetime)-p.age);
            s.advance(step);
        }
        for (auto& p : s.packets)
            trial.rows[p.algorithm]={p.state,p.age,p.hops(),p.attempts,p.failures,
                p.retransmissions,p.replans(),p.cpu,p.expanded,p.examined};
        trial.rank();
        results.trials.push_back(trial);
        progress.completed=n+1;
    }
    if (!progress.stop) results.summarize();
    return results;
}

void Results::summarize() {
    stats={};
    allFailed=tied=0;
    double n=double(trials.size());
    if (!n) return;
    std::array<std::vector<int>,3> latency;
    for (auto& t : trials) {
        if (!t.first) ++allFailed;
        else if (t.first & (t.first-1)) ++tied;
        for (int i=0;i<3;++i) {
            auto& a=stats[i];
            auto& r=t.rows[i];
            if (r.delivered()) {
                ++a.delivered;
                latency[i].push_back(r.ms);
            }
            if (r.state==State::Exhausted) ++a.exhausted;
            if (r.state==State::Expired) ++a.expired;
            if (t.first==(1<<i)) ++a.wins;
            else if (t.first & (1<<i)) ++a.ties;
            a.hops+=r.hops/n;
            a.attempts+=r.attempts/n;
            a.failed+=r.failed/n;
            a.rtx+=r.rtx/n;
            a.replans+=r.replans/n;
            a.cpu+=r.cpu/n;
            a.expanded+=r.expanded/n;
            a.examined+=r.examined/n;
        }
    }
    for (int i=0;i<3;++i) {
        auto& a=stats[i];
        const double p=a.delivered/n, z=1.95996398454, denom=1+z*z/n;
        double centre=(p+z*z/(2*n))/denom;
        double margin=z*std::sqrt(p*(1-p)/n+z*z/(4*n*n))/denom;
        a.low=100*std::max(0.,centre-margin);
        a.high=100*std::min(1.,centre+margin);
        a.rate=p*100;
        a.winRate=a.wins*100/n;
        auto& v=latency[i];
        if (v.empty()) continue;
        std::sort(v.begin(),v.end());
        int k=a.delivered;
        a.mean=std::accumulate(v.begin(),v.end(),0.)/k;
        a.median=(v[(k-1)/2]+v[k/2])*.5;
        a.p95=v[(95*k+99)/100-1];
        for (int x : v) a.sd+=(x-a.mean)*(x-a.mean);
        a.sd=std::sqrt(a.sd/k);
    }
}

// All textual fields come from fixed ASCII enums without CSV metacharacters.
void Results::csv(std::ostream& out,bool raw) const {
    constexpr const char* labels[]={"Dijkstra","Greedy Best-First","Widest Path"};
    constexpr const char* modes[]={"Deterministic baseline","Static stochastic","Dynamic stochastic"};
    out.imbue(std::locale::classic());
    out<<std::setprecision(12);
    if (raw) {
        out<<"trial,algorithm,trial_seed,source,destination,success,failure,terminal_ms,hops,attempts,"
             "failed_attempts,retransmissions,replans,cpu_us,expanded,examined,race_outcome\n";
        int number=0;
        for (auto& t : trials) {
            ++number;
            for (int i=0;i<3;++i) {
                auto& r=t.rows[i];
                out<<number<<','<<labels[i]<<','<<t.seed<<','<<t.source<<','<<t.target<<','
                   <<r.delivered()<<','<<(r.delivered()?"":r.state==State::Expired?"Lifetime":"TTL")
                   <<','<<r.ms<<','<<r.hops<<','<<r.attempts<<','<<r.failed<<','<<r.rtx<<','
                   <<r.replans<<','<<r.cpu<<','<<r.expanded<<','<<r.examined<<','
                   <<(!t.first?"All failed":t.first==(1<<i)?"Win":t.first&(1<<i)?"Tied first":"Loss")<<'\n';
            }
        }
        return;
    }
    out<<"algorithm,mode,seed,snapshot_ms,trials,source,destination,random_pair,random_layout,"
         "pagers,towers,speed_multiplier,ttl,success_ms,timeout_ms,fail_limit,ban_ms,lifetime_ms,refresh_ms,"
         "pager_dBm,tower_dBm,pager_dBi,tower_dBi,d0_m,L0_dB,exponent,wall_dB,interior_dB_m,"
         "threshold_dBm,width_dB,sigma_dB,rho,min_probability,successes,failures,success_pct,"
         "wilson_low_pct,wilson_high_pct,mean_ms,median_ms,sd_ms,p95_ms,mean_hops,mean_attempts,"
         "mean_failed_attempts,mean_retransmissions,mean_replans,mean_cpu_us,mean_expanded,mean_examined,"
         "wins,win_pct,tied_first,ttl_failures,lifetime_failures,all_failed_trials,tied_trials\n";
    auto& c=config;
    for (int i=0;i<3;++i) {
        auto& a=stats[i];
        out<<labels[i]<<','<<modes[options.mode]<<','<<c.seed<<','<<snapshot<<','<<trials.size()<<',';
        if (options.randomPair) out<<",,";
        else out<<options.source<<','<<options.target<<',';
        out<<std::setprecision(std::numeric_limits<double>::max_digits10)
           <<options.randomPair<<','<<options.randomLayout<<','
           <<c.population<<','<<c.towers<<','<<c.speed<<','<<c.ttl<<','<<c.success<<','<<c.timeout<<','
           <<c.retries<<','<<c.blacklist<<','<<c.lifetime<<','<<c.refresh<<','<<c.pagerPower<<','
           <<c.relayPower<<','<<c.pagerGain<<','<<c.relayGain<<','<<c.d0<<','<<c.loss0<<','<<c.exponent<<','
           <<c.wall<<','<<c.interior<<','<<c.threshold<<','<<c.width<<','<<c.sigma<<','<<c.rho<<','<<c.minimum
           <<std::setprecision(12)<<','<<a.delivered<<','<<trials.size()-a.delivered<<','<<a.rate<<','<<a.low<<','<<a.high<<',';
        if (a.delivered) out<<a.mean<<','<<a.median<<','<<a.sd<<','<<a.p95;
        else out<<",,,";
        out<<','<<a.hops<<','<<a.attempts<<','<<a.failed<<','<<a.rtx<<','<<a.replans<<','<<a.cpu<<','
           <<a.expanded<<','<<a.examined<<','<<a.wins<<','<<a.winRate<<','<<a.ties<<','<<a.exhausted
           <<','<<a.expired<<','<<allFailed<<','<<tied<<'\n';
    }
}
}
