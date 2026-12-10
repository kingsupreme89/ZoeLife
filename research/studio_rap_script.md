# Studio / rap recording script research (2026-12-09)

All hashes are joaat (lowercase). Sources: nativedb/db/1794606036/names/script_hashes.tsv, models.tsv, ped_models.tsv,
M0ModMenu/trainer/names.json, Larp/bin/shvi/shvi.log, sdk/include/shvi/natives_full.hpp.

## 1. Which script runs the studio
- NOT identified by name. 43 distinct script hashes appear in shvi.log "script linked" lines; ~35 are unresolved.
  None of ~150 joaat candidates matched (studio, recording_studio, am_studio, rap, music_studio, activity_studio,
  recordingstudio, s4s, booth, mic, freestyle, stu_*, csc_stu_*, sc_stu_* x {intro,party,plane,stadm,stn06,stn08,veh01,fstnt,...}).
  Resolved log hashes: 0x0068A77E dealercontact, 0x0C5EAB74 compoundsan4santowerblock, 0x67370147 compoundsan4sandrughouse,
  0x2163727E compoundguardiabrothersstagingpoint, 0x5B5EEFFE story000, 0xE1B6886F photomode, 0xD5258221 backseatholdup, 0xEFA57AFC drivebyplayer.
- Confirmed data pointing at the studio:
  - Compound identifier `compoundsan4sanrecordingstudio` = 0xAE66D898 (used with _0xCF5DB566FA7A2231, 14 sites / 7 programs) -
    same pattern as the san4san tower block / drug house compounds that DO show up as scripts in the log. The studio is the
    San4San ("s4s") gang's recording studio compound. Map/levels: `americascommon/cmp_san4sanrecordingstudio`,
    `..._lawaftermath` (0xEF0B98D4) - aftermath variant after police raid.
  - Compound ped slots: `compounds/s4srecordingstudio/s4s_recording_studio_{gang_member_N,guard_1..3,worker_1}`
    e.g. gang_member_1 0x59440C7E, gang_member_5 0xA22A1E49, gang_member_9 0x03EF61D2, guard_1 0x5A0DAF40, guard_2 0x485D0BDF,
    guard_3 0x7A1AEF5A, worker_1 0x843891AE (all via _0x71D00491649F6893 = ambient schedule/scenario assign).
  - Side Chapter "Studio" (prefix `stu`): ped models csc_stu_intro_{m,f}_00, csc_stu_party_{m_00,m_01,m_02(police),f_00},
    csc_stu_plane_*, csc_stu_stadm_*, csc_stu_stn06_*; model-names also csc_stu_fstnt, csc_stu_stn08, csc_stu_veh01.
    names.json keys e.g. 0xbe8fa79d76689f6e = csc_stu_intro_m_00. Mission script names for these were not guessable.
  - names.json NPCs "Camp: Record Studio (M/F)" - a camp/hub population at the studio.
- Script-named props: `mic` 0x62C8AE3D (3 sites, 2 programs) and `microphone` 0xA7ABD472 (2 sites, 1 program), both
  fetched with VI_GET_SCRIPT_PROP_BY_NAME. Strong hint that the booth mic is a script-owned named prop. `s4s` 0x102E705E via VI_GET_SCRIPT_ENTITY_BY_NAME.
  Prop model seen: prop_am_studio_equipmentcart_01a. No mic prop model name resolved.
- Anims: names.json "DJ Booth (Hip-Hop)" dict 0xc704d910 clip 0xe58ba1fc, "DJ Booth (Latin)" dict 0x12063c70 (same clip). No rap/mic anim dict resolved.

## 2. Natives usable (natives_full.hpp)
- Thread enumeration: SCRIPT_THREAD_ITERATOR_RESET, SCRIPT_THREAD_ITERATOR_GET_NEXT_THREAD_ID (0x817C8283C31C04E9, line ~25931),
  _GET_HASH_OF_THREAD (0xCA4D7C2F8DB34762, ~26201), IS_THREAD_ACTIVE, TERMINATE_THREAD, _REQUEST_THREAD_EXIT.
  (No GET_NUMBER_OF_THREADS_RUNNING_THE_SCRIPT_WITH_THIS_HASH in this DB - iterate threads instead.)
- Launch: DOES_SCRIPT_WITH_NAME_HASH_EXIST, START_NEW_SCRIPT_WITH_NAME_HASH, SET_SCRIPT_WITH_NAME_HASH_AS_NO_LONGER_NEEDED.
- Named objects: VI_GET_SCRIPT_PROP_BY_NAME (0x50B831D1E99F53A5, ~26041), VI_GET_SCRIPT_ENTITY_BY_NAME, VI_GET_SCRIPT_PERSCHAR_BY_NAME,
  VI_GET_SCRIPT_AREA_BY_NAME, VI_GET_SCRIPT_ARRAY_*_BY_NAME, _GET_SCRIPT_NAMED_ENTITY, _GET_SCRIPT_NAMED_SCENARIO_POINT.
  Caveat (guess): these likely resolve in the calling thread's context, so from our .asi they may return 0.
- Location: GET_INTERIOR_FROM_ENTITY, GET_ROOM_KEY_FROM_ENTITY / GET_KEY_FOR_ENTITY_IN_ROOM, GET_ENTITY_MODEL, IS_ENTITY_PLAYING_ANIM.
- No script globals/statics for the studio were found (no RVAs). Nothing in rvas.json was studio-related (not searched exhaustively).

## 3. Practical hooks (confidence)
1. Identify the studio script hash empirically (HIGH that it works): in-game, enumerate threads with the iterator + _GET_HASH_OF_THREAD
   when the player is at the mic vs. away; diff the set. Also diff shvi.log "script linked" lines around entering the studio
   (candidates linked while in-session last run: 0x9513BB24, 0x4EA76DD6, 0xEFA57AFC, 0xB63FE7D7, 0x63A03A9C, 0x6BF9FB5B - guess).
2. Detect "player is recording" (MEDIUM): player in studio interior (record GET_INTERIOR_FROM_ENTITY + room key while at mic) AND
   studio thread alive AND player near a mic prop / playing the booth clip (log the player's anim via an anim-dump if available).
3. Studio coords (NOT confirmed): not in map_places.txt. Log PLAYER coords/interior/room key at the mic next session and store them.
4. Reward on end (MEDIUM): watch studio thread hash disappear after a "recording" state -> pay money/rep in ZoeLife.
5. Launch the activity (LOW): START_NEW_SCRIPT_WITH_NAME_HASH on the found hash likely needs args/mission state; risky.
6. Add our own choices (MEDIUM, mod-side only): when the recording state is detected, show our own menu/prompt (existing phone/UI code)
   with e.g. "drop a diss track" -> rep, "sell beats" -> money; don't touch the game script.
7. Compound hostility hook (MEDIUM): studio is a San4San compound (0xAE66D898) - our turf/gang logic can treat it as s4s territory.

## What to build first
1. Debug hotkey: dump all running thread hashes (iterator + _GET_HASH_OF_THREAD) + player coords, heading, interior id, room key to the log.
2. Take dumps at the mic and outside; record studio hash + coords in this file / zoelife.ini.
3. Implement StudioWatch: per-tick "studio thread alive && in studio interior" -> recording state, edge events start/end.
4. On end: ZoeLife money/rep reward + notification; then add a custom choice prompt.
