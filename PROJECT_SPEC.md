# PROJECT: Dynamic RF Mesh Routing and Stochastic Performance Analysis in a Campus Digital Twin

## 1. Your role and primary objective

Act as a senior C++ software engineer with expertise in:

- Microsoft Foundation Classes (MFC)
- Native Windows desktop application development
- Data structures and graph algorithms
- Wireless mesh communication networks
- Computational geometry
- Discrete-time and stochastic simulations
- Monte Carlo experimentation
- Scientific data visualization

I am an undergraduate electrical engineering student developing an end-semester Data Structures and Algorithms project.

The repository you have been given contains an existing C++ MFC application developed by my teammate, which implements a simplified campus environment populated by moving people, buildings and obstacles, along with physical pathfinding demonstrations using BFS, DFS and A*.

My responsibility is to implement a separate RF mesh communication simulation using the same campus environment and general visual identity.

Your task is to autonomously design, implement, test, debug and deliver a complete, functional, standalone C++ MFC application implementing the specifications below.

I have limited experience with MFC, Visual Studio project configuration and Git. Therefore, do not merely provide code snippets, instructions for manually connecting components, or partially completed classes. Perform the implementation directly in the accessible repository and provide a complete Visual Studio solution.

The intended final workflow for me is:

1. Open the generated `.sln` file in Visual Studio.
2. Select the appropriate configuration.
3. Build and run the application.
4. Use all implemented features without manually writing or integrating additional MFC code.

Prioritize correctness, completeness, reliability, maintainability and a polished demonstration experience.

Do not stop after producing an implementation plan. Proceed through implementation, testing, debugging and documentation.

## 2. Repository inspection and Git safety

Before implementing anything:

- Inspect the complete repository structure.
- Identify the existing Visual Studio solution, project files, resources, MFC application architecture, classes and entry points.
- Understand how buildings, people, coordinate transformations, node movement, timers and drawing operations are currently implemented.
- Identify the existing campus dimensions, coordinate system, building names, obstacle positions and population size.
- Determine the existing MSVC toolset, C++ language standard, Windows SDK and project configuration.
- Inspect the active Git branch and working tree.
- Identify which commit contains the merged physical-layer implementation.

Preserve the existing implementation.

Create a new feature branch named `feature/rf-mesh`, or an appropriately numbered variant if that branch already exists and is in use.

If the working tree contains uncommitted user changes, do not discard, overwrite or silently stash them. Preserve them and use a safe separate working directory or worktree when necessary.

Do not force-push, delete existing branches, rewrite Git history or merge into the main branch.

Do not make changes to unrelated teammate code.

Create a separate standalone RF mesh application, preferably in a dedicated `RFMeshSimulator` directory containing its own solution and project files.

Reusing or duplicating relevant portions of the existing campus and movement implementation is explicitly permitted. Immediate integration with the existing physical-layer application is not required.

The RF application must not depend on building or executing the original application.

Preserve useful architectural conventions from the original project wherever reasonable, but do not inherit unnecessary bugs, boilerplate or dependencies.

Do not create an additional remote GitHub repository unless explicitly requested.

## 3. Technology constraints

The following requirements are mandatory:

- Native C++.
- Microsoft Foundation Classes (MFC).
- Visual Studio-compatible project and solution.
- Prefer C++17 or a newer standard already supported by the repository.
- Windows desktop application.
- No Python runtime dependencies.
- No Qt, Electron, web-based UI or alternative application frameworks.
- No actual RF hardware requirements.
- No external server, API or internet connectivity required for normal operation.
- Prefer the C++ standard library, MFC, Win32 APIs and GDI/GDI+.
- Avoid external charting libraries and unnecessary third-party dependencies.
- Use native C++ implementations of the required data structures and routing algorithms.

Use the repository's existing toolset wherever practical. Do not unnecessarily require a newer Visual Studio version.

Support x64 Debug and Release configurations, and retain other configurations if useful.

Generate all required `.sln`, `.vcxproj`, `.vcxproj.filters`, resource files, headers, source files and configuration files.

Do not use absolute machine-specific paths.

The complete project should be portable to another Windows machine with the appropriate Visual Studio C++ and MFC components installed.

## 4. Conceptual overview

The application represents a simplified digital twin of a campus-wide RF pager network.

Each moving person carries a wireless pager capable of receiving, decoding and retransmitting packets.

The environment includes:

- Mobile human-carried pager nodes.
- Three stationary, higher-capability RF relay towers.
- Buildings that attenuate RF propagation.
- Dynamically changing network connectivity.
- Stochastic signal shadowing.
- Probabilistic packet transmission failures.
- Multiple competing routing strategies.

Represent the network as a dynamic, directed, weighted graph.

Vertices represent pager nodes and stationary relay towers.

Edges represent currently feasible RF communication links.

Edge properties include received signal strength, packet reception probability and routing costs.

The user selects a source and destination node. Three independent copies of the same packet are then transmitted through the same evolving environment using three different routing algorithms.

Animate their progression, compare their behaviour, record performance metrics and provide statistical benchmarking capabilities.

The purpose is to investigate how different routing objectives behave under changing topology, environmental attenuation and unreliable communication.

## 5. Campus environment and node movement

Reuse the original application's campus layout wherever possible.

Preserve the original:

- Building positions and dimensions.
- Building names.
- Campus proportions.
- General coordinate system.
- Approximate population.
- Existing visual familiarity.

The original environment includes named buildings such as Admin, Central Library, Auditorium, SEECS, NBS, C2, S3H, MRC, SNS and Academic Block. Use the repository as the authoritative source for their precise placement and naming.

Convert the three unlabelled rectangular obstacles into stationary RF relay towers located at their centres.

In this standalone RF application, buildings are not physical barriers to moving pager nodes.

Mobile nodes may enter and exit buildings. This is an intentional abstraction and a permitted difference from the original physical-layer simulation.

Buildings should appear translucent in the RF interface.

Reuse the existing stochastic node movement logic where appropriate, adapting it to allow indoor movement.

Each moving node must have:

- A unique and stable integer ID.
- A two-dimensional world position.
- A movement direction or velocity.
- A speed.
- A transmission power.
- An antenna gain.
- A node type.
- An indoor/outdoor status.

