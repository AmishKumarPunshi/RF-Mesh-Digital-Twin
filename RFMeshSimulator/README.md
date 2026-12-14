# RF Mesh Simulator

Three packets leave the same campus pager at the same instant. Dijkstra seeks low expected delay, Greedy Best-First seeks geographical progress and Widest Path seeks a strong weakest link. Watch where they go, then measure how often each strategy succeeds over many trials.

This is a standalone native Windows application. It runs offline. The original physical pathfinding demo in `RF_mesh2` is separate.

## First run in Visual Studio

1. In Visual Studio Installer, select **Modify** for Visual Studio 2026 (18). Under **Desktop development with C++**, include the MSVC v145 x64/x86 build tools, **C++ MFC for latest v145 build tools (x86 & x64)** and a Windows 10 or 11 SDK. The tested installation used MSVC 14.52 and SDK 10.0.26100.0.
2. In Visual Studio choose **File → Open → Project/Solution** and open `RFMeshSimulator/RFMeshSimulator.sln` from the repository. Select **Release** and **x64** on the toolbar. The solution contains the application and a console test project. If Visual Studio selects CoreTests, right-click **RFMeshSimulator** and choose **Set as Startup Project**.
3. Choose **Build → Build Solution** (Ctrl+Shift+B). Press **Ctrl+F5** to run. The local executable is `RFMeshSimulator/x64/Release/RFMeshSimulator.exe`. Build outputs are ignored by Git. On a second PC, build from source with MFC installed.

### Optional command line

In PowerShell at the repository root, run the following to build both configurations, run the full automated tests and start the Release application.

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\RFMeshSimulator\build.ps1 Both -Full
.\RFMeshSimulator\x64\Release\RFMeshSimulator.exe
```

Use `Debug` or `Release` in place of `Both` to build one. Omit `-Full` for the quick suite. Close the corresponding application before rebuilding so Windows can replace the executable.

## Demonstrate a race

1. Click **Start race** for the default 0 → 20 pair. For another race choose **Select source** and click a dot or gold triangle. Repeat with **Select dest.** on a different node. **Random pair** chooses two distinct enabled nodes. Resetting the campus restarts this sequence at the configured seed. Hover to inspect a node.
2. Cyan marks the sender and magenta the destination. Blue is Dijkstra, orange is Greedy Best-First and green is Widest Path. Dashed trails show plans. Solid trails retain the recorded transmission and arrival positions. Moving nodes can leave those trails behind. A red flash marks a failed attempt.
3. Use **Pause** and **Resume** during a race. At the default 0.1× speed a 40 ms hop takes about 0.4 seconds to watch. Choose 0.05× for more time or 4× to get through long waits. **Start race** resumes a paused clock.
4. Read **Try** as attempts, **RTX** as additional attempts after failure, **Plan+** as searches after the first and **ms** as simulated elapsed time. CPU µs measures search elapsed time on this PC. The recent route IDs, expansions and examined edges appear beneath each row.
5. **Clear race** cancels and clears the current display. **Reset campus** regenerates the seeded environment. The last completed race remains available under **Results and CSV** until another finishes.

**Freeze motion** holds positions while live shadowing continues. **Relay towers** removes or restores all three relays. Endpoints are repaired if a selected tower disappears. **RF links** colours each half from its own transmitter to the midpoint. A missing half indicates no viable reverse link. Dense graphs use lower opacity to keep the map legible. **Heatmap** shows best outgoing single-link coverage from hypothetical pager positions. Choose **Heat opacity** to adjust the overlay between 25%, 50% and 75%. Use the two route toggles to reduce clutter.

**Settings** changes population, seed, mobility multiplier, TTL, timing and RF parameters. Enter a decimal point for fractions. **Apply and reset** validates the fields and restarts the environment. **Defaults** fills in the original settings for review. Supported ranges include 2–150 mobile pagers, 1–100 hops, 10–5,000 ms graph intervals and 1–120,000 ms lifetimes. The three tower IDs immediately follow the mobile IDs.

## Run and reproduce an experiment

Choose **Dynamic stochastic** for moving nodes, **Static stochastic** for fixed positions with time-varying shadowing, or **Deterministic baseline** for fixed links and perfectly successful viable attempts. Mode selection applies to the benchmark. Dynamic mode enables movement even when the live map was frozen.

Set 1–100,000 trials. With both randomization boxes clear, every trial uses the selected IDs and current positions. The boxes independently choose new endpoint IDs or new initial layouts per trial. Each trial begins at virtual time zero, with a full graph interval before the first refresh. Press **Run benchmark**. **Cancel** retains any previous completed results. The live map returns in its prior paused or running state.

For the repeatable example in [the test report](TEST_REPORT.md), keep the original settings, pair 0 → 20 and towers enabled. Pause, reset the campus while paused and run 1,000 dynamic trials. Check the snapshot time is 0 ms. Running again without advancing the campus reproduces the simulated results. Changing the starting snapshot can change them even with the same seed.

Open **Results and CSV** to compare the last completed benchmark and the most recent finished live race. Run both to see all three plots. Use **Save summary CSV** for three algorithm rows or **Save raw trials CSV** for three rows per trial. Choose a local folder and filename in each Save As dialog. Empty latency cells mean no successful samples. With random endpoints, the summary leaves both ID columns empty. The raw rows record the actual pair in each trial. Results are kept in memory until exit, so export before closing.

## Scope and reading

This is an illustrative centralized simulation. Obstacles attenuate signals and allow pedestrian motion. The model omits collisions, contention, distributed discovery and actual radio protocols. Dense links can overlap, and the map and charts are easiest to read at desktop resolution. Release is recommended for large experiments and coverage updates. Detailed assumptions, verification and study notes are in [RF model](RF_MODEL.md), [architecture](PROJECT_ARCHITECTURE.md), [code walkthrough](CODE_WALKTHROUGH.md), [algorithms and viva](ALGORITHMS_AND_VIVA.md) and [test report](TEST_REPORT.md).
