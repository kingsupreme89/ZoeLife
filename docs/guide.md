Last updated: 2026-12-09 (build 11: real wallet cash, New Life without restart, texting Boobie and the connect, delivery fees, Deal Focus map)

# ZoeLife: ZoeLife Player Guide

A street-life roleplay mod for GTA VI on PC. Start broke, get fronted by a plug, work corners, and build it into a crew, a block and a house.

## What's new in this build

### Tal KB and clothes (2026-12-10)
- **Tal KB now comes from the Protagonist Swap Mod** (alpha 2.1, by Sweet-Victory, GPL-3; get it from its own Releases page). Put `protagonist-swap.dll` (from its `for-Darner` folder) in `Larp\mods`. Larp loads it by itself; do **not** use its `winmm.dll` build, which would replace RTXMFG's.
- **F1** turns Tal KB on or off. The swap mod's own menu is **F5**, the same key as Kerosene's.
- **Clothes:** `jason_wardrobe = on` in `Larp\mods\protagonist-swap.ini` (already set). The in-game wardrobe and shops then dress Tal KB on his own body.
  - The first time: **save the game, then load that save once.**
  - To keep an outfit, save it as an outfit at the wardrobe, then save the game.
  - To pick one of Tal KB's own outfits instead, use F5 > Outfit (this turns Wardrobe off).
- ZoeLife's own Tal KB look code, which froze the game, stays off while the swap mod is loaded.

### Build 11 notes
- **Real wallet cash.** Sales now pay your real in-game wallet, using the game's own add-cash call (the same one M0 used). Real Money turns itself on once when the mod can read your wallet (it tests with $1 first). With Dirty Money on, only clean money goes in, so have Yaz wash it. It only runs on the current game version; after a game update it switches itself off and your money stays as drug money. shvi.log shows a "direct cash" line for every payment.
- **Start New Life, no restart.** F9 > Start New Life (press twice) now starts you over right away. Your old save is backed up in plugins\zoelife
ewlife-backup, and the Getting Started guide comes back on.
- **Delivery fee.** Clients more than a mile away pay a delivery fee on top: $25, plus $10 for every extra half mile (up to $150). The order text shows it, for example "+$35 delivery (1.8 mi)".
- **Text Boobie.** Open his thread in Messages and ask for a re-up (pick the product and amount; his price shows), ask "Where you at?" for the GPS, or check what you owe. He holds the re-up for 20 minutes; pull up to his spot and it goes through like buying in person.
- **Text the sneaker connect.** A new "Sneaker Connect" contact: ask what he's got, set up a meet (GPS included), or cancel.
- **Real conversations.** Clients, Yaz, Big Loc and your crew answer differently depending on your debt, heat, the time of night and your orders. A client with an open order gets "On my way", "How far is that?" or "Can't do it"; after you accept, "Pulling up", "Where exactly?", "Running late" or "Something came up". In Chirp, replying to someone starts a short back-and-forth (up to 3 replies). Fans can turn into clients; haters and rivals build beef.
- **Phone closes on the pause map.** Opening the pause menu or map closes the phone, so you no longer control the phone with the map up.
- **Deal Focus (map).** The map shows only Boobie and Yaz (big cash icons) and every trap house, owned or for sale (big house icons), until you take a deal. Once you accept a drop-off, its pin appears, along with runs, meets and the GPS pin. Turn it off in F9 > Settings > Map Icons > **Deal Focus** to see every pin. The house icon's name is a guess: if it shows plain, pick another in Map Icons > Trap houses.
- **No more teal.** The one-colour "Mod Pin Color" is off by default now.
- **Tal KB's look on Jason.** You always stay Jason underneath, so your save, wardrobe, story and stats are all Jason's. With the M0 trainer installed, M0 puts Tal KB's look on (as before) and the mod stays out of its way. It also finds M0 under a different loader name, such as version.dll. Without M0, the mod tries to do the same itself; that part is still being tested.
- **Crew stays out.** Recruits and the crew you call no longer vanish when you drive off. Past 120 m they go back to where they showed up and hold that spot; come back within 60 m and they roll with you again. No waiting to recruit, and you can fill all 8 spots.
- **Crew pull guns with you.** When you draw, anyone empty-handed gets the kind of gun you're holding, and everyone draws. Holster and they put theirs away.
- **Wallet notification.** Every payment into your real wallet shows "+$X to your wallet". The $1 test now waits for the game to confirm it, and tries again next session if it didn't work.
- **Map: less clutter.** Deal Focus shows only Boobie and Yaz (cash icon, black-and-pink pin), the trap houses, and the deal you took. Meets, runs and drop-offs use the house icon, not cash.
- **Tal KB look and Jason's Wardrobe (M0).** F9 > Settings has Tal KB look (1-4) and Jason's Wardrobe. They write M0's settings and take effect next game start.
- **Accepting a text deal closes the phone.** The drop-off shows as a big black-and-pink cash pin.
- **Baggies at the counter.** At any gas station, walk up to the clerk at the counter and press G (D-pad Right): 100 for $25. A tip shows when you arrive, and every station whose clerk you've met is remembered.
- **Log Scripts Here** (F9 > Settings > Debug / Test): logs every running game script and your spot, for finding the studio script.
- **Studio.** In the Jack of Hearts club booth, stand at the mic and press G (D-pad Right) to record a track: a few rep and some stream money into your wallet. One track every 8 minutes.
- **Drop-off clients come out.** At a drop-off, someone nearby walks up to you and you face each other before the hand-off.
- **Test Hand Position** (Debug / Test): logs where the right hand is, so hand-off props can stay in hands. The bone can be set with hand_bone= in zoelife.ini.
- **Sale money goes to your wallet.** Dirty Money is now off by default, so street cash goes straight into your real wallet (all but $200 kept for re-ups; change it in F9 > Money). Turn Dirty Money on to make Yaz wash it first.
- **Map open = mod paused.** While the pause menu or map is up, the D-pad and keys do nothing in the mod, and the F9 menu closes.
- **Texts are banners.** New texts show as a pop-up at the top right for 5 seconds instead of the phone sliding up.
- **Cook at home.** Kitchen batches only start at your safe house. Set it once: stand inside and pick F9 > Player > Set Home Here.
- **GPS pin is back.** Setting the GPS (or accepting a deal) puts a pin on the map again, even with Deal Focus on.
- **Chirp street beef.** Rival posts show who and what set they belong to, like "[San4San, North Vice]". When a beef runs hot and you walk into their hood, their set's people pull up on you.
- **Bosses on Chirp.** Boobie, Yaz and Big Loc @ you with work: a re-up when you're dry, a wash when your pocket's heavy, a run from Big Loc.
- **Customers from posts.** A fan who hypes you up on Chirp may text you an order a minute later.
- **Book bag.** Big hand-offs use the book bag (rucksack) instead of the duffel.
- Not yet tested in game.

### Build 10 notes
- **New app: Chirp.** A free, built-in social feed on the phone's home screen (blue icon with an @). It's where the city talks about you: fans hype you, haters taunt you, and rival crews start beef. Answer mentions, check people's profiles, and settle beefs. See "Chirp" under The apps.
- **No more floating weed bag after a sale.** The bag and cash props during a hand-off are now **off by default**. They used to float in the air and drop as a pickup you had to carry. You still get paid exactly the same (dirty cash or TrapPay). To turn them back on: F9 > Settings > **Hand-off Props**, or set handoff_props = 1 in zoelife.ini.
- **Tal KB body fix.** The mod used to mistake the frame-generation tool (OptiScaler, which also installs as dxgi.dll) for the M0 trainer. So it never swapped you to Tal KB, and you got the clothes without the body. Now it only counts M0 as installed if the file really is M0, so with M0 removed the mod keeps you Tal KB itself (F8 toggles). Not yet tested in game.
- **Texts are easier to read.** Bigger message bubbles and text in the phone's Messages app. The small text pop-up from D-pad Left now grows with your Text Size setting. Phone banners show the message on two lines instead of one cut-off line.
- **Control hints in CAPITALS.** All the button hints at the bottom of screens are now in capitals: the phone hint bar, the phone quick wheel, the LT target menu, the hotbar, the lock screen ("A / ENTER TO UNLOCK") and the call screen ("B END").
- **Graphics fixes.** The coloured header in TrapPay and Clout now follows the phone's rounded corners (no square corners poking out). The TrapPay chart and its 7-day label were moved so nothing overlaps.

