# Corner Selling: handoff (2026-12-08, build 2)

## Build and install
- Build:
  `"/c/Program Files (x86)/Microsoft Visual Studio/2022/BuildTools/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe" --build /k/GTAVI/src/scripthook-vi/build --config Release --target corner_selling`
- Install: copy `K:\GTAVI\src\scripthook-vi\build\shvi\plugins\corner_selling.asi` into `K:\GTAVI\Larp\bin\shvi\plugins\` and into `K:\GTAVI\corner-selling\`.
- Backups of edited sources are in `%TEMP%\cs_bak\`.
- Standing rule: after every build, amend `docs/guide.md` (only what changed) and rebuild the PDF with `python -I docs\make_guide_pdf.py`.
- Leave `K:\GTAVI\Larp\bin\dxgi.dll` (M0ModMenu) alone.

## Build 5b: money_spy (log-only), NOT tested in game
User doesn't want probes that pay or take money; they want a log of what actually moves money. So:
- **Money Probe 2 button removed** (code `MoneyProbe2` left in corner_selling.cpp, unused). Cash Watch stays.
- **New plugin `money_spy.asi`** (source `corner-selling/money_spy/money_spy.cpp`, CMake target `money_spy`, links minhook). Installed in `Larp\bin\shvi\plugins`. Writes `money_spy.log` next to itself.
  - The game code is NOT larp.exe: it's `larp-image-<hash>.dll` (current: `larp-image-b99f876b74d4a77f.dll`, in `Larp\cache\images`). M0's RVAs are relative to that DLL. At larp.exe's base they hit data and mid-function bytes; hooking there would crash.
  - Hooks 9 functions from M0 `rvas.json` (currency balance read, add-by-hash, add-direct, add-direct-slot, add request ctor, submit single, create/submit batch, get_ped_inv_alt). Each hook checks the first 4 bytes match the b99f876b74d4a77f image (checked on disk); otherwise it skips (safe on a new build).
  - Each call logs: caller module+offset (GAME / dxgi.dll = M0 / corner_selling.asi), 8-frame stack, args a0-a7 with known hashes named (CASH, SLOT_WALLET...), 48 bytes behind pointer args, return value. Identical repeat calls are counted, not re-logged.
  - Risk: the detour forwards 8 integer args. A hooked function with more than 8 args or float args would get garbage past that. If the game crashes right after "hooked", delete money_spy.asi.
- **User test:** start game, check money_spy.log says "hooked" for each, add money with M0, buy something in a store, quit, send money_spy.log. The calls with caller dxgi.dll during M0's add show exactly which function and args M0 uses; copy that into `GiveRealCash`.

## Build 5 (2026-12-08, night): compiles clean, installed, NOT tested in game
### Why
User's play log (shvi.log ~19:48): the old Money Probe paid $100 eight ways; every call said "done 1" and all 4 wallet reads stayed 0, HUD never moved. Blind Deposit was on, so clean money ($23) was "paid" into a wallet that never got it. Earnings ($49,883) were safe as drug money.
### Changed
- **Saves edited by hand (game closed):** `corner_selling_save.ini` real_money = 0, `corner_selling_life.ini` blind_deposit=0 (`.bak` copies beside them). `M0ModMenu\trainer\protagonist-swap.ini` jason_wardrobe = off (`.before-wardrobe-fix` copy).
- **Cash Watch** (Settings, corner_selling.cpp `CashSnapshot` / `CashWatchTick`): once a second logs ped-inventory reads (4), GET_PED_MONEY, ped inv id, character inventory 0-2 (id + both cash hashes), mission inventory, mirroring flag. Logs `cash watch CHANGE:` on any change.
- **Money Probe 2** (`MoneyProbe2`): SET_PED_MONEY +100, then `_ADD_INVENTORY_ITEM_TO_PED` with both cash hashes, args (hash, 0, 100) and (100, 0, hash). Logs a full snapshot after each step. Risk: `_ADD_INVENTORY_ITEM_TO_PED` args are guessed (third-party name); a wrong call could crash the game.
- **Jason invisible:** `EnsureSwapIni` (corner_life.inc) now forces jason_wardrobe = off; wardrobe on made the swapped body not draw. Outfits come from M0's look picker; clothes shops don't work on the swapped character.
- **LT menu clash:** while the target menu is up, also disables FRONTEND_LEFT/ACCEPT, GAMEPAD_DPAD_*, CONTEXT, CONTEXT_A/B/X/Y/SECONDARY/LT/RT, SELECT_WEAPON. Our menu reads raw keys/pad, so it still works. Unverified that these names are the ones the game's talk prompt uses.
- **Sneakers:** new "IN THE STORE" section in Flips. Within 30 m of a marked shoe spot you buy any non-drop pair at shelf price (`kSneakers[s].base`). Limited drop still = connect meet out back (unchanged). `StartShoeMeet` now calls PullWallet (old audit MED item 2, fixed).
- **Text size:** Settings > Text Size (%) 100-170, default 130, saved as life key `text_size`. Scales the F9 menu (rows, tags, hints, title, width, fewer visible rows), the help cards and the LT target menu. Not scaled: inventory grid, phone, hotbar, progress bar.

### Next steps
1. **User test, in this order:** a) Jason visible as Dre'Quan? b) aim at a person with LT: our menu works and the game's prompt doesn't fire? c) Text Size feels right at 130? d) mark a shoe store, buy off the shelf; take a drop via the connect.
2. **Money, step 1:** user turns on Cash Watch, adds money with M0's add-money option (twice, different amounts), quits, sends shvi.log. Find the `cash watch CHANGE` read that matches the HUD.
   - If a read moves: make it the wallet read (`CashRead` / `RealCashBalance`), then run Money Probe 2 and keep the step that raises it. Wire that into `GiveRealCash`, turn Real money back on, retest deposit and take.
   - If nothing moves: the native route is dead. Go to M0's engine functions by RVA (M0 `trainer\rvas.json`): read `inv_get_currency_balance` 0xb1ef00, add `inv_add_item_by_hash` 0x2ee71b0 with item 0x7c407083, slot 0x545aa73a, reason 0xbc9403c8. Plugin can call `GetModuleHandleW(nullptr) + RVA` from a script callback. First confirm the exe build matches M0's (larp.exe, series-s, schema v37.0) and disassemble each function for its args.
3. **Menu refresh:** fixed. Tick1s rebuilds the menu when you walk into or out of a marked store.
4. Remaining money audit items from build 2 (drop-off margin, hand-off abort rollback, etc.) still open; see below.
5. After each build: update guide.md + PDF (standing rule).

## Build 4 (2026-12-08, late): compiles clean, installed, NOT tested in game
Installed to `Larp\bin\shvi\plugins` and `corner-selling\`. Guide and PDF amended. No new tester zip made.
Patch scripts used this session are in the session scratchpad; the shell here collapses `\\` so write Python patches to a file.

### Money (the open problem)
- Log evidence: `real cash +$1 -> start 0, done 1` then `wallet 0 -> 0`. Player cash sits in wallet slot 0x545AA73A (M0 `trainer\rvas.json`: cash_wallet_slot; also inv_get_currency_balance RVA 0xb1ef00, which the SDK can't call). `_INVENTORY_GET_INVENTORY_ITEM_COUNT_WITH_ITEMID` likely can't see it.
- Added: configurable GiveRealCash (g_cashHash / g_cashMode / g_cashSlot), CashRead (4 ways), MoneyProbe (8 methods, $100 each, 3 s apart), Cash Method 1-8, Blind Deposit (a $100 visible test when switched on). Saved as life keys cash_method, cash_read, blind_deposit.
- Fixed: a partial wallet take now credits what came out; cash-out needs the full +$1,000.
- **Waiting on the user:** which probe step moved the HUD cash, and the probe lines from shvi.log.
- Known: blind mode trusts "task finished", not "cash landed". Mode 0 with a negative count is unproven for taking cash.

### Wardrobe
- EnsureSwapIni writes `jason_wardrobe = on`. It keeps any trainer pick other than "jason", matches keys case-insensitively, and adds a missing trailing newline. The user's ini was edited to `on` too. Old risk: changing a hat once put Jason back.

### Props
- Fixed models from nativedb `names/models.tsv`:
  - lean: plastic cup 0xED10C468D1A76962, or the pharma bag 0xFD9524DB2F9E8205 for 4+
  - mid size: rucksack 0x57147A01FDD70491
  - big: duffel 0xCC8B2EC5037E818D
  - cash: roll / pile 0xEFFFD54F1D2716A5 / strap 0x96CBFC2474941578
- No promethazine or purple-cup model exists by name. The user saw lean in a house and will capture it with Debug > Capture Nearest Prop As Lean. Captures are saved as `propN=` in corner_extras.ini.
- StepProps now logs made / not made. Bone -1 falls back to 0 (bone 57005 is unverified on VI).
- **Props have never been seen in game.** Ask for the "prop N" lines from shvi.log.

### Car meet (user: cars fell from the sky, floated, crashed into each other)
- Cars spawn only within 120 m (was 400 m, before the ground was loaded). Each car is snapped to its slot, set on the ground, and frozen 1.5 s later. Cars are unfrozen for a race, on release and when the meet breaks up.
- Default layout: two rows of 4 facing each other across the spot (3.6 m apart, rows 12 m apart).
- Custom layout: Add Parking Spot Here / Clear Parking Spots, saved as `slot=` lines in corner_meet.ini. Both refuse during a race and drop any spawn in flight.
- MeetSave writes a temp file, then CommitFile.
- Meet rep (+1 show-off, +3 race win) gates races: $2k at rep 3, $5k at 8, $20k at 15.

### Auditor features (corner_extras.inc, saved in corner_extras.ini)
1. NativeCheck runs at startup and from Debug. It logs every native the mod uses and Helps the user if any are missing.
2. Crash-safe saves for the meet and extras files.
3. Debug / Test page under Settings: game functions, Fill Inventory, Props In Hand, Money Probe, Log Objects Near Me, Capture Nearest Prop As X, Reset Captured Props, inventory to log, Car Meet Forced On, Max Heat, Cool Off.
4. Haggling: HaggleApply runs after SkillCheckApply.
5. Heat card on the HUD. Undercover buyers above 70 heat, in ExtrasAdjustDeal.
6. Demand per turf and product (price 70-120%, recovers +2/min, night bonus for weed and lean). A "Street" hot-tip text every 15 minutes.
7. **Not done:** hand-off animations. The anim natives are unverified.
8. Phone Messages inbox: last 30 texts with "Mark All Read".
9. Crew loyalty: skimming at collection, a snake may talk (+heat), +20 on promotion. Shown on each crew member's page.
10. Meet rep, described above.

### Other
- Item icons are drawn from shapes (DrawItemIcon in corner_inventory.inc). The UI backend has only Rect and Text, and there is no DRAW_SPRITE native, so the game's own icons can't be used without a present_register (D3D12) texture path.
- GunLearn: 0x5595784F is always unarmed. (The discovery report showed the Duke 1922, 0x63701876, being logged as unarmed.)
- The discovery log had cars only, with no REL or PED lines. Check those branches in DiscoverTick. Car-meet candidates seen nearby: chino, buccaneer, slamvan, youga2, dominator9, impaler6, gauntlet5, ruiner, phoenix.

### Verification done
- Two read-only review passes.
- Pass 1 (partial) found: the unread count was cleared on every rebuild, editing spots mid-race lost the bet, an in-flight spawn could land on the wrong slot, and loyalty wasn't saved after a removal. All fixed, plus a delayed freeze and an extras load-before-save guard.
- Pass 2 found: a glued-key bug in the swap ini, money lost on a partial take, the blind-deposit drain, and a loose cash-out check. All fixed.
- Not verified: SafeName and `|` in a sender, conservation of SettleClean/g_cleanLoan, the MeetCarAt pick when two same-model cars are within 6 m, and everything in game.

### Next steps
1. Get the Money Probe result from the user, then lock that method in as the default.
2. Read shvi.log for prop, meet and native-check lines after the user's test.
3. Item 7 (animations) and a D3D12 sprite path for real game icons, if wanted.
4. The older audit items still open are listed under "Still to do" below.

## State right now
Build 2 of 2026-12-08 compiles clean and is installed (`Larp\bin\shvi\plugins` and here). The tester zip is
`K:\GTAVI\CornerSelling_Tester_2026-12-08_b2.zip`, and the post text is in `DISCORD_TESTERS.md`. **Nothing from this or the
previous session has been tested in game.** Backups from before this session are in `%TEMP%\cs_bak2\`.

## Done this session (build 2)
- **What the log showed:** `real_money = 0` in the save, so the wallet bridge never ran. shvi.log has no wallet lines.
- **Real money turns itself on once:** at the top of Tick1s, using `realMoneyAsked` (save key `real_money_asked`) and ToggleRealMoney with its $1 test. With WashOn, only clean money goes to the wallet.
- **Bigger menu:** ApplyTheme sets g_style itemHeight 0.040, itemScale 0.34, tagScale 0.32, hintScale 0.27 and width 0.29 at x 0.68.
- **R1 is now R3:** `kRB` = 0x0080 (XInput right thumb), DualSense byte 8 bit 0x80, and INPUT_FRONTEND_RS for the game fallback. All help text, CONTROLS.md and the guide are updated. The name `kRB` was kept.
- **No jumping in the menu:** BlockGameControls now also disables JUMP, SPRINT, ENTER, RELOAD, COVER, DUCK, CONTEXT, SELECT_WEAPON, LOOK_BEHIND and the MELEE_ATTACK_* controls.
- **Hotbar use:** HotUse in corner_inventory.inc. Press the same number again (g_hotKey 1-5 on the selected slot), or D-pad Down (g_hotKey 200).
  - A product becomes what you sell.
  - Raw 4 (Soda and Candy) heals max/4 and calls LifeSave.
  - Money shows a summary. Other raws show a note.
- **Guns:** GunLearn records every hash seen in your hands while IS_PED_ARMED is true, plus the unarmed hash. GunNext cycles guns, then fists, with **6** or D-pad Up (g_hotKey 300). The list is not saved; it's relearned each session.
  - Unverified: the `IS_PED_ARMED(ped, 6)` flags, the `HAS_PED_GOT_WEAPON` args, and whether D-pad Up opens the phone in VI.
- **Place name tags:** DrawPlaceTags in corner_life.inc projects MapEntries with GET_SCREEN_COORD_FROM_WORLD_COORD.
  - Turf tags show only within 150 m.
  - Toggle: Settings > Place Name Tags (`g_placeTags`, not saved).
  - MapEntries gained entries for Yaz, the meet, and the car meet (MeetMapEntry).
  - The game has no native to put custom text on a blip (only _SET_BLIP_LABEL_KEY with an unknown key).
- **Discovery log:** DiscoverTick (corner_selling.cpp, every 5 s from Tick1s) writes to `plugins\corner_discover.log`. It logs new relationship groups (named with SetName), ped models, car models within 150 m, and the gun in your hands. New sets it can name also show a Help. Toggle: Settings > Discovery Log.
- **All mod pins red:** in BlipStyle, `g_modRed` (ini `blip_mod_red`, default 1) returns blip_style_enemy 0x318C617C for every category, crew and turf included. BlipSave writes BlipStyleRaw, so turning it off restores the picked styles.
  - There is no colour native. Only red, yellow and green styles have been seen on the map.
- **Nightly car meet:** corner_meet.inc, saved to `plugins\corner_meet.ini`.
  - Runs from 21:00 to 02:00. Up to 8 cars in an 11 m ring around the spot, spawned while you're within 400 m and released past 500 m.
  - Cars spawn through the core's vehicle wrapper (kNativeModule, 0xFFFFFF01) with the trainer's 12-cell block, then are found by model within 6 m of their slot. The models are 19 muscle/super keys from trainer_models.inc.
  - Drivers come through QueueSpawn kind 5 (MeetDriverSpawned) and are put in seat -1.
  - Revs and burnouts use TASK_VEHICLE_TEMP_ACTION 31/30. Those are GTA V numbers and unverified.
  - Show-off: 10 s parked in the ring pays $100-400 once a night.
  - Race: bets of $500, $2k or $5k from dirty money. TASK_VEHICLE_DRIVE_TO_COORD to the finish the player sets; first within 15 m wins 2x; 4 min timeout.
  - At 02:00 the drivers wander off and everything is released after 60 s.
  - No colour/mod natives exist (SET_VEHICLE_COLOURS and SET_VEHICLE_MOD are missing).
  - **Risk:** the vehicle spawn is the first use of the wrapper from this mod. Check shvi.log for "car meet car N parked" or "car meet spawn failed".
- **Audit fixes this session:**
  - Hash* and float* outputs now use 8-byte cells (GET_CURRENT_PED_WEAPON, GET_SCREEN_COORD_FROM_WORLD_COORD).
  - Empty meet slots refill.
  - The driver is released when the game removes their car.
  - Soda use saves the life file.
  - The gun list isn't wiped when HAS_PED_GOT_WEAPON says no to everything.

## Known risks in build 2 (not fixed)
- The meet driver (kind 5) uses the shared spawn matcher, which can grab a nearby ambient ped of the same model (old audit item 1.4).
- Holding R3 on foot: look-behind is now blocked while R3 is held (g_life.r3BlockLook, life key r3_block_look, Settings toggle). Crouch/other R3 uses are not blocked.
- A red style on turf radius blips may be refused. It falls back to the category default, then to area.
- MeetBlip keeps its own handle. "Apply to map" (BlipApplyAll) may leave it stale until the meet closes.
- DiscoverTick walks up to 768 peds and vehicles every 5 s. Watch for hitches.

## Still to do
1. **Fix the entity/native audit findings** (all verified by the reviewer; line numbers are approximate):
   1. HIGH: `SET_PED_AS_NO_LONGER_NEEDED` takes a pointer. Every call passes `r.lo`. Use `Ref t=r; A::SET_PED_AS_NO_LONGER_NEEDED(reinterpret_cast<std::uint64_t>(&t));`. Call sites: LetGo (~cpp:1446), StepCrew dead crew (~:1644), StepYaz, the robber in LifeStep.
   2. HIGH: check `shvi::script_owner_tick()==SHVI_OK` before `SET_ENTITY_AS_MISSION_ENTITY` in Spawned (kinds 0 and 4), JoinCrew/StepCrewSpawn and ApplyRank. Otherwise retry next frame.
   3. MED: ApplyRank (Promote) re-runs the full JoinCrew on a mission ped. Set only combat ability, accuracy and health.
   4. MED: spawn matching takes any new ped of the model within 8 m. Take the nearest within 3 m, and skip mission peds, the second player and Boobie.
   5. MED: call SET_ENTITY_INVINCIBLE(false) before releasing Yaz. Release Big Loc when you're more than 300 m away.
   6. MED: add BlipUntrack(h) in DropBlip, MovePlugBlip and RemoveBlipOf before REMOVE_BLIP.
   7. MED: props from cancelled or timed-out async creates leak (DropProp/StepProps). Keep an orphan list and delete them.
   8. LOW: EndMeet should erase kind-3 spawns from g_lr.queue.
   9. LOW: LifeAdjustDeal can queue a shooter with model 0. Check that the entity exists and the model isn't 0 first.
2. **Fix the money audit findings** (verified by the reviewer; line numbers approximate):
   1. HIGH: drop-off pays 60% of street price, which is more than the re-up cost, so buy-and-drop-off makes free money. Cap DropOffValue at about 90% of PlugCost for those units, or lower dropOffPct and enforce it in Clamp.
   2. MED: StartShoeMeet (life ~957) checks earnings without calling PullWallet first. With Real Money on, the meet can never start. Add PullWallet().
   3. MED: when a crew member walks over unpaid upkeep (PayCrew -> RemoveCrew, cpp ~2659), LifeCrewRemoved isn't called, so their posted product is stranded and the next recruit inherits the post. Call LifeCrewRemoved first.
   4. MED: aborting a hand-off after MakeDeal (ReleaseBuyer ~774, unsafe-buyer branch ~2535) keeps the cash and skips the snitch roll and skill-check penalty. Roll it back, or run FinishDeal when g.dealt is set.
   5. LOW: LifeMinute calls LifeSave without SettleClean. Call SettleClean at the top of LifeSave.
   6. LOW: in TakeRealCash, credit `before - after` on a partial take. In PushWallet, use a long long for `before + amt`.
   7. LOW: cash-out should check `after >= before + 1000`.
   8. LOW: add a Spendable() helper (earnings + clean + wallet when the take works) and use it for every Dim/ok check.
   9. LOW: cap the debt from late fees so it can't overflow.
3. **Collect the two remaining audit reports** (input/threads, UI/drawing). They were still running when the usage limit hit. If their results are lost, run those two reviews again.
3. **Re-verify all the fixes with an agent**, then build and install.
4. **Cross-check the mod against the new larp build** (user's request).
   - Diff the new build's natives and APIs against what the mod uses: shvi.h, natives_full.hpp, and the nativedb in `src/scripthook-vi/nativedb`.
   - Check the APIs used: script_owner_tick, script_function_call and kCreatePedWrapper, VI_GIVE_ITEM_TO_PED_ASYNC/currency, world_get_all, and BLIP_ADD_*.
   - Check the RVAs/hashes in the mod: kGasModels, kModelLoc/Connect/Hood, and the blip style hashes.
   - Find out where the new larp build is. Ask the user if it isn't obvious.
5. ~~Amend the PDF guide~~ Done: map icon size, pulse, red pins, .bak saves and all build 2 features are in the guide.
6. **Waiting on the user:**
   - Yaz spot coordinates (and other locations) to make defaults.
   - A better ped model for Yaz.
   - Custom sneaker crafting is the proposed next feature.
   - Whether to loosen Boobie's debt timer.
