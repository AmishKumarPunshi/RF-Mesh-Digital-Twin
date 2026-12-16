#include "Simulation.h"
#include <algorithm>
#include <stdexcept>

namespace rf {
// Counter-based sample. The same link at the same instant sees the same draw.
// Durations are positive, so a retry always has a new timestamp.
static double sample(unsigned seed, int from, int to, int64_t now) {
    uint64_t z=(uint64_t(seed)<<32) ^ (uint64_t(from)<<16) ^ uint64_t(to);
    z+=0x9e3779b97f4a7c15ULL*(now+1);
    z=(z^(z>>30))*0xbf58476d1ce4e5b9ULL;
    z=(z^(z>>27))*0x94d049bb133111ebULL;
    return double((z^(z>>31))>>11)*0x1.0p-53;
}

void Packet::event(const Config& c, const Campus& world, const Graph& g,
                   int nextRefresh, int64_t now, bool perfect) {
    if (sending() && age==due) {
        int next=plan[1];
        if (success) {
            current=next;
            --ttl;
            consecutive=0;
            visited.push_back(current);
            times.push_back(age);
            travelled.push_back({launched,world.nodes[current].pos});
            plan.erase(plan.begin());
        } else {
            flash=age;
            failedFrom=current;
            failedTo=next;
            lastFailure={launched,world.nodes[next].pos};
            ++failures;
            if (++consecutive>=c.retries) {
                bans[{current,next}]=age+c.blacklist;
                consecutive=0;
                plan.clear();
            }
        }
        state=State::Planning;
    }
    // Resolve arrivals exactly on the deadline before checking either budget.
    if (current==target) { state=State::Delivered; return; }
    if (!ttl) { state=State::Exhausted; return; }
    if (age>=c.lifetime) { state=State::Expired; return; }
    for (auto it=bans.begin();it!=bans.end();) {
        if (it->second<=age) it=bans.erase(it);
        else ++it;
    }
    if (plan.size()<2 || !link(g,current,plan[1])) {
        auto route=search(algorithm,g,world.nodes,current,target,bans);
        ++plans;
        expanded+=route.expanded;
        examined+=route.examined;
        cpu+=route.us;
        plan=std::move(route.path);
        if (plan.empty()) {
            state=State::Waiting;
            due=age+nextRefresh;
            for (auto& ban : bans) due=std::min(due,ban.second);
            return;
        }
    }
    const auto& edge=*link(g,current,plan[1]);
    // A wait is not an attempt. Keep the streak if the very same link
    // returns, but never charge the new receiver for another link's failure.
    if (failedFrom!=current || failedTo!=edge.to) consecutive=0;
    state=consecutive ? State::Retrying : State::Sending;
    if (failures && failedFrom==current && flash>=times.back()) ++retransmissions;
    ++attempts;
    sent=age;
    launched=world.nodes[current].pos;
    success=perfect || sample(c.seed,current,edge.to,now)<edge.p;
    due=age+(success ? c.success : c.timeout);
}

Simulation::Simulation(Config c) : config(c), world(c), radio(c), untilRefresh(c.refresh) {
    radio.refresh(world,c,false);
}
bool Simulation::racing() const {
    return std::any_of(packets.begin(),packets.end(),[](auto& p){return p.active();});
}
void Simulation::cancel() {
    for (auto& p : packets) if (p.active()) p.state=State::Cancelled;
}
void Simulation::race(int source,int target) {
    int enabled=config.population+(config.towers?3:0);
    if (source<0 || target<0 || source>=enabled || target>=enabled)
        throw std::invalid_argument("Race endpoints must be enabled nodes");
    start=now;
    for (int i=0;i<3;++i) {
        auto& p=packets[i];
        p=Packet{};
        p.id=nextID++;
        p.algorithm=Algorithm(i);
        p.state=State::Planning;
        p.source=p.current=source;
        p.target=target;
        p.ttl=config.ttl;
        p.visited={source};
        p.times={0};
        p.event(config,world,radio.graph,untilRefresh,now,mode==Baseline);
    }
}

void Simulation::advance(int milliseconds) {
    while (milliseconds>0) {
        int dt=std::min({milliseconds,untilRefresh,10-int(now%10)});
        for (auto& p : packets) if (p.active())
            dt=std::min(dt,std::min(p.due,config.lifetime)-p.age);
        milliseconds-=dt;
        now+=dt;
        if (now%10==0 && mode==Dynamic && !config.frozen) world.move(.01*config.speed);
        untilRefresh-=dt;
        if (!untilRefresh) {
            untilRefresh=config.refresh;
            if (mode!=Baseline) radio.refresh(world,config,true);
        }
        for (auto& p : packets) if (p.active()) {
            p.age+=dt;
            if (p.age==p.due || p.age==config.lifetime)
                p.event(config,world,radio.graph,untilRefresh,now,mode==Baseline);
        }
    }
}
}
