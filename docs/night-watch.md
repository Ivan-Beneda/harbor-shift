# Reading the night watch

**Update for 1.3.0, 27 December 2026.** The rules below still apply. The session-only log and Windows-only text switch described in the original 1.2 notes have changed. Both builds now save unfinished watches, night results and preferences locally where storage is available. Both support **T** for larger labels. Only standard day routes can be sent for browser verification and only on request. [See the current controls](../README.md#windows-controls).

[Try watch 8](https://ivan-beneda.vezen.chatgpt.site/play/harbor-shift/?lang=en&night=1&shift=8). Four is closed for the first lift. Moving from bay 2 to bay 1 looks promising because it cuts the shortest distance by one. It leaves no path through the remaining closures. Press **Z** to wind back the lift, then **H** to see a better start, **1 → 3**. The first three closures are **4, 3, 4**. You have eight lifts.

![An illuminated quay in the Windows build](night-watch.webp)

## What changed at sea level in 1.2

* A shift has one closure per lift. A closed bay cannot be a source or a destination. Time advances with a completed move. Waiting does nothing. Undo restores the previous closure.
* The [twelve timetables](../Source/HarborShift/Watch.inc) are visible in full. Nothing is reshuffled during a night watch. A risky lift is still legal when it uses two open bays, even if it makes the remaining puzzle impossible.
* Press **N** to change service and keep the current position. The demonstration borrows the crane, then restores cargo, lift count, clock and undo history. Only ordinary day shifts contribute to local records or browser replay verification. Night checkmarks and unfinished watches live in the current session.
* In the Windows game, **T** enlarges text during the session. A line still has to fit in its allotted space. **V** opens the overhead plan. The browser has the same plan, including when WebGL is unavailable.

## A hint that survives the next closure

The original breadth-first search in [Yard.h](../Source/HarborShift/Yard.h) gives the minimum distance to the target with all bays open. A timetable allows exactly that many lifts. Every valid solution must decrease the ordinary distance by one on every lift. A move can decrease it by at most one because each edge has unit cost.

[The native search](../Source/HarborShift/NightWatch.h) visits only those downhill edges, skipping the closed bay at both ends. It accepts a step only if a complete path exists from the next board through all future closures. The maximum depth here is 13. The [browser search](../Web/src/watch.js) asks the original Wasm module to try each move. A `finally` block undoes it, including on success. A hint leaves no extra move in the player's actual history. Both searches try the same ordered pairs.

## Why the dock looks this way

* The [GDC design postmortem on telegraphing threats](https://media.gdcvault.com/gdc2019/presentations/Into%20the%20Breach%20Postmortem%20Final.pdf) prompted an experiment with revealing future closures. The row above the crane gives the whole sequence before the player touches a container.
* [Xbox guidance on multiple cues](https://learn.microsoft.com/en-us/xbox/accessibility/xbox-accessibility-guidelines/103) and [objective clarity](https://learn.microsoft.com/en-us/xbox/accessibility/xbox-accessibility-guidelines/109) informed the physical barrier, cross, number, written status and explicit recovery prompt. The cargo keeps its day stripes under night lighting. [Epic's point light reference](https://dev.epicgames.com/documentation/en-us/unreal-engine/point-lights-in-unreal-engine) informed the small pools of warm light at the quay.
* [Xbox text guidance](https://learn.microsoft.com/en-us/xbox/accessibility/xbox-accessibility-guidelines/101) and [W3C guidance on pointer targets](https://www.w3.org/WAI/WCAG22/Understanding/target-size-minimum.html) informed the separate text setting and narrow phone layout. The checks below cover selected sizes.

## Verification on 18 December 2026

| Layer | Result |
| --- | --- |
| [C++20 rules](../Tests/YardTests.cpp) | 72,336 reachable states and 458,028 directed moves in the original charts. The night suite checks 82 lifts across twelve solutions and every matching undo. Along those prefixes it also tries 183 moves involving a closed bay and 211 legal detours requiring recovery. |
| [Web rules](../Web/tests/watch.test.mjs) | Nine Node tests passed across the web suite. The native and Wasm night routes agree lift for lift. The original 768 layout fingerprints still match the native generator. |
| [Browser interaction](../Web/tests/browser.mjs) | Seven automated tests in headless Edge, including the night route, the alternative plan, demonstration return and day replay isolation. Screen checks covered English and Slovak layouts from 320 to 1440 CSS pixels wide. |
| Unreal Engine 5.8.4 Development | Offscreen DX11 runs passed `-HarborKeys`, `-HarborBoard`, `-HarborWatch` and `-HarborChecks`. The existing showcase and reel paths produced 600 and 240 sequential frames respectively. See [commands in the main README](../README.md). |
| Unreal Engine 5.9.0 compatibility | In a separate editor copy, `-HarborWatch` and all 24 boards in `-HarborChecks` passed in offscreen DX11. The source project remains associated with 5.8. |
| Windows x64 Shipping, 5.8.4 | Cooked and packaged from a clean working copy. A fresh extraction passed `UnrealPak -Test`. The embedded tug matched the original GLB byte for byte. Both the launcher and the game binary solved all 24 boards and produced 24 distinct starting frames apiece with `-HarborChecks -HarborPlates`. |

The rendered checks used virtual input and isolated profiles. Their effective viewport sizes included 1536 × 864, 1280 × 720 and 960 × 540 with larger text. These model the space left at 125%, 150% and 200% of a 1920 × 1080 desktop. The operating system's DPI setting stayed unchanged. Audio checks cover the sample queue. Physical devices, speakers and screen readers still need hands-on playtesting.
