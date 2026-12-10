# GPS route / waypoint research (GTA VI build 1794606036)

Research only. No mod code changed.

## TL;DR
- None of the GTA V / RDR2 hashes (SET_BLIP_ROUTE 0x4F7D8A9BFB0B43E9, SET_BLIP_ROUTE_COLOUR 0x837155CD2F63DA09, SET_NEW_WAYPOINT 0xFE43368D2AA4F2FC) appear anywhere in the VI DB. VI native ids are their own; there is no hash carry-over (e.g. IS_WAYPOINT_ACTIVE is 0x3954A11BDFD4E440 here vs 0x1DD1F58F493F1DA5 in V).
- Several names the caller saw in natives.json are not real bindings. DOES_BLIP_HAVE_GPS_ROUTE, CLEAR_ALL_BLIP_ROUTES, SET_GPS_ACTIVE, SET_FORCE_SHOW_GPS, SET_APPLY_WAYPOINT_OF_PLAYER, REFRESH_WAYPOINT and GET_WAYPOINT_BLIP_ENUM_ID appear only as low-margin `candidates` on unnamed natives. They are not in native_table_full.json, and natives_full.hpp has no wrapper for them. Their positions make them almost certainly wrong. Example: the DOES_BLIP_HAVE_GPS_ROUTE candidate (0x28E82D6395957260) sits between DESTROY_ITEMSET and SHOOT_SINGLE_BULLET..., and the SET_APPLY_WAYPOINT_OF_PLAYER candidate (0x112DDA7969E67998, (Entity,int)) sits among loot-table natives. **Do not use these names or call those ids.**
- Reliable (corroborated or guide-sorted) natives: IS_WAYPOINT_ACTIVE 0x3954A11BDFD4E440 `()->bool`, SET_WAYPOINT_OFF 0xFDF2CBC60573BE17 `()`, _GET_WAYPOINT_COORDS 0x3C0878C4D64CF2F8 `()->Vector3` (guide name, 28 call sites), GET_GPS_BLIP_ROUTE_FOUND 0x41605FF979625534 `()->bool`, GET_GPS_BLIP_ROUTE_LENGTH 0x0A37557A444BA3C3 `()->int` (PATHFIND, corroborated). Use them to check results.
- The real setters are unnamed natives. The HUD/MAP command wrappers are laid out in sort-key (roughly alphabetical) order, so the slot an unnamed native sits in tells us its approximate name. That gives the candidates below.

## 1. Candidate natives (unnamed, found by layout position)

| id | signature (cells) | layout slot | guess | confidence |
|---|---|---|---|---|
| 0x43D5F41AED047FF0 | void (float x, float y, float z, int i3) [4] | between SET_MINIMAP_FOW_SHOULD_UPDATE and SET_PAUSEMAP_COORDS_WITH_RADIUS / SET_PED_* (alphabetical "SET_N..": **SET_NEW_WAYPOINT**) | SET_NEW_WAYPOINT(x,y,z,flags?) | medium (best waypoint candidate; 2 call sites, 1 program) |
| 0xB8122E322D15FD34 | bool (Blip blip, BOOL on, int i2) [3] | in the BLIP_ADD_STYLE ... BLIP_REMOVE_MODIFIER group (BLIP_<C..R> setters) | BLIP_SET_GPS_ROUTE / set route + colour | low-medium (4 call sites, 3 programs) |
| 0x432C7F795B63E048 | bool (Blip, BOOL, BOOL) [3] | same group | route on/off + extra flag | low |
| 0x054A6C54798FC8A8 | bool (Blip, BOOL, Vector3) [4] | same group | blip setting with a coordinate (route target or offset?) | low |
| 0x5733B712B1BCAFC1 | int (Blip) [1] | same group | getter (maybe route state) | low |
| 0xEA9D86AA43C6E811 | void (Ped, int) [3] | right before SET_WAYPOINT_OFF | SET_WAYPOINT_* for a ped (DB candidate: SET_WAYPOINT_CLEAR_ON_ARRIVAL_MODE) | low |
| 0xB4FE99E6417FB9C0 | bool (int, BOOL) [2] | SET_TEXT_RENDER_ID .. SET_WAYPOINT_OFF | unknown SET_U/V/W... | low |
| 0x100DBD1AE690A29E | void (Vector3, float) [3] | MAP setter group, 10 call sites | pause-map/radius-style coord setter | low |
| _SET_PAUSEMAP_COORDS_WITH_RADIUS (in table) | void (Vector3, float, BOOL) | named (guide) | centres the pause map, does not set a route | n/a |

