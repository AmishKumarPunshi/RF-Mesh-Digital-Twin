# Architecture and data flow

The solution builds two executables. Both compile the same four domain implementation files and the experiment module. The test executable has a console entry point. The desktop application uses a modal MFC main dialog and GDI+ rendering. Closing that dialog ends the process.

```mermaid
flowchart TD
    Settings --> Config
    Config --> Simulation
    Simulation --> Campus
    Campus --> Radio
    Radio --> Graph
    Graph --> Search
    Search --> Packet
    Packet --> Simulation
    Simulation --> Display
    Simulation -->|copy| Benchmark
    Benchmark -->|individual trials| Simulation
    Benchmark --> Results
    Results --> Charts
    Results --> CSV
    Packet -->|completed live history| Charts
```

## Environment and graph

A Config value carries the RF, mobility and timing parameters. Campus owns a vector of nodes. IDs index that vector and remain stable for the life of a layout. The last three slots always represent towers. Disabling them omits their links, display, selection and coverage contributions. This avoids renumbering active pagers.

The original view used a 1,000-unit square with a metre-based separation comment, 50 users, a Y-up coordinate system and a 50 ms movement timer. The RF version treats each unit as one metre. It takes positions and sizes from RF_mesh2View.h and labels from PathView.cpp in commit abc0681. The original contains four unnamed rectangles. To match the requested tower count, the first three supply centres (605,705), (485,300) and (930,475). The fourth, centred at (305,745), is omitted.

Pagers start at least 10 m apart from each other with a random heading and a speed of 1–2 m/s. Positions can be indoors. Every 10 ms of virtual time the heading may change by up to 60 degrees. The turn probability is 1 − exp(−Δt/4), with the movement multiplier applied to elapsed movement time. Boundary reflections keep the nodes in bounds. There is no collision avoidance after placement. The square map uses the same scale on both axes and inverts Y for the screen. Picking uses the same transform.

Radio keeps a triangular vector of shadow states. Each graph refresh processes unordered pairs once for geometry and shadowing, then considers each direction separately. A vector of adjacency vectors stores only viable directed edges. Search uses vertex-indexed score, predecessor, hop and closed arrays and a priority queue. A packet's ordered map stores directed exclusions and their expiry ages. The shared graph stays unchanged during searches.

## Time and forwarding

The main timer samples elapsed wall time and applies a display multiplier, carrying fractional milliseconds. A single stalled frame contributes at most 150 wall milliseconds. The UI checks a 12 ms work budget after each short step. If it runs out, playback slows and discards excess wall-clock backlog. Each virtual event still runs in order. A single expensive step can exceed the budget. Simulation advances in integer milliseconds to the earliest movement boundary, graph refresh, packet due time, lifetime deadline or requested end time. If events coincide, movement runs first, graph refresh second and packet events last. Attempts already in flight keep their sampled result.

```text
start → plan → transmit → success → transfer and consume one TTL
           ↑        │                     │
           │        │                     ├─ destination → delivered
           │        │                     ├─ zero TTL → exhausted
           │        │                     └─ validate next edge → send or replan
           │        └─ timeout → retry or ban directed edge and replan
           └─ no path → wait for next refresh or earliest ban expiry
```

An exact-deadline arrival is resolved before expiration. An unfinished attempt at the lifetime limit is counted as started and the packet expires. The source and cumulative time zero start each history. Each later time corresponds to an actual transfer, so consecutive differences include intervening waits and failures. A temporarily missing link retains its consecutive failure count until success, a different receiver or a ban. A separate vector stores fixed world-space endpoints of successful transmissions. Successful hop count is the history length minus one. An additional attempt after failure at the same relay counts as a retransmission even if rerouting changes the receiver.

## Windows and concurrency

App.cpp owns the live Simulation, settings, controls, last completed race, results and worker lifetime. The map uses an off-screen bitmap and one BitBlt. A separate coverage bitmap is refreshed independently of painting in approximately 5 ms slices. Each pending grid uses a copy of the sampled campus. The display swaps in completed bitmaps and discards obsolete work on relevant settings changes. The settings dialog edits a draft. A successful apply constructs a new seeded simulation.

A benchmark uses std::async with an explicit asynchronous launch and a value copy of the live simulation. The UI skips advancement and map work, checks two atomic fields and polls the future without blocking. Each trial gets a private simulation shared by all three packet copies. Its timer and graph refresh phase start at zero. Positions and movement headings come from the live snapshot unless randomized. Baseline recomputes current links before freezing them, even when the live map was between graph updates. Only completed results replace the previous table. The worker never accesses MFC objects. Closing requests cancellation, and the dialog destructor waits for the worker before its progress storage is destroyed. The original live simulation is never advanced by trial work.

For future integration, feed positions expressed in metres and persistent IDs into Campus. Advance one virtual clock for both models, adapt physical obstacles separately from RF attenuators and keep the routing API independent of the physical pathfinder.
