#pragma once
#include <array>
#include <cmath>
#include <random>
#include <vector>

namespace rf {
constexpr double side = 1000;
struct Point { double x, y; };
inline double distance(Point a, Point b) { return std::hypot(a.x-b.x, a.y-b.y); }

struct Building {
    const wchar_t* name;
    double left, low, right, high;
    bool contains(Point p) const {
        return left < p.x && p.x < right && low < p.y && p.y < high;
    }
};
extern const std::array<Building,10> campus;

struct Config {
    int population = 50;
    unsigned seed = 2026;
    bool towers = true, frozen = false;
    double speed = 1;
    double pagerPower = 14, relayPower = 20, pagerGain = 0, relayGain = 3;
    double d0 = 1, loss0 = 40, exponent = 2.7, wall = 8, interior = .3;
    double threshold = -90, width = 4, sigma = 3, rho = .95, minimum = .05;
    int ttl = 8, success = 40, timeout = 100, retries = 2;
    int blacklist = 1000, lifetime = 10000, refresh = 100;
};

struct Node {
    int id;
    Point pos;
    double heading, speed, power, gain;
    bool tower, indoor;
};

struct Campus {
    std::vector<Node> nodes;
    std::mt19937 motion;
    explicit Campus(const Config& config);
    void move(double seconds);
};
}