Movement should be smooth and temporally coherent, with occasional stochastic changes in direction rather than independently randomized coordinates every frame.

Nodes must remain inside campus boundaries.

Stationary towers must never move.

Provide configurable population size, with the existing repository's population as the initial default.

Provide a node movement speed multiplier and the ability to freeze movement.

Keep simulation coordinates separate from display pixels. Resize the application without changing the physical geometry of the simulation.

Determine the conversion between world coordinates and metres from the existing implementation. If no meaningful conversion exists, choose and document a consistent illustrative campus scale.

## 6. RF node types

Implement two node types.

### 6.1 Mobile pager nodes

Default characteristics:

- Transmission power: 14 dBm.
- Antenna gain: 0 dBi.
- Mobile.
- Capable of originating, receiving and forwarding packets.

### 6.2 Stationary relay towers

Default characteristics:

- Transmission power: 20 dBm.
- Antenna gain: 3 dBi.
- Stationary.
- Capable of originating, receiving and forwarding packets.

These towers are regenerative digital relays, not analog RF amplifiers.

They receive, decode and retransmit messages.

Do not artificially force routing algorithms to use towers.

Towers should become naturally advantageous because their superior transmission power and antenna gain improve connectivity.

Allow towers to be enabled or disabled through the user interface.

Disabled towers must be excluded from graph construction, routing and heatmap calculations.

Both towers and mobile pagers must be selectable as source or destination endpoints when enabled.

## 7. RF propagation model

Implement a physically motivated but computationally lightweight RF propagation model.

The model is illustrative and is not intended to reproduce a specific commercial radio or actual measured campus propagation.

### 7.1 Received signal strength

For transmission from node i to node j:

`Pr(i,j) = Pt(i) + G(i) + G(j) - L(i,j)`

Where:

- Pr is received signal strength in dBm.
- Pt is transmitter power in dBm.
- G represents antenna gain in dBi.
- L represents total propagation loss in dB.

### 7.2 Total propagation loss

Use:

`L(i,j) = L0 + 10*n*log10(max(d(i,j), d0)/d0) + Nw*Lw + alpha*db + X(i,j,t)`

Definitions:

- L0: Reference path loss in dB.
- d0: Reference distance in metres.
- d(i,j): Euclidean distance between transmitter and receiver.
- n: Environmental path-loss exponent.
- Nw: Number of building boundaries intersected by the transmission segment.
- Lw: Attenuation per intersected wall in dB.
- db: Total length of the transmission segment inside building interiors, in metres.
- alpha: Additional building penetration loss per metre.
- X(i,j,t): Temporally correlated Gaussian shadowing term in dB.

Clamping distance to at least d0 prevents numerical singularities and unphysical near-distance gains.

### 7.3 Building intersection and penetration depth

Represent buildings using the existing rectangular geometry.

For every candidate RF link, calculate:

1. How many building boundaries the transmission line crosses.
2. The total distance travelled inside building interiors.

Implement a robust line-segment versus axis-aligned rectangle clipping algorithm, such as Liang–Barsky or an equivalent method.

Correctly handle:

- Both nodes outside a building.
- One node inside a building.
- Both nodes inside the same building.
- Nodes inside different buildings.
- Signals passing through multiple buildings.
- Signals that merely touch a building corner.
- Signals tangent to a building boundary.
- Horizontal and vertical segments.
- Coincident node positions.

A signal entering and exiting a building normally incurs two wall losses.

A signal originating inside a building and exiting normally incurs one wall loss.

Two nodes inside the same building incur interior penetration loss even if no exterior wall is crossed.

Tangential contact without entering a building should not incur artificial interior penetration loss.

Document the treatment of exact boundary cases.

Do not model physical diffraction, ray tracing or electromagnetic fields.

### 7.4 Temporally correlated shadowing

Implement an autoregressive Gaussian shadowing process:

`X_new = rho*X_old + sigma*sqrt(1-rho*rho)*Z`

Where:

- Z is an independent standard normal random variable.
- rho is the temporal correlation coefficient.
- sigma is the stationary standard deviation in dB.

Initialize each shadowing state from the appropriate Gaussian distribution.

Update shadowing on the simulation graph refresh interval, not on each rendering frame.

Maintain stable shadowing state associated with node pairs. If practical, use reciprocal shadowing for the two directions of the same physical link while allowing directional received power to differ.

Do not independently regenerate shadowing on every query to the same edge.

If a node pair becomes disconnected and later reconnects, retain its shadowing state while the nodes continue to exist.

### 7.5 Packet reception probability

Convert received signal strength into a packet reception probability using:

`p(i,j) = 1 / (1 + exp(-(Pr(i,j)-Pthreshold)/s))`

Where:

- Pthreshold is the receiver threshold in dBm.
- s is a configurable transition width in dB.

Use a numerically stable implementation.

Clamp computed probabilities into the valid interval from zero to one.

A link is considered viable if its packet reception probability is at least the configured minimum viable probability.

Probabilities below that threshold are excluded from the routing adjacency graph.

Do not interpret these probabilities as experimentally validated LoRa packet error rates.

### 7.6 Default RF parameters

Initialize the simulator with:

| Parameter | Default |
|---|---:|
| Pager transmission power | 14 dBm |
| Relay transmission power | 20 dBm |
| Pager antenna gain | 0 dBi |
| Relay antenna gain | 3 dBi |
| Reference distance d0 | 1 m |
| Reference path loss L0 | 40 dB |
| Path-loss exponent n | 2.7 |
| Wall attenuation Lw | 8 dB |
| Interior attenuation alpha | 0.3 dB/m |
| Receiver threshold | -90 dBm |
| Sigmoid transition width s | 4 dB |
| Shadowing standard deviation | 3 dB |
| Shadowing correlation rho | 0.95 |
| Minimum viable link probability | 0.05 |

Expose these parameters through a settings dialog or an organized settings panel.

Validate all numerical inputs.

After inspecting the campus scale, determine whether these defaults produce a reasonably connected but nontrivial network.

If necessary, tune the illustrative campus scale or default RF parameters to make the initial simulation demonstrable. Document every deviation from these requested defaults and its reason.

Do not artificially guarantee that every node is reachable.

