#include "Routing.h"
#include <algorithm>
#include <chrono>
#include <queue>
#include <tuple>

namespace rf {
// A stronger, longer prefix can hide a shorter path when a later edge
// reduces BOTH bottlenecks to the same value. Once the optimum is known,
// minimize hops on the eligible edges. Include this work in search metrics.
static void refineWidest(const Graph& g,int source,int target,double optimum,
                         const Bans& bans,std::vector<int>& parent,Route& result) {
    using Entry=std::pair<int,int>; // hops, stable ID
    std::priority_queue<Entry,std::vector<Entry>,std::greater<Entry>> queue;
    std::fill(parent.begin(),parent.end(),-1);
    parent[source]=source;
    queue.emplace(0,source);
    while (!queue.empty()) {
        auto [count,u]=queue.top();
        queue.pop();
        ++result.expanded;
        if (u==target) return;
        for (auto& e : g[u]) {
            ++result.examined;
            if (e.p<optimum || parent[e.to]!=-1 || bans.count({u,e.to})) continue;
            // All edges now cost one hop, so first discovery is shortest.
            parent[e.to]=u;
            queue.emplace(count+1,e.to);
        }
    }
}

Route search(Algorithm algorithm, const Graph& g, const std::vector<Node>& nodes,
             int source, int target, const Bans& bans) {
    using Clock=std::chrono::steady_clock;
    auto start=Clock::now();
    Route result;
    if (source<0 || target<0 || size_t(source)>=g.size() || size_t(target)>=g.size() ||
        (algorithm==Greedy && nodes.size()<g.size())) return result;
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
            if (algorithm==Widest && count>1)
                refineWidest(g,source,target,score,bans,previous,result);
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