### Build 9 notes
- **Start New Life.** F9 main page (and F9 > Settings) > **Start New Life**, press it twice. Restart the game: money, stash, rep and progress start fresh and the Getting Started guide runs from step 1. Your settings and turf stay. The old save is kept in `plugins\zoelife\newlife-backup`.
- **Current objective pin stands out.** The GPS pin now uses the game's mission style (its own colour and name), so it no longer looks like the other mod pins (which the map lists as "Friend"). Change it in F9 > Map & GPS > Map Icons.
- **Fixes:** floating place names no longer stack on top of each other; the phone's app screens keep rounded corners; the grey band over the top of apps is gone; TrapPay's "7 days" line no longer overlaps the buttons; the ZoeLife wallpaper logo sits below the app icons.
- **Hint Text Size.** New setting in F9 > Settings > **Hint Text Size (%)**, separate from Text Size and the phone size. It scales the key instructions at the bottom of the screen and the phone's A/B hints (default 130%). Those lines are now bold, brighter, and the hotbar keys sit on a dark strip.
- **Notifications easier to read.** Lock-screen notifications and the drop-down banner use dark cards with white text, readable on any wallpaper.
- **Clout explained.** The Clout app opens with two pinned posts: it's your street rep online (sales, drop-offs and blocks post by themselves) and followers pay +1% on orders per 1K, up to +15%. Below your posts the city posts too: locals talking about blocks, plugs, sneakers and cops, changing every day.
- The M0 trainer is no longer used. The mod keeps you as Tal KB itself (F8 toggles).
- **Getting Started guide.** 6 steps with a card at the top left (step, keys, distance) and auto GPS. Works with any character. On or off in F9 > Settings. F9 > Street > Getting Started has Set GPS and Skip guide. See "Getting started" below.
- **Baggies at any known gas station.** Stand at one and press G / D-pad Right. A hint shows when you're there. Known stations: the built-in list, your F3 scouts tagged Gas station, ones you mark, or any station with a clerk nearby. Aiming LT at the clerk still works.
- **New F9 main page.** It's now categories: Street, Plugs & Supply, Money, Gang & Crew, Real Estate, Flips & Side Hustles, Map & GPS, Player, Settings. See "The F9 menu at a glance".
- **Phone fits any screen.** It fits any screen shape and size. Long text shrinks or trims. PlugBook orders and Stash scroll.
- **Smaller F9 logo.**
- **Scrolling fix.** Scrolling no longer skips rows.
- **One-click installer.** Unzip the download anywhere, close the game, and double-click "Install ZoeLife.bat". It finds your Larp folder (or asks you to pick it), backs up what it replaces, installs the ScriptHook loader and the mod, and keeps your settings and saves. See "How do I install or update?" in the FAQ.
- **Loader fix.** Earlier zips didn't include the ScriptHook loader. That's why the mod didn't load for some people. The installer now puts it in.
- **"ZoeLife loaded" notice.** After the game loads you see "ZoeLife loaded. Press F9 for the menu, F5 for the phone." If the logo file is missing, it tells you to reinstall.
- **Scout is on F3** (moved from F7). F7 now does nothing in the mod.
- **10-level audit.** A 10-level-deep audit fixed 3 bugs before release: scouted spot names with commas broke the saved file; a rare out-of-range pick in the Scout app; block soldiers could stop showing up after loading a save.
- **M0 is optional**, **block crew and collections**, and **Trap Phone 2.0** are all in this build (details below).
- **ZoeLife logo.** The F9 menu shows the ZoeLife graffiti logo at the top; it slides and fades in when you open the menu, with a soft red glow. The Trap Phone home screen wallpaper is now the logo, scaled to fit. The logo file is Larp\bin\shvi\plugins\zoelife\zoelife_logo.png; if it's missing, the menu and phone look as before.

- **M0 is now optional.** Without M0, the mod makes you Tal KB and keeps you Tal KB. If a death, load or mission turns you back into Jason, it switches you back within a few seconds once you're on foot and no cutscene is playing (it waits longer after failed tries). F8 to Jason means you stay Jason until you press F8 again. With M0's Protagonist Swap installed, M0 handles the look as before and the mod leaves it alone. Set keep_tal=off in zoelife.ini to turn the auto-keep off. shvi.log shows "corner: no M0; the mod keeps you Tal KB itself" or "M0 protagonist swap found".
- **The Trap Phone.** A full iPhone-style phone drawn by the mod. It's the hub for everything the base game doesn't have: Messages, Contacts, PlugBook, TrapPay, Maps, Settings and the Trap Store. Open it with **D-pad Left** (Show Hotbar off) or **F5**. See "The Trap Phone" below. It needs the updated shvi_core.dll.
- **Phone looks better.** Text is about 40% bigger (iPhone size) and uses the Inter font, which now ships with the mod. App icons and message avatars are properly rounded, no wallpaper shows in the screen corners behind apps, and the phone keeps its shape on any screen (16:10, ultrawide, windowed). See "Phone font" under The Trap Phone.
- **Phone upgrades.** Banners for texts, orders and TrapPay payments (a small one top-right with the phone away). Smoother motion. Signal bars and a "Cops nearby" lock screen show heat. TrapPay has a 7-day chart. **Haggle** with clients in their thread. **Burn Phone** in Settings. A free built-in **Clout** app. **Crew runners** do drop-offs for you (Y in PlugBook > Orders; turn down is now X / Delete). A **quick wheel** (hold Q, or hold D-pad Left). Maps has a **map view**, and drop-offs and scouted spots get **real game-map pins**. See "The Trap Phone".
- **Your blocks have their own people.** Within about 200 m of a block you hold, 3 of your people show up (plus one per crew member posted there, up to 6) and walk the block in your colors. They fight for it. Each held block also brings in $20-45 a minute in collections. See "Crew and gang".
- **No jump when closing the phone.** Pressing B to close it no longer makes you jump.
- **Clients and drop-offs.** Every corner buyer is saved to PlugBook. Every few minutes clients text you for drop-offs, corner open or not. They pay about 35% more than the corner, with less heat.
- **TrapPay.** Some buyers pay by app instead of cash. That money can't be robbed, but it's still dirty.
- **Bodyguards.** Your crew sticks with you: they join your set, pull their guns when you do, ride in your car, and take another car if yours is full. New **Send Home** on a crew member's page.
- **Home.** F9 > Player > **Set Home Here** (stand inside the apartment Boobie gave you). Turn on **Spawn at Home** to wake up there each time the game loads.
- **F3 = Scout.** Press **F3** anywhere, phone open or not. It catches exactly where you stand and the phone opens on "What is this?". Pick a category with the D-pad/arrows, **A**/Enter saves, **B** cancels. Close the F9 menu or inventory first. See "Scout" under The apps.
- **Money Spy crash fixed.** One of its hooks crashed the game, so that hook is gone. It still logs to money_spy.log.
- **Money Spy entry probes.** 8 new probes watch the duffel and inventory functions: duffel slot lookup, remove item, remove by category, add equipped item, equip to slot, item request builder, can-carry check and add weapon. They only write down each call's arguments on the way in, then let the game run its own function untouched, so they can't break it the way the old item-request hook did. Each probe only turns on if its address is a real function start. money_spy.log says "probe ... on" or "skipped (safe)" for each. The old log is kept as money_spy_0209.log; each new run writes a fresh money_spy.log.
- **Testing the duffel and dirty money.** Start the game and pick up a weed bag so it goes into the duffel. Note the time and your dirty money. Wait about 10 seconds, then note them again and whether the weed stayed. Quit and send money_spy.log, corner_discover.log and shvi.log with those times. If the game crashes, send the crash report: it names the hook, and only that one gets removed.
- **Sneaker connect prompt.** At the connect, press **G** or **D-pad Right** to buy. Nothing is bought until you press it.
- **More logs for testing.** shvi.log lines start with "phone:", "crew:", "corner: home" and "perf:" (frame stalls over 120 ms, to compare with audio crackle). It also logs gang attention and shoe meet distances. corner_discover.log logs item changes, and money_spy.log keeps logging money.
- **7 bug fixes:** double charge in the Trap Store, replies going to the wrong thread, calls connecting after you closed the phone, blasts wiping the inbox, bad save values, sneakers bought without pressing, and a stale crew page.

### Earlier builds

- **Sell anywhere (on by default).** You can open a corner anywhere now. Off your own block (a hood you hold 50%+, or one your joined set runs), every sale raises the local gang's attention there. It cools 2 points a minute.
  - At 25: a warning text from "Unknown".
  - At 50: up to 2 of that gang's members nearby turn on you.
  - At 80: they may send 2 shooters.
  - Your joined set never minds. To go back to turf only, set sell_anywhere=0 in zoelife.ini.
- **Real hand-off.** During a sale you hand the product bag to the buyer, and the buyer hands you a cash prop.
- **Change clothes in the game.** The mod no longer turns off Larp's wardrobe when you swap to Tal KB. Change clothes with the in-game wardrobe (or M0: F4 if needed).
- **Item log.** Once a second the mod writes changes to the game's own items (weed, bricks, lean, duffel, cash and so on) to corner_discover.log. Changes during a deal are tagged "[during a sale]".
- **Money Spy now loads.** The add-on was skipped before. Now it runs and writes money_spy.log.
- **Trap phone on D-pad Left.** With Show Hotbar off, not aiming, not holding R3 and no menu open, D-pad Left pulls out the trap phone. (From build 8 this opens the full Trap Phone.) The inventory moved to R3 + Circle/B (or I / F2).
- **Tal KB replaces Dre'Quan.** F8 (or hold R3 + Y) now plays as Tal KB. The auto-setup writes jason = tal_kb into M0's protagonist-swap.ini, and an old "drequan" pick is upgraded to tal_kb. In M0's trainer it's F4 > Protagonist Swap > Jason = Tal KB.
- **Hotbar hidden by default.** Turn it back on in F9 > Settings > **Show Hotbar** (saved). With it off, the controller D-pad does: Up = next gun, Right = next product you're holding, Down = eat Soda and Candy, Left = Trap Phone.
- **Joining a set holds.** While you're with a set, the mod keeps it friendly to you every second and calms any member within 60 m who was already fighting you. Block respect around your properties is re-applied every 10 seconds.

