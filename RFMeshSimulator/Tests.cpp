#include "Radio.h"
#include <iostream>
#include <string>
#include <stdexcept>
using namespace rf;
#define CHECK(x) do { if (!(x)) throw std::runtime_error("line " + std::to_string(__LINE__) + " " #x); } while(false)
bool near(double a,double b) { return std::abs(a-b)<1e-8; }

void radioTests() {
    Building b{L"unit",0,0,10,10};
    CHECK(clip({-2,-2},{-1,-1},b).walls==0);
    CHECK(clip({5,5},{5,15},b).walls==1);
    auto across=clip({-2,5},{20,5},b);
    CHECK(across.walls==2 && near(across.metres,10));
    auto within=clip({2,3},{5,7},b);
    CHECK(within.walls==0 && near(within.metres,5));
    CHECK(clip({-1,0},{11,0},b).walls==0);
    CHECK(clip({-1,1},{1,-1},b).metres==0);
    CHECK(clip({2,2},{2,2},b).metres==0);
    CHECK(clip({0,1},{2,1},b).walls==1);
    Config c;
    auto cross=propagation({0,815},{999,815},c);
    CHECK(cross.through.walls==6 && near(cross.through.metres,245));
    CHECK(propagation({140,815},{780,815},c).through.walls==4);
    CHECK(propagation({0,0},{0,0},c).loss==40);
    CHECK(propagation({0,0},{100,0},c).loss>propagation({0,0},{10,0},c).loss);
    CHECK(cross.loss>propagation({0,0},{999,0},c).loss);
    CHECK(probability(-1e8,c)==0 && probability(1e8,c)==1 && probability(-90,c)==.5);
    CHECK(probability(-90+c.relayGain,c)>probability(-90,c));
    CHECK(expected(.5,c)==140);
    Campus w(c);
    Radio a(c), d(c);
    a.refresh(w,c,false);
    size_t count=0;
    for (auto& n : w.nodes) {
        count+=a.graph[n.id].size();
        CHECK(!link(a.graph,n.id,n.id));
    }
    std::cout<<"Initial directed links: "<<count<<" of 2756\n";
    CHECK(count>50 && count<2756);
    c.towers=false;
    for (int t=0;t<8;++t) {
        a.refresh(w,c,true);
        d.refresh(w,c,true);
        CHECK(a.graph[50].empty());
        for (auto& list : a.graph) for (auto& e : list) {
            CHECK(e.to<50 && e.p>=c.minimum && e.p<=1);
            CHECK(link(d.graph,e.from,e.to)->received==e.received);
            CHECK(near(link(a.graph,e.to,e.from)->received,e.received));
        }
    }
    for (int i=0;i<1000;++i) w.move(.1);
    CHECK(w.nodes[50].pos.x==605 && w.nodes[50].pos.y==705);
    for (auto& n : w.nodes) CHECK(n.pos.x>=0 && n.pos.y>=0 && n.pos.x<=side && n.pos.y<=side);
}

int main(int argc,char**) try {
    radioTests();
    std::cout<<"PASS ("<<(argc>1?"full":"quick")<<")\n";
    return 0;
} catch(const std::exception& error) {
    std::cerr<<error.what()<<"\n";
    return 1;
}
