#include "Routing.h"
#include "Simulation.h"
#include "Benchmark.h"
#include "Radio.h"
#include <iostream>
#include <string>
#include <chrono>
#include <algorithm>
#include <thread>
#include <stdexcept>
#include <limits>
#include <sstream>
#include <future>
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
    auto start=std::chrono::steady_clock::now();
    for (int i=0;i<48;++i) for (int j=0;j<48;++j) {
        Point p{(i+.5)*side/48,(j+.5)*side/48};
        double v=coverage(p,w,c);
        CHECK(v>=0 && v<=1);
    }
    std::cout<<"Coverage grid ms: "<<std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count()<<"\n";
    double tower=coverage(w.nodes[50].pos,w,c);
    c.towers=false;
    CHECK(tower>coverage(w.nodes[50].pos,w,c));
    // Place a pager near a tower to verify asymmetric powers and shared noise.
    {
        Config directional;
        Campus pair(directional);
        pair.nodes[0].pos={610,705};
        Radio radio(directional);
        radio.refresh(pair,directional,false);
        auto up=link(radio.graph,0,50), down=link(radio.graph,50,0);
        CHECK(up && down && near(down->received-up->received,6) && down->p>up->p);
        directional.minimum=(down->p+up->p)/2;
        radio.refresh(pair,directional,false);
        CHECK(!link(radio.graph,0,50) && link(radio.graph,50,0));
    }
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

void connect(Graph& g,int u,int v,double p=1) {
    g[u].push_back({u,v,1,0,p,expected(p,{}),{}});
}
void routingTests() {
    Campus w({});
    auto& nodes=w.nodes;
    Graph g(7);
    for (int i=0;i<7;++i) nodes[i].pos={double(7-i),0};
    connect(g,0,5,.1); connect(g,5,6,.1);
    connect(g,0,2,.9); connect(g,2,6,.9);
    connect(g,0,1,.99); connect(g,1,3,.99); connect(g,3,6,.99);
    auto a=search(Dijkstra,g,nodes,0,6);
    CHECK(a.path==std::vector<int>({0,2,6}) && near(a.score,2*expected(.9,{})));
    auto b=search(Greedy,g,nodes,0,6);
    CHECK(b.path==std::vector<int>({0,5,6}) && b.expanded==3 && b.examined==4);
    auto d=search(Widest,g,nodes,0,6);
    CHECK(d.path==std::vector<int>({0,1,3,6}) && d.score==.99);
    CHECK(search(Dijkstra,g,nodes,0,6,{{{2,6},100}}).path==d.path);
    for (auto algorithm : {Dijkstra,Greedy,Widest}) {
        CHECK(!search(algorithm,g,nodes,6,0).found);
        CHECK(!search(algorithm,g,nodes,0,4).found);
        CHECK(search(algorithm,g,nodes,0,0).path==std::vector<int>({0}));
        CHECK(search(algorithm,g,nodes,1,3).path==std::vector<int>({1,3}));
    }
    g[5].clear();
    CHECK(search(Greedy,g,nodes,0,6).path==a.path);
    connect(g,0,4,.9); connect(g,4,6,.9);
    CHECK(search(Dijkstra,g,nodes,0,6).path==a.path);
    connect(g,0,6,.99);
    CHECK(search(Widest,g,nodes,0,6).path.size()==2);
}

