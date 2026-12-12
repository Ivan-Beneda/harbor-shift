# Harbor Shift

Run a dockside crane across twelve 3D container puzzles. Only the top container can move. Every destination is labelled by colour and stripe count. The rightmost bay is temporary storage.

[Open the demo](https://ivan-beneda.vezen.chatgpt.site/?p=harbor-shift&lang=en) · [Slovenská verzia](https://ivan-beneda.vezen.chatgpt.site/?p=harbor-shift) · [Portfolio source](https://github.com/Ivan-Beneda/portfolio)

![A 3D container crane puzzle built in C++ for Unreal Engine 5.8](docs/preview.webp)

## Try it

[Download the Windows x64 build](https://github.com/Ivan-Beneda/harbor-shift/releases/latest) and extract the entire folder before launching `HarborShift.exe`. [Play the browser version](https://ivan-beneda.vezen.chatgpt.site/play/harbor-shift/?lang=en) without installation. The portfolio also has a recording of the Windows game.

- Use the mouse or the number keys **1–5** to choose a source and a destination. Select the same bay to cancel.
- Press **H** for an optimal next move. **Enter** carries it out. **Z** undoes a move, **R** resets the shift, and the left and right arrows change shifts.
- **Q** and **E** orbit the scene, **C** recentres the camera, **L** switches language and **Esc** opens the menu. Shuffle changes the starting arrangement at the same optimal distance.
- The demo solves the current shift automatically. It does not write a personal record.

## Web edition

The browser compiles the very same `Yard.h` to WebAssembly, with a separate Three.js renderer, a keyboard-friendly plan and a server that checks shared solutions lift by lift. The [interactive tugboat model](https://ivan-beneda.vezen.chatgpt.site/play/harbor-shift/?lang=en&model=brizka) was built in Blender. The [browser guide](Web/README.md) includes the data flow, build instructions, editable art and parity tests.

![Brízka alongside a three-bay container yard](docs/browser.webp)

## How the Windows game works

- `Source/HarborShift/Yard.h` is engine-independent C++20. Each cell occupies three bits. Legal transfers are reversible. A breadth-first search from the target builds a table of exact distances and optimal next moves. Levels come from specific distances in this table.
- `Port.cpp` uses instanced basic shapes grouped by material on each rigid assembly. The view and input conversion project the stack positions onto the screen. A move goes through approach, attachment, lift, travel, lowering and release.
- `HarborHUD.cpp` manages input, animation lockout, undo, hints and best records. The record is stored locally for the original layout.
- All scenery is generated at launch using engine primitives. The project references the engine’s entry map and contains no exported Unreal assets.

## Build

Use Unreal Engine 5.8.4 with the Windows C++ toolchain. The project association is 5.8. A separate copy associated with 5.9.0 passed the same campaign and keyboard checks. Set the engine directory for your installation before running the commands below.

```powershell
$engine = 'D:/EpicGames/UE_5.8/Engine'
$project = (Resolve-Path HarborShift.uproject).Path
& "$engine/Build/BatchFiles/Build.bat" HarborShiftEditor Win64 Development "-Project=$project" -WaitMutex
& "$engine/Binaries/Win64/UnrealEditor.exe" $project -game
```

Package the project using [Epic’s BuildCookRun workflow](https://dev.epicgames.com/documentation/en-us/unreal-engine/build-operations-cooking-packaging-deploying-and-running-projects-in-unreal-engine).

```powershell
& "$engine/Build/BatchFiles/RunUAT.bat" BuildCookRun "-project=$project" -noP4 -platform=Win64 -clientconfig=Shipping -build -cook -map=/Engine/Maps/Entry -stage -pak -iostore -compressed -archive "-archivedirectory=$PWD/Build" -unattended -nodebuginfo
```

## Verification

Run `./Tests/Run.ps1` from an x64 Visual Studio Developer PowerShell prompt. The standalone tests check 72,336 reachable states and 458,028 reversible moves, including cargo conservation, legality, shortest-path advice and undo.

For in-engine checks add the following flags separately to the editor game command. Use `-unattended -Windowed -RenderOffscreen -dx11` for unattended rendering.

| Flag | Check |
| --- | --- |
| `-HarborChecks` | Plays all 12 shifts, verifies each final container transform after a move, compares moves to par and exits. Also supported in the shipping player. |
| `-HarborKeys` | Sends H and Enter through the controller input path and checks that one optimal move executed. Editor or development builds only. |
| `-HarborQA -Shift=9` | Captures two frames under Saved/Screenshots and tests a hint transition. Editor or development builds only. |

On 12 December 2026 the first UE 5.9.0 run completed the puzzles but logged two input initialization errors. Explicit Enhanced Input classes in `Config/DefaultInput.ini` corrected both. The keyboard and 12-shift runs then finished without logged errors in 5.8.4 and 5.9.0.

See the [instanced mesh component guide](https://dev.epicgames.com/documentation/unreal-engine/instanced-static-mesh-component-in-unreal-engine) for the rendering technique. Unreal Engine is a trademark of Epic Games.

## Scope

The crane movement is a timed animation over discrete puzzle states. The shipping build targets Windows x64 and uses DirectX 11. No external service or network account is required to play.

Part of Ivan Beneda’s December 2026 portfolio, developed with AI assistance.
