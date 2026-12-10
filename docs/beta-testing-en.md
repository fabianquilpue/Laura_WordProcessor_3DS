# Laura – WP 3DS | Beta testing 1.0

Status: closed Beta 1, not a public release.
Executable source: 5d3aff917e26dfbb94379d86ed7d78524f76e431.
Updated diagrams validated by CI: 930b3181e0bb75c18443f5d015d6172cf1e517c7, Actions 48673258459 (build 498).
Exact tester reference: commit and build in LAURA_BUILD_INFO.txt of the Beta 1 package distributed by the project owner. Do not mix builds.
Previous architecture backup: stable/pre-format-runs.

## Scope and precautions

Record the actual New Nintendo 3DS / New Nintendo 3DS XL / New Nintendo 2DS XL model, system version, CIA or 3DSX installation, interface language, theme, handedness and build hash (LAURA_BUILD_INFO.txt). Untested configurations are not certified. Freeze existing design/features; only approved defect fixes. Dictionary and achievements are out of scope.

Close Laura normally, back up documents and metadata in /3ds/Laura to a computer, and use disposable test documents. Never remove the SD or cut power during writes. Actual sudden-power-loss and SD-fault tests require an isolated backed-up setup; do not attempt them on personal documents. Do not share private text as evidence.

Record PASS, FAIL, BLOCKED or NOT RUN per case. Report build, configuration, steps, actual result and optional evidence with the GitHub issue template. S0: data loss/corruption or recovery-threatening crash; S1: crash or blocked normal use; S2: reproducible defect with workaround or performance/interaction regression; S3: cosmetic/text issue. P0 is integrity/stability, P1 functional, P2 presentation.

## Test matrix (IDs match Spanish protocol)

| ID | Priority | Test and expected result |
|---|---|---|
| B01 | P0 | Install, launch twice and exit through Laura; no freeze. |
| B02 | P1 | First-run language, switch language and restart; settings persist. |
| B03 | P1 | Touch keyboard, SHIFT lock, ALT GR, accents and physical modifiers; correct typing. |
| B04 | P1 | Cursor/selection navigation and C-Stick; smooth independent scrolling and correct clipping. |
| B05 | P1 | Mixed bold/italic/underline, fonts, sizes 8–48 and colors; preserve unchanged attributes. |
| B06 | P1 | Alignment, indent, spacing, lists, presets, ENTER and soft/page breaks; coherent layout. |
| B07 | P0 | Undo/redo text and styles across UTF-8 and paragraphs; faithful restoration. |
| B08 | P1 | Copy, cut, rich/plain paste across documents; copy clears selection, clipboard persists in session. |
| B09 | P1 | Case-sensitive and whole-word search, replace one/all; correct matches and replacements. |
| B10 | P0 | Save new RTF, edit, save, close and reopen; supported formatting preserved. |
| B11 | P0 | External RTF import/export round trip; supported attributes preserved. |
| B12 | P0 | TXT UTF-8, tabs, newlines and RTF-to-TXT conversion; text intact and loss warning when applicable. |
| B13 | P0 | Save As collision, cancel and confirm using disposable files; only intended destination changes. |
| B14 | P0 | Duplicate, rename, delete and protected LICENSE.RTF; correct actions and protection. |
| B15 | P1 | Reopen previously navigated document; cursor and line-level view behavior preserved. |
| B16 | P0 | R1 autosave test; original untouched, recovery snapshot available. |
| B17 | P0 | R2 system closure/recovery; prompt and intact snapshot. |
| B18 | P0 | R3 normal exit/discard; no stale recovery prompt. |
| B19 | P0 | Invalid RTF/TXT, file over 8 MiB and decoded text over 512 KiB; reject without harming existing document. |
| B20 | P1 | Edit long supported mixed-format file for 30 minutes; no crash, loss or progressive degradation. |
| B21 | P1 | Notices, touch/physical focus, left-handed mode, light/dark and 3D slider; consistent behavior. |
| B22 | P1 | Screenshot cancel/confirm and collision; correct feedback and files. |
| B23 | P2 | Welcome, manual and About in both languages; consistent visuals/audio, no HOME freeze. |

## Priority recovery protocols

R1: Save a disposable BETA_RECOVERY.RTF containing ORIGINAL; add UNSAVED ñá and distinct formatting without saving. Stay in the editor for at least 45 seconds (nominal interval 30 seconds, some contexts defer it). Continue with R2 and compare the untouched original before explicitly saving the recovered document. A HOME checkpoint alone does not establish periodic timer behavior.

R2: With unsaved changes, press HOME and close Laura via the system when available. Relaunch and accept recovery. Compare text and formatting with the last snapshot; save recovered work under another name. Repeat with an unnamed new document and TXT. Confirm the original is not overwritten without an explicit save. Record accept and cancel paths and manual recovery availability after cancel. Do not force power off or remove SD. System-managed closure is not a sudden-power-loss test.

R3: Wait for autosave on a disposable modified document, exit using Laura's menu with explicit save/discard, and relaunch. No stale recovery prompt; saved changes persist, discarded changes do not. Repeat after accepting recovery. Check normal cleanup.

## Exit gate (proposed)

All P0/P1 cases pass on at least one New 3DS; no open S0/S1; S2 fixed or explicitly accepted; S3 documented. Additional hardware configurations remain individually tracked. Green CI for the exact distributed commit. Retest affected cases after each correction and all P0 before a release candidate. Project owner authorizes beta exit and public publication. CI alone does not certify a beta.
