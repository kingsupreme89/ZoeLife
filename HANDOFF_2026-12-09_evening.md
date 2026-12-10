# ZoeLife handoff: 2026-12-09 (evening)

The mod is **ZoeLife**. File names still say `corner_*`. Build with
`powershell -ExecutionPolicy Bypass -File K:\GTAVI\corner-selling\build-and-install.ps1`, which installs `zoelife.asi` into `K:\GTAVI\Larp\bin\shvi\plugins`. After every build, update `docs/guide.md` and run `python docs/make_guide_pdf.py`. Don't move DLLs in `Larp\bin` without the user's OK.

## Install state
- **M0 trainer:** restored as `Larp\bin\dxgi.dll`. The OptiScaler `dxgi.dll` it replaced is in `Larp\bin-backup-2026-12-09-optiscaler-dxgi\`. `winmm.dll` (OptiScaler) is untouched.
- **M0 handles Tal KB's look.** The mod's own look hook stays off when M0 is found (`M0 found (dxgi.dll)` in the log).
- **Test save is maxed:** level 101, $5M drug money, $1M clean, 1000 of each product, every property with every upgrade, all skills. The original save is in `plugins\zoelife\test-backup-2026-12-09\`.

## What works (from the logs)
- **Real money: adding.** The direct wallet path confirms each add, and the wallet went from $1.5M to $1.515M. Each payment shows "+$X to your wallet".
- **Real money: taking out does not work.** Every `real cash -$1` failed with "NOT taken". M0 can take money from the carried Cash item (at 19:31, +$100M then -$100K). **Next:** reverse how M0 subtracts.
- **Crew:** spawning works. Recruiting has no wait and no cap below 8.

## Built today (all installed, mostly untested in game)
- **Crew stays out.** Past 120 m from you they go back to where they first showed up and guard it; within 60 m they rejoin your group. No teleport. Drawing a gun gives empty-handed crew your weapon type.
- **Map:** Deal Focus shows Boobie, Yaz and an accepted drop-off as the cash icon with the black-and-pink style (`0x7D199FA6`). Trap houses, meets and runs use `blip_safehouse` (a guess). More sprite guesses for Dunk, pills, leaf and house are in the Map Icons list.
- **Phone:** accepting a text deal closes the phone.
- **Drop-off:** the nearest local (not crew, not a mission ped) walks up, then you both face each other. It waits up to 15 s.
- **Gas stations:** a hint says baggies are at the counter. Stations whose clerk you've walked up to are saved, with 35/45 m hysteresis.
- **Studio:** Jack of Hearts booth mic at -684.52, 1199.86, 6.64 (scouted, interior 00044F01). Press G / D-pad Right to record: +2-4 rep and $250-750+ to the wallet, once every 8 minutes. No animation yet.
- **M0 options (F9 > Settings):** Tal KB look 1-4 and Jason's Wardrobe. They read M0's current values, rewrite only the changed key with an atomic temp-file swap, and apply on the next game start.
- **Debug / Test:**
  - Log Scripts Here: lists running script hashes plus your location.
  - Test Hand Position: logs candidate right-hand bones relative to you.
  - `hand_bone=` in zoelife.ini overrides the bone (default 57005).
- **Hand-off book bag:** the rucksack replaces the duffel.
- **New Life:** backup path fixed (`zoelife\\newlife-backup`).

## Audit (2026-12-09 evening)
- **Fixed:**
  - Real Money auto-enable retried every second and spent $1 each time. Now once per session.
  - The M0 options overwrote the other key and showed the wrong state.
  - M0 file writes were not atomic, the path search was fragile, and a missing key was never added.
  - The drop-off client ped was left as a mission entity; the mod no longer locks it.
  - NearestLocal could pick a ped another system owns; it now skips mission entities.
  - Crew guard-spot data didn't shift when a member died; crew were teleported out of cars.
  - The gas station hint repeated at the 35 m edge, and learned stations weren't saved straight away.
  - The script-list loop now stops on ids of 0 or less.
- **Not fixed:**
  - New Life leaves half a backup if a move fails partway, and two New Lifes in the same second share a backup folder.
  - Learned gas spots have no cap.
  - The auditor did not cover blips, the crew gun give, RecruitNearby, ProductProp, BoobieReup or the delivery fee.

## Research (see `research\`)
- `studio_rap_script.md`: the studio is a San4San compound (`compoundsan4sanrecordingstudio` = 0xAE66D898). The user says it's just a room in the Jack of Hearts, so the mod runs its own session there.
- `handoff_animations.md`:
  - **Animations:** no TASK_PLAY_ANIM in this build. `PLAY_ENTITY_SCRIPTED_ANIM` (0xB818030E885E113A, game image +0x44C15B0) probably replaces it; the layout of its argument struct is unknown, so disassemble it next. The best clip from M0's data is Elaborate Handshake: dict 0xa37992fa, clip 0x2a83707a.
  - **Hand bone:** 57005 probably fails, which is why props float. Use Test Hand Position.

## Next steps
1. User presses Test Hand Position in game. Pick the bone that sits at the hand, set it as the default, and turn `g_handoffProps` on.
2. Decode the args of `PLAY_ENTITY_SCRIPTED_ANIM` and play the handshake on both peds during hand-offs (corner, walk-ups, Boobie, drop-off, studio).
3. Reverse how M0 subtracts cash so re-ups and houses can come out of the real wallet.
4. Confirm the pills icon name (Dunk's missions) with the Map Icons preview.
5. GitHub: README for Build 11 pushed to kingsupreme89/ZoeLife. `release\ZoeLife-Build11.zip` and `-source.zip` still need uploading as a Release (no gh CLI here). Source history is in a local git repo in corner-selling. Discord needs a webhook, or the user pastes `CHANGELOG_DISCORD.md`.