No native that takes coordinates looks like SET_APPLY_WAYPOINT_OF_PLAYER (question 2). The only waypoint setter that takes coordinates is 0x43D5F41AED047FF0, and it has three separate floats, not a packed Vector3.

PATHFIND neighbours of GET_GPS_BLIP_ROUTE_FOUND (0x445DE00..0x445E300) are getters or route queries (e.g. 0x9504A68AF6E55DAB int(int, Vector3), 0xD301044DAD16B74D uint(Vector3,Vector3)). They are not setters.

## 3. Calling an unnamed native through the SDK
- Hash scheme (shvi.h / shvi.hpp): `SHVI_ENGINE_HASH_TAG(0x5649<<48) | atStringHash(name)`. Unnamed natives are bound under the name `_0x<ID>`, which is exactly how natives_full.hpp calls them, e.g. `a->native_init(::shvi::sdk::EngineHash("_0x112DDA7969E67998"))`. Raw 64-bit ids are NOT passed to native_init.
- Ready-made wrappers exist in `sdk/include/shvi/natives_full.hpp` as `shvi::nativedb::<NS>::_0x<ID>(...)`: MAP::_0xB8122E322D15FD34, MAP::_0x432C7F795B63E048, MAP::_0x054A6C54798FC8A8, TASK::_0x43D5F41AED047FF0. Check the namespace with grep.
- Generic call: `shvi::invoke<R>(shvi::sdk::EngineHash("_0x43D5F41AED047FF0"), x, y, z, 0)`. Floats go through to_slot (one cell each). A Vector3 parameter takes two cells: `pack_xy(v)` then `z` (see natives_full.hpp detail::pack_xy). Entities/peds are shvi_entity_ref and take two cells (lo, hi).
- Guard each call with `shvi::native_exists(shvi::sdk::EngineHash("_0x..."))` (ABI 1.5). An unbound call returns zeros and does not crash.

## Exact calls to try, in order
1. `TASK::_0x43D5F41AED047FF0(x, y, z, 0)`, the waypoint candidate. Then check `IS_WAYPOINT_ACTIVE()` and `_GET_WAYPOINT_COORDS()` (should be about x,y,z). If it works, the map waypoint gets the game's own purple GPS line. Retry with i3 = 1 if 0 does nothing.
2. `MAP::_0xB8122E322D15FD34(blip, true, 0)`, then retry with i2 = a colour index or 1. Check `GET_GPS_BLIP_ROUTE_FOUND()` and `GET_GPS_BLIP_ROUTE_LENGTH() > 0` after one or two frames.
3. `MAP::_0x432C7F795B63E048(blip, true, false)` and then `(blip, true, true)`. Same checks.
4. `MAP::_0x054A6C54798FC8A8(blip, true, coords)`. Same checks.
5. Fallback if nothing works: put the blip at the destination and let the player set the waypoint by hand. Clean up with `SET_WAYPOINT_OFF()`.
Undo after each test: call the same native with `false`, or SET_WAYPOINT_OFF for #1.

## Safe test plan (debug button)
- Add a dev-only menu entry "GPS probe". On press, set a flag and do the work in the script tick, never in the keyboard callback.
- Target: a fixed known road point about 300 m away, plus a test blip from BLIP_ADD_FOR_COORDS at that point.
- For each step N above:
  1. Log `native_exists` for the id. If false, skip.
  2. Log the baseline: IS_WAYPOINT_ACTIVE, _GET_WAYPOINT_COORDS, GET_GPS_BLIP_ROUTE_FOUND, GET_GPS_BLIP_ROUTE_LENGTH.
  3. Make the call and log its return value (for the bool natives).
  4. Wait about 500 ms (several ticks; route solving is async). Log the same four values again, and ask the tester to look at the minimap for a line.
  5. Undo (call with false, or SET_WAYPOINT_OFF) and wait about 250 ms before the next step.
- Run one step per button press (keep an index), so a crash points to a single id. Log to the mod's existing log file.
- Do not call the DB-candidate names (DOES_BLIP_HAVE_GPS_ROUTE etc.). They resolve to unrelated natives (items, loot, entities) and could have side effects.
- Note: DOES_BLIP_HAVE_GPS_ROUTE cannot be used for verification because it is not a real binding. Use GET_GPS_BLIP_ROUTE_FOUND / LENGTH and IS_WAYPOINT_ACTIVE instead.