void packetTests() {
    Config c;
    c.ttl=2;
    c.refresh=5000;
    c.blacklist=37;
    Simulation s(c);
    Graph& g=s.radio.graph;
    g=Graph(g.size());
    connect(g,0,1); connect(g,1,2); connect(g,2,3);
    s.race(0,1);
    s.advance(40);
    auto& p=s.packets[0];
    CHECK(p.state==State::Delivered && p.age==40 && p.ttl==1);
    s.config.lifetime=40;
    s.race(0,1);
    s.advance(40);
    CHECK(p.state==State::Delivered && p.age==40);
    s.config.lifetime=c.lifetime;
    s.race(0,2);
    auto origin=s.world.nodes[0].pos;
    s.advance(40);
    auto transit=s.world.nodes[1].pos;
    s.advance(100);
    CHECK(p.state==State::Delivered && p.ttl==0 && p.times==std::vector<int>({0,40,80}));
    CHECK(p.travelled.size()==2 && distance(origin,p.travelled[0].from)==0);
    CHECK(distance(transit,p.travelled[0].to)==0 && distance(transit,p.travelled[1].from)==0);
    CHECK(distance(transit,s.world.nodes[1].pos)>0);
    s.race(0,3);
    s.advance(80);
    CHECK(p.state==State::Exhausted && p.current==2);
    s.race(0,2);
    g[1].clear();
    s.advance(40);
    CHECK(p.state==State::Waiting && p.replans()==1 && p.ttl==1);
    connect(g,1,2,1e-12);
    s.race(0,2);
    s.advance(140);
    CHECK(p.current==1 && p.failures==1 && p.ttl==1 && p.state==State::Retrying);
    CHECK(p.travelled.size()==1 && distance(p.lastFailure.to,s.world.nodes[2].pos)==0);
    s.advance(100);
    CHECK(p.bans.size()==1 && p.retransmissions==1 && p.state==State::Waiting);
    CHECK(p.id!=s.packets[1].id && p.replans()==1);
    s.packets[1].bans.clear();
    CHECK(!p.bans.empty());
    g[1][0].p=1;
    s.advance(37);
    CHECK(p.bans.empty() && p.attempts==4);
    s.advance(40);
    CHECK(p.state==State::Delivered && p.times.back()==317 && p.retransmissions==2);
    s.config.lifetime=15;
    s.race(0,1);
    s.advance(100);
    CHECK(p.state==State::Expired && p.age==15 && p.current==0);
    s.race(0,0);
    CHECK(p.state==State::Delivered && !p.hops());
    s.race(1,0);
    s.cancel();
    CHECK(!s.racing() && p.state==State::Cancelled);
    Simulation waiting;
    waiting.radio.graph=Graph(waiting.world.nodes.size());
    waiting.race(0,20);
    CHECK(waiting.packets[0].state==State::Waiting);
    waiting.advance(100);
    CHECK(waiting.packets[0].sending() && waiting.packets[0].age==100);
    Simulation a,b;
    a.race(0,20); b.race(0,20);
    std::reverse(b.packets.begin(),b.packets.end());
    a.advance(517);
    for (int i=0;i<47;++i) b.advance(11);
    CHECK(a.world.nodes[0].pos.x==b.world.nodes[0].pos.x);
    for (int i=0;i<3;++i) {
        auto& left=a.packets[i]; auto& right=b.packets[2-i];
        CHECK(left.times==right.times && left.visited==right.visited && left.failures==right.failures);
    }
}

void boundaryTests() {
    Building box{L"test",0,0,10,10};
    // A positive interval ending just inside a wall must still count that wall.
    CHECK(clip({-100,5},{1e-11,5},box).walls==1);
    CHECK(clip({1e-11,5},{-100,5},box).walls==1);
    CHECK(clip({0,0},{0,0},box).walls==0);
    CHECK(clip({10,0},{10,20},box).walls==0);
    CHECK(clip({-5,15},{15,-5},box).walls==2);
    CHECK(clip({0,0},{10,10},box).walls==2);
    CHECK(clip({10,10},{5,5},box).walls==1);
    CHECK(clip({-2,8},{2,12},box).walls==0);
    CHECK(clip({-5,5},{0,5},box).walls==0);
    Config c;
    CHECK(near(propagation({0,0},{.5,0},c).loss,40));
    CHECK(near(propagation({0,0},{100,0},c).loss,94));
    auto blocked=propagation({350,835},{550,835},c);
    CHECK(near(blocked.loss,40+27*std::log10(200.)+16+110*.3));
    auto inside=propagation({400,835},{500,835},c);
    CHECK(near(inside.loss,94+100*.3));
    CHECK(near(probability(-80,c),1/(1+std::exp(-2.5))));
    for (int x=-2;x<=12;++x) for (int y=-2;y<=12;++y)
        for (int u=-2;u<=12;++u) for (int v=-2;v<=12;++v) {
            Point a{double(x),double(y)}, b{double(u),double(v)};
            auto ab=clip(a,b,box), ba=clip(b,a,box);
            CHECK(ab.walls==ba.walls && near(ab.metres,ba.metres));
            CHECK(ab.metres>=0 && ab.metres<=distance(a,b));
        }
}

void widestTies() {
    // Two equally wide routes share a last edge. The stronger prefix to
    // vertex 2 must not force an extra hop through 1.
    Campus w({});
    Graph g(4);
    connect(g,0,1,.9); connect(g,1,2,.9); connect(g,0,2,.8); connect(g,2,3,.7);
    auto route=search(Widest,g,w.nodes,0,3);
    CHECK(route.score==.7 && route.path==std::vector<int>({0,2,3}));
    CHECK(search(Widest,g,w.nodes,0,3,{{{0,2},100}}).path==std::vector<int>({0,1,2,3}));
}

