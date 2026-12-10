# Hand-off animations: research (2026-12-09)

Confidence tags: **[DATA]** = seen in the native DB, names.json, rvas.json or a log. **[GUESS]** = inferred, needs an in-game test.

## 1. Natives that play animations
- **No TASK_PLAY_ANIM** in natives_full.hpp / natives_meta.inc / nativedb 1794606036. [DATA]
- `PLAY_ENTITY_SCRIPTED_ANIM` 0xB818030E885E113A, RVA 0x44C15B0, namespace TASK, `void (Entity entity, Any* args)`, 3 arg cells, "corroborated", present in meta.inc. [DATA] This is the RDR2-style replacement for TASK_PLAY_ANIM. The args struct layout is **unknown**. [GUESS] In RDR2 it is a scripted-anim descriptor (dict hash, clip hash, blend in/out, duration, flags), so expect to probe it.
- `REQUEST_ANIM_DICT` 0xCDE06B4B579D5D52 takes an **int (hash)**, not a string. `HAS_ANIM_DICT_LOADED`, `DOES_ANIM_DICT_EXIST`, `REMOVE_ANIM_DICT`, `IS_ENTITY_PLAYING_ANIM`, `GET_ENTITY_ANIM_CURRENT_TIME`, `HAS_ANIM_EVENT_FIRED`, `REQUEST_CLIP_SET`/`HAS_CLIP_SET_LOADED` are also available. [DATA]
- Anim scenes: `TASK_ENTER_ANIM_SCENE` 0xF9BD99BB3DCD64FD (`Ped, AnimScene`) plus `_GET_ANIM_SCENE_*` and `_TRY_REGISTER_ANIM_SCENE` (scout-high). No CREATE_ANIM_SCENE was found, so this route is not usable yet. [DATA]
- Scenarios (the fallback): `TASK_START_SCENARIO_IN_PLACE_HASH` 0xEDD6EAB0ADB4ABC9 `(ped, Hash scenario, int duration, BOOL playEnter, Hash conditional, float heading, BOOL)`, `TASK_START_SCENARIO_AT_POSITION` 0xCB50C32EB2E09E03, `_TASK_START_SCENARIO_IN_PLACE_2` 0xD3102DEA56E81C60. No VI scenario-hash list was found. [DATA]
- How M0 plays emotes: names.json stores each emote as `dict_hash` + `clip_hash` + `looped` + `upper_body`, and rvas.json has `hands_up_anim_dict_*`/`hands_up_anim_clip`. So M0 uses hashed dict and clip pairs with a looped/upper-body flag. That matches what an anim descriptor would need for PLAY_ENTITY_SCRIPTED_ANIM. [DATA for the data model; GUESS that M0 calls this native rather than an internal RVA] Its dxgi.dll strings reveal no native names.

## 2. Usable clips (names.json `animations`, 141 entries)
No dedicated "give/receive/drug deal" clip is listed. The closest matches: [DATA]
| Name | dict_hash | clip_hash | flags |
|---|---|---|---|
| Elaborate Handshake | 0xa37992fa | 0x2a83707a | one-shot, full body |
| Goodbye Handshake | 0x70156547 | 0x2a83707a | one-shot, full body |
| Big Hangout Greeting | 0xdbc6c11a | 0x7ab1aaf9 | one-shot |
| Casual Greeting Glance (M) | 0x35a34f6b | 0x041688ff | one-shot |
| Casual Greeting Glance (F) | 0x60a1b3a9 | 0x041688ff | one-shot |
| Cage Dancer Money Pose | 0x0b56a88b | 0x95b298e4 | looped |
| Texting on Phone (M/F) | 0xad034d09 / 0xdd4fce64 | 0xe58ba1fc | looped, upper body |
| Smoke Puff (Item Interaction) | 0x7bf23e59 | 0x44e21c90 | looped, upper body |
Common clip hashes: 0xe58ba1fc = looped "base", 0x44e21c90 = base, 0x71c21326 = idle. [GUESS from the pattern]
names.json also has string ids such as `CLB_DEAL`, `COM_DEAL_INTR`, `AO_DEAL_T_SYNTH` and "Event: Night Deal (M)". These look like mission or ped ids, not clips. [DATA/GUESS]

