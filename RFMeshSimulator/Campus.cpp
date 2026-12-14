#include "Campus.h"
#include <algorithm>

namespace rf {
const std::array<Building,10> campus{{
    {L"Admin",395,810,505,860}, {L"Central Library",128,720,183,820},
    {L"Auditorium",735,755,815,835}, {L"SEECS",260,562,380,607},
    {L"NBS",808,565,853,675}, {L"C2",540,475,600,535},
    {L"S3H",100,370,150,460}, {L"MRC",750,328,860,373},
    {L"SNS",265,170,355,240}, {L"Academic Block",565,160,695,200}
}};
constexpr Point relays[] = {{605,705},{485,300},{930,475}};
constexpr double pi = 3.141592653589793;
static bool inside(Point p) {
    return std::any_of(campus.begin(), campus.end(), [p](auto& b){return b.contains(p);});
}
Campus::Campus(const Config& c) : motion(c.seed ^ 0xbeef1234) {
    std::mt19937 layout(c.seed);
    std::uniform_real_distribution<double> coord(20,980), angle(0,2*pi), speed(1,2);
    for (int i=0; i<c.population; ++i) {
        Point p;
        do { p = {coord(layout),coord(layout)}; }
        while (std::any_of(nodes.begin(),nodes.end(),[p](auto& n){return distance(p,n.pos)<10;}));
        nodes.push_back({i,p,angle(layout),speed(layout),c.pagerPower,c.pagerGain,false,inside(p)});
    }
    for (Point p : relays)
        nodes.push_back({int(nodes.size()),p,0,0,c.relayPower,c.relayGain,true,inside(p)});
}
void Campus::move(double seconds) {
    for (auto& n : nodes) {
        if (n.tower) continue;
        if (std::bernoulli_distribution(1-std::exp(-seconds/4))(motion))
            n.heading += std::uniform_real_distribution<double>(-pi/3,pi/3)(motion);
        auto& p = n.pos;
        p.x += n.speed*seconds*std::cos(n.heading);
        p.y += n.speed*seconds*std::sin(n.heading);
        if (p.x<0 || p.x>side) n.heading = pi-n.heading;
        if (p.y<0 || p.y>side) n.heading = -n.heading;
        p.x = std::clamp(p.x,0.,side);
        p.y = std::clamp(p.y,0.,side);
        n.indoor = inside(p);
    }
}
}
