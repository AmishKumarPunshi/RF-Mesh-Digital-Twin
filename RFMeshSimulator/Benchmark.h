#pragma once
#include "Simulation.h"
#include <atomic>
#include <iosfwd>

namespace rf {
struct Experiment {
    int trials=1000, source=0, target=20;
    Mode mode=Dynamic;
    bool randomPair=false, randomLayout=false;
};
struct Progress {
    std::atomic<int> completed{0};
    std::atomic<bool> stop{false};
};
struct Observation {
    State state;
    int ms,hops,attempts,failed,rtx,replans;
    double cpu;
    int64_t expanded,examined;
    bool delivered() const { return state==State::Delivered; }
};
struct Trial {
    unsigned seed;
    int source,target;
    std::array<Observation,3> rows{};
    int first=0; // bit mask: empty for all failed, multiple bits for ties
    void rank();
};
struct Summary {
    int delivered=0, exhausted=0, expired=0, wins=0, ties=0;
    double rate=0,low=0,high=0,winRate=0;
    double mean=0,median=0,sd=0,p95=0;
    double hops=0,attempts=0,failed=0,rtx=0,replans=0,cpu=0,expanded=0,examined=0;
};
struct Results {
    Config config;
    Experiment options;
    int64_t snapshot=0;
    std::vector<Trial> trials;
    std::array<Summary,3> stats{};
    int allFailed=0,tied=0;
    void summarize();
    void csv(std::ostream& out,bool raw) const;
};
Results benchmark(const Simulation& live,Experiment options,Progress& progress);
}