Disconnected nodes and network partitions are legitimate simulation outcomes.

## 8. Graph representation and data structures

Use a directed weighted adjacency list as the primary routing representation.

A directed graph is necessary because transmission power differences can make communication feasibility asymmetric.

Each graph vertex refers to a stable node ID.

Each edge should store at least:

- Source node ID.
- Destination node ID.
- Distance.
- Received signal strength.
- Packet reception probability.
- Number of intersected walls.
- Total building penetration distance.
- Expected transmission cost.

Use suitable standard C++ data structures, including:

- `std::vector` for node collections and adjacency lists.
- `std::priority_queue` for heap-based searches.
- Arrays, vectors or maps for predecessor and distance tracking.
- Appropriate visited-state structures.
- Queues or event structures for packet forwarding.
- Stable random-number generators.

For approximately 50 nodes, straightforward pairwise graph reconstruction is acceptable.

Construct candidate edges in both directions for every distinct node pair.

Do not create self-edges.

Use a default graph reconstruction interval of 100 simulated milliseconds.

Temporarily blacklisted links must be filtered independently for each packet's routing state, rather than globally removed from the environment.

Separate graph construction, routing algorithms, propagation calculations, packet state and visualization.

Do not place the entire implementation in one MFC view class.

## 9. Required routing algorithms

Implement exactly three primary competing routing algorithms.

Do not substitute BFS, DFS or A*, as those are already used by the original physical-layer component.

### 9.1 Dijkstra's algorithm

Objective: minimize expected end-to-end packet forwarding latency.

Use a min-priority queue and a nonnegative additive edge cost.

At minimum, incorporate the agreed ETX-inspired cost:

`ETX(i,j) = 1 / p(i,j)`

For a simplified transmission-time model:

`w(i,j) = t_success / p(i,j)`

Prefer the following slightly more faithful cost when successful transmission and failed-attempt timeout durations differ:

`w(i,j) = t_success + ((1-p(i,j))/p(i,j))*t_failure`

This follows from a geometric number of failed attempts before success under independent attempts and constant link probability.

Use the preferred expected-delay expression consistently in Dijkstra and explain it in the documentation.

It is an approximate local routing cost; finite retry limits, topology changes and replanning mean actual observed latency can differ.

Implement ordinary Dijkstra correctly, including predecessor tracking and path reconstruction.

### 9.2 Greedy Best-First Search

Objective: prioritize geographical proximity to the destination.

Use:

`h(v) = EuclideanDistance(v, destination)`

The priority queue orders candidate nodes using h(v).

Only viable RF links may be explored.

Implement genuine Greedy Best-First graph search with a frontier, visited tracking and predecessor reconstruction.

Do not silently replace it with A*.

Do not implement simple one-neighbour greedy forwarding and call it Greedy Best-First Search.

It may find a feasible but suboptimal route because it does not directly optimize cumulative latency or link reliability.

### 9.3 Widest Path

Objective: maximize the minimum packet reception probability encountered along the selected route.

The path score is:

`bottleneck(path) = min(p(edge)) for every edge in path`

The algorithm selects the route that maximizes this bottleneck value.

Implement a modified Dijkstra-like algorithm using a max-priority queue.

The relaxation operation is:

`candidate = min(best[current], probability(current, neighbour))`

Update a neighbour if the candidate improves its current bottleneck score.

Initialize the source bottleneck score to 1.

Use a deterministic tie-breaking rule, preferring fewer hops and then stable node ordering where practical.

Document that maximizing bottleneck reliability does not necessarily maximize the product of all link probabilities or minimize expected delivery latency.

### 9.4 Common routing interface

All three algorithms must accept equivalent inputs:

- Current graph snapshot.
- Source node ID.
- Destination node ID.
- Applicable temporary edge exclusions.

All must return:

- Whether a route was found.
- Ordered path of node IDs.
- Number of nodes expanded.
- Number of edges examined.
- Routing computation time.
- Relevant algorithm-specific path cost.

Use deterministic tie-breaking where possible.

Measure computation time using `std::chrono::steady_clock` or another appropriate monotonic high-resolution clock.

Do not include rendering time, intentional animation delays or simulated packet transmission latency in algorithm computation time.

The comparison should demonstrate three distinct routing objectives rather than implying that all algorithms optimize the same quantity.

## 10. Packet state and forwarding behaviour

When the user initiates a packet race, create three independent logical copies of the same packet.

Each copy uses one of the three routing algorithms.

All copies share:

- The same source.
- The same destination.
- The same initial simulation time.
- The same environmental state.
- The same node mobility trajectories.
- The same underlying shadowing process.

Each copy maintains independent routing and forwarding state.

Packets do not physically interfere with one another.

Each packet should maintain:

- Unique packet ID.
- Assigned routing algorithm.
- Original source.
- Destination.
- Current relay.
- Planned route.
- Actual traversed route.
- Remaining TTL.
- Successful hop count.
- Total transmission attempts.
- Failed transmission count.
- Consecutive failure count.
- Replanning count.
- Cumulative simulated latency.
- Cumulative CPU routing computation time.
- Cumulative nodes expanded.
- Cumulative edges examined.
- Per-hop timing history.
- Temporary link blacklist.
- Current forwarding status.
- Final success or failure reason.

Use an explicit packet state machine.

Suggested states:

- Idle.
- Planning.
- Transmitting.
- Awaiting outcome or acknowledgement.
- Retrying.
- Replanning.
- Waiting for connectivity.
- Delivered.
- TTL exhausted.
- Timed out.
- Cancelled.

### 10.1 Transmission attempts

For a viable link from node i to j, generate a uniform random number u in the interval from zero to one.

A transmission succeeds if:

`u < p(i,j)`

Define a consistent event-time convention for evaluating link probability, preferably at the start of the transmission attempt.

A successful attempt transfers the packet to the receiving node after the configured successful-hop duration.

An unsuccessful attempt consumes the configured failure timeout.

Treat acknowledgement handling as abstracted into the probability of successful forwarding.

Do not implement a separate RF acknowledgement packet protocol.

### 10.2 Successful forwarding

Upon successful transmission:

