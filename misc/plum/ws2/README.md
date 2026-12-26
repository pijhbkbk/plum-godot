# WS2 offline review

Experimental changes for the Plum Godot 4.8 fork. Keep the three optimizations,
the optional counters and the external controller delta separate. Nothing in
this directory is wired into SCons, startup or CI. No launch authorization,
machine records or engine binaries are included.

## Engine logic checks

Use a full local checkout with the following objects available. The tests
require Python 3.10+, Git, a C++17 compiler and a writable, executable
temporary directory. They have been checked with Apple Clang on arm64.

| Source | Commit |
| --- | --- |
| plum-4.8 | 6315f2f5072712f7f91c82945a8e6ec3600589d9 |
| PG-010 | de475eb3012131fd2b5a5ecfa9def2eb7e1c090b |
| PG-001 | 55647d6fd8c3e9c113d108ee81f1d3a451202aba |
| Dock progress | 9dd21a4383fb20495ed850e7ec310fff491cd11d |
| Window backing scale | 1edf9ca1308abcffd89050c2d43519d8efa82b25 |
| Metal layer state | 03a86620df2ac1dd15c183d429164acec9750585 |

From this directory, run `python3 -IB run_offline.py`. It uses local Git
objects only. It extracts the five source files under test, applies the
two relevant earlier changes to the Metal file and checks the SHA-256
values in inputs.json. This reconstructs the five B inputs, not the full
seven-change engine. The three new diffs must yield exactly the C files.

The suite checks all six patch orders and reversals, simulated draw
callbacks, scale and Metal state, per-surface FIFO counters, two fault
injections and 35 formatter cases. It compiles temporary C++ stubs only.
For actual Apple APIs, checks/source_paths.py additionally takes the kit
directory, an existing full B checkout and optionally a macOS SDK path.
It reads source text only.

## Optional diagnostics

The diagnostic diffs under diagnostics/B and diagnostics/C are independent
zero-context insertion patches for those exact inputs. Never apply them to
an arbitrary branch. The offline runner checks the inputs and generates both
instrumented variants in disposable directories. B-D and C-D use the same
counter definitions. The engine optimization branches contain no counters.

The Dock counters cover event pumps, explicit display requests and draw
entries. Each Metal layer reports acquisition, presentation, dequeue and
pending counts on normal destruction. A missing record is unknown.
An uncached drawable is not a reason to skip presentation.

The standalone repro project contains a synthetic progress bar. The modes
are unused, clear, static, repeat, animated and sweep. Preparation covers
steps 1–299, observation covers 300–3899, cleanup begins at 3900 and the
scene exits at 3960. It is excluded from the offline checks except for
source inspection. No live presentation or performance claims are made.

## Controller owners only

The optional delta is for a separately maintained controller. Its private
source, historical fixtures, site configuration and executable entry are
excluded. No production controller is changed by checking out this branch.
With the matching 112-file source and offline fixtures already available:

```sh
python3 -IB controller/check_delta.py "$TREE21" "$FIXTURES" "$NEW_OUTPUT"
```

TREE21 contains candidate/review and offline. FIXTURES contains
prior/history/integration/G0-SYNTHETIC.json. NEW_OUTPUT must be a new
private directory outside both inputs. The script verifies both source
maps, applies the isolated patch, restores the formatter's original terminal
newline, and runs 20 closeout controls plus 65 original/candidate pairs.
The controller comparison uses synthetic input, a virtual clock and fake
targets. It does not require private system logs. A missing, late, failed
or mismatched optional explanation remains UNKNOWN. The original first
stop and all required closeout work take priority.

All code here follows the license in the repository root. Engine source
excerpts retain the upstream Godot MIT terms.
