# ZoeLife — GTA VI single-player mod

Run corners, hold blocks, build a crew and work the Trap Phone. **Story mode only** — the core refuses to run online.

## Download
Grab **ZoeLife-Build11.zip** from [Releases](../../releases). The source is in `ZoeLife-Build11-source.zip`.

## Install (one click)
You need **Larp** installed first.
1. Unzip **ZoeLife-Build11.zip** anywhere (don't run it from inside the zip).
2. Close the game, then double-click **Install ZoeLife.bat**. It finds your Larp folder, backs up what it replaces, and installs the ScriptHook loader, the mod, settings and phone fonts. Updating keeps your saves.
3. Start the game with Larp. You'll see **"ZoeLife loaded"**, and new players get a step-by-step **Getting Started** guide.

Didn't load before? Earlier zips were missing the ScriptHook loader. Re-download and run the installer. Uninstall with **Uninstall ZoeLife.bat**. Full guide: `ZoeLife-Guide.pdf`.

**Main keys:** End open a corner · F5 Trap Phone · F3 scout a spot · F9 menu · F1 Tal KB (needs the Protagonist Swap Mod) · PgUp switch product · PgDn re-up.

## Latest update (Build 11)
- Real money: sales pay straight into your game wallet, with a "+$X to your wallet" notice
- Crew stays out: they hold the spot they showed up at when you leave, and roll with you when you're back. Recruit any time, up to 8
- Crew pull guns when you do
- Clean map: Deal Focus shows only Boobie, Yaz, trap houses and the deal you took (big cash pins)
- Accepting a text deal closes the phone; drop-off clients walk out to meet you
- Studio: record a track at the Jack of Hearts booth for rep and money
- Gas stations: baggies at the counter, stations remembered once you've been
- Text Boobie for re-ups, text the sneaker plug, delivery fee past a mile
- New Life restarts in game, no relaunch
- Works alongside the M0 trainer (Tal KB look and wardrobe options in Settings)

## Build 9 highlights
- Your crew holds your blocks and collects money every minute
- Trap Phone 2.0: haggling, burner, Clout app, crew runners, live map, quick wheel
- F3 Scout with real map pins
- M0 no longer required

## Source code
The mod's source lives in this repo (`corner_selling.cpp` and the `corner_*.inc` files). Build it with `build-and-install.ps1`, which needs the ScriptHook VI source next to it. Developer notes: `docs/DEV_README.md`, `CONTROLS.md`, and the `HANDOFF_*.md` files.

## Report bugs
Open an [issue](../../issues) with what you did, the time it happened, and these files from `Larp\bin\shvi\`: `shvi.log` and, for crashes, the crash report. Install problems: attach `ZoeLife-install.log` (next to the installer).

## Credits & licenses
- Built on **ScriptHook VI** (GPL-3.0) — see `LICENSE-ScriptHookVI-GPL3.txt`; our modified source ships in the source zip.
- Phone font **Inter** (SIL Open Font License) — see `Inter-LICENSE.txt`.
- Not affiliated with or endorsed by Rockstar Games or Take-Two. No game files are included.