- Transfer packet ownership to the receiving node.
- Decrement remaining TTL by one.
- Increment successful hop count.
- Record the actual node ID reached.
- Record hop duration and cumulative latency.
- Clear consecutive failure state for the completed hop.
- Animate the receiving node lighting up briefly.
- Continue towards the destination.

If the receiving node is the destination, mark the packet delivered immediately, even if its remaining TTL has just reached zero.

### 10.3 Failed forwarding

Upon failure:

- The packet remains at the current transmitting relay.
- Do not move it back to the original source.
- Do not decrement TTL.
- Record the failed attempt.
- Display a brief red failure indication.
- Retry the transmission if appropriate.

After two consecutive failures on the same planned link:

- Temporarily blacklist that directed link for that packet copy.
- Clear the obsolete remaining route.
- Recompute the route from the current relay to the destination.

### 10.4 Dynamic route invalidation

Before attempting each planned hop, verify that its edge still exists in the latest routing graph.

If the edge has become nonviable because of movement or signal changes, replan from the current relay.

Do not recompute routes every rendering frame unnecessarily.

Replan when:

- No route has yet been computed.
- A required link disappears.
- The retry threshold is reached.
- A planned route otherwise becomes invalid.

If no route exists, enter a waiting-for-connectivity state and retry routing after an appropriate graph refresh or blacklist expiry interval.

Avoid repeated zero-time replanning loops.

### 10.5 TTL and packet expiration

TTL represents the maximum number of successful forwarding hops available to a packet.

The default is eight hops.

TTL does not reset upon reaching a relay tower.

TTL does not decrease during retransmissions or waiting.

If TTL reaches zero before delivery, terminate the packet with the appropriate failure reason.

The default routing algorithms may compute routes without incorporating TTL as an additional optimization dimension. If a planned path exceeds the remaining TTL, do not incorrectly report that no physical route exists. Enforce the limit during forwarding and report TTL exhaustion separately.

A packet must also have a maximum simulated lifetime to prevent endless retries and waiting.

### 10.6 Default timing parameters

| Parameter | Default |
|---|---:|
| Initial TTL | 8 hops |
| Successful forwarding duration | 40 simulated ms |
| Failed-attempt timeout | 100 simulated ms |
| Consecutive failures before rerouting | 2 |
| Temporary blacklist duration | 1000 simulated ms |
| Maximum packet lifetime | 10000 simulated ms |
| Graph refresh interval | 100 simulated ms |
| Suggested internal simulation step | 10 simulated ms |

Make these values configurable where appropriate.

Use one consistent unit for internal time representation and avoid unit-conversion errors.

Direct source-to-destination delivery must be permitted.

## 11. Simulation architecture and virtual time

Separate the simulation clock from real-world rendering time.

Implement a deterministic virtual-time simulation core.

A live demonstration and a headless benchmark must use the same simulation logic.

The rendering layer should display simulation state rather than determine the underlying physical or routing outcomes.

Suggested implementation:

- Fixed simulation timestep or correctly ordered discrete events.
- Independently scheduled mobility updates.
- Graph refreshes at the configured interval.
- Packet forwarding events at their appropriate simulated times.
- Rendering refreshes on a separate UI timer.

Changing animation speed must not change measured simulation outcomes for an identical seed and configuration.

CPU time spent rendering must not be included in simulated network latency.

At normal or reduced animation speed, users must be able to follow each hop visually.

Provide controls to slow down, accelerate and pause the live visualization.

Default the animation speed to a visually understandable value. A nominal 40 ms simulated hop may otherwise be too quick to observe.

This animation slowdown must never artificially increase measured simulated packet latency.

## 12. MFC user interface

Produce a polished, functional and reasonably compact native MFC interface.

Preserve the recognizable campus map from the original project while making RF-specific visual elements distinct.

Use existing MFC application architecture where appropriate. A document/view structure or a well-structured dialog-based application is acceptable, provided the resulting application is reliable and maintainable.

Prefer a resizable main window with:

- Campus simulation canvas.
- Control and settings panel or toolbar.
- Live packet status information.
- Results panel or separate analysis window.

Avoid excessive visual clutter and unnecessary decorative graphics.

All controls must actually function.

### 12.1 Campus map

Display:

- Grid or map background consistent with the original project.
- Translucent rectangular buildings.
- Building labels.
- Moving mobile pager nodes.
- Three distinguishable stationary towers.
- Selected source and destination.
- Optional connectivity graph.
- Current packet positions.
- Actual packet trajectories.
- Optional planned routes.
- Optional RF coverage heatmap.

Use double-buffered drawing to avoid flickering.

Resize the visualization proportionally while maintaining correct coordinate transforms and hit-testing.

### 12.2 Colour conventions

Use the following consistent visual identities:

- Source node: glowing cyan.
- Destination node: glowing magenta.
- Dijkstra route and packet: blue.
- Greedy Best-First route and packet: orange.
- Widest Path route and packet: green.
- Failed transmission: flashing red.
- Relay towers: gold or amber.
- Buildings: translucent grey.
- Background nodes: neutral or muted colour.
- Unselected graph links: thin, unobtrusive lines.

Use different line styles or labels in addition to colour where practical.

### 12.3 Node selection

Allow the user to select a source and destination by clicking directly on nodes.

Provide a clear interaction mechanism, such as:

- A Select Source mode.
- A Select Destination mode.
- Clicking the desired node.
- Visible selected-node highlighting.
- An optional random endpoint selection button.

Selected nodes must visibly light up and remain identifiable as they move.

Allow selection of enabled towers.

Prevent ambiguous or invalid selection states.

Either prevent selecting the same source and destination or handle it explicitly as immediate zero-hop delivery.

When inspecting a node, display:

- Node ID.
- Node type.
- Current world coordinates.
- Indoor/outdoor status.
- Transmission power.
- Antenna gain.
- Number of viable outgoing neighbours.

### 12.4 Live packet animation

Animate each packet copy travelling from its current transmitter towards the intended receiver.

Successful arrival should produce a short receiving-node pulse.

Failed attempts should produce a temporary red indication on the attempted link and leave the packet at its current transmitter.

Distinguish actual completed trajectories from future planned paths.

When multiple algorithms use the same edge, ensure their visualizations remain distinguishable through line styles, offsets, markers or another suitable technique.

