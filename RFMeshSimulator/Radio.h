#pragma once
#include "Campus.h"

namespace rf {
struct Passage { int walls=0; double metres=0; };
Passage clip(Point a, Point b, const Building& building);
struct PathLoss {
    double metres, loss;
    Passage through;
};
PathLoss propagation(Point a, Point b, const Config& c);
double probability(double received, const Config& c);
double coverage(Point location, const Campus& world, const Config& c);
inline double expected(double p, const Config& c) {
    return c.success + (1-p)/p*c.timeout;
}
struct Edge {
    int from, to;
    double metres, received, p, delay;
    Passage through;
};
using Graph = std::vector<std::vector<Edge>>;
const Edge* link(const Graph& graph, int from, int to);

class Radio {
    std::mt19937 noise;
    std::normal_distribution<double> normal;
    std::vector<double> shadows;
public:
    Graph graph;
    explicit Radio(const Config& c);
    void refresh(const Campus& world, const Config& c, bool advance);
    void reseed(unsigned seed);
};
}
