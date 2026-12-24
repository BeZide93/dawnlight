# Android vertex buffer investigation

## Phase 1 — measure the existing renderer

Only Android arm64 on the diagnostic branch enables this probe in CI. For a local
build, pass `-DDAWNLIGHT_VERTEX_PROBE=ON` to the Android CMake configuration.
Normal builds leave it out. No dashboard setting, save change or APK modification
is required. The probe runs independently of the Survivors log and performance
toggles. It does not change buffer sizes, GPU bindings, vertex data or copy flags.
Sampling introduces waits, so use the ordinary package after testing.

The target is Dusklight v2.0.4, commit `cc279a3f3098c91caedced0031e3462bdfa2373b`,
[arm64 release build](https://github.com/TwilitRealm/dusklight/actions/runs/49893984642),
GNU build ID `364cadfde89f618d132dc97379afb7da671a6275`.
[Aurora frame allocation](https://github.com/encounter/aurora/blob/f5a0dd4a593ddb100f99e36492f67d0110923d50/lib/gfx/frame.cpp#L623-L704)
and [copy scheduling](https://github.com/encounter/aurora/blob/f5a0dd4a593ddb100f99e36492f67d0110923d50/lib/gfx/encoding.cpp#L338-L407)
both assume a 5 MiB vertex region. The next 24 MiB hold uniforms.
The probe compares the packet address with the resolved two-slot array before
reading private fields. The 528-byte stride, operation count, vertex view, frame
ID, staging slot and copy progress are specific to this release binary.
Any new build needs a fresh ABI review.

### One device session

1. Install the diagnostic Dawnlight bundle in the existing Android app. Start
   with frame interpolation off. Spend at least 30 seconds in the hub.
2. Enter Hyrule Survivors. Play at normal settings for at least 60 seconds,
   including a wave and a menu transition. Return to the hub.
3. Enable frame interpolation and repeat. If the host requires a restart,
   keep both logs. Avoid intentionally provoking an overflow.
4. From the mod menu outside the run, disable Dawnlight, re-enable it once,
   then exit normally. Keep the full Dusklight log including startup and shutdown.
   Record the map, other active mods and any visible stalls. A crash or STOP
   is a result. Preserve the log and stop testing.

### Reading the log

Search for `[VertexProbe]`. The three hook results must all be zero.
A STOP means this session cannot establish feasibility. Unknown builds,
missing symbols and registration failures leave the mod running. Failed
registration triggers immediate cleanup. A later fault blocks further sampling
until teardown. The diagnostic hooks always let the host continue.

- `window`, `transition` and `final` summarize the first completed frame,
  each 300-frame window, state changes and shutdown. `arena` comes from the
  last mod update. `interp` and `separate` are independent frame timing flags.
- `frames` counts matched recording boundaries. `zero_ticks` and `multi_ticks`
  count frames with zero or multiple mod updates. Interpolated frames can have
  zero updates. `no_painter` and `repeated` need separate accounting.
- `samples` counts synchronized first-painter observations, normally one per
  31 frames. `early`, `ops` and `copies` count samples with existing vertices,
  recorded frame operations or vertex copy commands respectively. Operations
  can include unrelated work. Copy progress describes encoding, not GPU completion.
- `before_max`, `copied_max` and `peak` are bytes. Peak includes every matched
  frame at end of recording, even when the painter was not sampled.
- `fifo_us`, `worker_us` and `end_us` are mean/maximum microseconds for FIFO
  drain and worker synchronization at painter entry, then worker synchronization
  after recording. `over_2ms` counts samples with combined waits above 2 ms.
  This measures an instrumented path. It cannot predict continuous upload cost.
- `partial=1` is possible on mid-frame activation. `open=1 after_painter=0`
  can occur when disabling before drawing. `after_painter=1` means the proposed
  ownership interval overlaps teardown. Require a fresh start and paired frames
  after reactivation. Check for thread errors, shutdown faults and uninstall warnings.

## Decision and patch sequence

These are proposed engineering gates. A clean sample cannot prove an unseen frame safe.

1. **Evidence review.** Require at least 30 arena samples per interpolation mode,
   a complete reload cycle, correct build identity, matching frame boundaries
   and no thread errors. Separate missing coverage from a failure. Any previous
   vertex copy, nonempty vertex view, overlap with teardown or unexpected painter
   order blocks an unconditional switch. Classify any pre-existing operations
   before proceeding. Repeated combined waits above 2 ms warrant stopping the
   synchronous approach. Do not try other offsets on the device.
2. **Offline validation.** Only after review, model two frames in flight, aligned
   writes around 5 MiB, pre-existing passes, skipped frames, resource allocation
   failure, active mods, reload and cancellation. Require previous submit before
   the next upload and upload before current submit. Worker synchronization alone
   is not GPU completion. Verify a safe fallback before any frame state changes.
3. **Separate opt-in prototype.** If the invariants hold, target only the vertex
   stream at 10 MiB. Keep uniform, index, storage and texture regions intact.
   Rebuild the static binding with the original layout. Provide an independent
   upload path and prevent stale vertex copies. Guard every frame, retain original
   resources until safe to release, and restore them before detach. Reject unknown
   layouts and conflicting overrides. Never continue a partially switched frame.
4. **Device acceptance.** Compare against stock under the same load, with and
   without interpolation. Require measured use above 5 MiB, correct geometry and
   UI, no validation errors or new crashes, and acceptable frame times and memory.
   Test disable/reload and reset. Consider 20 MiB only if measurements justify it.
   If a safe ownership interval cannot be established, move resizing into Aurora
   before allocation. Keep the existing pressure controls in Dawnlight.

## Offline regression check

From the repository root with the pinned Dusklight SDK available, run

```sh
g++ -std=c++20 -Wall -Wextra -Werror -Wno-attributes -DDUSK_MOD_FEATURE_GAME \
    -Idusklight/sdk/include -pthread tests/vertex_probe_test.cpp -o /tmp/vertex-probe-test
/tmp/vertex-probe-test
```

This checks callbacks with synthetic packets and a fake hook service. Android
hook relocation, real queue timings and graphics output require a device.