Do not draw failed transmissions as successfully traversed hops.

### 12.5 Background RF links

Provide a toggle for displaying all currently viable RF links.

Colour links by reliability, for example:

- Green: high probability.
- Yellow or amber: intermediate probability.
- Red: weak but viable probability.

If reciprocal directions differ significantly, use arrows, directional indicators or an appropriate visual convention.

Do not allow background links to obscure the primary packet routes.

Provide a visible legend.

### 12.6 Main controls

Include functional controls for:

- Selecting source.
- Selecting destination.
- Randomizing endpoint selection.
- Starting a three-algorithm packet race.
- Pausing and resuming the simulation.
- Cancelling or resetting the current race.
- Resetting the environment.
- Freezing or enabling mobility.
- Adjusting movement speed.
- Adjusting animation speed.
- Setting population size.
- Setting TTL.
- Enabling or disabling towers.
- Toggling the connectivity graph.
- Toggling planned route visibility.
- Toggling actual travelled route visibility.
- Toggling the RF heatmap.
- Opening RF parameter settings.
- Choosing simulation or benchmark mode.
- Setting the benchmark iteration count.
- Setting or displaying a reproducible random seed.
- Starting and cancelling a benchmark.
- Viewing results and charts.
- Exporting results to CSV.

Organize less frequently used controls in menus or settings dialogs instead of crowding the main map.

Disable conflicting controls while an experiment is active.

## 13. RF coverage heatmap

Implement a toggleable RF coverage heatmap overlay.

For a hypothetical standard mobile pager at world position x, compute the maximum single-link reception probability to any currently enabled network node:

`H(x) = max_i p(x,i)`

Use a consistent direction convention, preferably transmission from the hypothetical pager to the existing node.

This metric represents best available outgoing single-link coverage, not guaranteed end-to-end connectivity or the probability of successful reception by at least one of multiple independent receivers.

Use the same RF propagation model, including:

- Transmission distance.
- Wall intersections.
- Interior penetration distance.
- Relevant antenna gains.
- Enabled towers.

For hypothetical locations without a persistent node-pair shadowing state, use zero-mean shadowing or another deterministic, documented approximation. Do not sample a fresh random shadowing value for every pixel on every redraw.

Display the coverage heatmap using a red-to-yellow-to-green gradient:

- Red: poor coverage.
- Yellow: moderate coverage.
- Green: strong coverage.

Provide a numerical legend from zero to 100 percent.

Compute the heatmap on a coarse grid and upscale the result for display.

Refresh less frequently than ordinary node rendering.

Cache the heatmap bitmap rather than recomputing it on each paint event.

Ensure that building outlines, tower symbols, node positions and packet trajectories remain legible when the overlay is enabled.

Make heatmap opacity adjustable if straightforward.

Heatmap calculation and rendering must be disabled during headless benchmarking.

## 14. Live numerical statistics

Display a separate status line or compact table for each routing algorithm.

Include:

- Algorithm name.
- Current packet status.
- Current node ID.
- Remaining TTL.
- Successful hops.
- Transmission attempts.
- Retransmissions.
- Replanning count.
- Cumulative simulated latency.
- Cumulative CPU routing computation time.
- Nodes expanded.
- Edges examined.
- Final delivery result.

Display simulated network latency in milliseconds.

Display actual routing computation time in microseconds.

Never combine these two metrics into a single number.

Update live statistics at a reasonable UI refresh rate.

## 15. Monte Carlo benchmarking

Implement a complete headless Monte Carlo benchmarking subsystem.

The user should be able to run 1000 trials by default, or select another positive iteration count.

Provide three experimental modes.

### Mode A: Deterministic baseline

- Freeze node movement.
- Freeze shadowing.
- Disable probabilistic packet failures.
- Every attempted viable link succeeds.

Retain propagation-derived link probabilities for graph construction and routing weights.

Document that this mode isolates routing choices and graph structure rather than emulating realistic unreliable packet delivery.

### Mode B: Static stochastic

- Freeze node positions.
- Enable time-varying correlated shadowing.
- Enable probabilistic transmission failures.
- Continue dynamic link updates caused by shadowing.

### Mode C: Dynamic stochastic

- Enable node mobility.
- Enable correlated shadowing.
- Enable probabilistic transmission failures.
- Continue dynamic graph reconstruction.

Mode C is the principal realistic demonstration mode.

### 15.1 Fair comparison requirements

Fairness is a critical requirement.

Do not allow algorithms to experience independently randomized initial campus conditions within the same trial.

For every trial:

1. Create a common initial environment snapshot.
2. Use the same source and destination IDs for all algorithms.
3. Ensure identical initial node positions and movement states.
4. Ensure identical initial shadowing states.
5. Ensure identical RF and timing settings.
6. Give each algorithm independent packet forwarding state.
7. Ensure environmental randomness is independent of routing algorithm execution order.

Prefer running the three packet copies inside a common deterministic environment with one shared virtual clock.

Alternatively, clone the exact same environment state into independent simulations with guaranteed identical environmental random processes.

Use separated random-number streams for:

- Initial environment or trial initialization.
- Node mobility.
- Shadowing.
- Packet transmission outcomes.

Avoid a shared sequential random generator whose state changes merely because one routing algorithm performs more operations or attempts more transmissions.

Where practical, use reproducible link/time/attempt-based random sampling so that equivalent transmission attempts encounter equivalent random conditions without introducing artificial global coupling.

Document the random-number strategy clearly.

A repeated benchmark with the same seed and settings should produce identical simulated delivery results, hop counts, retransmission counts and race outcomes.

CPU computation timings are naturally exempt from exact reproducibility.

### 15.2 Trial initialization

By default, benchmark the currently selected source and destination.

Keep these endpoint IDs fixed throughout the benchmark.

Use the current live environment snapshot as the common starting layout for all trials by default, while generating independent trial-level stochastic processes.

Provide optional endpoint randomization and independent initial-position randomization for broader experiments, but keep them disabled by default.

Each trial must produce independent statistical samples subject to the selected experiment mode.

### 15.3 Performance and threading

Before starting a benchmark:

