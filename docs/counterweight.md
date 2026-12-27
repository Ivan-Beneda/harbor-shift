# Protiváha / Counterweight

In Harbor Shift 1.3, press **B** for the sunset shift. In the browser start with `?lang=sk&balance=1&shift=1` or change the language to `en`. The two builds share the [twelve assignments](../Source/HarborShift/Counterweight.inl) and the [one-box rule](../Source/HarborShift/Yard.h).

![The crane above four stacks on Counterweight 9](counterweight.webp)

## Two targets

A lift changes **both** the stacks and the height on the right tower. The number of stripes on the top container is the amount. Moving right adds it, moving left subtracts it. The length of the trip does not matter. The two end stops are 0 and 6. A move past either stop leaves everything in place. The number on the outlined marker is your target. Match every numbered stack, empty the spare and finish at the target. There is no timer. The minimum is a score to aim for.

**1 · Prvý zdvih.** Na móle 3 leží jeden pruh na dvoch. Presuň vrchný kontajner na mólo 1. Výška klesne z 5 na 4. Teraz presuň dva pruhy z móla 3 na mólo 2. Výška klesne na 2. Obe móla aj protiváha sú pripravené.

**2 · Upper stop.** A two-stripe lift from 1 to 2 looks useful. At 5 it would raise the weight to 7, so the console blocks it. Take the top single stripe from 3 to 2 instead. **Z** restores the stack and weight together.

**3 · Round trip.** Everything is sorted at the start. Moving a single box out and straight back always cancels the height change. Try moving through the spare bay. Open **F** to see how each legal move changes the distance still to go. A tick marks every equally short continuation. Choose with arrows and press **Enter** to preview a move. Confirm separately. The five most recent lifts show how you got here.

<details>
<summary>A six-lift solution for the sorted start</summary>

Move 1 → 3, 2 → 1 and 3 → 2. Repeat those three transfers. The heights are 5, 6, 4, 3, 5, 4 and 2. The same sequence of bay numbers moves different weights on the second pass.

</details>

## The twelve assignments

Read each group of digits from bottom to top. A dash means an empty bay. The spare is always at the right. The last two columns compare the shortest route for the stacks alone with the shortest route for both targets.

| # | Slovensky / English | Bays | Height | Stacks | Both |
| --- | --- | --- | --- | ---: | ---: |
| 1 | Prvý zdvih / First lift | `1 2 21` | 5 → 2 | 2 | 2 |
| 2 | Horný doraz / Upper stop | `2 2 11` | 5 → 2 | 3 | 5 |
| 3 | Okruh / Round trip | `11 22 -` | 5 → 2 | 0 | 6 |
| 4 | Prvý stupeň / First notch | `1 31 3 22` | 1 → 3 | 4 | 7 |
| 5 | Od nuly / From zero | `13 3 1 22` | 0 → 3 | 6 | 9 |
| 6 | Plný bubon / Full drum | `1 32 1 32` | 6 → 3 | 8 | 11 |
| 7 | Tri vrstvy / Three tiers | `1 231 31 223` | 2 → 1 | 6 | 9 |
| 8 | Úzka medzera / Narrow gap | `133 221 21 3` | 5 → 1 | 8 | 12 |
| 9 | Dvojité zlato / Twin gold | `122 321 1 33` | 5 → 1 | 11 | 16 |
| 10 | V strede / Dead centre | `1 33 21 4 42` | 3 → 2 | 7 | 12 |
| 11 | Ťažká dvojica / Heavy pair | `2 31 13 2 44` | 3 → 2 | 10 | 16 |
| 12 | Odchod lode / Departure | `43 42 21 31 -` | 5 → 2 | 13 | 21 |

## How hints survive detours

Each stack arrangement has a dense row in the ordinary breadth-first search. A Counterweight state uses row × 7 plus the height. The solver expands each ordinary transfer once, recording its signed stripe change. Starting at the sorted arrangement and requested height, it visits reachable combinations in order of increasing distance. A transfer in reverse carries the same box the other way and therefore restores both coordinates. The first visit gives an exact shortest route. A different optimal choice has the same remaining distance.

