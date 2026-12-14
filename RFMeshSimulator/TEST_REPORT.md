# Build and validation report

## Native environment

Windows x64, Visual Studio 18 Community, MSBuild discovered by vswhere, MSVC 14.52.37025 (v145), dynamic MFC, Windows SDK 10.0.26100.0 and C++17. The generated RFMeshSimulator.sln was built in both configurations. Initial sandbox access to MSBuild FileTracker was denied. Native execution succeeded. An early missing test include and compiler warnings were corrected.

Run the following from the repository root to repeat the two final checks.

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\RFMeshSimulator\build.ps1 Debug -Full
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\RFMeshSimulator\build.ps1 Release -Full
```

| x64 configuration | MFC executable and CoreTests | Full suite | 1,000-trial portion | 48² coverage calculation |
|---|---|---|---:|---:|
| Debug | Built | PASS | 15.877 s | 39.6002 ms |
| Release | Built | PASS | 2.73053 s | 16.157 ms |

Executables are under `RFMeshSimulator/x64/<configuration>/`. Times vary with machine load. Grid timing excludes painting. These measurements are local observations.

## Automated coverage

- Geometry includes clear lines, one and two walls, multiple buildings, endpoints in different interiors, a shared interior, boundary starts, horizontal and vertical paths, tangency, corners and zero length.
- RF checks include increasing distance and obstacle loss, sigmoid limits, expected cost, tower gain, asymmetric cutoff, identical seeded shadow sequences, reciprocal loss, disabled towers, movement bounds and stationary relays. Default initial connectivity was 1,027 of 2,756 possible directed edges.
- Searches cover disconnected and asymmetric graphs, equal endpoints, single and multiple hops, three different preferred paths, a Greedy dead end, ties, predecessor reconstruction and exclusions.
- Packet tests include exact-deadline success, TTL exhaustion and last-hop delivery, failed ownership retention, retry accounting, independent bans, expiry, a disappearing link, reconnection after waiting, cancellation and lifetime termination. Reversing packet order and advancing time in separate chunks preserved simulation outcomes.
- Experiment tests include one baseline trial, all-failed partition, repeated seven-trial static and dynamic experiments with both randomizations, synthetic ties and mixed successes, correct success denominators, latency exclusion, zero-success rows, CSV column counts, cancellation on another thread, live state preservation and a full default dynamic run.

## Measured baseline for comparison

The full test used **dynamic stochastic** mode, seed 2026, fixed pair 0 → 20, 50 pagers, three towers, time zero, 1,000 trials and default parameters. Debug and Release gave the same totals. Several Release runs agreed.

| Algorithm | Delivered | Successful mean (ms) | Mean hops over all trials | Outright wins | Tied first |
|---|---:|---:|---:|---:|---:|
| Dijkstra | 1,000 | 134.48 | 2.357 | 304 | 372 |
| Greedy Best-First | 1,000 | 231.56 | 2.154 | 235 | 298 |
| Widest Path | 998 | 200.581 | 4.108 | 89 | 87 |

There were 372 tied races and zero all-failed races. The 628 outright wins plus 372 ties account for all trials. Greedy used fewer successful hops on average than Dijkstra, yet its mean delivery took about 97 ms longer. A shortcut can expose a packet to expensive timeouts. Widest used more hops and two packets failed. These differences describe this snapshot.

## Windows interaction checks performed

- Confirmed that the final Release heatmap and its colour legend changed together when switching opacity from 50% to 75%.

- Launched Debug, selected tower 51 as source, saw the cyan and magenta endpoints, ran a race to pager 20, paused, resumed and closed. Dijkstra and Greedy delivered in 40 ms. Widest exhausted TTL at 420 ms.
- Launched Release, toggled heatmap, disabled towers, enabled directed links, opened settings and applied the values. Ran a live race and then 1,000 dynamic trials. Observed disabled controls, progress, map restoration and all three charts with the comparison table.
- Saved both CSVs through native dialogs. Parsed three summary rows and 3,000 raw rows with PowerShell. For each algorithm, the success count, successful mean latency and outright wins agreed. This different snapshot had towers disabled at 2,064 ms. Wins were 210, 249 and 110 with 431 ties. Greedy recorded more outright wins here despite a larger mean delay.
- Cancelled a 30,000-trial run while paused. The prior result remained accessible and the clock stayed at 8,263 ms. Closed the application while another long run was active and verified its window disappeared.
- Found stale button pixels when maximizing while paused. Disabled old pixel copying on control moves and invalidated all children. Rebuilt Release, maximized again, saw clean labels and selected tower 51 as destination at its resized position.

## Additional manual checks

No known blocking defects remain. GUI checks were sampled on one display. Long-duration resource use, high-DPI layouts and every possible input combination were not exhaustively tested.

1. On a second display, resize repeatedly and verify the map stays square. Watch for persistent flicker. Toggle plans, trails, motion and towers independently.
2. Enter a zero sigmoid width or fractional TTL in Settings. Verify rejection. Apply a valid seed and small population, then select both endpoints and try a race at each animation speed.
3. Raise the receiver threshold to force a partition, shorten lifetime and run a benchmark. Check that successful latency is N/A and failed termination times remain in the raw CSV.
4. Run baseline and static stochastic modes through the UI with randomized pairs and layouts. Cancel a second experiment and confirm prior CSV results remain available. Inspect resource use during repeated runs on the intended demonstration PC.