void intermittentFailure() {
    Config c;
    c.refresh=200;
    c.minimum=1;
    Simulation s(c);
    Graph& g=s.radio.graph;
    g=Graph(g.size());
    connect(g,0,1,1e-12);
    s.race(0,1);
    g[0].clear();
    s.advance(100);
    auto& p=s.packets[0];
    CHECK(p.state==State::Waiting && p.failures==1);
    // Inject the same link at the waiting deadline without another graph rebuild.
    s.untilRefresh=500;
    connect(g,0,1,1e-12);
    s.advance(200);
    CHECK(p.failures==2 && p.bans.count({0,1}) && p.state==State::Waiting);
    CHECK(p.current==0 && p.ttl==c.ttl && p.retransmissions==1);
}

void trialClock() {
    Simulation live;
    Experiment options;
    options.randomPair=options.randomLayout=true;
    options.trials=12;
    Progress progress;
    auto before=benchmark(live,options,progress);
    live.advance(157);
    auto after=benchmark(live,options,progress);
    for (size_t j=0;j<before.trials.size();++j) {
        auto& a=before.trials[j]; auto& b=after.trials[j];
        CHECK(a.seed==b.seed && a.source==b.source && a.target==b.target && a.first==b.first);
        for (int i=0;i<3;++i) {
            auto& x=a.rows[i]; auto& y=b.rows[i];
            CHECK(x.ms==y.ms && x.attempts==y.attempts && x.replans==y.replans && x.state==y.state);
        }
    }
}

// Independent oracle for tiny directed graphs. Enumerate every simple path
// without using the production heap, relaxation rules or predecessor arrays.
void comparePaths() {
    Campus w({});
    constexpr int size=5;
    std::mt19937 rng(1108);
    for (int sample=0;sample<60;++sample) {
        Graph g(size);
        Bans bans;
        for (int i=0;i<size;++i) for (int j=0;j<size;++j) {
            if (i==j || rng()%3==0) continue;
            connect(g,i,j,.25*(1+rng()%4));
            if (rng()%7==0) bans[{i,j}]=100;
        }
        for (int from=0;from<size;++from) for (int to=0;to<size;++to) {
            double shortest=std::numeric_limits<double>::infinity(), widest=0;
            int minHops=size;
            auto visit=[&](auto&& self,int u,unsigned seen,double cost,double width,int hops)->void {
                if (u==to) {
                    shortest=std::min(shortest,cost);
                    if (width>widest) { widest=width; minHops=hops; }
                    else if (width==widest) minHops=std::min(minHops,hops);
                    return;
                }
                for (auto& e : g[u]) {
                    unsigned bit=1u<<e.to;
                    if ((seen&bit) || bans.count({u,e.to})) continue;
                    self(self,e.to,seen|bit,cost+40+100*(1/e.p-1),std::min(width,e.p),hops+1);
                }
            };
            visit(visit,from,1u<<from,0,1,0);
            for (auto which : {Dijkstra,Greedy,Widest}) {
                auto r=search(which,g,w.nodes,from,to,bans);
                CHECK(r.found==(widest>0));
                if (!r.found) { CHECK(r.path.empty()); continue; }
                CHECK(!r.path.empty() && r.path.front()==from && r.path.back()==to);
                double sum=0, bottleneck=1;
                for (size_t j=1;j<r.path.size();++j) {
                    int a=r.path[j-1], b=r.path[j];
                    auto edge=link(g,a,b);
                    CHECK(edge && !bans.count({a,b}));
                    sum+=edge->delay;
                    bottleneck=std::min(bottleneck,edge->p);
                }
                if (which==Dijkstra) CHECK(near(sum,shortest) && near(r.score,sum));
                if (which==Widest) CHECK(widest==bottleneck && r.score==widest && int(r.path.size())==minHops+1);
            }
        }
    }
}

