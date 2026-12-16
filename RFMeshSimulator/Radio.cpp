#include "Radio.h"
#include <algorithm>
#include <limits>

namespace rf {
// Clip to the open interior. A segment on a wall never enters it.
Passage clip(Point a, Point b, const Building& box) {
    // Exact rejection also handles lines lying along a wall. Clip from the
    // indoor end when present to retain very small positive entry distances.
    if (std::max(a.x,b.x)<=box.left || std::min(a.x,b.x)>=box.right ||
        std::max(a.y,b.y)<=box.low || std::min(a.y,b.y)>=box.high) return {};
    if (box.contains(b)) std::swap(a,b);
    double start=0, end=1;
    auto slab=[&](double x, double delta, double low, double high) {
        if (delta==0) return low<x && x<high;
        double t1=(low-x)/delta, t2=(high-x)/delta;
        if (t1>t2) std::swap(t1,t2);
        start=std::max(start,t1);
        end=std::min(end,t2);
        return end>start;
    };
    if (!slab(a.x,b.x-a.x,box.left,box.right) ||
        !slab(a.y,b.y-a.y,box.low,box.high)) return {};
    return {int(!box.contains(a))+int(!box.contains(b)),(end-start)*distance(a,b)};
}

PathLoss propagation(Point a, Point b, const Config& c) {
    PathLoss path{distance(a,b),0,{}};
    for (auto& box : campus) {
        auto section=clip(a,b,box);
        path.through.walls+=section.walls;
        path.through.metres+=section.metres;
    }
    path.loss=c.loss0+10*c.exponent*std::log10(std::max(path.metres,c.d0)/c.d0)
        +path.through.walls*c.wall+path.through.metres*c.interior;
    return path;
}

double probability(double received, const Config& c) {
    double x=(received-c.threshold)/c.width;
    double z=std::exp(-std::abs(x));
    return x>=0 ? 1/(1+z) : z/(1+z);
}

double coverage(Point location, const Campus& world, const Config& c) {
    double strongest=-std::numeric_limits<double>::infinity();
    for (auto& n : world.nodes) {
        if (n.tower && !c.towers) continue;
        const double power=c.pagerPower+c.pagerGain+n.gain;
        // Reject candidates that cannot win even without buildings.
        const double d=distance(location,n.pos);
        const double freeLoss=c.loss0+10*c.exponent*std::log10(std::max(d,c.d0)/c.d0);
        if (power-freeLoss>strongest)
            strongest=std::max(strongest,power-propagation(location,n.pos,c).loss);
    }
    return probability(strongest,c);
}

const Edge* link(const Graph& graph, int from, int to) {
    for (auto& e : graph[from]) if (e.to==to) return &e;
    return nullptr;
}

void Radio::reseed(unsigned seed) {
    noise.seed(seed ^ 0x74f131ac);
    normal.reset();
}
Radio::Radio(const Config& c) : graph(c.population+3) {
    reseed(c.seed);
    shadows.resize(graph.size()*(graph.size()-1)/2);
    for (auto& x : shadows) x=c.sigma*normal(noise);
}

void Radio::refresh(const Campus& world, const Config& c, bool advance) {
    for (auto& edges : graph) edges.clear();
    const double innovation=c.sigma*std::sqrt(1-c.rho*c.rho);
    size_t index=0;
    for (auto& a : world.nodes) {
        for (int j=0;j<a.id;++j) {
            const auto& b=world.nodes[j];
            double& x=shadows[index++];
            if (advance) x=c.rho*x+innovation*normal(noise);
            if (!c.towers && (a.tower || b.tower)) continue;
            auto path=propagation(a.pos,b.pos,c);
            auto add=[&](const Node& tx,const Node& rx) {
                double dbm=tx.power+tx.gain+rx.gain-path.loss-x;
                double p=probability(dbm,c);
                if (p>=c.minimum)
                    graph[tx.id].push_back({tx.id,rx.id,path.metres,dbm,p,expected(p,c),path.through});
            };
            add(a,b);
            add(b,a);
        }
    }
}
}