The [Windows desk](../Source/HarborShift/WeightDesk.cpp) and [browser desk](../Web/src/balance.js) use the same C++ query for a projected state. Looking ahead does not move cargo. The ordinary solver has 72,336 arrangements across four yard sizes. With seven heights, 491,852 combinations connect to the target in their respective yards. The 14,500 disconnected combinations never appear as starts.

## Saving and replay

Windows uses the game settings file. Each service keeps twelve independent slots. A saved slot contains the layout variation and one-based bay pairs. Reopening it reconstructs the stacks, current height, closures and undo chain by replaying the inputs. A malformed or illegal route is discarded. The game caps a Windows bookmark at 4,096 moves. The browser caps a route at 256 and uses local browser storage. Settings and scores do not sync between devices or editions.

A demonstration parks your own route and cannot change a record. Hint-assisted Counterweight clears count in both editions. Only the browser's standard day puzzles support an optional replay check. [Browser storage and replay details](../Web/README.md#local-progress).

## Verification on 27 December 2026

- [Standalone C++20 tests](../Tests/YardTests.cpp) compiled with Visual C++ at warning level 4, warnings treated as errors. They checked 458,028 ordinary moves, 82 optimal night lifts, 183 closure rejections, 211 recoverable night detours and 126 optimal Counterweight lifts. The seven-stop search checked 2,160,238 directed lifts and 987,412 otherwise possible transfers beyond the stops.
- UE 5.9.0 editor checks covered the three services, keyboard and pointer input, menus, playback, save and restore in separate processes, and the 750-frame gameplay capture. A separate 5.8.4 editor copy checked the 36 boards and the Counterweight controls. The Windows package targets UE 5.9.0, x64, DirectX 11. The tested toolchain was newer than the preferred Visual C++ version reported by the engine.
- The extracted Shipping archive passed `-HarborChecks -HarborPlates` via the outer launcher at 960 × 540 and via the game executable at 1280 × 720, with 36 distinct starting frames in each run. Both entry points also passed `-HarborBalanceQA`. Additional control captures covered 1024 × 768, 1440 × 810, 1920 × 1080 and 2560 × 1080. The cooked tugboat matched the GLB source byte for byte.
- The [web tests](../Web/README.md#verification) used the local built distribution. Native and WebAssembly results agreed on 768 day routes with undo. The Counterweight fixtures also checked 583 legal previews and 180 impossible heights along the twelve solutions. Under heavy concurrent builds an earlier browser run timed out during two launches. The same suite passed on rerun without extending timeouts.
- The Windows controls used simulated input and isolated profiles. The browser mobile checks used Playwright emulation. Audio checks covered generated samples and decoding the recording. Hardware audio playback, physical phones, screen readers and keyboards on other operating systems remain untested.

Reproduce the native checks using the [build commands and test flags](../README.md#verification). The compiler and engine outputs are separate from source. Use a fresh directory for `-UserDir` and the same isolated location for both profile launches.

## Art and sound

The [console notes](console.md) record sources, limitations and before-and-after views. The crane, motion, lights and procedural material are part of the project. Unreal's bundled geometry and fonts are used inside the Unreal game. The existing Brízka Blender model supplies the tugboat in both editions. The browser has separate Three.js scenery and procedurally generated surfaces. The game generates latch, drive and bell sounds. The movie uses the game’s own sample stream. No external soundtrack is included.

The supplied `Content/Quay/M_SaltSpray.uasset` is ready to cook. To generate another copy from [the material source](../Tests/BuildSurface.py), use a disposable UE 5.8.4 editor copy with an empty Content folder. The script refuses to overwrite a material. With `$engine` and `$project` pointing to that editor and copy, run this from its project folder.

```powershell
$script = (Resolve-Path Tests/BuildSurface.py).Path
& "$engine/Binaries/Win64/UnrealEditor-Cmd.exe" $project -unattended -NoSound -EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities -run=pythonscript "-script=$script"
```

This portfolio game was developed with AI assistance. Original credits and licensing notices are in the [project guide](../README.md), [Windows guide](../PLAY.txt) and [browser guide](../Web/README.md).
