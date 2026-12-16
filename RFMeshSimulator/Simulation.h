#pragma once
#include "Routing.h"
#include <cstdint>
namespace rf {
enum Mode { Baseline, Static, Dynamic };
enum class State { Idle, Planning, Sending, Retrying, Waiting, Delivered, Exhausted, Expired, Cancelled };
struct Packet {
    struct Segment { Point from,to; };
    Point launched{};
    Segment lastFailure{};
    std::vector<Segment> travelled;
    Algorithm algorithm=Dijkstra;
    State state=State::Idle;
    int64_t id=0;
    int source=0, target=0, current=0, ttl=0;
    int attempts=0, failures=0, consecutive=0, retransmissions=0, plans=0;
    int64_t expanded=0, examined=0;
    double cpu=0;
    std::vector<int> plan, visited, times;
    Bans bans;
    int age=0, due=0, sent=0, flash=-100, failedFrom=-1, failedTo=-1;
    bool success=false;
    int hops() const { return visited.empty()?0:int(visited.size())-1; }
    int replans() const { return plans ? plans-1 : 0; }
    bool active() const { return state>=State::Planning && state<=State::Waiting; }
    bool sending() const { return state==State::Sending || state==State::Retrying; }
    void event(const Config& c, const Campus& world, const Graph& graph,
               int nextRefresh, int64_t now, bool perfect);
};
struct Simulation {
    Config config;
    Campus world;
    Radio radio;
    Mode mode=Dynamic;
    int64_t now=0, start=0, nextID=1;
    int untilRefresh;
    std::array<Packet,3> packets;
    explicit Simulation(Config c={});
    bool racing() const;
    void race(int source,int target);
    void advance(int milliseconds);
    void cancel();
};
}