- Snapshot the live simulation state.
- Pause live simulation advancement.
- Suspend expensive map rendering and animation.
- Disable heatmap updates.
- Disable conflicting controls.

Execute benchmark computation on a background worker thread.

Do not manipulate MFC UI objects directly from the worker thread.

Use appropriate thread-safe message passing, `PostMessage`, or a similarly suitable MFC mechanism to communicate progress and completion.

Keep the main application responsive.

Display:

- Completed trials.
- Total trials.
- Percentage completion.
- Cancellation control.

Cancellation must be cooperative and safely terminate the benchmark.

Do not use unsafe thread termination.

Prevent data races, use-after-free errors and application hangs during shutdown.

After benchmarking or cancellation, restore the original live environment and resume its previous paused or running state.

Benchmark simulation must not use artificial sleeps or wait for real-time packet transmission durations.

### 15.4 Benchmark metrics

For each algorithm, calculate:

- Number of attempted trials.
- Number of successful deliveries.
- Number of failed deliveries.
- Delivery success percentage.
- Mean successful delivery latency.
- Standard deviation of successful delivery latency.
- Median successful delivery latency.
- 95th percentile successful delivery latency.
- Mean successful hop count.
- Mean transmission attempts.
- Mean failed transmission attempts.
- Mean replanning count.
- Mean CPU routing computation time.
- Mean nodes expanded.
- Mean edges examined.
- Number of race wins.
- Race win percentage.
- Number of tied first-place finishes.
- Failure counts categorized by reason.

For delivery latency statistics, exclude unsuccessful deliveries and clearly display the successful sample count.

Do not represent failed deliveries as zero-duration successful deliveries.

For algorithms with zero successes, show latency metrics as N/A rather than divide by zero.

If straightforward, report a Wilson 95% confidence interval for the packet delivery success proportion.

### 15.5 Race winner definition

The winner is the algorithm that successfully delivers its packet in the least simulated time.

Failed deliveries cannot defeat successful deliveries.

If multiple algorithms finish at the same earliest simulated time, record a tie.

Report ties separately rather than awarding arbitrary wins according to algorithm iteration order.

If all three algorithms fail, categorize that trial as an all-failed trial.

Use the total number of completed trials as the denominator for overall outright win percentages, and label it clearly.

Do not define the winner using CPU routing execution time.

## 16. Required graphs and analysis interface

Implement all three primary graph types using native MFC drawing, GDI/GDI+, or another dependency-free native drawing approach.

Use consistent algorithm colours throughout the application.

All charts must include readable titles, axis labels, units and legends as appropriate.

Graphs must reflect genuine computed simulation results.

Do not use placeholder or randomly fabricated chart values.

### Graph 1: Average successful packet delivery latency

Bar chart.

- X-axis: routing algorithm.
- Y-axis: average simulated delivery latency in milliseconds.
- Three bars: Dijkstra, Greedy Best-First and Widest Path.
- Display numerical values.
- Lower values represent faster successful delivery.

Do not draw an N/A result as a zero-latency bar.

### Graph 2: Packet delivery success rate

Bar chart.

- X-axis: routing algorithm.
- Y-axis: successful delivery percentage.
- Fixed vertical scale from 0 to 100 percent.
- Display numerical values.
- Higher values indicate a higher probability of delivery under the tested conditions.

If confidence intervals are implemented, display them here where practical.

### Graph 3: Cumulative simulated latency versus successful hop count

Line chart with discrete integer hop indices.

- X-axis: successful hop index, beginning at zero.
- Y-axis: cumulative simulated packet latency in milliseconds.
- One line for each routing algorithm.

Use hop index rather than node ID because different algorithms may traverse different nodes.

The time difference between consecutive successful-hop points must include retries, timeout delays and waiting occurring between those hops.

Allow the user to inspect actual visited node IDs through the route log or chart labels where practical.

Do not extend shorter routes with artificial data.

For failed packets, stop the line at the final actual successful hop and indicate terminal failure separately.

Use the most recent live race as the default source for this chart. If providing benchmark trial selection, clearly identify which actual trial is displayed.

### Additional numerical analysis

Provide a readable comparative results table containing the remaining benchmark metrics.

Do not create excessive additional graphs.

Make charts and tables accessible after a benchmark and without rerunning the simulation.

## 17. CSV export

Implement CSV export using a native file-save dialog.

Provide export of:

### Summary statistics

One row per routing algorithm, including:

- Benchmark configuration.
- Experiment mode.
- Random seed.
- Number of trials.
- Delivery successes and failures.
- Success rate.
- Mean, median, standard deviation and percentile latency.
- Mean hop count.
- Mean retransmission count.
- Mean replanning count.
- Mean CPU routing computation time.
- Mean search expansion count.
- Race wins and win percentage.

### Raw trial results

One row per trial per algorithm, including:

- Trial number.
- Algorithm.
- Seed or reproducible trial identifier.
- Source and destination IDs.
- Success status.
- Failure reason.
- Simulated delivery or termination time.
- Successful hops.
- Transmission attempts.
- Retransmissions.
- Replanning count.
- CPU routing computation time.
- Nodes expanded.
- Race outcome.

Include appropriate column headers and explicit units.

Handle missing values appropriately.

Do not write invalid CSV when text contains separators or quotation marks.

## 18. Suggested software architecture

Adapt this structure to the inspected repository and MFC conventions.

Suggested modules or classes:

- `RFNode`: node properties and state.
- `Building`: campus geometry and attenuation.
- `SimulationConfig`: validated RF, movement and timing parameters.
- `CampusEnvironment`: map and population management.
- `MobilityModel`: stochastic movement.
- `PropagationModel`: path loss, wall intersection, penetration depth and shadowing.
- `RFGraph`: directed weighted adjacency list.
- `GraphBuilder`: dynamic connectivity reconstruction.
- `RoutingAlgorithms`: common interface and three search implementations.
- `RouteResult`: computed path and search statistics.
- `PacketState`: independent packet forwarding state.
- `PacketSimulator`: forwarding, retries, TTL and replanning.
- `SimulationEngine`: virtual clock and overall event coordination.
- `BenchmarkRunner`: headless experiments and thread control.
- `BenchmarkResults`: statistical aggregation.
- `HeatmapCalculator`: coverage grid computation.
- `CSVExporter`: results serialization.
- MFC view, dialog or frame classes for drawing and interaction.

