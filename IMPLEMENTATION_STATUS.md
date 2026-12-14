# RF mesh recovery log

Work on feature/rf-mesh. Read PROJECT_SPEC.md for the complete requirements and the last entry below for the current state. The user requests tested local commits, no push, no paid services and minimal repeated work. Historical next steps are superseded by later entries.

## Inspection complete
- Clean Haziq at abc0681 contains the physical pathfinding implementation (single parent 6a9bcae, no merge commit). Original SDI app uses RF_mesh2.slnx, a 50 ms view timer, a Y-up 1000 m square and 50 moving users. No explicit language standard. Leave it unchanged.
- Use standalone C++17, v145, dynamic MFC, Windows SDK 10.0, x64. VS 18 Community, MSBuild, MFC headers and SDK 10.0.26100.0 found. Keep simulation independent of MFC. Use PathView.cpp names and the first three of four unnamed rectangles in RF_mesh2View.h for towers, omitting the extra obstacle.
- Saved specification and verified SHA256 against attachment. No builds yet or known bugs.
- Next create RFMeshSimulator solution and build script, build mobile campus, then RF, routing, packet simulation, UI, coverage, experiments, analytics, final validation and documentation.
