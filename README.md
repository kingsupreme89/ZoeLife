# ZoeLife — GTA VI single-player mod

Run corners, hold blocks, build a crew and work the Trap Phone. **Story mode only** — the core refuses to run online.

## Download
Grab **ZoeLife-Build13.zip** from the [latest release](../../releases/latest). The source is in `ZoeLife-Build13-source.zip`.

## Works with VODKA
ZoeLife runs on **[VODKA](https://git.gtahub.st/skuza/vodka)** (skuza's larp fork) as well as **Larp**. The installer finds either one: it looks for `vodka.exe`, then `larp.exe`.

## Install (one click)
You need **VODKA** (or Larp) installed first.
1. Unzip **ZoeLife-Build13.zip** anywhere (Desktop is fine). Don't run it from inside the zip.
2. Close the game, then double-click **Install ZoeLife.bat**. It finds your VODKA or Larp folder (or asks you to pick it), backs up what it replaces, and installs the ScriptHook loader, the mod, settings and phone fonts. Updating keeps your saves.
3. Start the game with VODKA (or Larp). You'll see **"ZoeLife loaded"**. Press **F9** for the menu, **F5** for the phone. New players get a step-by-step **Getting Started** guide.
4. **Tal KB (optional):** put `protagonist-swap.dll` (the Protagonist Swap Mod) in `VODKA\mods` (or `Larp\mods`), restart the game, then press **F1**.

**If it doesn't work**
- "Windows protected your PC": click **More info**, then **Run anyway**.
- Files missing after install: your antivirus removed them. Add the VODKA (or Larp) folder as an exclusion (or run Larp's `2b-Optional-Defender-Exclusion-RunAsAdmin.bat`), then run the installer again.
- To remove it, run **Uninstall ZoeLife.bat**. The full guide is `ZoeLife-Guide.pdf` in the zip.

**Main keys:** End open a corner · F5 Trap Phone · F3 scout a spot · F9 menu · F1 Tal KB (needs the Protagonist Swap Mod) · PgUp switch product · PgDn re-up.

## Latest update (Build 13)
- **Works with VODKA:** the installer finds `vodka.exe` and installs next to it. Tested on VODKA alongside Kerosene and the Protagonist Swap Mod
- Chirp street beef: rivals say who they are and what set they rep. Get too hot in their hood and their people pull up
- Boobie, Yaz and Big Loc @ you on Chirp with work; fans who hype you can turn into customers who text orders
- Texts show as a banner instead of the phone sliding up; the mod ignores keys and the D-pad while the pause map is open
- Cooking only at your safe house (F9 > Player > Set Home Here)
- Sale money goes straight to your game wallet (Dirty Money is now optional)

## Build 12 highlights
- Tal KB with clothes: F1 through the Protagonist Swap Mod; clothing stores and the wardrobe dress Tal KB
- GPS works: pin and minimap route every time, also from the phone; any game icon can be a GPS target (phone > Maps > My map marker)
- Client texts drop a pin on the map; turf circles in colour (turn Deal Focus off to see them)
- No hotbar popups in the wardrobe, shops or game menus; the baggie prompt only shows at the register
- Fixed map pin crashes inside the game; the game's Sell prompt turns itself off when it fails

## Build 11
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
