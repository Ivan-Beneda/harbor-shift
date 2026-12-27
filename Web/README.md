# Harbor Shift for the browser

[Play twelve day shifts](https://ivan-beneda.vezen.chatgpt.site/play/harbor-shift/?lang=en) · [Try twelve night watches](https://ivan-beneda.vezen.chatgpt.site/play/harbor-shift/?lang=en&night=1&shift=9) · [Inspect Brízka](https://ivan-beneda.vezen.chatgpt.site/play/harbor-shift/?lang=en&model=brizka) · [Play the first shared solution](https://ivan-beneda.vezen.chatgpt.site/play/harbor-shift/?lang=en&shift=1&route=32)

![Counterweight on the WebGL quay](../docs/counterweight-browser.webp)

## Counterweight

Press **B** or open `?lang=en&balance=1&shift=1`. Moving right adds the box's stripe count to the winch height. Left subtracts it. Keep the weight between 0 and 6. Sort the boxes and reach the indicated height. On the first job move from bay 3 to bay 1, then 3 to 2. Try shift three when ready to solve a puzzle that starts fully sorted.

**F** compares possible lifts. Use the arrow keys to select one and **Enter** to preview it. **Enter** again performs the move. On touch screens tap the proposed lift and confirm. The panel shows the five most recent transfers and the minimum number of lifts remaining after each choice. [Rules and worked examples](../docs/counterweight.md) · [Console and accessibility notes](../docs/console.md)

<img src="../docs/counterweight-hint.webp" width="360" alt="Slovak phone view showing the gold lift from 4 to 3, changing height from 5 to 2">

## Night watch

Press **N** or use the moon button. Each number in the timetable closes one bay for a lift, in order from left to right. The striped barrier, cross and numbered text identify the closed bay. The lift limit is exact. **Z** restores the last move and the corresponding closure.

![Night work on the 1.2 browser console](../docs/night-browser.webp)

[The timetable](../Source/HarborShift/Watch.inc) is also compiled into Unreal. The build reads it, checks every starting layout and verifies a route within the budget. The browser's [night hint](src/watch.js) explores legal moves through the same Wasm module and unwinds each trial with undo. The [design notes](../docs/night-watch.md) describe why choosing the first ordinary hint can fail.

## A shared solver

This browser edition compiles [the original C++20 rule set](../Source/HarborShift/Yard.h) through [a narrow C ABI](core/bridge.cpp). No Unreal runtime or Unreal assets are shipped on the web. Both builds use the same legal transfers, optimal distance, undo history and shuffle rules. The two renderers are independent.

```mermaid
flowchart TD
    A[Counterweight.inl] --> Y[Yard.h]
    Y --> U[Unreal Engine for Windows]
    Y --> B[bridge.cpp]
    B --> W[yard.wasm]
    W --> C[Web controller]
    C --> R[WebGL 2 dock]
    C --> M[Accessible 2D plan]
    W --> S[Canonical starting positions]
    C --> L[Local settings, records and parked routes]
    C -->|day verification on request| V[POST /api/harbor]
    S --> V
    V -->|lifts and par| C
```

## Run locally

Use Node.js 24 or newer and a full repository checkout so the build can read the shared timetable. From this directory run the following.

```sh
npm ci
npm start
```

Open [the local server](http://127.0.0.1:4194/). It serves a fixed file list, the compiled WebAssembly and the verifier. `PORT` overrides the port. The committed module is ready to run. To regenerate it, activate Emscripten 4.0.20 and run `npm run compile` before building. For an SDK that exposes only a Python driver, set `EMXX_PY` and `EMSDK_PYTHON`. The build checks that all starting positions extracted from Wasm agree with [the schedule](api/schedule.js) used by the verifier.

## On the quay

Choose the source stack and destination with two taps or number keys. Each bay has a stripe count and a colour. Leave the bay marked with a dash empty. Every lift animates the spreader approach, rope travel, lift, crossing, drop and release.

| Input | Effect |
| --- | --- |
| N, B | Switch to night watch or Counterweight. Use the same key again for day. |
| F | Compare lifts during Counterweight. |
| M, T, S | Reduce movement, enlarge labels, toggle audio. |
| 1 to 5 | Choose a bay. Select it twice to cancel. |
| H, Enter | Show an optimal move, then apply it. |
| Z, R | Undo, restart |
| D | Demonstrate the solution or return to your position. |
| Q, E, C | Orbit left or right, centre |
| V | Switch between the dock and the plan |
| Left and right | Change shift |
| L, Escape | Switch language, open or close the menu |

The plan works without WebGL 2. Reduced motion skips crane travel. The operating system’s reduced motion setting takes precedence over the game switch. Sound resumes after an input gesture where the browser requires one. All stack buttons carry accessible descriptions in English and Slovak. In the 3D model viewer, drag or use the arrow keys to orbit and press Home to reset the camera.

## Local progress

The browser keeps earlier day records in `harbor.shift.1` through `harbor.shift.12`. The [local profile](src/offline.js) in `harbor.offline.1` keeps service, shift, language, motion, audio, text size, view, additional records and unfinished routes. A route is checked again by the rules when resumed. Invalid or unavailable data leaves a playable session. The menu indicates if storage is unavailable. Neither the settings nor the stored progress is uploaded.

Best day scores exclude hints, demos and shuffled layouts. Night and Counterweight record a completed player route even with hints. A demo never overwrites it. To resume on a later visit, reopen the same origin and browser profile without a shift, service or replay query. Browser storage can be temporary in a private window. The static game files must be available to start a fresh page.

## Optional day verification

Finishing a puzzle sends nothing automatically. Choosing **Send lifts to verify a link** on a standard day shift enables the request. `POST /api/harbor` accepts a JSON object with exactly two fields. `shift` is an integer from 1 to 12. `route` is an even-length string of 2 to 512 digits, a one-based source followed by a destination for each lift.

```json
{"shift":1,"route":"32"}
```

The server derives the initial stacks. Every lift must be legal. A route must stop as soon as the goal is reached. The reply for the example is `{"shift":1,"lifts":1,"par":1,"optimal":true}`. Wrong destinations, an empty source, a full target, excess fields or an unfinished route return 400. Each request is limited to 32 KiB. The [Worker endpoint](https://github.com/Ivan-Beneda/portfolio/blob/main/app/api/harbor/route.ts) and local Node server run the same verifier. The copy button becomes available after a successful check. The recipient validates the route again in their browser. This proves that the moves solve the puzzle. It cannot prove who found them.

Only standard day layouts support shared solutions. The copied URL contains the shift and moves. Following one retains the recipient’s parked route. No account or score table is required. The 3D view falls back to the plan after loss of a WebGL context. A missing optional GLB leaves the lightweight boat in place.

## Asset pipeline

![Interactive Blender tugboat viewer in the earlier console](../docs/brizka.webp)

[Brízka](art/tug.blend) is an original stylised harbour tug. [The Python builder](art/tug.py) draws a flared hull from longitudinal stations, swept fenders and liferings, angled glazing, mooring posts and a folded pennant. It packs geometry by finish into twelve meshes. The [glTF binary](art/tug.glb) contains 5,548 triangles. Blender's Z-up scene is converted to the web renderer's Y-up convention during export.

```sh
blender --background --factory-startup --disable-autoexec --python-exit-code 1 --python art/tug.py
```

The script verifies closed edges, face normals, a single exported scene, mesh count and triangle count. To also rebuild the editable source, add `-- --blend`. The studio exporter clears the file browser’s directory buffer before saving. `node --test tests/model.test.mjs` decompresses the scene, checks for home directories and compares the glTF mesh counts. Tested with Blender 5.3.1. The game loop rotates the boat on two axes and feeds its location to the water shader for the wake.

## Verification

The 27 December 2026 run used the local `dist` entry page, installed Edge and Playwright's emulated mobile viewports. Eleven Node tests and seventeen browser tests passed. The [Counterweight fixture](tests/balance.test.mjs) follows all 126 lifts, 583 legal alternatives and 180 rail-limit rejections. Browser checks include 14 widths for the comparison desk, touch input, the save and restore cycle, keyboard focus, large print, no automatic verification and no-WebGL recovery. Physical phones and screen readers remain untested.

```sh
npm run build
npm test
npx playwright install chromium
npm run test:browser
```

To use an installed Edge browser set `CHANNEL=msedge`. On Windows run `./tools/compare.ps1` from an x64 Visual Studio Developer PowerShell prompt to regenerate the C++ fingerprints in memory and compare them with the fixtures. The 768 routes cover twelve shifts and 64 seeds with every undo frame. Tests also check malformed requests, a legal but inefficient route, a manual record, replays, shuffled layouts, all 12 hint-driven solutions, 12 screen widths, camera limits, both languages, the model viewer, a timed lift and a WebGL-free plan. [Night tests](tests/watch.test.mjs) check 82 lifts, 183 blocked transfers and 211 detours that leave no route in budget. The [browser suite](tests/browser.mjs) also exercises the 12 night routes, shift changes, returning from a demo and controls at 13 widths.

Runtime licensing is recorded in [the Wasm notices](core/NOTICES.txt) and the Three.js license distributed by the build. Artwork and gameplay were developed with AI assistance.
