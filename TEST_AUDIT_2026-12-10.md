# ZoeLife test audit (2026-12-10)

Build installed to `K:\GTAVI\Larp\bin`. Nothing below has been run in game yet. Test on a **copy** of your save.
After each session, send `Larp\bin\shvi\shvi.log`.

## Bugs found and fixed in this pass
1. **Sonar hash from the ini read wrong.** Hex above 0x7FFFFFFF was read as a signed number; it is now read as a full 32-bit value.
2. **Buyer gave up while waiting at the Sell prompt.** The 25 s buyer timeout could fire during the prompt. It now pauses while the prompt is up; the 8 s auto-sell still applies.
3. **Getting Started told you to stand by Boobie.** It said "No button" for the front, which now has to be taken from F9 > Boobie > Take The Front. The text is fixed.
4. **Jailed crew could be posted with the controller shortcut.** The guard is now in `PostCrew` itself.
5. **VISE port missing a thread check.** VISE checks that the game's script thread state is present before using text labels, hints or prompt text; the port didn't. It now does, so a bad call does nothing instead of faulting.

Reviewed with no bug found: the native table entries (cell counts and addresses match VISE), the waypoint ownership checks, the hint repeat check, bail and jail saving, phone walk-ins (older saves still finish the guide), inventory keys, props cleanup.

## Known risks (not bugs, but watch for them)
- **ViceHook (Kerosene) loads before ScriptHook VI** with no version check. If the game crashes at startup with nothing in `shvi.log`, move `Larp\mods\ViceHook.dll` aside and retry.
- **The sonar type hash is a guess.** No ping on buyers means it's wrong; set `buyer_sonar_hash = 0`.
- **One in-game day is assumed to be 48 real minutes.** If due times look off, say so.

## Test checklist (✔ / ✘ and what happened)
**Startup**
- [ ] Game reaches story mode. The log shows `zoelife` loaded, and lines for the VISE hooks (text labels / hint / interaction).
- [ ] Kerosene opens on F5. The larp menus (F6/F7/F9/F10) still work.

**Keys**
- [ ] End opens and closes the corner. F1 switches to Tal KB. F2 opens the phone. I opens the inventory. F9 opens the menu.

**Intro**
- [ ] New save: Boobie texts and offers the front; he does **not** hand it over by himself.
- [ ] F9 > Boobie > Take The Front: you get "Got it … Press I", and the due time reads as days and hours.
- [ ] The Getting Started guide shows the new front text.

**GPS**
- [ ] Set a GPS target. The minimap shows a road route; the log has `route=1`.
- [ ] Put down your own waypoint, then stop the mod GPS: your waypoint stays.
- [ ] Meets, runs, GPS and drop-offs each have a different icon.

**Corner**
- [ ] Opening a corner sets down a stool and cooler and zooms the minimap out. Closing removes both.
- [ ] A buyer walks up with a minimap ping, and a "Sell Weed" prompt appears on him.
- [ ] Pressing the prompt makes the deal. Not pressing: the deal goes through after about 8 s.
- [ ] The log shows `corner: sell prompt <id> up`.
- [ ] Short notices appear in the game's help box. Multi-line ones appear as the game's hint box with a title.
- [ ] Settings > Clean Up Props removes every mod prop.

**Money and crew**
- [ ] A bust leaves the first $5,000 alone (`dirty_threshold`).
- [ ] Late fees: a flat 5% of the front per game day late, at most 10 times.
- [ ] A posted worker gets picked up: "Bail's $X". F9 > Gang & Crew > Bail Out works. A jailed worker can't be posted or sent on phone jobs.
- [ ] Save, reload: the jail time is still there.

**Phone**
- [ ] No orders before the intro and guide are done.
- [ ] Only repeat buyers (2+ buys) text you, and only for product you're carrying.
- [ ] Order sizes are never more than you carry.

## Turning things off if something misbehaves (`zoelife.ini`)
`sell_prompt=0` · `corner_stall=0` · `game_help_box=0` · `buyer_sonar_hash=0` · `radar_zoom_deal=0`