void shadowTests() {
    Config c;
    c.population=2;
    c.towers=false;
    c.rho=-1;
    Campus world(c);
    world.nodes[0].pos={50,50};
    world.nodes[1].pos={100,50};
    Radio radio(c);
    auto signal=[&]() {
        auto e=link(radio.graph,0,1);
        CHECK(e);
        return e->received;
    };
    radio.refresh(world,c,false);
    double first=signal();
    double clear=c.pagerPower-propagation({50,50},{100,50},c).loss;
    radio.refresh(world,c,true);
    CHECK(near(first+signal(),2*clear));
    c.minimum=1;
    radio.refresh(world,c,true);
    CHECK(radio.graph[0].empty());
    c.minimum=.05;
    radio.refresh(world,c,false);
    CHECK(near(first,signal()));
    c.rho=1;
    radio.refresh(world,c,true);
    CHECK(near(first,signal()));
    for (bool towers : {true,false}) {
        c.towers=towers;
        for (int x=10;x<1000;x+=79) for (int y=0;y<1000;y+=93) {
            Point p{double(x),double(y)};
            double direct=0;
            for (auto& n : world.nodes) if (!n.tower || towers)
                direct=std::max(direct,probability(c.pagerPower+c.pagerGain+n.gain-propagation(p,n.pos,c).loss,c));
            CHECK(near(coverage(p,world,c),direct));
        }
    }
}

void baselineSnapshot() {
    Config c;
    c.population=2;
    c.towers=false;
    c.sigma=0;
    c.threshold=-60;
    c.lifetime=55;
    Simulation live(c);
    auto& nodes=live.world.nodes;
    nodes[0].pos={0,0}; nodes[1].pos={1000,1000};
    live.radio.refresh(live.world,c,false);
    CHECK(!link(live.radio.graph,0,1));
    nodes[1].pos={1,0}; // current layout changed between graph refreshes
    Progress p;
    auto r=benchmark(live,{2,0,1,Baseline},p);
    CHECK(r.tied==2 && r.stats[0].mean==40 && !link(live.radio.graph,0,1));
    bool rejected=false;
    try { live.race(0,2); } catch (const std::invalid_argument&) { rejected=true; }
    CHECK(rejected && !live.racing());
    CHECK(live.packets[0].hops()==0);
    p.stop=true;
    CHECK(benchmark(live,{1,0,1,Static},p).trials.empty() && !p.completed);
    r.options.randomPair=true;
    r.config.minimum=std::nextafter(1.,0.);
    std::stringstream csv;
    r.csv(csv,false);
    std::string row,cell;
    std::getline(csv,row);
    std::getline(csv,row);
    std::stringstream fields(row);
    for (int i=0;i<=32;++i) {
        CHECK(std::getline(fields,cell,','));
        if (i==5 || i==6) CHECK(cell.empty());
        if (i==32) CHECK(std::stod(cell)==r.config.minimum);
    }
}

// Verify the rank mask from simulated terminal times, then fingerprint every
// reproducible field so Debug/Release output can be compared independently.
void checkTrials(const Results& run) {
    uint64_t hash=14695981039346656037ull;
    auto mix=[&](uint64_t value){ hash=(hash^value)*1099511628211ull; };
    for (auto& t : run.trials) {
        mix(t.seed); mix(t.source); mix(t.target); mix(t.first);
        for (int i=0;i<3;++i) {
            auto& a=t.rows[i];
            bool fastest=a.delivered();
            for (auto& b : t.rows) if (b.delivered() && b.ms<a.ms) fastest=false;
            CHECK(fastest==bool(t.first&(1<<i)));
            CHECK(a.hops<=run.config.ttl && a.ms<=run.config.lifetime);
            CHECK(a.hops+a.failed<=a.attempts && a.attempts<=a.hops+a.failed+1);
            CHECK(a.rtx<=a.failed && a.ms>=a.hops*run.config.success+a.failed*run.config.timeout);
            CHECK(a.state!=State::Exhausted || a.hops==run.config.ttl);
            CHECK(a.state!=State::Expired || a.ms==run.config.lifetime);
            mix(unsigned(a.state)); mix(a.ms); mix(a.hops); mix(a.attempts); mix(a.failed);
            mix(a.rtx); mix(a.replans); mix(a.expanded); mix(a.examined);
        }
    }
    std::cout<<"Trial fingerprint (excluding CPU): "<<std::hex<<hash<<std::dec<<"\n";
}

