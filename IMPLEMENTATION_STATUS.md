# RF mesh recovery log

Work on feature/rf-mesh. Read PROJECT_SPEC.md for the complete requirements and the last entry below for the current state. The user requests tested local commits, no push, no paid services and minimal repeated work. Historical next steps are superseded by later entries.

## Inspection complete
- Clean Haziq at abc0681 contains the physical pathfinding implementation (single parent 6a9bcae, no merge commit). Original SDI app uses RF_mesh2.slnx, a 50 ms view timer, a Y-up 1000 m square and 50 moving users. No explicit language standard. Leave it unchanged.
- Use standalone C++17, v145, dynamic MFC, Windows SDK 10.0, x64. VS 18 Community, MSBuild, MFC headers and SDK 10.0.26100.0 found. Keep simulation independent of MFC. Use PathView.cpp names and the first three of four unnamed rectangles in RF_mesh2View.h for towers, omitting the extra obstacle.
- Saved specification and verified SHA256 against attachment. No builds yet or known bugs.
- Next create RFMeshSimulator solution and build script, build mobile campus, then RF, routing, packet simulation, UI, coverage, experiments, analytics, final validation and documentation.

## Build standalone MFC campus and moving pagers
- M1 foundation complete. Resizable double-buffered GDI+ dialog, metre-space campus, stochastic headings and stationary relays. No original project dependency.
- From repo root run powershell.exe -NoProfile -ExecutionPolicy Bypass -File RFMeshSimulator/build.ps1 Debug (Release or Both also supported). Debug x64 solution produced x64/Debug/RFMeshSimulator.exe. Sandbox denied MSBuild FileTracker, approved native build passed.
- No known defects yet. GUI pending. Next add propagation, graph and CoreTests, then M3-M8.

## Model RF attenuation, correlated shadowing and directed links
- M2 completed. Open-interior slab clipping, reciprocal AR(1) states, stable sigmoid, directed edge lists. Default seed 2026 gives 1027/2756 links so scale and defaults retained.
- Debug x64 build and CoreTests quick passed after including string. No known core defects. Next implement common routing interface and fixture with three distinct paths, then M4-M8.

## Implement and distinguish the three heap-based routing searches
- M3 complete. Expected delay, geographical frontier and max-min searches share reconstruction and instrumented counters. Fixture gives 0-2-6, 0-5-6 and 0-1-3-6. Debug x64 build and quick suite passed.
- No known issues. Next M4 implement virtual events, independent packet state and retry tests, then UI, heatmap, benchmarks and documentation.

## Run independent packet races on a deterministic virtual clock
- M4 complete. Timed completions, failure flashes, retries, directed bans, waiting, deadlines, TTL and same-link/time sampling. Mobility every 10 ms. Debug x64 app and quick tests passed including reversed algorithm order and partitioned clock steps.
- No known simulation failures. Next connect MFC to Simulation for selection, animation, settings and live counters. Then coverage, benchmark, analytics and delivery.

## Connect MFC controls, settings, map and live race telemetry
- M5 built Debug x64 and passed quick suite. Visually launched Debug, selected tower 51, raced to pager 20, observed Dijkstra/Greedy delivery at 40 ms and Widest TTL after 420 ms, pause/resume and close. Removed GDI+ colour warnings and rebuilt.
- No known blockers. Next add cached coverage, then background trials, summary, charts and export, complete GUI checks and M8.

## Cache best outgoing pager coverage on a 48 by 48 grid
- M6 complete. Zero shadowing and same geometry as links. Cached GDI+ bitmap refreshed after 500 simulated ms or configuration changes. Release x64 build/quick suite passed, grid 8.87 ms, tower exclusion verified.
- No known blockers. Next M7 implement benchmark worker, statistics, charts and CSV, then M8 verification and documentation.

## Add reproducible trials, race statistics and CSV serialization
- M7 core complete. Snapshot copies, independent stochastic fields, three modes, cancellation, Wilson intervals, raw/summary CSV. Release -Full passed all suites including repeatability and cancellation. Seed 2026, 0 to 20, 1000 dynamic trials at t=0 in 2.6473 s. Deliveries 1000/1000/998, means 134.48/231.56/200.581 ms, wins 304/235/89, 372 tied races.
- No known test failures. Next wire asynchronous worker and controls, draw real charts/table, use native save dialogs, then M8.

## Expose background experiments, three native charts and CSV save dialogs
- M7 implemented with async copy, atomic progress and stop, UI polling, persistent prior results, live history, two native CSV saves. Release -Full reproduced all trial totals in 2.421 s. Rebuilt quick after resolving compiler warnings.
- Next M8 test completed interface in Release, fix issues, rebuild Debug and Release and write all six documents. No open build failures.

