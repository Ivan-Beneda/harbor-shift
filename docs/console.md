# The operator's station

Design notes for Harbor Shift 1.3. Research checked on 27 December 2026. This is a puzzle set on a fictional quay. The counterweight deliberately follows a puzzle rule. The game has no role in operating or training on machinery.

## What should stay in view?

- A real [remote operating station from Konecranes](https://www.konecranes.com/sites/default/files/2024-04/brochure_remote_operating_station_2024.pdf) (2024 brochure, pp. 2–3) combines the working view, process data and audible feedback. The [2022 review of crane interfaces](https://doi.org/10.3390/mti6060045) discusses the cost of fitting multiple views on a small display in section 3.2. Here one view gets the available space. V swaps the operating view and the schematic while keeping the same bay numbers, direction and decision.
- [Alex Wawro's account of Justin Ma's design reasoning](https://www.gamedeveloper.com/design/-i-into-the-breach-i-dev-on-ui-design-sacrifice-cool-ideas-for-the-sake-of-clarity-every-time-) (5 March 2018) describes making future consequences visible in a turn-based game. For the quay that means showing the height after a possible lift before it happens. Keep an exact-distance solver behind the comparison key so a player who wants to work it out can do so.
- The overhead readout and lower control rail belong to the same instrument. Use an amber backlight for a current selection, a second shape and number for a target, a hard stop for an unsafe move, and a separate operator message. Leave open water visible between the instruments. The industrial lettering, numerals and symbols are project graphics. No controls, layouts, images or fonts were extracted from the references.

## Reading and input

- Microsoft’s Xbox guidelines for [text](https://learn.microsoft.com/en-us/xbox/accessibility/xbox-accessibility-guidelines/101), [multiple cue channels](https://learn.microsoft.com/en-us/xbox/accessibility/xbox-accessibility-guidelines/103), [input](https://learn.microsoft.com/en-us/xbox/accessibility/xbox-accessibility-guidelines/107) and [navigation](https://learn.microsoft.com/en-us/xbox/accessibility/xbox-accessibility-guidelines/112) inform the contrast, larger labels and tap-by-tap operation. Number, stripe pattern and destination distinguish cargo when hue is unavailable. A failed transfer must be legible with audio off. The day and counterweight puzzles have no clock, and a night closure advances on a lift.
- [WCAG 2.2](https://www.w3.org/TR/2024/REC-WCAG22-20241212/) is a reference for the browser. Check ordinary foreground text against 4.5 to 1, the 24 CSS pixel minimum pointer target in 2.5.8 and the 44 CSS pixel enhanced target in 2.5.5. Formal conformance has not been evaluated.
- [WAI's dialog pattern](https://www.w3.org/WAI/ARIA/apg/patterns/dialog-modal/) and [MDN on native dialogs](https://developer.mozilla.org/en-US/docs/Web/HTML/Reference/Elements/dialog) informed modal focus, Escape and return to the opener. The browser always honours the device's [reduced motion preference](https://developer.mozilla.org/en-US/docs/Web/CSS/@media/prefers-reduced-motion). If the device permits full motion, M changes the saved in-game preference.

## Same job on both instruments

These pairs show Counterweight shift 9 before and after the console redesign on 27 December 2026. The earlier capture came from the working 1.3 build before its interface and material pass. Both columns show the same puzzle with no lifts taken. The browser comparison uses a 1440-pixel desktop viewport and a 390-pixel touch viewport at double pixel density. The latter was emulated.

| View | Earlier 1.3 work | Revised console |
| --- | --- | --- |
| Windows, Slovak | ![Early Windows rig](console-before-pc.webp) | ![Windows with the signed winch scale and salt-worn steel](counterweight.webp) |
| Browser, English | ![Early web shift](console-before-browser.webp) | ![Browser with the new crane controls and illuminated displays](counterweight-browser.webp) |
| Phone, Slovak | <img src="console-before-mobile.webp" width="220" alt="Earlier mobile shift"> | <img src="counterweight-mobile.webp" width="220" alt="Mobile console with separated keys, height and goal"> |

The 3D bay markers and the plan use the same arithmetic. A highlighted destination shows the next height or the limit it would break. The top rail keeps the target visible. The lower rail describes the active decision. On a phone the motion and view controls move into their own row. The menu and shift log scroll on short screens.

## Engine choices and limits

Epic documents [HUD and Canvas](https://dev.epicgames.com/documentation/unreal-engine/user-interfaces-and-huds-in-unreal-engine?lang=en-US) and [Slate viewport widgets](https://dev.epicgames.com/documentation/unreal-engine/using-slate-ingame-in-unreal-engine?application_version=5.9) in Unreal Engine 5.9. The quay already computes hit areas from projected 3D locations. Drawing the instrument in the same HUD pass keeps the schematic, geometry and pointer targets aligned. Regular text uses the engine's bundled type and Slate font measurement. The hand-drawn HUD does not provide the [screen reader accessibility tree associated with UMG controls](https://dev.epicgames.com/documentation/en-us/unreal-engine/supporting-screen-readers-in-unreal-engine). The browser uses real buttons and textual bay descriptions. Neither build has been certified for assistive technology.

[Physically based materials](https://dev.epicgames.com/documentation/unreal-engine/physically-based-materials-in-unreal-engine) explains why painted metal and exposed steel should reflect light differently and why roughness varies with scuffs. [Unreal Editor scripting](https://dev.epicgames.com/documentation/en-us/unreal-engine/scripting-the-unreal-editor-using-python) covers the command-line asset workflow. These references describe engine features. The game uses a small forward-looking diorama with an oblique camera, authored light values and a finite animated water surface. It does not simulate full-scale port physics.