- **Money stays in the mod for now.** The mod can't pay into the game's wallet yet, so **Real Money** and **Blind Deposit** are now OFF by default. Everything you earn stays as drug money in the mod. Check it with the Drug Money hotbar slot.
  - **Cash Watch** (F9 > Settings): writes your cash to shvi.log once a second. Turn it on, add money with another tool (like M0's add money), then send shvi.log.
  - **Money Spy** (a separate add-on, money_spy.asi, now loads properly): it never pays or takes money. It just writes down every time the game's money code runs and who asked for it, in money_spy.log. Add money with M0 or buy something in a store, then send that log.
- **Invisible Jason fixed.** (Build 5.) From build 7 the mod no longer forces Larp's wardrobe off with the Tal KB swap. Change clothes with the in-game wardrobe (M0: F4 if needed).
- **LT sell menu no longer clashes.** While the LT menu is open, the game's own talk-to-person prompts and D-pad buttons are blocked.
- **Buy sneakers in the store.** F9 > Flips & Side Hustles > Flips: Sneakers and Merch has a new **In the store** section. Walk into a shoe store you marked (Mark This Spot: Shoe Store) and buy regular pairs at shelf price. Limited drops are never on the shelf; you still meet the connect out back for those. The resale app works the same.
- **Bigger text.** F9 > Settings > **Text Size (%)** goes from 100 to 170 (130 to start). It makes the menu, help cards and LT sell menu bigger. This guide's print is bigger too.

- **Real item pictures.** Inventory and hotbar tiles now show little drawings instead of letters: a zip baggie of green bud, blue shards or white powder, the purple double cup with a straw, a stack of bills, a syrup bottle, a leaf, a soda can and a taped box. The game's own icon images can't be drawn by mods on this build, so these are drawn from shapes.
- **More real props in deals.** Small sales hand the baggie to the buyer (or the cup, or a bagged pill pack for 4+ lean). An ounce and up goes in a rucksack, and really big deals in a duffel. Cash is a roll under $250, a pile up to $600, then a strapped bundle.
- **Capture a prop from the world.** Found the lean in a house? Stand right next to it, then F9 > Settings > Debug / Test > **Capture Nearest Prop As Lean**. The mod holds it in your hand to test it, and small lean deals use it from then on. It works for any product. **Log Objects Near Me** writes every object within 4 m to shvi.log, and **Reset Captured Props** goes back to the defaults.
- **Blind Deposit safety.** (Off by default from build 5.) Turning Blind Deposit on now pays a visible $100 test. If your HUD cash didn't go up $100, turn it off again, or your clean money will vanish.

- **Car meet parking fixed.** Cars used to spawn up to 400 m away, before the ground had loaded, so they fell out of the sky or floated. Now:
  - Cars only appear once you're within 120 m of the spot.
  - Each car is placed exactly on its parking spot, set on its wheels and then frozen, so the cars can't slide or crash into each other. A car is unfrozen when it races or leaves.
  - By default they park in two neat rows of 4, facing each other across the spot. When you make the meet, face down the length of the lot.
  - **Your own layout (like a garage):** F9 > Flips & Side Hustles > Car Meet > **Add Parking Spot Here**. Park your car where a meet car should sit, nose the way it should face, and press it. Repeat for up to 8 spots. **Clear Parking Spots** goes back to the rows.
- **Meet rep.** Showing off your car gives +1 rep a night and winning a race gives +3. $2,000 races open at rep 3, $5,000 at rep 8, and a new $20,000 race at rep 15.
- **Heat card.** While you're working a corner, or whenever your heat is 25% or more, a HEAT card shows above the phone. Over 50%, cops notice hand-offs. Over 70%, **undercover buyers** show up: selling to one brings the cops and adds more heat.
- **Demand moves.** Each turf wants each product more or less. Selling the same thing in the same place lowers the price (down to 70%). Demand comes back by itself, and a starving block pays up to 120%. At night, weed and lean pay 10% more. Every 15 minutes a **Street** text tells you where demand is highest.
- **Haggling.** After a perfect hand-off, the buyer sometimes pays 10% more without haggling. Miss the timing and they sometimes talk you down 10%.
- **Crew loyalty.** Every crew member has a loyalty score (F9 > Gang & Crew > their name): SNAKE, SHAKY, SOLID or RIDE OR DIE. It grows slowly over time, and a promotion adds 20. Posted workers with low loyalty skim from what you collect, and a snake might talk (more heat).
- **Phone Messages.** F9 > Player > **Phone Messages** keeps your last 30 texts, newest first, with the time. A badge shows how many are new.
- **Debug / Test page** (F9 > Settings > Debug / Test): Check Game Functions, Fill Inventory, Props In Hand, Money Probe, Write Inventory To Log, Car Meet Forced On, Max Heat and Cool Off. Fill Inventory and Props In Hand moved here.
- **Game function check.** At startup the mod checks every game function it uses. It writes the result to shvi.log and tells you if any are missing.

- **Money Probe (Settings).** The game keeps your cash in a special wallet slot, so the mod couldn't see it and its deposits didn't show up. Settings > Money Probe pays $100 eight different ways, 3 seconds apart. Watch the cash on your HUD.
  - If the mod sees your wallet go up, it locks that way in. Then turn Real money on.
  - If not, note which step number made your HUD cash go up. Set **Cash Method** to that number and turn on **Blind Deposit**. Clean money then goes into your wallet without the mod checking the balance.
- **Your swapped character is left alone.** The mod no longer changes the character you picked in Larp's trainer. (From build 7 it doesn't touch the wardrobe either; see above.)
- **Props fixed.** The lean cup, cash stack and backpack used model names that don't exist in the game. Deals now use the plastic cup, a strapped cash bundle and a duffel bag. Settings > Debug / Test > **Props In Hand** puts each prop in your hand for a moment, and shvi.log says which ones spawned.
- **Fill Inventory (Settings > Debug / Test).** Adds 100 of every product, 50 of every crafting raw, $50,000 of drug money, and the game's own drug and bag items (weed, joints, coke, Purple Drank, pills, a duffel and more).
- **New phone look.** The phone looks like an iPhone 17, with a titanium frame, side buttons, a Dynamic Island and iMessage-style bubbles.
- **Gun fix.** A pistol is no longer mistaken for bare hands.

- **Yaz washes your money.** Laundering moved off your properties to a person, Yaz. Properties no longer wash money.
  - F9 > Money > Yaz (Wash Money) has: Where, Set GPS to Yaz, Wash $5,000, Wash All Dirty Cash, With Yaz Now, Clean Money and Meet Yaz Here.
  - You have to stand with Yaz to hand him cash. He washes $3,000 a minute and takes 20%, or 15% if you own the Mansion. He texts your phone when it's done.
  - There's no Yaz until someone picks his spot. Stand there, facing where he should stand, and choose F9 > Money > Yaz > Meet Yaz Here. The coordinates show on screen and go in shvi.log.
  - He has his own map icon. Change it in Map Icons under "Yaz (washes money)".
  - Money left in a property wash from the last build moves over to Yaz.
  - The Yaz page only shows when F9 > Money > Stash > Dirty Money (Laundering) is on.
- **Simpler intro.** About 5 seconds after you load in, Boobie texts you to come to Jack of Hearts. Pick up the pound there and get $50 on the tab for bags. He tells you any gas station clerk sells baggies. After that you're on your own: no reminder texts and no GPS to a gas station.
- **Hot tips.** A HOT TIP pops up every 10 to 15 minutes about something you can do. They come in random order, and none repeats until you've seen them all. They wait while a menu, the inventory or a deal is open, and don't start until you've picked up from Boobie. Turn them off in F9 > Settings > Hot Tips.
- **Dirty money** (from the last build). Cash from selling is **dirty cash**. On by default for new saves; turn it on or off in F9 > Money > Stash > Dirty Money (Laundering).
  - If you get busted or die, you lose half the dirty cash you carry (only when "Lose What You Carry If Busted" is on). Clean money is never lost that way.
  - When you spend, the mod uses dirty cash first, then clean money. Merch sales come in as clean money.
  - With Real Money on, only clean money goes into your real wallet, and cashing out only uses clean money.
  - Older saves that had Real Money on start with laundering off. Turn it on in F9 > Money > Stash.
  - Turning laundering off puts all your clean money, and anything still with Yaz, back into one pile.
  - The main menu shows Dirty Cash and Clean Money.
- **Buying baggies.** Aim at a gas station clerk (LT) and choose **Buy 100 Baggies** ($25) or **Buy Soda and Candy** from the target menu.
- **Phone texts.** Messages from Boobie, Big Loc, your crew and the kitchen now show on a phone that slides up at the bottom right. It has the real clock, a chat bubble for each text and a little buzz. Other notices are rounded cards that slide in and glide into place.
- **Hand-off skill check.** During a corner deal a "Making the hand-off" progress bar shows, and a needle sweeps across a bar.
  - Press **D-pad Right** or **G** while the needle is in the green: +12% pay, and the buyer is less likely to snitch.
  - Hit the bright centre for a PERFECT hand-off: +25% pay and even less snitching.
  - Missing costs you 10%. Not pressing changes nothing.
  - The Silver Tongue skill makes the green wider.
  - Turn it on or off in F9 > Settings > Hand-off Skill Check, or put skill_check=0 in zoelife.ini.
- **Real sneaker names at the sneaker meet:** Nike Air Force 1 Low 'Triple White', Nike Dunk Low 'Panda', Nike Air Max 95 'Neon', Reebok Club C 85 'Chalk', Air Jordan 4 'Cool Grey', Yeezy Slide 'Glow Green', Timberland 6-Inch 'Wheat' and Air Jordan 11 'Concord'. Shoe store spots you mark from now on are named "Foot Locker by" plus the turf name.