The names are suggestions rather than mandatory naming conventions.

Keep the simulation core independent of MFC where reasonably possible.

This permits unit testing without launching the graphical application and simplifies future integration.

Use clear ownership and lifetime management.

Prefer RAII, standard containers and smart pointers where appropriate.

Avoid global mutable state, unnecessary raw allocations and overengineered abstractions.

Write code at a level that an undergraduate student can understand and defend after studying it.

## 19. Explicit scope exclusions

Do not implement:

- RF packet collision modelling.
- Interference between the three competing packet copies.
- Actual LoRa modulation or demodulation.
- A real Meshtastic-compatible protocol.
- Full distributed routing discovery.
- Actual radio communication.
- Electromagnetic field simulation.
- Ray tracing or physical diffraction.
- Detailed MAC-layer scheduling.
- Encryption or cybersecurity protocols.
- Real-world GIS integration.
- Networking servers.
- User authentication.
- Immediate integration with the existing physical-layer application.

Assume centralized knowledge of the current network graph.

This is an intentional simplification for demonstrating data structures and algorithms.

Do not expand the project beyond the specified requirements.

## 20. Implementation order

Work autonomously through the following milestones.

### Milestone 1: Repository and application foundation

- Inspect and preserve the existing code.
- Establish the feature branch.
- Create the standalone MFC solution.
- Implement or adapt the campus drawing and mobile nodes.
- Verify that the new application builds.

### Milestone 2: Simulation and RF core

- Implement world-coordinate handling.
- Implement mobile and stationary nodes.
- Implement building geometry calculations.
- Implement propagation and shadowing.
- Implement graph construction.
- Verify mathematical correctness with unit tests.

### Milestone 3: Routing algorithms

- Implement Dijkstra.
- Implement Greedy Best-First.
- Implement Widest Path.
- Test each on small manually verifiable graphs.

### Milestone 4: Packet simulation

- Implement packet state machines.
- Implement successful and failed forwarding.
- Implement TTL, retries and temporary blacklisting.
- Implement dynamic route recalculation.
- Implement reproducible virtual time.

### Milestone 5: Interactive visualization

- Implement node selection and illumination.
- Implement packet race animations.
- Implement link visualization.
- Implement live statistics.
- Implement simulation controls and settings.

### Milestone 6: RF heatmap

- Implement best-link coverage calculations.
- Implement cached graphical overlay.
- Verify performance.

### Milestone 7: Benchmarking and analytics

- Implement fair Monte Carlo benchmarking.
- Implement experimental presets.
- Implement background processing and cancellation.
- Implement statistical aggregation.
- Implement all three required charts.
- Implement CSV export.

### Milestone 8: Final testing and delivery

- Build Debug and Release configurations.
- Run simulation-core tests.
- Run end-to-end benchmark tests.
- Check UI behaviour and application shutdown.
- Fix discovered defects.
- Produce documentation and final deliverables.

Maintain a concise implementation progress file such as `IMPLEMENTATION_STATUS.md` if useful.

Do not consider a milestone completed merely because corresponding files exist.

## 21. Testing and correctness requirements

Implement automated tests for the simulation core, preferably through a lightweight separate C++ test executable without introducing third-party dependencies.

Ensure tests are repeatable.

At minimum, test the following categories.

### Geometry and propagation

- Clear line of sight.
- One wall intersection.
- Two wall intersections.
- Multiple buildings.
- Building penetration depth.
- Both endpoints inside one building.
- Tangential and corner contact.
- Coincident nodes.
- Received power decreasing with distance when other parameters are fixed.
- Additional building attenuation lowering received power.
- Tower gain improving appropriate link probabilities.
- Probability values remaining within valid bounds.
- Reproducible shadowing sequences.

### Graph and algorithms

- Simple connected graph.
- Disconnected graph.
- Asymmetric directed graph.
- Single-hop route.
- Multiple competing routes.
- Source equal to destination.
- Unreachable destination.
- Correct predecessor reconstruction.
- Dijkstra selecting a minimum expected-cost route.
- Greedy Best-First selecting based on its geographical heuristic.
- Widest Path selecting the maximum-bottleneck route.
- Stable tie handling.
- Temporary blacklisting.

Create at least one carefully designed test graph where the three routing strategies produce meaningfully different path choices.

### Packet behaviour

- Successful direct delivery.
- Successful multihop delivery.
- Failed transmission retaining packet ownership.
- Retransmission not decreasing TTL.
- Replanning after the configured failure threshold.
- Link invalidation caused by topology change.
- Delivery on the final available TTL hop.
- TTL exhaustion before arrival.
- Maximum packet lifetime expiration.
- Waiting for temporarily unavailable connectivity.
- Blacklist expiration.
- Independent packet copy state.

### Benchmarking

- One-trial benchmark.
- Small multi-trial benchmark.
- Full default 1000-trial benchmark.
- Deterministic repeatability for the same seed.
- Correct race tie handling.
- Correct all-failed handling.
- Correct success percentages.
- Correct exclusion of failed deliveries from latency averages.
- Safe zero-success calculations.
- Independent environmental randomness from algorithm execution order.
- Cancellation.
- Restoration of original live simulation state.

### MFC interface and stability

Where the execution environment supports GUI testing, verify:

- Clean application launch.
- Window resizing.
- Node selection and highlighting.
- Running a complete packet race.
- Pausing and resuming.
- Toggling towers.
- Toggling RF graph and heatmap.
- Opening and applying settings.
- Displaying all three graphs.
- Exporting CSV.
- Benchmark progress and cancellation.
- Closing the application during or after benchmarking.
- No obvious rendering flickering.
- No excessive memory or CPU usage.

Do not claim to have manually or visually verified GUI interactions unless they were actually performed.

If GUI testing cannot be automated, provide a precise manual smoke-test checklist.

## 22. Build verification

This is an essential requirement, not an optional final suggestion.

Detect whether the current execution environment is native Windows with a usable Visual Studio and MFC installation.

Locate MSBuild using appropriate Visual Studio discovery mechanisms, such as `vswhere`, where available.

Build the actual generated `.sln` or `.vcxproj` using the installed Windows toolchain.

