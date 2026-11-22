# Final integration paired performance gate

Frozen before running the final integration performance batches.

- Compare three exact executables: Original and Current Dynamic from the untouched `Micromouse-dynamic-experiment/build-dynamic`; Integrated Dynamic from this worktree's `build-final`.
- Use identical procedural maze generator, seeds, ordered package selection, start pose and 4096 test cap. Existing diagnostic set: random seeds 93001–93025, 15 package configurations per maze. New untouched holdout: 94001–94025, 15 configurations per maze. Also run the structured `known` suite.
- Pair by maze name, package count, cap and package coordinate string. Reject any missing/mismatched pair. A seed is one independent maze; its 15 package configurations are correlated.
- Correctness gate: every case that Current Dynamic completes must complete in the integration. Any new failure is a blocker.
- Performance gate: report every move increase. Accept new BFS turn optimization only if it never trades an increased mission move count solely for fewer turns. Changes in later online sensing/DFS may cause total mission moves to differ despite each individual BFS path remaining shortest; report and investigate those cases. If mean or P95 moves increase materially (>1%) or any case worsens by >50 moves, do not claim performance preservation without further analysis.
- GUI is a separate gate. Prior baseline GUI runs are not integrated-build GUI runs.
