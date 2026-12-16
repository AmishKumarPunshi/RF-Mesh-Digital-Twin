#pragma once
#include "Radio.h"
#include <map>
namespace rf {
enum Algorithm { Dijkstra, Greedy, Widest };
using Bans = std::map<std::pair<int,int>,int>;
struct Route {
    bool found=false;
    std::vector<int> path;
    int expanded=0, examined=0;
    double us=0, score=0;
};
Route search(Algorithm algorithm, const Graph& g, const std::vector<Node>& nodes,
             int source, int target, const Bans& bans={});
}
