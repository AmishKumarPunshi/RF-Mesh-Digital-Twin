# Reading the implementation

Start with the example in `routingTests` in Tests.cpp. Trace the three candidate paths on paper. Then follow the production files in this order.

| Files | Inputs and outputs | What to follow |
|---|---|---|
| Campus.h and Campus.cpp | Config and seed → vector of Node records | Find the ten labelled rectangles, stable index IDs and three fixed tower centres. Follow Campus::move through a turn, a boundary reflection and an indoor-status change. |
| Radio.h and Radio.cpp | Two positions and Config → PathLoss, then Campus → Graph | Trace clip, propagation and probability for one pair. Radio::refresh carries forward a single shadow value for both directions. Check the separate power and viability decisions. Coverage uses the same propagation routine. |
| Routing.h and Routing.cpp | Algorithm, graph, positions, endpoint IDs and bans → Route | Inspect the priority comparator and each candidate rule. For a multi-hop Widest result, inspect refineWidest and the eligible edge threshold. Follow previous backwards after reaching the goal. The timer covers search and reconstruction. |
| Simulation.h and Simulation.cpp | Simulated milliseconds and selected IDs → three Packet records | Simulation::race initializes one copy per algorithm. Simulation::advance jumps to the earliest event. Packet::event resolves an earlier attempt before scheduling another. Watch age, due, current, times, ttl and bans. |
| Benchmark.h and Benchmark.cpp | Snapshot, Experiment and Progress → Results | Trace a trial seed, the common environment, rank bit mask and the successful-only latency vector. Check how ties and all-failed trials are distinguished. Results::csv writes to any output stream. |
| App.rc and Settings.cpp/.h | Dialog templates and typed values → validated Config | Settings::exchange maps numeric control IDs to fields. A draft is applied only after all checks pass. The main and analysis dialog templates also live in App.rc. |
| App.cpp | Windows events → Simulation calls and screen refresh | Begin at Application::InitInstance. Examine Main::layout, OnCommand, OnTimer and OnPaint. Compare runBenchmark and pollBenchmark with ordinary live advancement. The worker receives a copy. |
| Drawing.h and Drawing.cpp | Simulation and Display preferences → map and live statistics | Look at Map::pixel and Display::pick together. Then follow updateCoverage, campus and stats. Transmission markers interpolate between nodes. The travelled segments preserve the actual start and arrival coordinates for solid routes. The visited IDs supply the log. |
| Analysis.h and Analysis.cpp | Results and last completed live packets → charts, table and local files | Compare bars and history to understand their different data sources. The file dialog supplies a path for Results::csv. |
| Tests.cpp and build.ps1 | Test cases and chosen configuration → process success or failure | CHECK throws in both build modes. Full mode adds the default 1,000-trial run. The script discovers MSBuild and builds the whole solution before running CoreTests. |

## A useful debugging exercise

Set a breakpoint inside the failed completion branch in Packet::event. Run the `packetTests` fixture under the debugger. One hop has already succeeded. During the two forced failures, current stays at node 1 and TTL stays at one. The test then restores the link. The 37 ms ban expires, the final 40 ms transfer consumes the last TTL, and the packet reaches node 2 at 317 ms. That total includes the first hop, two timeouts, the ban and the final hop.

To inspect real outcomes, use the raw export and group by trial number. The three rows have the same trial seed and endpoints. Compare attempts, replans and successful hops to explain a delay gap. CPU time cannot determine the winner.
