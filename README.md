# ZoeLife (weed and coke) for GTA VI under larp

A ScriptHook VI plugin ([modpapi/scripthook-vi](https://github.com/modpapi/scripthook-vi)) for the Xbox Series
build 1.0.2.1 (PE timestamp 1794606036), story mode only. Not built or tested in game yet.

## Playing

| Key | Does |
|---|---|
| F11 | Open or close your corner where you stand |
| Page Up | Switch weed / coke |
| Page Down | Re-up the current product, paid from your earnings |
| Home | Write your real inventory (cash, weed, cocaine, coke baggies) to `shvi\shvi.log` |

People walking nearby come over one at a time. Some back out, some buy 1 to 3, some snitch (one star). The corner
closes if you walk more than 15 m away, get in a car, die or get wanted. All of it is set in `zoelife.ini`.

## Money

The game has no known native for adding player cash (ScriptHook VI's trainer docs list "Add cash" as having
none). So the mod keeps its own balance in `zoelife_save.ini`. `experimental_real_cash = 1` also tries
giving you the game's cash item (`currency_cash`, `0x7C407083`) through `VI_GIVE_ITEM_TO_PED_ASYNC`, the way the
ScriptHook VI trainer gives weapons. That is a guess: test it with Home and check your cash.

## Install

```powershell
powershell -ExecutionPolicy Bypass -File K:\GTAVI\corner-selling\build-and-install.ps1
```

It builds ScriptHook VI and this mod from `K:\GTAVI\src\scripthook-vi`, then puts `xinput1_4.dll` and a `shvi\`
folder next to `larp.exe`. Uninstall by deleting those two.

## Files

- `corner_logic.hpp`: products, prices, stash, deals, settings. No game calls.
- `corner_selling.cpp`: the plugin: buyers, tasks, wanted level, HUD text, keys.
- `zoelife.ini`: settings.
- `build-and-install.ps1`: build and install.

## Leads for later

- The game's own selling: scripts `dealercontact` and `dropoff`, and the contacts Dunk (narcotics) and Yasmani
  (`cs_yasmani_cabrera`, a fence). Reaching them means patching compiled game scripts (see ScriptHook VI's
  `docs/SCRIPT_MODDING.md`), which nobody has yet tested in a running game.
- Real drug items: Weed `0xBEFB879F`, Cocaine `0xE60D02F5`, Coke Baggie `0x86C4F67D`. No native to remove an
  item has been found yet, so the stash stays the mod's own.
