# Dirty Profit 0.3.1 — 60 ingots and a new engine

[Русский](README.md) · **English**　|　Development diary · Workshop No. 7

We loaded a save from version 0.3 in Godot halfway through a delivery. One iron ingot was already on the truck. Another 59 were waiting at the gate. The research institute was working on stamping. We pressed Space and watched the bank balance.

At normal speed, it took 29.5 seconds for **₽1,280** to come in. All 60 ingots shipped, the haulier took ₽220, and the researchers picked up where they’d left off.

That was one of our tests for the move to **Godot 4**. You can now run the factory on Windows, Linux and Mac. The game interface is in Russian. We’ve included the Russian button labels below to help you through your first shift.

**Download 0.3.1**　 [Windows x64](https://github.com/HsSaab/ZavodGame/releases/download/v0.3.1/DirtyProfit-0.3.1-Windows-x64.zip) · [Linux x64](https://github.com/HsSaab/ZavodGame/releases/download/v0.3.1/DirtyProfit-0.3.1-Linux-x64.zip) · [macOS Intel and Apple Silicon](https://github.com/HsSaab/ZavodGame/releases/download/v0.3.1/DirtyProfit-0.3.1-macOS-Universal2.zip)

![Furnaces firing, belts feeding machines and finished parts heading for the loading docks](preview/0.3.1/workshop.gif)

*Eight seconds on the factory floor in 0.3.1. We built this layout in advance for the recording. A new game starts with a single furnace.*

## First shift, 20 December 1991

Outside the gates, the Soviet Union is in its final days. Inside, you’ve got 60 units of iron ore at the receiving dock, ₽16,000 in the bank and half a factory floor to fill.

**Dirty Profit** is a factory management sandbox. You lay the belts, decide what to make, pay for deliveries and check the books at the end of each shift. Start a new game (**Новая игра**) and close the newspaper. The first line is already running. Follow a piece of ore from the left gate into the furnace. An iron ingot comes out the other side.

| First smelt | First shipment |
|---|---|
| ![A straight conveyor carries ore to the furnace and iron to the outgoing dock](preview/0.3.1/melting.png) | ![The dock holds 64 ingots. The truck takes 60 for a fee of 220 rubles](preview/0.3.1/shipping.png) |

There are 64 ingots on the right, but the truck can only take 60. Open **Market (Рынок) → Outbound 01 (Отгрузка 01) → Send cargo (Отправить груз)**. At ₽25 per ingot, that’s ₽1,500 in sales. Subtract the freight charge and you get the same ₽1,280 we saw in the old save. You still have to account for electricity and the next ore delivery.

What about the leftover iron? Open **Research (НИИ) → Production (Производство) → Machining (Механическая обработка)**. Once the research is complete, remove two adjacent empty belt sections just past the furnace. Fit a lathe there, leaving room for its second row. Approve the construction cost and you’ll see fasteners coming down the line to the same dock.

## How one belt turns into five lines

Take a bronze bushing. First you need copper and tin. Feed both into a combiner, then send the bronze to a lathe. If one furnace runs faster than the other, material starts backing up. That’s a good spot for a buffer. If the new belt crosses the ore supply, take it over the line on a bridge or under the floor through a tunnel.

![Five pairs of docks and several production lines sharing a single factory floor](preview/0.3.1/route3.png)

*Two belts meet at the combiner in the middle. The lower belt feeds the second ingredient through a buffer.*

Your first power connection supplies 50 kW. Once the machines start competing for power, you can expand the grid or change which machines get to start first. The diagnostic maps show where a line has stalled. The ledger tells you whether the rebuild paid off.

There are **26 recipes and 86 research projects**. One fork in the materials tree shapes the rest of your factory. Special Compounds leads to industrial components. Semiconductor Materials opens the way to electronics. You can only pursue one of those paths in a single game.

| Which material to research | How the factory is doing |
|---|---|
| ![Two mutually exclusive branches of the materials research tree](preview/0.3.1/choice.png) | ![The ledger tracks daily income and expenses](preview/0.3.1/accounts.png) |

## What changed in 0.3.1

We wanted the factory to keep its rhythm. Godot now handles the window, player input, camera and display. The C++20 simulation still runs production, shipping, research and the books at 20 steps per second on normal speed. Prices, recipes and research times are unchanged.

- **Camera.** At 1.55× zoom, the line drifted slightly away from the cell under the cursor. We fixed how the camera samples pixels and compared 19 frames against version 0.3.
- **Saves.** The game now catches broken bridge and tunnel connections, impossible cargo counts and invalid machine states. A failed save replacement also cleans up its temporary file.
- **Three platforms.** Windows x64 is joined by Linux x64 and a single Mac build for Intel and Apple Silicon. The engine is bundled with each download.

All 480 values matched across two test shifts. We also ran a fully equipped factory for 30 days and balanced the books each day. There’s a trade-off. In our Linux cloud test with software rendering, peak memory during startup went from 93 to 176 MiB. [Test results and methodology, in Russian](docs/TESTS-0.3.1.md)

## Running the game

You’ll need a driver with OpenGL 3.3 support. Extract the **entire ZIP** for your system and keep the files together. There’s no need to install Godot.

| System | Launch |
|---|---|
| Windows x64 | Open `DirtyProfit.exe`. The executable is unsigned. |
| Linux x64 | Run `./DirtyProfit.x86_64` in the game folder. If the executable bit was lost, run `chmod +x DirtyProfit.x86_64` first. Requires glibc 2.38 or newer. |
| macOS Universal 2 | Open `Dirty Profit.app`. The app is ad hoc signed, without a Developer ID or notarization. Gatekeeper may block it. |

[Release notes and checksums](https://github.com/HsSaab/ZavodGame/releases/tag/v0.3.1) · [Previous release 0.3](https://github.com/HsSaab/ZavodGame/releases/tag/v0.3.0)

## Bringing your factory over from 0.3

Both versions use **DP03** saves. Close both games and make a backup. Copy the `.sav` files you want from the `saves03` folder next to the old executable to the appropriate folder below. Create it if necessary and check for duplicate filenames before copying. The factory loads paused. Press Space to resume.

| System | Save folder in 0.3.1 |
|---|---|
| Windows | `%APPDATA%\Godot\app_userdata\Dirty Profit\saves03` |
| Linux | `~/.local/share/godot/app_userdata/Dirty Profit/saves03` or the corresponding path under `$XDG_DATA_HOME` |
| macOS | `~/Library/Application Support/Godot/app_userdata/Dirty Profit/saves03` |

Version 0.2 saves are incompatible with DP03.

<details>
<summary><strong>Controls and shortcuts</strong></summary>

| Action | Control |
|---|---|
| Pause or resume | Space |
| Simulation speed | 1, 2, 4 on the number row |
| Move the camera | WASD or drag with the middle mouse button |
| Zoom and reset the view | Scroll wheel and Home |
| Build or lay a belt | Left click and drag |
| Rotate or undo a stroke | R and Ctrl+Z while planning |
| Put a tool away or inspect a machine | Right click |
| Recipe book | C |
| Quick save and quick load | F5 and F9 |
| Back, menu and manual saves | Esc |

Planning pauses the clock until you approve the estimate. A shift lasts 12 minutes at 1× or 3 minutes at 4×.

</details>

<details>
<summary><strong>Development notes and source code</strong></summary>

[Change log](docs/DEVLOG-0.3.1.md) · [Build guide](docs/BUILD.md) · [Architecture](docs/ARCHITECTURE.md) · [Game data](tools/catalog.json) · [Art direction](docs/UI_GUIDE.md) · [Technical debt](docs/TECHNICAL_DEBT.md)

The engineering notes are in Russian. Open [godot/project.godot](godot/project.godot) after building the extension. On Linux, run `godot/tools/cloud-install.sh` followed by `./run-godot.sh`. This keeps development data under `build/probe/data`. The root-level `build.sh`, `factory` and `Start-Windows.cmd` belong to the SDL2 version.

[DejaVu font license](FONT-LICENSE.txt). Each package includes the Godot and godot-cpp notices.

</details>