## 3. Right-hand bone
- The mod uses `kBoneRightHand = 57005` (corner_selling.cpp:1308) -> `GET_PED_BONE_INDEX(ped, 57005)` -> `ATTACH_ENTITY_TO_ENTITY(obj, ped, bone, ...)` (line ~1398-1400). shvi.log shows the native resolves ("ok"), but the **returned index is never logged**. [DATA]
- Most likely cause of the floating props [GUESS]: either VI's bone ids differ, so GET_PED_BONE_INDEX returns -1 or 0 and the prop attaches to the root at the given offset, or the index is valid but the offset/rotation is wrong.
- Signatures: `GET_PED_BONE_INDEX` 0x41A551CEC0BD72F7 `int (Ped, int boneId)`, `GET_ENTITY_BONE_INDEX_BY_NAME` 0x3893EDB145357016 `int (Entity, int boneName)`. In this build the name parameter is an **int**, so pass a joaat hash, not a string. `GET_PED_BONE_COORDS` and `GET_WORLD_POSITION_OF_ENTITY_BONE` are available for verification. [DATA]
- Test plan: log `GET_PED_BONE_INDEX` for 57005 (SKEL_R_Hand), 28422 (PH_R_Hand), 18905 (SKEL_L_Hand) and 60309 (PH_L_Hand). Also log `GET_ENTITY_BONE_INDEX_BY_NAME(ped, joaat("SKEL_R_Hand"))` and `joaat("PH_R_Hand")`. For each result, compare `GET_WORLD_POSITION_OF_ENTITY_BONE` with the ped position: a hand is about 0.8-1.1 m up and about 0.2-0.4 m to the side. Use the first id that gives a sane position. Prefer PH_R_Hand, because offsets near 0 work for prop helpers. [GUESS ids carried over from GTA V]

## 4. Client comes out at a drop-off
Natives present in meta.inc [DATA]:
- `TASK_GO_TO_ENTITY` 0x14F2E77D95F8EDBA `(ped, target, int duration(-1), float moveBlend (1.0 walk / 2.0 run), float slowDownDist)`. The mod already uses this for corner buyers.
- `TASK_TURN_PED_TO_FACE_ENTITY` 0xEEACAC53A52DC2BF `(ped, target, int duration, float, float, float)`. Pass 0 for the extra floats [GUESS].
Pattern: spawn the client about 1 m in front of the door, out of the player's line of sight (or when the player is more than 20 m away). Then `TASK_GO_TO_ENTITY(client, player, -1, 1.0, 1.5)`. Poll the distance each tick, and when it is under 1.6 m, `TASK_TURN_PED_TO_FACE_ENTITY` on both peds. Afterwards, send the client back with `TASK_GO_TO_ENTITY` (or go-to-coord) toward the door and delete it on arrival or when off-screen.

## Build this: two-ped hand-off recipe
1. Approach: `TASK_GO_TO_ENTITY(buyer, player, -1, 1.0f, 1.5f)`, wait until distance < 1.6 m (timeout 15 s).
2. Face: `TASK_TURN_PED_TO_FACE_ENTITY(buyer, player, 1500, 0,0,0)` and the same for the player toward the buyer. Wait about 800 ms.
3. Bone: `int rh = GET_PED_BONE_INDEX(ped, kHandId)`, where kHandId is chosen by the section 3 test. If rh < 0, fall back to `GET_ENTITY_BONE_INDEX_BY_NAME(ped, joaat("PH_R_Hand"))`.
4. Product: create the product prop and `ATTACH_ENTITY_TO_ENTITY(prod, player, rhPlayer, {0.08,0.02,-0.02}, {0,0,0}, false,false,false,false,0)`.
5. Animate both peds (in order of preference):
   a. `REQUEST_ANIM_DICT(0xa37992fa)` and wait for `HAS_ANIM_DICT_LOADED`. Then `PLAY_ENTITY_SCRIPTED_ANIM` on the player and the buyer, with clip 0x2a83707a (Elaborate Handshake), or 0x70156547 for a quicker goodbye shake. **Blocked until the args struct is reverse-engineered:** decompile RVA 0x44C15B0 in larp-image-b99f876b74d4a77f.dll and see which struct fields it reads (dict hash, clip hash, blend, flags, duration). Confirm with `IS_ENTITY_PLAYING_ANIM`.
   b. Until then: use no animation, or play a short scenario through `TASK_START_SCENARIO_IN_PLACE_HASH(ped, scenarioHash, 1500, true, 0, heading, false)` once a VI scenario hash is known.
6. Swap at about 50% of the clip (or 700 ms): `DETACH_ENTITY(prod)` and re-attach it to the buyer's hand bone. Create the cash prop on the buyer's hand, wait about 300 ms, then re-attach the cash to the player's hand.
7. Wait about 800 ms. Delete the cash (it is now in the pocket), credit the money, and keep the product attached to the buyer or delete it.
8. Leave: `TASK_GO_TO_ENTITY` or wander away for the buyer; `REMOVE_ANIM_DICT`.

## Open items
- The PLAY_ENTITY_SCRIPTED_ANIM args layout (decompile RVA 0x44C15B0).
- The real VI hand bone id (log it as in section 3).
- A list of VI scenario hashes (none found in the data checked).
