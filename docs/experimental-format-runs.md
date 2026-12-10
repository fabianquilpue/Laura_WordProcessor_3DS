# Experimental format-runs branch

Base: 5257e532c0075cf566a761eeaee44c443ed95255. Main is not changed.

Phase 1: extract the existing UTF-8 primitives and canonical TextStyle into independent modules, and add a hardware-independent sparse interval store. The editor still uses the legacy live character map in this phase. FormatRuns is compiled and exercised against a deterministic dense reference on the host. It is not yet wired into RTF, rendering, clipboard or history.

Next: integrate adapters preserving missing explicit styles, character boundaries and exact import/export behavior; migrate rendering and editing, then undo/redo. Compare the new and legacy engines against reproducible fixtures, including accented text, mixed fonts, selections, lists, soft/page breaks and recovery. Only merge after host and hardware validation. The interval store shifts run boundaries, not individual glyph keys.

Build host tests:
```sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -Iinclude source/text_utils.cpp source/format_runs.cpp tests/format_runs_test.cpp -o /tmp/laura-format-tests
/tmp/laura-format-tests
```

## Phase F1: live format runs
The editor now stores canonical UTF-8 explicit styles in FormatRuns through CharacterStyles. Editing, rendering lookup, layout, history capture/restore, and RTF serialization use the live store. Noncanonical keys retain the exact legacy map semantics. The RTF parser and clipboard payload still use their legacy maps at the boundary; eliminate those transient maps after hardware validation. No file format or UI change is intended.

## Phase F2: direct RTF import and rich clipboard
RTF decoding now writes explicit styles directly to CharacterStyles, and the session clipboard stores a rebased slice of runs. Paste overlays explicit ranges without overwriting implicit gaps. Legacy noncanonical byte keys remain supported. The editor clears selection after a successful copy; cut still deletes the selection before clearing it. Host tests cover uniform long RTF, raw UTF-8 legacy keys, truncated preview, mixed clipboard styles and implicit gaps. Hardware validation and quantitative benchmarking remain required.

## Phase G: reproducible comparative benchmarking
The host workflow runs tests/format_benchmark.cpp against the actual CharacterStyles implementation and the previous std::map shift/erase routines, with five deterministic workloads: 100k uniform, mixed (64-character blocks), sparse (implicit gaps), 8192 alternating styles, and 500k uniform. Fixtures include multibyte UTF-8. Three trials per scenario report median milliseconds for style construction, lookup, 12 insert/erase pairs, copying half the document, and formatting 128 glyphs. Each stage checks equality against the old map. Memory counts requested allocator bytes for the old map plus its container, and allocated vector capacity plus the new wrapper. Excludes text, layout, history, allocator bookkeeping, temporary allocations and whole-process RSS. Results are host-specific, not Nintendo 3DS timings or peak memory. Fragmented input is reported rather than hidden; no timing threshold is used on variable CI hardware. CSV is published as a workflow artifact and in the job summary.

Reproduce from repository root:
```sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -Iinclude source/text_utils.cpp source/format_runs.cpp source/character_styles.cpp source/editor_operations.cpp tests/format_benchmark.cpp -o /tmp/laura-format-benchmark
/tmp/laura-format-benchmark
```

## Phase G2: bulk selection formatting
The initial benchmark exposed repeated vector rebuilding for individual glyphs. CharacterStyles::transform performs a single ordered pass over the selected glyphs and surrounding runs. All seven production selection-formatting paths use it (toggle, relative size, colors, font, paragraph preset, absolute size, 3D slider). It retains explicit/implicit separator behavior, fallback styles and legacy keys; tests compare it against the prior per-glyph path across UTF-8 boundaries. The benchmark now includes the previous run path on the same 128-glyph selection and a realistic attribute-only transformation over half of each fixture. The old and new outputs must match exactly. No UI changes or merge in this phase.

## Phase H: integration into main
The approved executable source is commit 5d3aff917e26dfbb94379d86ed7d78524f76e431. All three CI jobs (host tests, fonts, Nintendo 3DS build) passed in run 48490200002 and the user reported successful console testing. The pre-migration base is preserved as stable/pre-format-runs (5257e532c0075cf566a761eeaee44c443ed95255). Integration is a fast-forward, with a final CI/documentation-only commit enabling host tests on main and making successful tests a prerequisite of the console build. The experimental branch is retained at the tested source commit. Benchmarks are host measurements: the 500k-character uniform stress fixture exceeds the current 512 KiB decoded-document limit, and is not a supported-size claim. The fragmented 128-glyph transform improved from 12.2734 ms to 0.1316 ms in the same run; some small fragmented selections remain slower than the legacy map, while all five half-document transform scenarios are faster. No claim of measured whole-program or console memory or latency is made.