## Fix resize repaint and verify integrated Windows application
- M8 verification complete. Debug and Release x64 -Full passed (16.6614 s and 2.96703 s benchmark portions). Added targeted tests for directional feasibility, deadline equality, reconnect and partition. Repaint bug on maximize fixed and visually retested, including destination selection. Release GUI tested heatmap, links, towers, applying settings, race, 1000-trial progress, charts, cancellation while paused and exit while computing. Both saved CSVs checked against 3000 rows.
- No known blocking defects. Next finish README, architecture, RF model, viva, walkthrough and test report, check Git cleanliness. Generated binaries and sample exports stay ignored.

## Finish adjustable coverage and document the simulator, viva and test evidence
- M1–M8 complete. All six documents under RFMeshSimulator. Start with README.md. Confirmed opacity change visually. Latest powershell.exe -NoProfile -ExecutionPolicy Bypass -File RFMeshSimulator/build.ps1 Both -Full built both MFC executables and passed both full suites. 1000 trials took 15.877 s Debug and 2.73053 s Release with identical simulated totals.
- No known blocking bugs or missing dependencies. Extreme parameter combinations, extended resource use and high-DPI layouts remain manual checks in TEST_REPORT.md. Four original unnamed rectangles resolved as recorded above. Original app unchanged. No push or merge.
- Next for a demo open RFMeshSimulator/RFMeshSimulator.sln, Release x64, Ctrl+F5. Pause then reset with defaults before running 1000 dynamic trials for the published t=0 comparison. No implementation work pending.

## Correct widest ties, intermittent failures, RF clipping and benchmark clocks
- Second-pass audit of da91228. Reproduced four failing regression cases in Release before fixes. Widest now minimizes hops at the optimum bottleneck, counting both passes. Brief loss no longer resets a failed link's streak. Open-interior clipping retains tiny true crossings. Fresh trial times and refresh phases remove dependence on live time. Baseline links use the snapshot positions and frozen shadowing.
- Release x64 solution and -Full passed after fixes. 1000 trials, Dijkstra/Greedy/Widest wins 302/235/89 with 374 ties. Both committed profiles still require fresh build verification. Next independently cross-check searches and benchmark math, audit UI work and rendering, test native interactions, verify local clone and update docs. No new features.

## Cross-check directed paths, RF states and trial statistics and preserve settings precision
- Checked 1,500 endpoint cases against simple-path enumeration, 50,625 clipping directions, signal and shadow edge cases, heatmap equivalence, CSV and Wilson calculations. Randomized summaries no longer report a fixed pair. Precision preserved on settings and CSV round trips.
- Debug -Full and separate MSVC AddressSanitizer x64 Release CoreTests --full passed with fingerprint 2999057a465ea62c, also seen in previous Release. ASan flags verified for all six translation units. No whole-GUI leak claim. Next fix UI timing, trails and labels, test app, validate fresh checkout and update documentation.

## Keep packet trajectories fixed and bound map work per UI tick
- Recorded actual world positions for successful hops and failure flashes. Parallel trails use perpendicular offsets. Heatmap builds coherent slices even while paused. Limited timer catch-up work without skipping virtual events, ignored irrelevant focus notifications, refreshed hover hit tests and reset endpoint stream with seed. Fixed overlapping chart ticks and live counter spacing. Declared Windows 10 target.
- Release x64 -Full passed, fingerprint unchanged. Next verify interactions and committed tree in a fresh local clone (Debug and Release -Full), repeat sanitizer check and finalize docs.

## Keep dense RF links behind labels and scale their opacity by edge count
- Tested 150-pager Release with invalid and valid settings, heatmap, maximize, tower destination, live race and cancellation preserving the paused 1733 ms snapshot. Inspected all three charts after 25 trials. Confirmed window closure during a second worker run. Initial local clone at 9679b1b passed both full builds with only MSB8029 due to Temp output.
- Reduced dense-link overdraw, reused three pens and painted labels over the graph. Working tree Debug and Release Both -Full passed with fingerprint 2999057a465ea62c. Rebuilt and rechecked final core under MSVC AddressSanitizer with no reported errors. Debug retest at 150 nodes verified map readability, clear race, reset and reproducible Random pair (120 to 64).
- Next bring the isolated clone to this source revision for a clean final rebuild, update all documentation and check Git status.

## Document audit fixes, clean builds, regression coverage and corrected benchmark results
- Second pass complete. Final source revision 07ca3de. Fast-forwarded isolated local clone, MSBuild /t:Rebuild Debug and Release x64 + CoreTests.exe --full both passed. Only clone warning was MSB8029 (Windows Temp). In the clone benchmark portions took 16.6448 s and 1.87579 s, respectively. Working directory builds also passed. Full runs matched on all simulated fields hashed by checkTrials. 374 tied trials, zero all failed. No missing solution inputs or dependencies found.
- All six project documents updated. Test report distinguishes scope of current tests from past GUI checks. Remaining limits include non-exhaustive high-DPI and resource testing, no GUI leak detector, and no second pass through Save As. No known blocking bugs. Next validation if needed: powershell.exe -NoProfile -ExecutionPolicy Bypass -File RFMeshSimulator/build.ps1 Both -Full. No new features or changes to teammate application. Local only.