void benchmarkTests(bool full) {
    Simulation live;
    live.advance(35);
    auto at=live.world.nodes[2].pos;
    Progress progress;
    Experiment options;
    options.trials=1;
    options.mode=Baseline;
    auto first=benchmark(live,options,progress);
    CHECK(first.trials.size()==1 && progress.completed==1);
    for (auto& row : first.trials.front().rows) CHECK(!row.failed);
    Config isolated;
    isolated.threshold=0;
    isolated.minimum=1;
    isolated.lifetime=205;
    auto partition=benchmark(Simulation(isolated),options,progress);
    CHECK(partition.allFailed==1 && partition.stats[0].expired==1 && partition.trials[0].rows[0].ms==205);
    options.trials=7;
    options.randomPair=options.randomLayout=true;
    for (auto mode : {Static,Dynamic}) {
        options.mode=mode;
        auto left=benchmark(live,options,progress);
        auto right=benchmark(live,options,progress);
        CHECK(left.trials.size()==7 && right.trials.size()==7);
        for (int j=0;j<7;++j) {
            auto& l=left.trials[j]; auto& r=right.trials[j];
            CHECK(l.first==r.first && l.seed==r.seed && l.source==r.source && l.target==r.target);
            for (int i=0;i<3;++i) {
                auto& a=l.rows[i]; auto& b=r.rows[i];
                CHECK(a.ms==b.ms && a.hops==b.hops && a.state==b.state && a.rtx==b.rtx && a.replans==b.replans);
            }
        }
    }
    Results results;
    Trial t{};
    for (auto& row : t.rows) { row.state=State::Expired; row.ms=10000; }
    t.rank(); results.trials.push_back(t);
    t.rows[0].state=t.rows[1].state=State::Delivered;
    t.rows[0].ms=t.rows[1].ms=40;
    t.rank(); results.trials.push_back(t);
    t.rows[0].ms=80; t.rows[1].state=State::Exhausted;
    t.rank(); results.trials.push_back(t);
    results.summarize();
    auto& a=results.stats[0];
    CHECK(results.allFailed==1 && results.tied==1 && a.ties==1 && a.wins==1);
    CHECK(near(a.rate,200./3) && near(a.winRate,100./3) && a.mean==60 && a.sd==20);
    CHECK(a.median==60 && a.p95==80 && a.low<a.rate && a.high>a.rate);
    CHECK(near(a.low,20.76596008020477) && near(a.high,93.85080552796038));
    CHECK(results.stats[2].rate==0 && results.stats[2].expired==3);
    for (bool raw : {true,false}) {
        std::stringstream data;
        results.csv(data,raw);
        std::string line;
        int fields=0,rows=0;
        while (std::getline(data,line)) {
            int commas=int(std::count(line.begin(),line.end(),','));
            if (!rows++) fields=commas;
            CHECK(fields==commas && line.find("nan")==std::string::npos);
        }
        CHECK(rows==(raw?10:4));
    }
    Progress cancel;
    auto task=std::async(std::launch::async,[&]{return benchmark(live,{},cancel);});
    while (!cancel.completed && task.wait_for(std::chrono::milliseconds(1))!=std::future_status::ready) {}
    cancel.stop=true;
    CHECK(task.get().trials.size()<1000);
    CHECK(live.now==35 && live.world.nodes[2].pos.x==at.x && !live.racing());
    if (full) {
        auto start=std::chrono::steady_clock::now();
        Simulation initial;
        auto run=benchmark(initial,{},progress);
        CHECK(progress.completed==1000 && run.trials.size()==1000);
        checkTrials(run);
        int total=run.tied+run.allFailed;
        for (auto& row : run.stats) {
            total+=row.wins;
            CHECK(row.delivered+row.exhausted+row.expired==1000);
            std::cout<<"success "<<row.delivered<<" avg ms "<<row.mean<<" outright "<<row.wins<<" tied first "<<row.ties<<" avg hops "<<row.hops<<"\n";
        }
        CHECK(total==1000);
        std::cout<<"1000 dynamic trials in "<<std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()<<" s. Tied "<<run.tied<<", all failed "<<run.allFailed<<"\n";
    }
}

int main(int argc,char**) {
    int failures=0;
    auto test=[&](const char* name,auto run) {
        try { run(); }
        catch (const std::exception& error) {
            ++failures;
            std::cerr<<name<<": "<<error.what()<<"\n";
        }
    };
    test("radio",radioTests);
    test("geometry",boundaryTests);
    test("routing",routingTests);
    test("bottleneck ties",widestTies);
    test("packets",packetTests);
    test("intermittent failure",intermittentFailure);
    test("trial clock",trialClock);
    test("enumerated paths",comparePaths);
    test("shadow and coverage",shadowTests);
    test("snapshot baseline",baselineSnapshot);
    test("benchmark",[&]{ benchmarkTests(argc>1); });
    if (failures) return 1;
    std::cout<<"PASS ("<<(argc>1?"full":"quick")<<")\n";
    return 0;
}
