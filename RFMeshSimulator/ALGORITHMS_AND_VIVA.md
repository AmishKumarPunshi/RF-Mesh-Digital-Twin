# Algorithms and viva guide

## What each search asks

Each search gets the same directed graph, current node, destination and that packet's excluded links. Dijkstra asks which path has the smallest sum of expected delays. Greedy Best-First asks which frontier node is geographically closest to the destination. Widest Path asks which path has the highest minimum link probability. Together they separate a cumulative cost, a spatial heuristic and a bottleneck criterion.

### Shared search procedure

```text
Mark all vertices open and all predecessors unknown
Give the source its initial score and make it its own predecessor
Push the source into a priority queue
While the queue has entries
    Pop the best entry, skipping any already closed vertex
    Close this vertex u and count an expansion
    If u is the destination, reconstruct and return
    For each directed edge u → v
        Count an examined edge
        Skip closed v and excluded edges
        Apply the selected rule below
        On improvement, record parent[v] = u and push the new entry
If the frontier empties, report no route
```

Queue entries carry priority, hop count and stable ID. Equal priority favours fewer hops and then lower ID. A better entry can coexist with an older entry, which is skipped after closure. To reconstruct a route, walk backwards from the target through the predecessor array until reaching the source, include the source and reverse the sequence. A source equal to the destination has zero hops.

### Dijkstra

```text
dist[source] = 0
Pop smallest distance
candidate = dist[u] + success_ms + (1 − p) / p × timeout_ms
If v is undiscovered or candidate < dist[v], update dist[v]
```

All edge costs are positive because the graph excludes zero probability and durations must be positive. Extending a path cannot lower its sum. The best popped distance is final. At p = 0.5, the default edge costs 140 ms, so two nearly perfect hops can be cheaper than one weak direct hop. The return score is summed expected milliseconds.

### Greedy Best-First

```text
h(v) = Euclidean distance from v to the destination
Give the source priority h(source)
Pop smallest h
If v is undiscovered, set its priority to h(v) and record its parent
```

All alternatives stay on the frontier. When the closest candidate leads nowhere, another remains available. Because h depends only on v, a second discovery cannot improve its priority. There is no accumulated cost term in the queue. The returned path's geometric length is diagnostic. This search can find a short route quickly and still incur large retransmission delays.

### Widest Path

```text
best[source] = 1
Pop largest bottleneck
candidate = min(best[u], p(u,v))
If v is undiscovered or candidate > best[v], update best[v]
```

Appending an edge cannot increase a bottleneck. Once the strongest frontier label is selected, a later weaker prefix cannot improve it. The score is the weakest p on the path. Equal scores at a vertex favour shorter prefixes. This local tie rule does not guarantee a globally minimum hop count among every equivalent bottleneck route.

For example, four independent 0.9 links have bottleneck 0.9 and first-attempt path probability 0.9⁴ = 0.6561. A single 0.8 link has a weaker bottleneck and a larger first-attempt path probability. Even a strong route can run out of TTL.

### Hand-checkable fixture

In Tests.cpp the target is node 6. Node 5 is the closest first candidate. The only complete directed paths initially are the following.

| Path | Each link p | Predicted choice | Reason |
|---|---:|---|---|
| 0 → 2 → 6 | 0.90 | Dijkstra | About 102.22 ms expected delay |
| 0 → 5 → 6 | 0.10 | Greedy | Closest frontier vertex, then target |
| 0 → 1 → 3 → 6 | 0.99 | Widest | Best weakest link, about 123.03 ms expected delay |

Removing the outgoing link from node 5 tests the retained Greedy frontier. Excluding 2 → 6 tests packet-local replanning.

## Complexity

Let V count nodes, E viable directed edges, B buildings and K current bans. Geometry and shadow updates cost O(V²B) per rebuild with O(V²) persistent pair storage and O(V+E) adjacency storage. The 48² coverage cells cost O(48²VB) in the worst case. Reading the next edge scans one outgoing list.

The search arrays cost O(V). Each expanded vertex scans its outgoing edges once. With lazy priority-queue updates there are at most O(E+1) entries for Dijkstra and Widest and O(V) for Greedy. Dijkstra and Widest use O(V + E log(E+2) + E log(K+2)) time and O(V+E) auxiliary space. Greedy uses O(V log(V+1) + E log(K+2)) time and O(V) auxiliary space. The ban lookup term comes from std::map. Reconstruction costs O(V). These bounds describe one plan. A packet may make many plans.

## Fairness and charts

Layout, mobility and shadowing use separate seeded generators. Each trial derives its own seed by adding a fixed odd 32-bit increment times the one-based trial index. Endpoint randomization has its own stream. The three copies share one environmental timeline. A deterministic 64-bit mixing function turns the trial seed, directed link and virtual attempt-start millisecond into a uniform draw. Positive durations give retries distinct times. Equivalent simultaneous attempts get identical draws. Changing algorithm iteration order cannot consume another packet's randomness.

A baseline keeps the snapshot graph and succeeds on every viable attempt. Repetition of an unchanged baseline gives the same outcome. Static stochastic trials freeze movement. Dynamic stochastic trials move. Both stochastic modes draw an independent initial Gaussian field per trial and update it over time. With random layouts enabled the baseline also draws a new layout and then freezes it. Comparisons are paired within trials. Wilson intervals describe individual success proportions under a sampling assumption. Repeating one deterministic case does not create independent evidence.

The latency bars use successful samples only. Read them beside delivery percentages and counts to avoid rewarding an algorithm that quickly delivers only easy packets. Standard deviation uses the population divisor for observed successes, median averages the middle pair, and p95 uses nearest rank. Other means include every trial. Outright wins divide by all trials. Equal earliest successes share a tied finish. No successful delivery means all failed.

The line plot uses the last finished live race. Its slope between adjacent successful hops includes waiting and failed attempts. The line ends at the last actual arrival, even when expiry occurs much later. The legend gives the terminal time. Coincident traces indicate matching hop timings.

## Short viva answers

- **Why a directed adjacency list?** Different transmitter powers can produce one-way links. Lists let a search scan viable neighbours directly.
- **Why can a packet wait when the map looks dense?** The directed component containing its relay may have no path to the target, or a temporary ban may block the only exit.
- **Why blacklist temporarily?** Two failures on one link trigger an alternative search while allowing the original link to recover. Other copies keep their own choices.
- **How is TTL different from retries?** Each transfer consumes one TTL. A retry consumes simulated time and leaves ownership and TTL unchanged. A tower never resets TTL.
- **Why can a route be longer than TTL?** The search finds physical paths without a hop-budget dimension. Enforcement occurs during forwarding.
- **Can more powerful relays guarantee success?** No. Uplink feasibility, obstructions, changing shadowing and packet limits still matter.
- **Why report microseconds and milliseconds separately?** The monotonic timer measures local search work. Virtual milliseconds represent modeled network delay. Rendering is excluded from both search timing and packet outcomes.
- **Who wins?** Only the measured earliest successful arrival decides a trial. In the [tested snapshot](TEST_REPORT.md), Dijkstra had the lowest mean successful delay. A different snapshot changed the outright win ranking.
