# PG-013 · Synchronous viewport readback

Does a slow frame follow a particular animation phase, a readback, or the work performed on the returned image?
This small Godot 4.8 project changes one image pipeline at a time. It draws an original grid of 40-pixel tiles.
Three rows move, and eight tiles encode the phase in binary. The analyzer reconstructs the expected pixels without Godot.

The project is self-contained. It requires a window and a rendering device. There are no imported textures, native
extensions, engine modifications, or network services. Results from this probe apply to this workload and configuration.

## Run a block

Use the same project-capable executable, display mode, driver and renderer for all four processes. Record the exact
revision, platform and build flags with your results. The following commands target macOS with Metal and Mobile.
Set `GODOT` to the executable and run from the repository root. Each command should finish before the next one starts.

```sh
"$GODOT" --path tests/pg013_readback/godot --rendering-driver metal --audio-driver Dummy -- --arm=D0
"$GODOT" --path tests/pg013_readback/godot --rendering-driver metal --audio-driver Dummy -- --arm=D1
"$GODOT" --path tests/pg013_readback/godot --rendering-driver metal --audio-driver Dummy -- --arm=D3
"$GODOT" --path tests/pg013_readback/godot --rendering-driver metal --audio-driver Dummy -- --arm=D2
```

The project requests a 1280 × 800 window, disabled VSync and unlimited FPS. Keep it visible. Each process creates a
new folder under Godot's `user://` directory and prints the path to `trace.json`. A successful run has 241 events, 240
intervals and the PNGs below. A nonzero exit, a partial trace or a failed image check must be retained as a failure.

| Arm | Frames with a synchronous image call | Output |
| --- | --- | --- |
| D0 | 0, 60, 63, 64, 65, 120, 180, 239, 240 | Save and inspect each image immediately. |
| D1 | 0, 43, 46, 47, 48, 103, 163, 222, 240 | Move the seven inner reads 17 frames earlier. |
| D2 | Same as D0 | Hold nine distinct CPU images. Capture 240 before processing any image. |
| D3 | 240 | The timed region has no image calls. There is no baseline comparison. |

[The matrix](matrix.csv) is also available as CSV. For repeated comparisons, rotate the arm order through
`0132`, `1203`, `2310` and `3021`. Each digit stands for one independent process. Keep repeated blocks separate.

## Analyze a trace

Python 3.10 or newer is sufficient. Pass a single result directory or the four directories from one block.
The analyzer checks timestamps, phase, byte counts, PNG hashes, dimensions and every decoded color against the
procedural pattern. It accepts opaque RGB8 and RGBA8, reporting which was observed. It rejects mixed block formats.

```sh
python3 -IB tests/pg013_readback/analyze.py "$D0_DIR"
python3 -IB tests/pg013_readback/analyze.py "$D0_DIR" "$D1_DIR" "$D3_DIR" "$D2_DIR"
python3 -IB tests/pg013_readback/test_analyze.py -v
```

The last command uses generated inputs, no renderer. It checks wrong-frame assignment, early output, hidden reads,
format and pixel errors, the strict 50 ms threshold, and the final-frame boundary. Only a real windowed run can
establish renderer behavior.

## Trace format

All timestamps are integer microseconds from `Time.get_ticks_usec()` in one process. Never subtract timestamps
between processes. Schema 1 stores the arm, engine version string, driver, renderer, VSync, FPS cap, image channels,
size and an error string. The error string is empty on success.

* `events` contains rows of `[frame, process_entry, draw_event, before_return, image_calls]`.
  The draw event is sampled on entry to `frame_post_draw`. The last event has no return marker and uses -1.
* `outputs` has one row per captured frame. `frame` identifies the source, `ready` bounds the availability of a
  validated CPU image, and `save_frame` identifies the callback doing the output. Each of `get`, `save`, `data`,
  `equal`, `scan` and `hash` has a `_start` and `_end` timestamp. Unperformed comparisons use JSON null.
* `changes` counts differing bytes below the first 50 rows compared with frame 0. Unchanged alpha never contributes.
  The script examines 2,880,000 bytes in RGB8 and 3,840,000 in RGBA8. `png_sha256` covers the file as saved.
* `end_us` follows the last image operation and precedes trace serialization. The tail excludes trace output and process
  shutdown. The PNG stage includes the synchronous encoder and file output. Its internal stages are not timed separately.

## What the differences mean

Frame i is read **after** its event. Inspect the interval from event i to event i+1. Frame 239 contributes an interval,
and frame 240 contributes only to the tail. The first interval is reported separately. The analyzer uses nearest-rank
percentiles, counts only intervals strictly above 50,000 µs and pairs equal indices before taking median differences.

If peaks leave the original indices and appear at the shifted indices in D1, the image path is implicated.
Compare D0 with D2 to assess the combined cost of saving, fetching CPU data, comparing, scanning and hashing.
D2 also retains more memory. D2 versus D3 includes synchronization, CPU readback and retention together.
Any residual interval includes unmeasured application, rendering, scheduling and display work. The results cannot
isolate GPU wait time, prove a renderer defect or rank different engines.