## What the mod is

ZoeLife turns GTA VI into a street hustle. You buy product, bag it, sell it hand to hand on street corners, and grow from there. The mod keeps its own money, called **drug money**. The real cash option is off for now because the mod can't pay the game wallet yet.

### The loop

1. **Get product from Boobie.** Boobie is your plug. He waits at Jack of Hearts. On your first day he fronts you a pound of weed on credit. You owe him $2,500 within 200 minutes of play.
2. **Get baggies from a gas station.** Every sale except lean goes out in a baggie. Buy 100 for $25 at any gas station.
3. **Sell on corners.** Open your corner anywhere. People walk up and buy. Some say no. Some snitch and you get a wanted star. Off your own block, the local gang starts to notice (see Things that can go wrong).
4. **Take over turf.** Every sale on a hood block builds your control there. Past 50% the block is yours: buyers pay 10% more and fewer people snitch.
5. **Level up.** Every 15 units you sell is a level. Lean unlocks at level 10, meth at 20, coke at 30. Each level also gives you a skill point.
6. **Crew and gang.** Join a street set you find on the block, or start your own gang once you own a property. Recruit crew, dress them in your colours, post them on blocks to sell for you, and call backup when it gets hot.
7. **Properties and stashes.** Buy a trap house or stash house. It makes money every minute, holds product safely, and has a kitchen. Upgrade security, storage, crew and lab.
8. **Crafting and the kitchen.** Bag your own weed from loose pounds, mix lean, cut coke or cook meth at a property you own. Batches have a quality score, and buyers pay by quality.
9. **Big Loc.** At level 8 (or when Boobie runs dry) Boobie texts you about his people. Big Loc is a second plug. Run his test pack for free and he will sell to you, then give you credit later.
10. **Sneaker meets and merch.** Limited sneaker drops pop up around the city. Buy regular pairs off the shelf in a shoe store you marked, or meet the connect behind the store for limited drops at retail, and flip them on the resale app. You can also print merch for clean money.
11. **Skill tree.** Spend points in three branches: Hustle, Cook and Muscle.
12. **Real cash option.** Meant to put your drug money into your real in-game wallet. It's off for now, until the game wallet can be paid.
13. **Tal KB.** You can play as Tal KB instead of Jason, and switch back any time.

### Things that can go wrong

- **Heat.** Every sale adds heat. Over 50% the cops start noticing hand-offs. Heat cools when you stop selling. At night you are half as likely to be seen.
- **Selling on someone else's block.** Off your own block (a hood you hold 50%+, or one your joined set runs), every sale raises the local gang's attention. It cools 2 points a minute. At 25 you get a warning text from "Unknown". At 50, up to 2 of their members nearby turn on you. At 80 they may send 2 shooters. Your joined set never minds.
- **Jacks.** Now and then a "buyer" grabs part of your pack and runs. Drop him within 90 seconds to get it back. Poor areas and carrying too much make this more likely.
- **Rival dealers.** A rival on your block lowers your prices and slows buyers. Taking him out pays cash and makes the block want product for 10 minutes.
- **Debt.** Pay Boobie on time. If you are late he adds 10% every 10 minutes and stops selling to you.
- **Busts.** If you get busted or dropped you can lose what you carry. You can turn this off in F9 > Money > Stash. Product in a property stash is always safe.
- **Lab trouble.** Meth batches can blow up and burn half the cash waiting at that property. Hard drugs cooking can bring a lab bust. Lab upgrades help.

## Getting started: your first 10 minutes

0. **Install.** Close the game and double-click "Install ZoeLife.bat" from the unzipped download. Start the game. When "ZoeLife loaded" shows, you're set.

