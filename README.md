# Harbor Shift

Operate a dockside crane across twelve day shifts and twelve night watches. Read the stripe count on the quay and match each stack. Only the top container can move, and the spare bay on the right must be empty by departure.

[Open the demo](https://ivan-beneda.vezen.chatgpt.site/?p=harbor-shift&lang=en) · [Slovenská verzia](https://ivan-beneda.vezen.chatgpt.site/?p=harbor-shift) · [Portfolio source](https://github.com/Ivan-Beneda/portfolio)

![A 3D container crane puzzle built in C++ for Unreal Engine 5.8](docs/preview.webp)

## Try it

Download the latest ZIP from the [Windows x64 release page](https://github.com/Ivan-Beneda/harbor-shift/releases/latest). Extract the entire folder and start `HarborShift.exe`. You can also [play the browser version](https://ivan-beneda.vezen.chatgpt.site/play/harbor-shift/?lang=en) without installation.

The [20-second recording](https://ivan-beneda.vezen.chatgpt.site/?p=harbor-shift&lang=en) shows a three-lift solution, the shift log and the stack plan. The footage comes from UE 5.8.4 at 30 fps. A replay of the same inputs supplied the game’s synthesised effects, synchronised by frame. Timed captions are available in [Slovak](docs/harbor-shift.sk.vtt) and [English](docs/harbor-shift.en.vtt).

### Night watch

Press **N** or [try the night watch in a browser](https://ivan-beneda.vezen.chatgpt.site/play/harbor-shift/?lang=en&night=1&shift=9). The numbers above the crane are a timetable. Read them from left to right. The highlighted bay cannot send or receive cargo on that lift. Finish in exactly the number of lifts shown. When you need a different route, **Z** restores the previous stacks and closure. **H** looks ahead through all the remaining closures.

![The lit gantry, closed bay and night timetable](docs/night-watch.webp)

**Try watch 12.** Bay two is closed first. Moving the top box from bay three to the spare bay seems efficient. It even reduces the ordinary minimum from thirteen lifts to twelve. But all remaining routes would need a closed bay. Undo, take the top box from bay one to the spare and try again.

The night log is separate and lasts until the game closes. Switching services parks the unfinished shift, including its undo history. [Read about the two solvers and their checks](docs/night-watch.md).

### Windows 1.2 controls

Click two bays or use the number keys **1–5**. The first selection picks the uppermost container. The second chooses its destination. Select the same bay again or right-click to cancel. A full bay cannot receive cargo.

| Action | Key |
| --- | --- |
| Switch between day shift and night watch | **N** |
| Open the shift log, choose a shift and resume it | **Tab**, arrows, **Enter** |
| Previous or next shift | **←** or **→** |
| Toggle the playable front view of every stack | **V** |
| Suggest the next lift on a shortest route and carry it out | **H** then **Enter** or **Space** |
| Undo a lift or restart this layout | **Z** or **R** |
| Demonstrate the shortest solution or return to your position | **D** |
| Orbit the camera and return to the home view | **Q**, **E**, **C** |
| Reduce motion, enlarge text, toggle sound or switch English and Slovak | **M**, **T**, **S**, **L** |
| Close a panel or pause | **Esc** |

The log keeps unfinished shifts open during play, including their undo history. Each original layout has its own local record in the existing `HarborShift.Records` settings section. Demos and shuffled layouts never change these records. Shuffle gives the same minimum number of lifts. Restart resets only the current layout.

Reduced motion freezes water and passing traffic, and places cargo instantly. The plan shows every tier and lets you select a bay even when a crane leg obscures it. Numbered bays, stripes and written hints keep the puzzle playable without colour or sound.

![The Slovak shift log groups twelve shifts by bay and tier counts](docs/logbook.webp)

## Web edition

The browser compiles the very same `Yard.h` to WebAssembly, with a separate Three.js renderer, a keyboard-friendly plan and a server that checks shared solutions lift by lift. The [interactive tugboat model](https://ivan-beneda.vezen.chatgpt.site/play/harbor-shift/?lang=en&model=brizka) was built in Blender. The [browser guide](Web/README.md) includes the data flow, build instructions, editable art and parity tests.

![Brízka alongside a three-bay container yard](docs/browser.webp)

## How the Windows game works

- `Source/HarborShift/Yard.h` is engine-independent C++20. Each cell occupies three bits. Legal transfers are reversible. A breadth-first search from the target builds a table of exact distances and optimal next moves. Levels come from specific distances in this table.
- `Port.cpp` groups rigid scenery by mesh and finish using instanced components. The crane sizes itself to each yard. The grab approaches, latches, lifts the container clear of the tallest tier, travels across the rail and lowers it onto the destination stack.
- `Brizka.cpp` reads the project’s own untextured glTF export into twelve mesh sections. Both editions use `Web/art/tug.glb`, exported from [the Blender source](Web/art/tug.blend). Unreal stages it as game data. The reader is specific to this boat’s static meshes, float positions and normals, and 16-bit indices.
- `Tide.cpp` samples three wave trains. A shared surface function drives the water mesh, highlights and buoy heights. The tug follows a looping path with its wake aligned to the tangent.
- `NightWatch.h` combines the closure timetable with the exact distances in the ordinary solver. `Watch.inc` is shared with the web build.
- `Logbook.h` keeps a layout seed and legal moves for each parked shift. Restoring those moves through `Shift::Lift` preserves undo without keeping extra search tables.
- `HarborHUD.cpp` handles input, records and animation timing. Its C++ synthesiser mixes short bell tones, latch sounds and a completion chord into 24 kHz mono samples for `USoundWaveProcedural`. `HarborConsole.cpp` draws the bilingual HUD, stack plan and logbook with Slate fonts. Projected stack centres keep the mouse targets aligned as the view rotates.
- The project uses the engine’s entry map and builds the scene at runtime. It does not need imported Unreal asset packages.

## Build

Use Unreal Engine 5.8.4 with the Windows C++ toolchain. The project association is 5.8. For a compatibility check with 5.9.0, use a separate copy and change its engine association to 5.9. Set the engine directory for your installation before running the commands below.

```powershell
$engine = Join-Path $env:ProgramFiles 'Epic Games/UE_5.8/Engine'
$project = (Resolve-Path HarborShift.uproject).Path
& "$engine/Build/BatchFiles/Build.bat" HarborShiftEditor Win64 Development "-Project=$project" -WaitMutex
& "$engine/Binaries/Win64/UnrealEditor.exe" $project -game
```

Package the project using [Epic’s BuildCookRun workflow](https://dev.epicgames.com/documentation/en-us/unreal-engine/build-operations-cooking-packaging-deploying-and-running-projects-in-unreal-engine).

```powershell
& "$engine/Build/BatchFiles/RunUAT.bat" BuildCookRun "-project=$project" -noP4 -platform=Win64 -clientconfig=Shipping -build -cook -map=/Engine/Maps/Entry -stage -pak -iostore -compressed -archive "-archivedirectory=$PWD/Build" -unattended -nodebuginfo
```

For a portable release, place `PLAY.txt` beside the top-level `HarborShift.exe` and keep `NOTICES.txt` with the game. Extract the archive in a clean folder and run `HarborShift.exe -HarborChecks -unattended -Windowed -RenderOffscreen -dx11`. This checks the packaged boat, water, all twelve day shifts and all twelve night watches. A successful run exits with code zero.

## Verification

Run `./Tests/Run.ps1` from an x64 Visual Studio Developer PowerShell prompt. The standalone tests check 72,336 reachable states and 458,028 reversible moves, including cargo conservation, legality, shortest-path advice and undo. Logbook tests also cover the twelve records, returning from a demo, switching away mid-demo and resuming a shuffled board.

Run `./Tests/CheckSettings.ps1` to verify the Android file server stays disabled without generated credentials. For in-engine checks, use one of the flags below with the editor game command. These runs skip reading and writing player records, check synthesised sample queues and send no cue audio to the device. Add `-unattended -Windowed -RenderOffscreen -dx11` for unattended rendering. Use `-HarborSK` or `-HarborEN` to choose a language, `-HarborStill` for reduced motion and `-HarborLarge` for larger text. Starting a normal game with `-HarborNight` opens the night watch.

| Flag | Check |
| --- | --- |
| `-HarborChecks` | Checks the boat and water, solves all 24 boards, verifies the container positions after every lift and compares the totals to par. Add `-HarborPlates` to save a PNG per starting board. Both flags work in the Shipping build. |
| `-HarborKeys` | Sends H and Enter through the controller input path and checks that one optimal move executed. Editor or development builds only. |
| `-HarborQA -Shift=9` | Captures the initial yard, tip, lift and settled state in `Saved/Screenshots`. Editor or development builds only. |
| `-HarborBoard` | Tests the logbook, plan, demo, reduced motion, undo, number keys, keypad and virtual pointer hits. Captures screens along the way. Editor or development builds only. |
| `-HarborWatch` | Exercises closures, a recoverable mistake, enlarged text, return from a demonstration, the logbook and a complete night shift. Editor or development builds only. |
| `-HarborShowcase` | Captures 600 sequential PNGs at a fixed 30 steps per second. Includes a solved shift, the logbook and a three-tier lift. Editor or development builds only. |
| `-HarborReel` | Retains the original 240-frame orbit and automatic demonstration path. Editor or development builds only. |

On 12 December 2026 the first UE 5.9.0 run completed the puzzles but logged two input initialization errors. Explicit Enhanced Input classes in `Config/DefaultInput.ini` corrected both. The keyboard and 12-shift runs then finished without logged errors in 5.8.4 and 5.9.0.

On 13 December 2026 both editor builds passed the 1.1 keyboard, logbook and twelve-shift checks. During the first 5.9.0 capture some surfaces appeared grey while the shaders loaded. The repeat run at 1280 × 960 showed the full palette. The extracted UE 5.8.4 Windows build passed `-HarborChecks` through both the launcher and the game executable. `UnrealPak -Test` passed, and the packaged `tug.glb` matched the source file byte for byte.

See the [instanced mesh component guide](https://dev.epicgames.com/documentation/unreal-engine/instanced-static-mesh-component-in-unreal-engine) for the rendering technique. Unreal Engine is a trademark of Epic Games.

## Scope

The crane movement is a timed animation over discrete puzzle states. The shipping build targets Windows x64 and uses DirectX 11. No external service or network account is required to play.

A December 2026 portfolio project developed with AI assistance.
