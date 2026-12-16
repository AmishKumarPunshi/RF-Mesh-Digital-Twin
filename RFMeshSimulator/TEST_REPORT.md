# Build and validation report

## Native environment

Windows x64, Visual Studio 18 Community, MSBuild discovered by vswhere, MSVC 14.52.37025 (v145), dynamic MFC, Windows SDK 10.0.26100.0 and C++17. The generated RFMeshSimulator.sln was built in both configurations. The table shows working-directory runs after the audit fixes. Both executables were generated, including the Windows application with compiled dialog resources.

Run the following from the repository root to repeat the two final checks.

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\RFMeshSimulator\build.ps1 Debug -Full
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\RFMeshSimulator\build.ps1 Release -Full
```

| x64 configuration | MFC executable and CoreTests | Full suite | 1,000-trial portion | 48² coverage calculation |
|---|---|---|---:|---:|
| Debug | Built | PASS | 14.0329 s | 39.1002 ms |
| Release | Built | PASS | 2.88537 s | 9.7769 ms |

Executables are under `RFMeshSimulator/x64/<configuration>/`. Times vary with machine load. Grid timing excludes painting. These measurements are local observations.

## Clean checkout

Cloned the local feature/rf-mesh branch with no hard links into a new directory with spaces in its name. There was no x64 folder. All 18 app inputs and 11 test inputs existed and matched their project filters. Both configurations built and passed. After the final drawing adjustment the clone was fast-forwarded to source revision `07ca3de` and both solution configurations were rebuilt with MSBuild `/t:Rebuild`. Both full suites passed again, with the same fingerprint. The 1,000-trial portions took 16.6448 s in Debug and 1.87579 s in Release.

MSBuild issued MSB8029 for the isolated clone because its output was under Windows Temp, which can interfere with incremental tracking. The regular workspace build did not emit that warning. No compilation, resource or link failures remained. No generated binaries are required in Git.

## Second-pass audit

Four focused tests failed on the pre-audit implementation at da91228. Each passed after repair.

| Reproduction | Repair |
|---|---|
| One endpoint lies 10⁻¹¹ m inside a wall. A fixed clipping tolerance removed the entry. | Reject empty intervals and clip from the indoor endpoint when possible. |
| A longer and stronger prefix reaches the same relay just before a weaker common final edge. | Find the optimum bottleneck, then minimize hops within the subgraph meeting it. Include both passes in counters. |
| The failed link disappears during a timeout and returns after waiting. | Keep the failure streak across the wait and clear it on a change of receiver, success or ban. |
| Identical randomized layouts and seeds yield different race results when the live clock has advanced 157 ms. | Start every benchmark trial at a local time of zero with complete mobility and graph periods. Rebuild baseline links at the sampled positions. |

Additional tests checked 50,625 directed segment cases for reversal symmetry and length bounds, and 1,500 ordered endpoint cases on 60 seeded five-vertex graphs against exhaustive simple-path enumeration. The routing checks include viability, exclusions, Dijkstra delay, Widest bottleneck and minimum hops among tied optima. Greedy is checked for valid reachable paths and separately against a hand-worked heuristic fixture.

Checks also cover coverage against direct evaluation, ±1 shadow correlation, recovery after a nonviable interval, hop coordinates during motion, disabled tower rejection, pre-cancellation, randomized summary fields, double-precision cutoff round trips and Wilson bounds. The full test validates trial winners from individual rows, time and attempt accounting, then hashes the seeds, IDs, masks, terminal states, times, counts and search work of all 3,000 rows. The fingerprint was `2999057a465ea62c` in both configurations. CPU measurements are excluded.

A separate Release x64 CoreTests rebuild used MSVC AddressSanitizer. All six translation units had `/fsanitize=address`. The full suite passed with the same fingerprint and no sanitizer diagnostic. This check covered core memory accesses. It cannot establish absence of all leaks or races in the GUI.

## Automated coverage

- Geometry includes clear lines, one and two walls, multiple buildings, endpoints in different interiors, a shared interior, boundary starts, horizontal and vertical paths, tangency, corners and zero length.
- RF checks include increasing distance and obstacle loss, sigmoid limits, expected cost, tower gain, asymmetric cutoff, identical seeded shadow sequences, reciprocal loss, disabled towers, movement bounds and stationary relays. Default initial connectivity was 1,027 of 2,756 possible directed edges.
- Searches cover disconnected and asymmetric graphs, equal endpoints, single and multiple hops, three different preferred paths, a Greedy dead end, ties, predecessor reconstruction and exclusions.
- Packet tests include exact-deadline success, TTL exhaustion and last-hop delivery, failed ownership retention, retry accounting, independent bans, expiry, a disappearing link, reconnection after waiting, cancellation and lifetime termination. Reversing packet order and advancing time in separate chunks preserved simulation outcomes.
- Experiment tests include one baseline trial, all-failed partition, repeated seven-trial static and dynamic experiments with both randomizations, synthetic ties and mixed successes, correct success denominators, latency exclusion, zero-success rows, CSV column counts, cancellation on another thread, live state preservation and a full default dynamic run.

## Measured dynamic experiment

The full test used **dynamic stochastic** mode, seed 2026, fixed pair 0 → 20, 50 pagers, three towers, time zero, 1,000 trials and default parameters. Debug and Release gave the same totals. Several Release runs agreed.

| Algorithm | Delivered | Successful mean (ms) | Mean hops over all trials | Outright wins | Tied first |
|---|---:|---:|---:|---:|---:|
| Dijkstra | 1,000 | 134.48 | 2.357 | 302 | 374 |
| Greedy Best-First | 1,000 | 231.56 | 2.154 | 235 | 298 |
| Widest Path | 998 | 199.479 | 4.068 | 89 | 90 |

There were 374 tied races and zero all-failed races. The 626 outright wins plus 374 ties account for all trials. Greedy used fewer successful hops on average than Dijkstra, yet its mean delivery took about 97 ms longer. A shortcut can expose a packet to expensive timeouts. Widest used more hops and two packets failed. These differences describe this snapshot.

## Windows interaction checks during this audit

- In Release, rejected a population of zero, applied 150 pagers and tested the heatmap and maximizing while paused. Selected tower 151 as destination on the resized map. From pager 0, Dijkstra delivered at 120 ms, Greedy at 880 ms and Widest reached the TTL limit at 520 ms.
- Cancelled a 1,000-trial job with 150 pagers. Observed the map restored at the same paused 1,733 ms. Completed a separate 25-trial run and inspected all three charts and the comparison table. They showed 25, 25 and 7 deliveries respectively. Disabled towers, saw the destination repaired to pager 1, enabled graph links and closed the window during another benchmark.
- The 150-pager overlay was too dense. After reducing line opacity with density and drawing labels above links, launched Debug, applied 150 pagers and checked the graph and heatmap together. Started and cleared a race, paused and reset. Random pair reproduced 120 → 64.
- CSV serialization was retested automatically. Native Save As dialogs were exercised in the earlier implementation pass below. They were not repeated during this audit.

## Earlier Windows checks before the second-pass fixes

These observations are historical. The benchmark totals above supersede earlier results for the default experiment.

- Confirmed that the Release heatmap and its colour legend changed together when switching opacity from 50% to 75%.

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
