#include "Routing.h"
#include <algorithm>
#include <chrono>
#include <queue>
#include <tuple>

namespace rf {
Route search(Algorithm algorithm, const Graph& g, const std::vector<Node>& nodes,
             int source, int target, const Bans& bans) {
    using Clock=std::chrono::steady_clock;
    auto start=Clock::now();
    Route result;
    // Lexicographic ordering. Prefer short equal-score prefixes, then lower IDs.
    using Entry=std::tuple<double,int,int>;
    auto worse=[algorithm](Entry a, Entry b) {
        if (algorithm==Widest && std::get<0>(a)!=std::get<0>(b))
            return std::get<0>(a)<std::get<0>(b);
        return a>b;
    };
    std::priority_queue<Entry,std::vector<Entry>,decltype(worse)> frontier(worse);
    std::vector<double> best(g.size());
    std::vector<int> previous(g.size(),-1), hops(g.size());
    std::vector<bool> closed(g.size());
    auto h=[&](int id){return distance(nodes[id].pos,nodes[target].pos);};
    best[source]=algorithm==Widest ? 1 : algorithm==Greedy ? h(source) : 0;
    previous[source]=source;
    frontier.emplace(best[source],0,source);
    while (!frontier.empty()) {
        auto [score,count,u]=frontier.top();
        frontier.pop();
        if (closed[u]) continue;
        closed[u]=true;
        ++result.expanded;
        if (u==target) {
            result.found=true;
            result.score=score;
            for (int v=u;v!=source;v=previous[v]) {
                result.path.push_back(v);
                if (algorithm==Greedy) result.score+=distance(nodes[v].pos,nodes[previous[v]].pos);
            }
            result.path.push_back(source);
            std::reverse(result.path.begin(),result.path.end());
            break;
        }
        for (auto& edge : g[u]) {
            ++result.examined;
            int v=edge.to;
            if (closed[v] || bans.count({u,v})) continue;
            double candidate;
            if (algorithm==Greedy) {
                if (previous[v]!=-1) continue; // first discovery fixes its parent
                candidate=h(v);
            } else if (algorithm==Widest) candidate=std::min(score,edge.p);
            else candidate=score+edge.delay;
            bool better=algorithm==Widest ? candidate>best[v] : candidate<best[v];
            if (previous[v]==-1 || better || (candidate==best[v] && count+1<hops[v])) {
                previous[v]=u;
                best[v]=candidate;
                hops[v]=count+1;
                frontier.emplace(candidate,hops[v],v);
            }
        }
    }
    result.us=std::chrono::duration<double,std::micro>(Clock::now()-start).count();
    return result;
}
}
