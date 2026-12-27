# Harbor Shift

Run a crane through **36 puzzles** on three shifts. Sort a mixed stack in daylight. Work around closures at night. At sunset, every container you carry moves a counterweight too. Only the top box moves. Match the stripes on the quay and leave the rightmost bay empty by departure.

[Open the demo](https://ivan-beneda.vezen.chatgpt.site/?p=harbor-shift&lang=en) · [Slovenská verzia](https://ivan-beneda.vezen.chatgpt.site/?p=harbor-shift) · [Portfolio source](https://github.com/Ivan-Beneda/portfolio)

![Counterweight 9 on the Windows crane console in Unreal Engine 5.9](docs/counterweight.webp)

## Try it in 1.3.0

Download the latest ZIP from the [Windows x64 release page](https://github.com/Ivan-Beneda/harbor-shift/releases/latest). Extract the entire folder and start `HarborShift.exe`. You can also [play the browser version](https://ivan-beneda.vezen.chatgpt.site/play/harbor-shift/?lang=en) without installation.

### Counterweight

Press **B**. A move to the right raises the weight by the number of stripes on the box. Left lowers it. Crossing two bays costs the same as crossing one. Stay within **0–6**. The box stacks and the target height must both be correct.

**First shift** → move **3 → 1**, then **3 → 2**. The indicator drops from 5 to 4 to 2. On shift three every box already matches. Find a way to move the weight and bring the boxes back.

**F** opens a comparison of all available lifts and your last five transfers. Arrows select a lift. **Enter** previews it on the quay. A second **Enter** carries it out. [See the twelve assignments and checks](docs/counterweight.md) or [compare the two versions of the crane console](docs/console.md).

![The comparison desk shows the new height and lifts left for each option](docs/counterweight-desk.webp)

The 25-second Counterweight capture uses 750 frames from the UE 5.9 game, the game's own synthesised effects and timed captions in [Slovak](docs/harbor-shift-counterweight.sk.vtt) and [English](docs/harbor-shift-counterweight.en.vtt). The earlier 20-second UE 5.8.4 reel covered a three-lift solution, the shift log and the plan. Its [Slovak](docs/harbor-shift.sk.vtt) and [English](docs/harbor-shift.en.vtt) captions remain available.

### Night watch

Press **N** or [try the night watch in a browser](https://ivan-beneda.vezen.chatgpt.site/play/harbor-shift/?lang=en&night=1&shift=9). The numbers above the crane are a timetable. Read them from left to right. The highlighted bay cannot send or receive cargo on that lift. Finish in exactly the number of lifts shown. When you need a different route, **Z** restores the previous stacks and closure. **H** looks ahead through all the remaining closures.

![The 1.2 night watch with its lit gantry, closed bay and timetable](docs/night-watch.webp)

**Try watch 12.** Bay two is closed first. Moving the top box from bay three to the spare bay seems efficient. It even reduces the ordinary minimum from thirteen lifts to twelve. But all remaining routes would need a closed bay. Undo, take the top box from bay one to the spare and try again.

Each service has its own local log. Switching services or reopening the game restores the unfinished shift, including its undo history. [Read about the two solvers and their checks](docs/night-watch.md).

### Windows controls

Click two bays or use the number keys **1–5**. The first selection picks the uppermost container. The second chooses its destination. Select the same bay again or right-click to cancel. A full bay cannot receive cargo.

| Action | Key |
| --- | --- |
| Switch to night watch or back to day | **N** |
| Switch to Counterweight or back to day | **B** |
| Compare lifts, preview and confirm | **F**, arrows, **Enter** twice |
| Open the shift log, choose a shift and resume it | **Tab**, arrows, **Enter** |
| Previous or next shift | **←** or **→** |
| Toggle the playable front view of every stack | **V** |
| Suggest the next lift on a shortest route and carry it out | **H** then **Enter** or **Space** |
| Undo a lift or restart this layout | **Z** or **R** |
| Demonstrate the shortest solution or return to your position | **D** |
| Orbit the camera and return to the home view | **Q**, **E**, **C** |
| Reduce motion, enlarge text, toggle sound or switch English and Slovak | **M**, **T**, **S**, **L** |
| Close a panel or pause | **Esc** |

Windows saves the current service, shift, preferences and unfinished routes in `GameUserSettings.ini`. It keeps older `HarborShift.Records` day scores. Night and Counterweight have independent records. Demos and shuffled layouts never replace them. Day shuffles keep the same minimum number of lifts. Restart resets only the current layout. The [quick guide](PLAY.txt) covers both Slovak and English.

Reduced motion freezes water and passing traffic, and places cargo instantly. The plan shows every tier and lets you select a bay even when a crane leg obscures it. Numbered bays, stripes and written hints keep the puzzle playable without colour or sound.

## Web edition

The browser compiles the very same `Yard.h` to WebAssembly, with a separate Three.js renderer, a keyboard-friendly plan and optional verification for shared day solutions. Progress and preferences stay in your browser. A completed day shift sends a route only if you choose **Send lifts to verify a link**. The [interactive tugboat model](https://ivan-beneda.vezen.chatgpt.site/play/harbor-shift/?lang=en&model=brizka) was built in Blender. The [browser guide](Web/README.md) includes the data flow, build instructions, editable art and parity tests.

![A four-bay Counterweight shift on the WebGL dock](docs/counterweight-browser.webp)

## How the Windows game works

- `Source/HarborShift/Yard.h` is engine-independent C++20. Each cell occupies three bits. Legal transfers are reversible. A breadth-first search from the target builds a table of exact distances and optimal next moves. Levels come from specific distances in this table.
- `Port.cpp` groups rigid scenery by mesh and finish using instanced components. The crane sizes itself to each yard. The grab approaches, latches, lifts the container clear of the tallest tier, travels across the rail and lowers it onto the destination stack.
- `Brizka.cpp` reads the project’s own untextured glTF export into twelve mesh sections. Both editions use `Web/art/tug.glb`, exported from [the Blender source](Web/art/tug.blend). Unreal stages it as game data. The reader is specific to this boat’s static meshes, float positions and normals, and 16-bit indices.
- `Tide.cpp` samples three wave trains. A shared surface function drives the water mesh, highlights and buoy heights. The tug follows a looping path with its wake aligned to the tangent.
- `NightWatch.h` combines the closure timetable with the exact distances in the ordinary solver. `Watch.inc` is shared with the web build.
- `Counterweight.inl` searches the yard and seven-stop winch together. `WeightDesk.cpp` shows the exact distance after each legal lift. The moving mass, cable, pulley and height marker use the same values.
- `Logbook.h` keeps a layout seed and legal moves for each parked shift. Restoring those moves through `Shift::Lift` preserves undo without keeping extra search tables.
- `HarborHUD.cpp` handles input, records and animation timing. Its C++ synthesiser mixes short bell tones, latch sounds and a completion chord into 24 kHz mono samples for `USoundWaveProcedural`. `HarborConsole.cpp`, `Instrument.cpp` and `Dispatch.cpp` draw the bilingual HUD, custom markings, stack plan, shift tickets and logbook with Canvas and Slate font measurement. Projected stack centres keep the mouse targets aligned as the view rotates.
- The project uses the engine’s entry map and builds the scene at runtime. Keep `Content/Quay/M_SaltSpray.uasset` with the project. Its procedural paint, metal wear and water normals are described in [the material source](Tests/BuildSurface.py).

## Build

Use Unreal Engine 5.9 with the Windows C++ toolchain. For a 5.8.4 editor check, set the engine association to 5.8 in a separate copy. Set the engine directory for your installation before running the commands below.

```powershell
$engine = Join-Path $env:ProgramFiles 'Epic Games/UE_5.9/Engine'
$project = (Resolve-Path HarborShift.uproject).Path
& "$engine/Build/BatchFiles/Build.bat" HarborShiftEditor Win64 Development "-Project=$project" -WaitMutex
& "$engine/Binaries/Win64/UnrealEditor.exe" $project -game
```

Package the project using [Epic’s BuildCookRun workflow](https://dev.epicgames.com/documentation/en-us/unreal-engine/build-operations-cooking-packaging-deploying-and-running-projects-in-unreal-engine).

```powershell
& "$engine/Build/BatchFiles/RunUAT.bat" BuildCookRun "-project=$project" -noP4 -platform=Win64 -clientconfig=Shipping -build -cook -map=/Engine/Maps/Entry -stage -pak -iostore -compressed -archive "-archivedirectory=$PWD/Build" -unattended -nodebuginfo
```

For a portable release, place `PLAY.txt` beside the top-level `HarborShift.exe` and keep `NOTICES.txt` with the game. Extract the archive in a clean folder and run `HarborShift.exe -HarborChecks -unattended -Windowed -RenderOffscreen -dx11`. This checks the packaged boat, water, counterweight and all 36 puzzles. A successful run exits with code zero.

## Verification

Run `./Tests/Run.ps1` from an x64 Visual Studio Developer PowerShell prompt. The standalone tests check 72,336 reachable states and 458,028 reversible moves, including cargo conservation, legality, shortest-path advice and undo. The counterweight search adds 491,852 reachable combinations and 2,160,238 directed lifts. Logbook tests cover service changes, demos, shuffled boards, valid saves and malformed inputs.

Run `./Tests/CheckSettings.ps1` to verify the Android file server stays disabled without generated credentials. For in-engine checks, use one of the flags below with the editor game command. Use an empty, isolated `-UserDir` for each check. Only the two profile tests intentionally read and write test records. Automated checks inspect synthesised samples with device output suppressed. Add `-unattended -Windowed -RenderOffscreen -dx11` for unattended rendering. Use `-HarborSK` or `-HarborEN` to choose a language, `-HarborStill` for reduced motion and `-HarborLarge` for larger text. In a normal game use `-HarborNight`, `-HarborDay` or `-HarborBalance` to choose a service.

| Flag | Check |
| --- | --- |
| `-HarborChecks` | Checks the boat and water, solves all 36 boards, verifies the container positions after every lift and compares the totals to par. Add `-HarborPlates` to save a PNG per starting board. Both flags work in the Shipping build. |
| `-HarborBalanceQA` | Tests the rail limit, comparison desk, sorted start, plan, lift, ticket, service changes and undo. Works in Shipping and the editor. |
| `-HarborProfileWrite`, then `-HarborProfileRead` | Two editor launches with the same fresh `-UserDir`. Check settings and routes after restarting. |
| `-HarborBalanceFilm` | Captures 750 sequential frames and `Saved/Weight.raw`, mono signed 16-bit samples at 24 kHz. Editor or development builds only. |
| `-HarborKeys` | Sends H and Enter through the controller input path and checks that one optimal move executed. Editor or development builds only. |
| `-HarborQA -Shift=9` | Captures the initial yard, tip, lift and settled state in `Saved/Screenshots`. Editor or development builds only. |
| `-HarborBoard` | Tests the logbook, plan, demo, reduced motion, undo, number keys, keypad and virtual pointer hits. Captures screens along the way. Editor or development builds only. |
| `-HarborWatch` | Exercises closures, a recoverable mistake, enlarged text, return from a demonstration, the logbook and a complete night shift. Editor or development builds only. |
| `-HarborShowcase` | Captures 600 sequential PNGs at a fixed 30 steps per second. Includes a solved shift, the logbook and a three-tier lift. Editor or development builds only. |
| `-HarborReel` | Retains the original 240-frame orbit and automatic demonstration path. Editor or development builds only. |

On 27 December 2026 the [1.3 verification](docs/counterweight.md#verification-on-27-december-2026) covered two editor versions, the extracted UE 5.9 Windows build and the local web distribution. Earlier results below describe their original builds.

On 12 December 2026 the first UE 5.9.0 run completed the puzzles but logged two input initialization errors. Explicit Enhanced Input classes in `Config/DefaultInput.ini` corrected both. The keyboard and 12-shift runs then finished without logged errors in 5.8.4 and 5.9.0.

On 13 December 2026 both editor builds passed the 1.1 keyboard, logbook and twelve-shift checks. During the first 5.9.0 capture some surfaces appeared grey while the shaders loaded. The repeat run at 1280 × 960 showed the full palette. The extracted UE 5.8.4 Windows build passed `-HarborChecks` through both the launcher and the game executable. `UnrealPak -Test` passed, and the packaged `tug.glb` matched the source file byte for byte.

See the [instanced mesh component guide](https://dev.epicgames.com/documentation/unreal-engine/instanced-static-mesh-component-in-unreal-engine) for the rendering technique. Unreal Engine is a trademark of Epic Games.

## Scope

The crane movement is a timed animation over discrete puzzle states. The shipping build targets Windows x64 and uses DirectX 11. No external service or network account is required to play.

A December 2026 portfolio project developed with AI assistance.
