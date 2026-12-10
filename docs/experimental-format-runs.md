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