A **Getting Started** guide walks you through 6 steps. A card at the top left shows the step, the keys to press and how far away the target is. The GPS is set for you on each step. It works with any character. Steps you already did are skipped. Already playing and want the full walkthrough? Use **F9 > Start New Life**. Turn it on or off in **F9 > Settings > Getting Started guide**. **F9 > Street > Getting Started** has **Set GPS** (route to this step's target) and **Skip guide**.

1. **Go to Boobie at Jack of Hearts.** Follow the GPS and the BOOBIE name tag. The mod never teleports you, so drive there.
2. **Stand by Boobie.** He fronts you a pound of weed (128 eighths), $50 on the tab for bags, and tells you what you owe.
3. **Go to the nearest gas station.** The GPS takes you there.
4. **Buy baggies.** Stand at the station and press **G** (keyboard) or **D-pad Right** (controller). 100 baggies cost $25. No aiming needed.
5. **Go to the hood block and open up.** Follow the GPS. Get out of the car and press **F11** (or hold R3 + D-pad Up). Stand still and let people come, or aim at someone (hold LT or right mouse) and choose **Sell**.
6. **Make your first sale, then pay Boobie back.** When you have $2,500, go back to Boobie and use **F9 > Plugs & Supply > Boobie (the plug) > Pay What You Owe**. Re-up with **Page Down** (or R3 + D-pad Down) while standing with him.

**Stay put.** The corner closes if you walk more than 15 metres away, get in a car, die or get a wanted star. Lose the cops, then press F11 again. The F9 main page shows your drug money, what you owe, your level and the turf you are standing in.

## Controls

The mod also reads a PlayStation DualSense. In the controller table, Xbox names come first and PlayStation names are in brackets.

### Keyboard

| Group | Key | What it does |
|---|---|---|
| On foot | F9 | Open or close the mod menu |
| On foot | F11 | Open or close your corner where you stand |
| On foot | Page Up | Switch to the next product you have unlocked |
| On foot | Page Down | Re-up from Boobie (only when you stand with him) |
| On foot | F8 | Play as Tal KB, or switch back |
| On foot | F5 | Open or close the Trap Phone (F6 is M0's waypoint key) |
| Anywhere | F3 | Scout: save the spot you're on and pick what it is (close F9/inventory first) |
| Trap Phone | Arrow keys | Move |
| Trap Phone | Enter | Select |
| Trap Phone | Backspace or Esc | Back |
| Trap Phone | Space | Second action (like sending a crew runner) |
| Trap Phone | Delete | Turn down an order |
| Trap Phone | Q / E | Switch tabs |
| Anywhere | Hold Q 0.4 s | Quick wheel: arrows move, release picks |
| Sneaker connect | G | Buy the pair |
| Selling (LT target menu) | Aim at a person (right mouse) | Shows the target menu beside your crosshair |
| Selling (LT target menu) | Up / Down arrows | Pick an option in the target menu (the arrows only do this while you aim at someone) |
| Selling (LT target menu) | G | Do the picked option |
| Selling (hand-off check) | G | Stop the needle during a deal. Green pays more |
| Hotbar | 1, 2, 3, 4, 5 | Jump to that hotbar slot (works even with the hotbar hidden). Landing on a product makes it the one you sell |
| Hotbar | Same number again | Use that slot (sell it, eat soda and candy, check your cash) |
| Guns | 6 | Next gun, then fists |
| Inventory | I or F2 | Open the inventory. Press I or F2 again to close it |
| Inventory | Arrow keys | Move between tiles |
| Inventory | Enter | Pick up a product, then drop it on the other side. In pockets alone, sell this product |
| Inventory | Space | Open the item's actions (Sell This, Stash or Take All, Stash or Take Half) |
| Inventory | Tab | Switch between pockets and the property stash |
| Inventory | Backspace | Put down what you're holding, or close |
| F9 menu | Up / Down arrows (or Numpad 8 / 2) | Move up and down. Hold to scroll |
| F9 menu | Left / Right arrows (or Numpad 4 / 6) | Change a value, like an amount or a toggle |
| F9 menu | Enter (or Numpad 5) | Select |
| F9 menu | Backspace (or Numpad 0) | Go back. On the main page it closes the menu |
| Car meet | F9 > Flips & Side Hustles > Car Meet | Set the meet spot and race finish, race for money |
| Crew | F9 > Gang & Crew | Call Backup, Call the Crew, post workers (no hotkey on keyboard) |
| GPS / map | F9 > Map & GPS | Pick a place to drop a GPS pin. Clear GPS is at the top of that page |

### Controller

| Group | Xbox [PlayStation] | What it does |
|---|---|---|
| On foot | Hold R3 [right stick click] + D-pad Left | Open or close the mod menu |
| On foot | Hold R3 [right stick click] + D-pad Up | Open or close your corner |
| On foot | Hold R3 [right stick click] + D-pad Right | Next product |
| On foot | Hold R3 [right stick click] + D-pad Down | Re-up from Boobie |
| On foot | Hold R3 [right stick click] + Y [Triangle] for half a second | Play as Tal KB, or switch back |
| On foot | Hold R3 [right stick click] alone for a moment | Show the controller cheat sheet on screen |
| Selling (LT target menu) | Hold LT [L2] on a person | Shows the target menu beside your crosshair |
| Selling (LT target menu) | D-pad Up / Down (while aiming) | Pick an option |
| Selling (LT target menu) | D-pad Right (while aiming) | Do the picked option |
| Selling (hand-off check) | D-pad Right (during a deal) | Stop the needle. Green pays more |
| Guns | D-pad Up (not aiming) | Next gun, then fists |
| On foot | D-pad Right (not aiming, Show Hotbar off) | Next product you're holding |
| On foot | D-pad Down (not aiming, Show Hotbar off) | Eat Soda and Candy (+health) |
| On foot | D-pad Left tap (not aiming, Show Hotbar off, no R3, no menu) | Open the Trap Phone (on release) |
| On foot | Hold D-pad Left 0.4 s (Show Hotbar off) | Quick wheel: D-pad picks, A does it, B closes |
| Trap Phone | D-pad | Move |
| Trap Phone | A [Cross] | Select |
| Trap Phone | B [Circle] | Back. On the home or lock screen it closes the phone |
| Trap Phone | Y [Triangle] | Second action (like sending a crew runner) |
| Trap Phone | X [Square] | Turn down an order |
| Trap Phone | LB / RB [L1 / R1] | Switch tabs |
| Sneaker connect | D-pad Right | Buy the pair |
| Hotbar | D-pad Left / Right (not aiming, Show Hotbar on) | Previous or next hotbar slot |
| Hotbar | D-pad Down (not aiming, Show Hotbar on) | Use the highlighted slot |
| Inventory | Hold R3 [right stick click] + B [Circle] | Open or close the inventory |
| Inventory | D-pad | Move between tiles (hold to keep moving) |
| Inventory | A [Cross] | Pick up a product, then drop it on the other side. In pockets alone, sell this product |
| Inventory | X [Square] | Open the item's actions |
| Inventory | R3 [right stick click] | Switch between pockets and the property stash |
| Inventory | B [Circle] | Put down what you're holding, or close |
| F9 menu | D-pad Up / Down | Move (hold to scroll) |
| F9 menu | D-pad Left / Right | Change a value |
| F9 menu | A [Cross] | Select |
| F9 menu | B [Circle] | Go back. On the main page it closes the menu |
| Crew | Hold R3 [right stick click] + A [Cross] | Call backup (fills your car to 3 people) |
| GPS / map | Hold R3 [right stick click] + X [Square] | Clear the GPS pin |

**How the D-pad behaves.** When you are aiming at someone, D-pad Up and Down move through the target menu and D-pad Right does the picked option. When you are not aiming (and no menu is open), Up switches guns. With Show Hotbar off (the default), Right switches to the next product you're holding, Down eats Soda and Candy (+health; if you have none it tells you a gas station clerk sells it), and Left opens the Trap Phone. The inventory is on R3 + Circle/B (or I / F2). With Show Hotbar on, Left and Right flip through your hotbar and Down uses the highlighted slot. While R3 is held, the D-pad does the R3 combos instead. On foot, holding R3 doesn't turn the camera to look behind you; turn that off in F9 > Settings > R3 Blocks Look-Behind if you want the game's look-behind back. While the F9 menu or inventory is open, the D-pad only moves around in it. Cross, Square and Circle don't make you jump, reload or roll while the menu is open. The menu rows and amount tags are bigger now, so the numbers are easy to read.

**Changing keys.** With the game closed, open zoelife.ini. key_toggle (F11), key_product (Page Up), key_resupply (Page Down), key_menu (F9) and key_model (F8) can each be set to another key. They use Windows key codes, for example 0x7A for F11.

### Hotbar, guns and map names

- **Hotbar:** hidden by default; turn it on in F9 > Settings > Show Hotbar. 1-5 picks a slot (or D-pad Left/Right with Show Hotbar on). Press the same number again, or D-pad Down with Show Hotbar on, to **use** it: a product becomes what you sell, Soda and Candy heals you, Drug Money shows your cash, other supplies tell you what they're for.
- **Guns:** **6** or **D-pad Up** switches to your next gun, then fists. The mod learns each gun the first time you hold it, so pull every gun out once with the weapon wheel.
- **Place name tags:** names float over Boobie, Yaz, your houses, meets and nearby turf, with the distance. The game can't show custom names on map pins, so use these and **F9 > Map & GPS** (select one to set the GPS). Turn the tags off in Settings > Place Name Tags.
- **Red mod pins:** every mod pin (Boobie, Yaz, Big Loc, houses, meets, runs, GPS, the car meet, your crew and the turf circles) is hot red, so anything red on the map is the mod's. Turn it off in F9 > Settings > Map Icons > All Mod Pins Red.
- **Discovery Log:** the mod writes every new gang, person model, car model and gun it sees to `corner_discover.log` next to the mod. New gangs also pop up on screen. Once a second it also logs changes to the game's own items (weed, bricks, lean, duffel, cash and so on), tagged "[during a sale]" when a deal is on. Turn it off in Settings > Discovery Log.

### The nightly car meet

Every night from **9 pm to 2 am**, muscle and super cars pull into your meet spot and park in a ring, engines running. Drivers rev and do burnouts. At 2 am they drive off.

1. **Set it up once.** Stand in the middle of a big open parking lot and pick **F9 > Flips & Side Hustles > Car Meet > Make the Meet Here**. Then drive to where races should end and pick **Set Race Finish Here**.
2. **Show your car.** Park inside the ring for 10 seconds. The crowd tips you $100-$400, once a night.
3. **Race for money.** In your car at the meet, pick **Race for $500 / $2,000 / $5,000**. After a 3-second countdown a driver races you to the finish. First within 15 m wins double the bet, as dirty cash. Taking more than 4 minutes loses.

Cars only show up while you're within about 400 m, and they leave when you go more than 500 m away. The meet has a map pin, a floating name tag, and a line in Map: What's Where.

## The Trap Phone

The Trap Phone is an iPhone-style phone the mod draws on screen. It's where you find everything the base game doesn't have: texts, contacts, clients, app money, GPS and settings. It needs the updated shvi_core.dll next to the mod.

### Opening it and moving around

- **Open:** D-pad Left (with Show Hotbar off) or **F5** on keyboard. (F6 is M0's waypoint key, so the phone isn't on F6.)
- **Move:** D-pad or arrow keys. **Select:** A or Enter. **Back:** B, Backspace or Esc. B on the home or lock screen closes the phone.
- **Second action:** Y or Space (for example, send a crew runner). **Turn down an order:** X or Delete. **Switch tabs:** LB/RB (L1/R1) or Q/E.
- **Quick wheel.** Keyboard: hold **Q** 0.4 s, arrows move, release picks. Pad (Show Hotbar off): hold **D-pad Left** 0.4 s, D-pad picks, **A** does it, **B** closes. Actions: Blast, Call Boobie, Cash Out, Scout spot. A quick tap of D-pad Left still opens the phone (now on release).
- **Motion.** Pages slide, the row highlight glides, and home icons pop when pressed.
- While the phone is up, the game's jump, attack, enter car, horn and handbrake are blocked. You can still walk, move the camera, steer and drive.
- Game buttons stay blocked for a moment after you close the phone, so B doesn't make you jump.
- Opening the F9 menu or the inventory closes the phone.

### Lock screen and home screen

The phone opens on the **lock screen**: the clock and your recent texts. Press **A** to unlock. The **home screen** has 3D app icons and a glass dock at the bottom. Apps zoom out of their icon when you open them. When a text comes in, a glass banner drops down from the top and the Dynamic Island widens.

- **Banners.** Texts, new orders, TrapPay payments and Chirp mentions drop in as banners for about 3 seconds with a soft tone. The message shows on two lines so it isn't cut off. With the phone away, a small banner shows top-right.
- **Heat.** The signal bars drop as local heat rises (SOS at 0). When you're wanted or heat is 60+, the lock screen gets a red tint and "Cops nearby".

### Phone font

The mod ships the Inter font (free, SIL Open Font License; the license is Inter-LICENSE.txt in Larp\bin\shvi\plugins\phone\fonts). The phone uses Inter first. If you remove Inter's files, it uses Helvetica Neue if you own it and put HelveticaNeue.ttf (or .otf) and HelveticaNeue-Bold.ttf (or HelveticaNeue-Medium) in that folder. If neither is there, it uses Arial. To install, copy the phone\fonts folder from the mod download into Larp\bin\shvi\plugins\. The shvi.log line "overlay: phone face ..." shows which font loaded.

### The apps

- **Messages.** Your texts, one thread per sender, in big easy-to-read bubbles. Pick a quick reply to answer.
  - **Haggling:** in a client's thread, Left/Right picks Accept / Counter +15% / Ghost, and A answers. A counter lands about 55% of the time (less after lots of blasts); otherwise the client walks.
- **Contacts.** Call or message people, or set GPS to them.
  - **Boobie:** Call to re-up.
  - **Yaz:** Call to set GPS to him.
  - **Big Loc** is here too.
  - **Clients:** calling one may get you an order.
- **PlugBook.** Your client book, in three tabs.
  - **Orders:** A sets GPS to the drop-off. X (Delete on keyboard) turns it down (was Y).
  - **Crew runners:** Y sends a free crew member with the product. They report in a "Crew" thread in 2-4 minutes. Success pays 80% into TrapPay. There's a 10% chance they get popped (product lost, a little heat). Cop and setup orders always fail.
  - **Blast:** send one text to all your clients. Presets: "Got that gas in", "Lean back in stock", "We got shoes", a weekend special, and "I deliver now". Every blast raises your blast heat.
  - **Clients:** everyone who has bought from you.
- **TrapPay.** A Cash App-style money app.
  - Some buyers pay here instead of cash: about 1 in 5 corner buyers and 2 in 5 drop-off clients.
  - Your TrapPay balance can't be robbed, but it's dirty money.
  - **Cash Out** moves it into your drug money for a 3% fee. **Send to Yaz** sends it to him to wash.
  - A bar chart shows money in and out for the last 7 days (real calendar days).
  - Over $10,000 in TrapPay, there's a 2% chance each minute of a review. A review takes 25% and locks the account for 10 minutes. Don't let it pile up.
- **Scout.** Spots you saved with **F3**. **A** sets GPS, **Y** deletes. Categories: Client spot, Drug buy / trap, Plug meetup, Stash house, Corner to work, Drop-off point, Studio, Club / venue, Car meet, Shoe store, Gas station, Home / safe house, Rival set, Cops / danger, Video shoot, Other.
  - Every spot is also written to Larp\bin\shvi\plugins\corner_scout.csv (time, category, x, y, z, heading, area, interior). Send that file to the dev.
- **Maps.** Your Scout spots show here too. Set GPS to home, Boobie, Yaz, your properties, drop-offs, the Jack of Hearts studio, NINE1NINE, The Vault, Shore Club, or your blocks.
  - **L1/R1** switches list / map view. The map has pulsing pins: Up/Down picks a pin, A sets GPS.
- **Clout** (free, built in). A feed from your sales, drop-offs, new blocks and burns. Followers and likes grow every minute. Orders pay +1% per 1,000 followers (max +15%). The first piece of the rap career.
- **Chirp** (free, built in; blue icon with an @ on the home screen). The city's social feed. People who don't have your number talk about you here.
  - **Who's on it.** Every account is a city local with their own life story (where they grew up, what they do, who they run with, a quirk) and a feeling about you: fan, hater or neutral. Their stories are saved and stay the same.
  - **Tabs** (L1/R1, or Q/E): **For You** is the timeline. **Mentions** is posts that @ you; the tab shows how many are new. **Beefs** is everyone you have history with, most heated first.
  - **The feed lives.** People post on their own about once a minute. Fans hype you, haters taunt you. The more Clout followers you have, the more you get mentioned. Big sales and taking a new block get noticed, and taking a block makes a rival crew start beef.
  - **Mentions.** When someone @s you, a banner says "@name mentioned you" (with sound and vibration unless Do Not Disturb is on), and the Chirp icon gets a red badge.
  - **Answering.** Press **A** on a mention and pick: **Clap back** (beef +15, some followers), **Laugh it off** (beef -8), **Pull up then** (beef +30, more followers, and your GPS goes to their hood) or **Let it go** (beef drops a little, you may lose a few followers). They often answer back 20-60 seconds later.
  - **Profiles.** Press **A** on any other post to open that person's profile: their story, followers, their beef meter with you, and your win/loss record against them. **A** on the profile answers them.
  - **Beef** runs from 0 to 100. Big beefs keep flaring up on their own. At 100 it settles: whoever has more clout wins. Win and you gain followers and post about it. Lose and you lose followers and they gloat.
  - **Your handle** is @ZoeLife305. To change it, close the game and edit handle= in zoelife_chirp.ini (next to zoelife.ini in Larp\bin\shvi\plugins). Everything Chirp remembers is saved in that file.
- **Settings.**
  - **Burn Phone** ($1,500): press A twice within 4 seconds. It wipes your threads and half your clients, resets blast heat, and cools every area by 25. Go more than 7 days without burning and undercover-cop odds climb 1% a day (max +10%).
  - **Scout pins on map** turns the game-map pins for scouted spots on or off.
  - **Ringtone**, **Text Tone**, **Volume**, **Vibrate** (Xbox pads only) and **Do Not Disturb**.
  - **Wallpaper.** The home screen wallpaper is the ZoeLife logo, scaled to fit (needs the zoelife folder in plugins).
  - **Phone & Text Size:** 60% to 160%. The whole phone scales together and stays sharp.
  - **Your own ringtones:** drop .wav files in Larp\bin\shvi\plugins\phone\sounds.
- **Trap Store.** Buy new apps.
  - **Stash** ($500, level 1): your product, money, TrapPay, money at Yaz and sneakers at a glance.
  - **SoundStream** and **GigBook** are coming soon, for the rap career.

### Clients and drop-offs

1. **Every corner buyer is saved** to PlugBook as a client.
2. **Clients text you** every few minutes, corner open or not, asking for a drop-off. Drop-offs pay about 35% more than the corner, with less heat.
3. **Take the order** in PlugBook > Orders. Press A to set the GPS.
4. **Go to the pin** with the product on you. Get out of the car and walk within 10 m. The deal completes by itself.
5. **Be quick.** An order runs out after 8 minutes.

**Watch out.** Once in a while a client is an undercover cop, and you get 2 wanted stars. It's more likely after lots of blasts. Rarely, an order is a setup: 2 robbers come for you, and that client is cut off.

## The screens

### Inventory tiles

Your pockets are a grid of 20 tiles (5 across, 4 down). Each tile shows a short badge (W for weed, LN for lean, ME for meth, CK for coke), how many you have, and the name along the bottom.

- **Products** show their quality as a percent in the corner. Under 70% shows in red. A green line marks what you are selling.
- **Ingredients** like baggies, loose weed, cut, syrup, soda and candy, and precursor kits also show up here.
- **Drug money** sits in its own tile with a $ badge.
- The bar at the top shows your **carry load**. Green is fine, orange is getting heavy, red means too much. Carrying too much brings more heat and more jacks.
- Tiles 1 to 5 have a small number in the corner. Those are your hotbar slots.
- Stand at a property you own and its **stash** opens on the right. Pick up a product with A (Enter), move to the other side, and press A again to move all of it. Or use X (Space) for Stash Half or Take Half.
- The world dims behind the inventory so you can read it.

### Hotbar

The hotbar is hidden by default. Turn it on in F9 > Settings > **Show Hotbar** (it's saved). With it off, D-pad Left opens the Trap Phone. When it's on, five slots at the bottom centre of the screen show your first five pocket tiles. The bar is bright for a few seconds after something changes, then fades so it doesn't cover the game. Landing on a product makes it what you sell. You can't switch in the middle of a deal; finish it first.

### LT target menu

Aim at a person within about 12 metres and a small list appears to the right of your crosshair. A green bar on the left of an option means you can do it. Red means you can't right now, and the text says why.

| Who you aim at | Options |
|---|---|
| A gas station clerk | **Buy 100 Baggies** ($25). **Buy Soda and Candy** ($20). |
| A stranger | **Sell** (shows how much you have, or says you're out or need baggies). **Put Them On** to recruit them, only for people wearing your colours. **Who Runs This Block?** |
| Your crew | **Promote**. **Post Up Here** to leave them selling on this hood block. **Cut Loose** (press it twice within 3 seconds to confirm). |
| Your backup | **Who Runs This Block?** |

Selling from the target menu opens your corner right there if it isn't open yet. Someone who already bought from you won't buy again. While it's open, the game's own talk-to-person prompts and D-pad buttons are blocked so they don't clash. The menu won't show while you are wanted, mid-deal, in a car, or with a menu open.

### Hand-off skill check

When a buyer reaches you, a "Making the hand-off" progress bar shows near the bottom centre, with a needle sweeping across a bar. Press D-pad Right or G while the needle is in the green for a SMOOTH hand-off (+12% pay, less snitching). The bright centre is PERFECT (+25%, even less snitching). Pressing outside the green is FUMBLED IT (-10%). If you don't press, the deal goes through as normal.

### Phone texts

From build 8, texts also land in the Trap Phone's Messages app (see "The Trap Phone"). Messages from **Boobie**, **Big Loc**, your **crew** and the **Kitchen** slide up on an iPhone-style phone at the bottom right, with a little buzz. It shows the real time, the sender's name, and up to the last four messages, one chat bubble each. It grows with F9 > Settings > Text Size. The phone slides away by itself after a few seconds.

### Notices (toasts)

Everything else shows as a rounded dark card at the bottom right with a coloured stripe on the left. Cards slide in and glide into place. Up to three stack at once, newest at the bottom. They fade on their own. If the GPS is set, a gold card at the bottom shows the place, how far it is, and which way to turn.

### Map Icons page

Go to **F9 > Settings > Map Icons**.

- **Icon For** picks which of the mod's pins you are styling: Boobie, Big Loc, Yaz, Properties, your turf, rival turf, open turf, Crew, Gas stations, Meets and pickups, Runs, and the GPS pin.
- **Deal Focus** (on by default) shows only Boobie and Yaz until you take a deal, then that deal's pins. Turn it off to see every mod pin.
- **Mod Pin Color** (replaces All Mod Pins Red) sets the style of every mod pin except Boobie and Yaz. Default is Off (it used to be teal "companion"). Scroll it and watch the preview pin to find a color the map doesn't already use. The game has no direct color setting, and each style's color is untested.
- **Real map pins.** Client drop-offs and scouted F3 spots get pins on the game map (up to 30). Phone Settings > "Scout pins on map" turns the scouted ones off. Yaz, drop-offs, meets and runs use the cash icon.
- **Icon Size** makes the mod's pins Normal, Bigger or Big. Boobie and Yaz (cash icon) and the trap houses (house icon) are always double size. **Pulse** makes Key Spots or Every Pin grow and shrink so they catch your eye.
- **Sprite** is the picture. **Style (colour)** sets the colour, since the game picks colour by style (green friendly, red enemy, yellow objective, and so on). There is no way to set any other colour.
- **Test Pin Near You** puts a sample pin 20 metres north of you while the page is open. Look at the minimap or pause map.
- **Apply to Map** redraws every mod pin with your picks.
- **Reset This One** and **Reset All** put things back.
- **Pin Gas Stations You Marked** shows the gas stations you marked yourself.
- Sprites marked **[guess]** may not exist in the game. If the test pin looks plain or vanishes, pick another one. Your picks are saved for next time.

### The F9 menu at a glance

| You want to... | Go to |
|---|---|
| See your heat | Street > Heat |
| Open or close your corner, pick what you sell | Street |
| Follow or skip the Getting Started guide | Street > Getting Started |
| See turf, set an area Rich, Normal or Poor | Street > Territory |
| Re-up, pay, get a front or a delivery job | Plugs & Supply > Boobie (the plug) |
| Buy from the second plug | Plugs & Supply > Big Loc (Second Plug) |
| See what a recipe takes, buy ingredients | Plugs & Supply > Crafting: What You Need |
| See carry load and baggies, turn off losing product when busted, turn laundering on or off | Money > Stash |
| Wash dirty cash, set Yaz's spot | Money > Yaz (Wash Money) |
| Real money, wallet top-up | Money |
| Join a set, call backup, recruit, post workers | Gang & Crew |
| Buy, upgrade, collect, stash, cook | Real Estate > your property |
| Flip sneakers or print merch | Flips & Side Hustles > Flips: Sneakers and Merch |
| Car meet spot, race finish, race for money | Flips & Side Hustles > Car Meet |
| Find a place and set GPS, clear GPS | Map & GPS |
| Skill points, phone messages, Play As Tal KB / Switch Back, Set Home Here, Spawn at Home | Player |
| Getting Started guide on/off, Cash Watch, Text Size, Show Hotbar, Map Icons, Hand-off Skill Check, Hand-off Props, Hot Tips, Place Name Tags, Discovery Log, R3 Blocks Look-Behind, Debug / Test | Settings |

## Money, levels and places

### Products

| Product | Street price per unit | Boobie's price | Unlocks at |
|---|---|---|---|
| Weed (by the eighth) | $35 to $60 | $20 | Level 1 |
| Lean | $80 to $150 | $40 | Level 10 |
| Meth | $120 to $250 | $70 | Level 20 |
| Coke | $150 to $300 | $90 | Level 30 |

Boobie gives a discount on big orders: 5% off at 25, 10% at 50, 15% at 100. Weed buyers may take an eighth, a quarter, a half or an ounce. Some weed buyers become regulars who come back for ounces. Boobie also buys product back at 60% of street price (Drop Off), with no buyers and no snitches.

### Properties

| Property | Price | Income per minute (before upgrades) |
|---|---|---|
| Southside Trap House | $25,000 | $60 |
| San4San Stash House | $60,000 | $140 |
| Port Gellhorn Stash House | $90,000 | $200 |
| Watson Bay Safehouse | $150,000 | $300 |
| The Mansion | $1,000,000 | None, but +15% street prices and +25% income everywhere |

Each property (not the Mansion) has four upgrades, up to level 3: **Security** (lowers raid risk), **Storage** (holds more cash), **Crew** (more income, needs a gang) and **Lab** (needed to cut coke and cook meth). If a door is blocked, use **Move Property Here** at a better door.

### Crafting

| Recipe | Takes | Makes | Time |
|---|---|---|---|
| Bag Weed | 1 lb loose weed + 128 baggies | 128 weed | 10 min |
| Mix Lean | 4 codeine syrup + 2 soda and candy | 20 lean | 8 min |
| Cut Coke | 1 box of cut + 20 coke from the stash | 30 coke (lower quality) | 5 min, needs Lab |
| Cook Meth | 1 precursor kit | 40 meth | 20 min, needs Lab |

Baggies and soda and candy come from any gas station. Loose weed, cut, syrup and precursor kits come from Big Loc, or from Boobie once you're his level 3. Start a batch at **Real Estate > your property > Kitchen**. It lands in that property's stash, and the Kitchen texts you when it's done.

### Skill tree

You get one point per level. Each skill goes to rank 3. The second and third skill in a branch open once the one above has a point.

| Branch | Skills (per rank) |
|---|---|
| Hustle | Silver Tongue (+5% street pay), Low Key (-15% heat from sales), Deep Pockets (+10 carry) |
| Cook | Fast Hands (batches 10% faster), Clean Product (+4% batch quality), Steady Burner (fewer blow-ups and lab busts) |
| Muscle | Shot Caller (+1 crew spot), Hard Bodies (+75 health for crew and backup), Street Smart (-2% chance of getting jacked) |

### Crew and gang

- **Join a set.** F9 > Gang & Crew > Scan the Block for Sets reads which groups are around you. Join one and you can call their people as backup. While you're with a set, the mod makes it friendly to you both ways every second (your original group too, in case the game puts you back), and calms any member within 60 m who was already fighting you. Block respect around your properties is re-applied every 10 seconds.
- **Start your own gang.** Costs $10,000 and needs a property. Gives +10% street prices and +25% property income.
- **Colours.** Pick your gang's look in Gang > Colors. Recruits show up dressed in it.
- **Recruit.** $2,000 each. Use Gang > Put Someone On, or aim at a stranger in your colours and choose Put Them On. You start with room for 3. Crew upgrades, lieutenants and Shot Caller add more.
- **Ranks.** Corner Boy, Soldier ($5,000, level 5), Lieutenant ($15,000, level 15). Each lieutenant makes room for one more.
- **Workers.** Post crew on a hood block and they sell for you. They keep 20%. Collect at Gang > Collect From Workers.
- **Block people.** Within about 200 m of a block you hold, 3 of your people show up (plus one for each crew member you posted there, up to 6). They wear your set's or gang's colors, walk the block, are on your side and fight for it. Leave (280 m or more) and they go inside. If one dies, a replacement comes in 3 minutes. shvi.log lines start with "corner: block soldier".
- **Collections.** Each block you hold brings in $20-45 a minute (less when the block is hot, nothing while a rival dealer is set up there, +$10 a minute per person standing on it). It's added to the worker money; collect at F9 > Gang & Crew > Collect From Workers. About every 20 minutes you get a "Your block" text when $500 or more is waiting.
- **Upkeep.** Crew costs money every minute. If you can't pay, the newest one walks.
- **Backup.** Free. Fills your car to 3 people. They follow, ride with you and fight. Send them home from the Gang page.
- **Bodyguards.** Your crew stays in your group and your set. If you join a set, they move with you. They pull their guns when you pull yours and put them away when you do. They get in your car with you. If your car is full (like a two-door), the rest take the nearest empty car, follow you, and get out when you do.
- **Send Home.** On a crew member's page (F9 > Gang & Crew > their name), Send Home makes them leave now. They come back next time you Call the Crew. Cut Them Loose still lets them go for good.

### Home

Stand inside the apartment Boobie gave you and choose **F9 > Player > Set Home Here**. Turn on **Spawn at Home** and you wake up there each time the game loads. Home also shows in the Trap Phone's Maps app.

## FAQ

**Nobody wants to buy.**
Stand still and give it time; buyers come one at a time from within about 40 metres. A worn-out corner slows down, so move to a fresh block. A rival dealer on the block also slows buyers. And make sure you actually have the product you are selling.

**It says I need baggies.**
Every sale except lean needs a baggie. See "How do I buy baggies?" below. If the page doesn't say YOU'RE AT ONE, nobody is behind the counter. Use Mark This Spot as a Gas Station while you stand there.

**The LT menu doesn't show up.**
You have to be on foot, not wanted, not mid-deal, and aiming at a living person within about 12 metres. Menus must be closed. If it still never appears, open the shvi.log file (in Larp\bin\shvi) and look for a line that says "LT target seen through". If that line is missing, the game isn't telling the mod who you're aiming at. Send the log to the developer.

**What's the green bar during a deal?**
That's the hand-off skill check. Press D-pad Right or G while the needle is in the green for more money and less chance of a snitch. The bright centre is a perfect hand-off. Miss and you lose 10%. Ignore it and nothing changes. Turn it off in F9 > Settings > Hand-off Skill Check.

**How do I buy baggies?**
Go to any known gas station and stand there. Press **G** (keyboard) or **D-pad Right** (controller) to buy 100 baggies for $25. A hint shows when you're at one. Known stations are the built-in ones, your F3 scouts tagged Gas station, ones you mark, or any station with a clerk nearby. Aiming at the clerk (hold LT or right mouse) and choosing **Buy 100 Baggies** still works. New players get $50 from Boobie for this. If a station isn't known, use F9 > Plugs & Supply > Crafting: What You Need > Mark This Spot as a Gas Station there.

**How do I wash money?**
Take it to Yaz. Open F9 > Money > Yaz (Wash Money) and use Set GPS to Yaz, then drive there. Standing with him, choose Wash $5,000 or Wash All Dirty Cash. He washes $3,000 a minute and keeps 20% (15% if you own the Mansion), and texts you when it's done. If the page says NO SPOT YET, stand where Yaz should be, face where he should stand, and choose Meet Yaz Here. You won't see the Yaz page unless F9 > Money > Stash > Dirty Money (Laundering) is on.

**Why didn't my sales go into my wallet?**
Turn on F9 > Money > Real money to pay your real wallet. With Real Money on, only clean money goes into your real wallet. Sales come in as dirty cash. Have Yaz wash it first (F9 > Money > Yaz), and the clean money goes to your wallet.

**How do I make lean?**
Own a property (not the Mansion) and stand at it. Open F9 > Real Estate > that property > Kitchen > Start: Mix Lean. You need 4 pints of Codeine Syrup ($150 each, from Big Loc, or from Boobie once you're level 3 with him) and 2 packs of Soda and Candy ($20 each, from a gas station clerk: aim at them with LT). It takes 8 minutes, needs no Lab upgrade, can't fail, and makes 20 cups at about 95% quality. Lean needs no baggies.

**How do I turn off the tips?**
Open F9 > Settings and switch off Hot Tips. Turn it back on the same way.

**Keys 1 to 5 also switch my weapon.**
The game uses the same keys for weapon slots, and the mod can't stop the game from seeing them. Use D-pad Right (or Left/Right with Show Hotbar on), Page Up, or the inventory to change product instead. Then pick your weapon again from the weapon wheel.

**Where is my stash?**
Product you carry is in your pockets (press I). Product you stashed is at the property you put it in. Stand at that property and press I: its stash opens on the right. You can also use Real Estate > the property > Stash.

**How do I change map icons? Some icons look plain.**
F9 > Settings > Map Icons. Pick the pin, then a sprite and a style, and choose Apply to Map. Turn off All Mod Pins Red first, or every pin stays red. Sprites marked [guess] may not exist in this version of the game, so they show as a plain dot or nothing. Try another sprite, or Reset This One.

**My controller isn't working. What about a DualSense?**
An Xbox pad works right away. A DualSense is read directly over USB or Bluetooth. The log should say "DualSense found". If it doesn't, unplug the controller and plug it back in; the mod checks again every few seconds. Remember most mod buttons are combos: hold R3 (click the right stick) first. Hold it alone for a moment to see the cheat sheet.

**Jason is invisible after a swap.**
Build 5 fixed this. From build 7 the mod no longer forces Larp's wardrobe off with the Tal KB swap. Change clothes with the in-game wardrobe (M0: F4 if needed).

**I can't change clothes.**
M0's Protagonist Swap (Tal KB) dresses Jason again over any outfit the game puts on, from a store or the wardrobe. Turn the swap off in M0 (F4) to change clothes. A phone Clothes app is planned.

**Do I need M0?**
No. Without M0 the mod makes you Tal KB itself and keeps you Tal KB (set keep_tal=off in zoelife.ini to stop that). With M0's Protagonist Swap installed, M0 handles the look and the mod leaves it alone. shvi.log says which one is in use. From build 10 the frame-generation tool OptiScaler (also a dxgi.dll) is no longer mistaken for M0.

**I got Tal KB's clothes but not his body.**
Before build 10 the mod mistook OptiScaler (a frame-generation tool that also installs as dxgi.dll) for M0, so it never swapped your body. Build 10 fixes this: with M0 removed, the mod keeps you Tal KB itself. Press F8 if you need to toggle.

**A bag floats in the air after a sale.**
That was the hand-off props. From build 10 they're off by default and you get paid exactly the same. To turn them back on, use F9 > Settings > Hand-off Props, or set handoff_props = 1 in zoelife.ini.

**Why is someone on Chirp talking about me?**
Chirp is the city's social feed. Locals post about you on their own: fans hype you, haters taunt you. The more Clout followers you have, the more they mention you. Big sales and taking a new block get noticed, and taking a block makes a rival crew start beef. Open their profile (A on their post) to see their story and how heated things are.

**How do I end a beef on Chirp?**
Answer their mention with **Let it go** (or **Laugh it off**) to cool it down; Let it go may cost you a few followers. Or push it to 100: then it settles, and whoever has more clout wins. Big beefs flare up on their own, so cooling one may take a few answers.

**The menu text is too small.**
F9 > Settings > Text Size (%). Go up to 170.

**Did I lose my progress?**
Probably not. Your progress lives in a few files next to the mod in Larp\bin\shvi\plugins: zoelife_save.ini (money, stash, level, turf, properties, crew), zoelife_life.ini (heat, Big Loc, sneakers, kitchen, skills, stashes) zoelife_blips.ini (map icons) and corner_meet.ini (car meet spot). Each save also keeps a .bak copy of the last good one, and the mod loads the .bak if a save is broken. Keep those files when you update. corner_discover.log is just a log of what the mod has seen, so you can delete it. Copy them somewhere safe if you want a backup.

**What's the difference between real money and drug money?**
Drug money is the mod's own cash. It pays for re-ups, houses and crew. Turn on F9 > Money > Real money and sales go into your real in-game wallet. The mod tests with $1 first. If the game won't let the mod take cash back out, it runs "deposit only" and keeps an amount you choose as drug money for re-ups. Real Money uses the game's own add-cash call (the one M0 used) and only works on the current game version. With Dirty Money on, street cash stays dirty until Yaz washes it; only clean money lands in the wallet.

**How do I get crew?**
Two ways. For quick backup, join a street set (F9 > Gang & Crew > Scan the Block for Sets, then Join) and use Call Backup or R3 + A. For a real crew, buy a property, start a gang ($10,000), pick your colours, then recruit for $2,000 each.

**The game stutters.**
Frame generation helps. Open Larp\bin\launch.ps1 in a text editor and check these lines: LARP_FRAME_GENERATOR set to 'mvfg' and LARP_FRAME_GENERATION set to '2x'. That turns on Larp's own frame generator at 2x, which works on RTX 30-series cards. The mod itself costs almost nothing per frame.

**How do I install or update?**
Unzip the download anywhere. Close the game. Double-click "Install ZoeLife.bat".
- It finds your Larp folder, or asks you to pick it.
- It backs up every file it replaces into Larp\bin\shvi\zoelife-backup.
- It installs the ScriptHook loader: xinput1_4.dll next to larp.exe, shvi\shvi_core.dll, shvi_crash.exe and shvi\natives\1794606036.json. Then it installs the mod.
- It keeps your zoelife.ini, zoelife_turf.ini and saves.
- It removes the old corner_selling.asi, unblocks the files, and checks that antivirus didn't delete anything.
- It writes ZoeLife-install.log next to itself.

Old corner_selling_*.ini files are copied to the new zoelife_* names on first load, so your progress carries over. To undo, double-click "Uninstall ZoeLife.bat". It puts back the old files and keeps your saves. Manual install: copy everything in files\ into Larp\bin. Start the game and look for "ZoeLife loaded".

**The mod doesn't load / no "ZoeLife loaded" message.**
Earlier zips didn't include the loader, so the mod never started for some people. Run "Install ZoeLife.bat" again. If it still doesn't load, antivirus may be removing files. Run Larp's 2b-Optional-Defender-Exclusion-RunAsAdmin.bat as admin, then run the installer again. Still stuck? Post ZoeLife-install.log and Larp\bin\shvi\shvi.log in #zoelife-bugs.

**The Trap Phone won't open.**
Check that you have the new shvi_core.dll from build 8. On a controller, Show Hotbar must be off and you can't be aiming or holding R3. On keyboard use F5. Look in shvi.log for lines that start with "phone:".

**What logs should I send when testing?**
shvi.log (lines starting "phone:", "crew:", "corner: home" and "perf:", plus gang attention and shoe meet distances), corner_discover.log and money_spy.log. "perf:" lines mark frame stalls over 120 ms; note if they match audio crackle.
For the duffel test, send money_spy.log (it shows each probe as "on" or "skipped (safe)"), corner_discover.log and shvi.log, plus the times, dirty money and whether the weed stayed. If the game crashed, send the crash report too. The old money_spy_0209.log is kept; you don't need to send it.

**The DualSense makes the audio crackle.**
Open Larp\bin\launch.ps1. Under the LARP_DS_TRIGGERS line, add a line that sets LARP_DS_HAPTICS to 0. If it still crackles, also set LARP_XMA_PRIORITY to 1.

**I don't want to be Tal KB.**
Press F8 to switch back to Jason any time. You stay Jason until you press F8 again. To stop the mod switching you back after a death, load or mission, set keep_tal=off in zoelife.ini. To stop the mod setting up Tal KB on load, set auto_drequan to 0 in zoelife.ini while the game is closed.

**Boobie won't sell to me.**
You have to stand right next to him. If you owe him money, pay first. If he is out of stock, wait a minute for him to restock, or go to Big Loc. Some products are locked until your level is high enough.

**F11 says nobody's buying out here.**
Sell anywhere is off (sell_anywhere=0 in zoelife.ini), and you are outside any turf. Use F9 > Street > Territory to find a hood block and set the GPS, or mark the spot you're on as hood turf from that page.

## Game menus, GPS and the D-pad (2026-12-10)

- **Wardrobe, clothing shops, cutscenes:** while the game has taken your control away, every ZoeLife key and D-pad press is left to the game, and the phone and F9 menu put themselves away. No more "You're not hungry." or "Gun 1 of 2" popping up while you browse clothes.
- **GPS from the phone:** picking a place in the phone now shows "Setting GPS..." for a moment, then drops the pin and the minimap route. (Before, a GPS set from the phone could silently fail.)

## Map, texts and the gas store (2026-12-10, later)

- **Turf circles** use the one map style the game is known to draw. Colour says who runs a block: green yours, red a rival, white nobody's.
- **Client texts drop a pin.** A drop-off pin goes on the map as soon as the text comes in, not only after you accept.
- **GPS to any game blip:** open the pause map, put your marker on any game icon (a store, a mission, anything), then in the phone go to **Maps** and pick **My map marker** at the top. Our own places (Boobie, Yaz, your blocks, drop-offs) are listed under it, so either can be the GPS target.
- **Baggies at the gas station:** the "press G" prompt only shows at the register (within a few steps of the clerk), not everywhere in the store.