Do not merely compile standalone C++ logic and claim that the complete MFC application builds.

Build both:

- Debug x64.
- Release x64.

Resolve compiler, linker and resource compiler errors.

Verify that the expected executable is generated.

Launch the application when the environment and permissions permit.

If build components are missing:

- Identify the exact missing components.
- Provide their Visual Studio Installer names.
- Do not silently switch to another GUI framework.
- Do not install system-wide software or modify unrelated machine settings without authorization.

If execution occurs in a non-Windows cloud environment:

- Complete as much implementation and testing as possible.
- Compile and test portable simulation-core code where possible.
- Explicitly state that the native MFC application remains unverified.
- Provide exact Windows build commands.
- Provide a simple build-validation script suitable for running locally.
- Do not fabricate successful build logs or GUI verification.

Continue debugging until the project builds successfully when the required toolchain is actually available.

## 23. Documentation and presentation preparation

Produce useful documentation aimed at an undergraduate who will need to understand and defend the project.

### `README.md`

Include:

- Project overview.
- Required Visual Studio components.
- Exact solution path.
- Exact build and run instructions.
- Description of controls.
- Instructions for performing a packet race.
- Instructions for performing benchmarks.
- Instructions for exporting results.
- Known limitations.

The README must be understandable to someone unfamiliar with MFC and Git.

### `PROJECT_ARCHITECTURE.md`

Include:

- Software architecture.
- Responsibilities of major files and classes.
- Simulation data flow.
- Graph construction process.
- Packet state machine.
- Interaction between simulation logic and MFC.
- Threading design.
- Data structure choices.
- Future integration considerations.

Use readable Mermaid diagrams or ordinary text diagrams where appropriate.

### `RF_MODEL.md`

Explain:

- Every propagation equation.
- All parameter definitions and units.
- Building intersection geometry.
- Received power.
- Temporally correlated shadowing.
- Packet reception probability.
- Directional links.
- Expected transmission cost.
- Heatmap interpretation.
- Physical limitations of the model.

Clearly distinguish physically motivated equations from illustrative parameter choices.

### `ALGORITHMS_AND_VIVA.md`

Explain:

- Why Dijkstra, Greedy Best-First and Widest Path were selected.
- Their pseudocode.
- Their respective optimization objectives.
- The relevant data structures.
- Time and space complexity under the implemented representation.
- How path reconstruction works.
- Why a directed adjacency list is used.
- Dynamic graph construction complexity.
- Why temporary blacklisting is useful.
- How TTL differs from retransmission limits.
- Why CPU execution time differs from network latency.
- Why widest-path reliability is not end-to-end reliability.
- How fair Monte Carlo comparisons are implemented.
- Meaning of the generated graphs.
- Expected trade-offs between algorithms.
- Important assumptions and limitations.
- Potential viva questions with concise technically correct answers.

Do not predetermine which algorithm must win.

Interpret actual benchmark results rather than manufacturing outcomes consistent with an assumed hypothesis.

### `CODE_WALKTHROUGH.md`

Provide a recommended reading order for the source files.

For each major file, describe:

- Its purpose.
- Its principal classes or functions.
- Important inputs and outputs.
- Which other modules interact with it.
- Key logic that should be understood before presentation.

Do not simply reproduce the source code in documentation.

### `TEST_REPORT.md`

Record:

- Build configurations tested.
- Actual build outcomes.
- Automated tests executed.
- Test results.
- Benchmark tests executed.
- Any GUI checks actually performed.
- Known outstanding issues.
- Features requiring manual verification.

Never invent test results.

## 24. Definition of done

The implementation is complete only when the following conditions are satisfied or explicitly identified as blocked by the environment:

- A standalone native C++ MFC Visual Studio solution exists.
- The original physical-layer application remains preserved.
- The new application contains the original recognizable campus environment.
- Mobile nodes move stochastically and can enter buildings.
- Three stationary relay towers exist and function.
- RF propagation incorporates logarithmic distance loss, wall loss, interior penetration depth and correlated Gaussian shadowing.
- A dynamic directed weighted adjacency graph is generated.
- Dijkstra is implemented correctly.
- Greedy Best-First Search is implemented correctly.
- Widest Path is implemented correctly.
- Three independent packet copies can race between selected endpoints.
- Source and destination nodes light up upon selection.
- Successful and unsuccessful transmissions are visibly distinguishable.
- Packet retries, TTL, timeouts and rerouting function correctly.
- Stationary towers can be enabled or disabled.
- The RF connectivity graph can be visualized.
- An RF coverage heatmap functions.
- RF and simulation parameters can be adjusted.
- Deterministic, static stochastic and dynamic stochastic benchmark modes work.
- The 1000-trial benchmark runs without rendering and without freezing the UI.
- Benchmark progress and cancellation work.
- The three required performance charts display genuine results.
- Numerical comparison statistics are available.
- CSV export functions.
- The simulation core passes its automated tests.
- The complete MFC application builds successfully if the native toolchain is available.
- Documentation and viva preparation files exist.
- No unrelated teammate code has been unnecessarily modified.
- No major functionality is represented by nonfunctional buttons, placeholders or unfinished TODOs.

## 25. Final delivery instructions

Commit coherent changes to the feature branch when appropriate.

Do not merge or push changes to shared branches without my approval.

Exclude generated build directories, Visual Studio caches, `.vs` folders, intermediate object files and other unnecessary artifacts from version control.

Preserve all required source files, project files and resources.

At the end of the task, provide a concise delivery report containing:

1. What was implemented.
2. The Git branch containing the implementation.
3. The exact relative path to the standalone Visual Studio solution.
4. The recommended configuration to select.
5. The exact executable path if it was successfully built.
6. The build and test results.
7. Any missing dependencies or environment limitations.
8. Any deviations from this specification and why they were necessary.
9. A short beginner-friendly sequence of actions for me to run the project.
10. The location of the documentation and viva preparation material.

If I need to perform any action manually, make the instruction explicit and as simple as possible.

Prioritize delivering a complete working application over merely describing what could be implemented.

Begin by inspecting the repository and execution environment, then proceed autonomously through implementation and verification.

Do not stop after outlining your intended approach.