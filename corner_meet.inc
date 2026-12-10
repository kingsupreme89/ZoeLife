// corner_meet.inc -- the nightly car meet. #included inside corner_selling.cpp's anonymous namespace,
// after corner_inventory.inc.
//
// From 9 pm to 2 am, muscle and super cars pull into the meet spot (set in F9 > Flips & Side Hustles > Car Meet), park in a ring
// with a driver inside, and rev or do burnouts. Park your own car in the ring for a few seconds to show it
// off (tips, once a night), or race one of the drivers to the finish you set, for a bet. At 2 am they drive
// off and the mod lets the cars go.
//
// Cars spawn through the vehicle wrapper the ScriptHook VI core builds (sentinel offset 0xFFFFFF01 in the
// "native" module, docs/TRAINER.md section 5), with the same 12-cell block the trainer passes. The spawned
// car is found by model near its slot, like the ped spawns. Drivers go through the life layer's spawn queue
// (kind 5) and are put in the driver's seat.

constexpr std::uint32_t kCreateVehicleWrapper = 0xFFFFFF01u;
// 64-bit model keys (from the trainer's model table): muscle and super cars.
constexpr std::uint64_t kMeetCars[] = {
    0x01A1AE9AB2380F78ull /* Dominator */,       0xC5DFEB180225A12Aull /* Tempesta */,
    0x6B51DDE796318472ull /* '65 Chino */,       0x2F81C06CC0A606B0ull /* '32 Hustler */,
    0xC5101D817A676095ull /* '56 Slamvan */,     0x53A3F4AE497E0C3Bull /* Furia */,
    0x98616824B640027Aull /* Thrax */,           0xA6476A758597B199ull /* '72 Deviant */,
    0x9132B1FA6B156C7Cull /* Emerus */,          0x1E4C5B339626C217ull /* Gauntlet Hellfire */,
    0xB6D4DCD1E5ACCBE0ull /* Vitello */,         0x89A0FB6C8537830Eull /* '69 Gauntlet Custom */,
    0x7D409A35DAD5745Bull /* '77 Phoenix */,     0xFC18EF4CCE88602Dull /* Itali RSX */,
    0x5E9E7A5F19DC7A1Aull /* '65 Buccaneer */,   0xE2DB600C92AC9F01ull /* Zorrusso */,
    0x72D7BF7ED381CA0Cull /* Dominator GT */,    0xFD7543F31248CA3Aull /* '82 Ruiner */,
    0x263BED25BE0A4AFAull /* '80 Impaler */,
};
constexpr int kMeetCarModels = static_cast<int>(sizeof(kMeetCars) / sizeof(kMeetCars[0]));
constexpr int kMeetMax = 8;

struct MeetCar {
    Ref car, driver;
    std::uint64_t model = 0;
    bool mission = false;     // SET_ENTITY_AS_MISSION_ENTITY done
    bool driverAsked = false;
    int freezeAtMs = 0;       // freeze once it has settled (0 = done)
};
struct Meet {
    bool spotSet = false, finishSet = false;
    Vec3 spot{}, finish{};
    float heading = 0;
    std::string spotName;
    struct Slot { Vec3 p; float h; };
    std::vector<Slot> slots;  // parking spots you picked (F9 > Flips & Side Hustles > Car Meet > Add Parking Spot); empty = the grid
    // live
    std::vector<MeetCar> cars;
    bool spawning = false;
    int spawnSlot = -1, spawnStartMs = 0, nextSpawnMs = 0, nextShowMs = 0;
    std::uint64_t spawnModel = 0, pin = 0;
    bool leaving = false;
    int leftAtMs = 0;
    int blip = 0;
    int showSince = 0;
    int shownDay = -1;        // the night you already showed off (game day of week)
    // race
    int race = -1;            // car index racing you, -1 = none
    int raceBet = 0, raceStartMs = 0, raceGoMs = 0;
} g_meet;

std::string MeetPath() { return PluginDir() + "corner_meet.ini"; }
void MeetSave() {  // temp file, then swapped in: a crash mid-write can't eat your spot
    const std::string tmp = MeetPath() + ".tmp";
    FILE* f = std::fopen(tmp.c_str(), "w");
    if (!f) return;
    std::fprintf(f, "spot=%d %.2f %.2f %.2f %.1f\n", g_meet.spotSet ? 1 : 0, g_meet.spot.x, g_meet.spot.y, g_meet.spot.z, g_meet.heading);
    std::fprintf(f, "finish=%d %.2f %.2f %.2f\n", g_meet.finishSet ? 1 : 0, g_meet.finish.x, g_meet.finish.y, g_meet.finish.z);
    std::fprintf(f, "name=%s\n", g_meet.spotName.c_str());
    for (const auto& sl : g_meet.slots) std::fprintf(f, "slot=%.2f %.2f %.2f %.1f\n", sl.p.x, sl.p.y, sl.p.z, sl.h);
    std::fclose(f);
    corner::CommitFile(tmp.c_str(), MeetPath().c_str());
}
void MeetLoad() {
    FILE* f = std::fopen(MeetPath().c_str(), "r");
    if (!f) return;
    char line[256];
    while (std::fgets(line, sizeof(line), f)) {
        int on = 0;
        float x = 0, y = 0, z = 0, h = 0;
        if (std::sscanf(line, "spot=%d %f %f %f %f", &on, &x, &y, &z, &h) == 5) { g_meet.spotSet = on != 0; g_meet.spot = V(x, y, z); g_meet.heading = h; }
        else if (std::sscanf(line, "finish=%d %f %f %f", &on, &x, &y, &z) == 4) { g_meet.finishSet = on != 0; g_meet.finish = V(x, y, z); }
        else if (std::sscanf(line, "slot=%f %f %f %f", &x, &y, &z, &h) == 4) { if (g_meet.slots.size() < kMeetMax) g_meet.slots.push_back({V(x, y, z), h}); }
        else if (std::strncmp(line, "name=", 5) == 0) { g_meet.spotName = corner::Trim(std::string(line + 5)); }
    }
    std::fclose(f);
}

bool MeetTime() {
    if (g_meetForce) return true;
    if (!Has("GET_CLOCK_HOURS")) return false;
    const int h = A::GET_CLOCK_HOURS();
    return h >= 21 || h < 2;
}
bool MeetLive() { return g_meet.spotSet && MeetTime(); }

// Parking: your own spots if you set any, else two tidy rows of 4 facing each other across the spot
// (3.6 m apart side by side, 12 m between rows), so cars never overlap.
int MeetSlotCount() { return g_meet.slots.empty() ? kMeetMax : static_cast<int>(g_meet.slots.size()); }
Vec3 MeetSlot(int i, float* heading) {
    if (!g_meet.slots.empty()) {
        const auto& sl = g_meet.slots[static_cast<std::size_t>(i) % g_meet.slots.size()];
        if (heading) *heading = sl.h;
        return V(sl.p.x, sl.p.y, sl.p.z + 0.3f);
    }
    const float hr = g_meet.heading * 3.14159265f / 180.0f;
    const float fx = -std::sin(hr), fy = std::cos(hr);  // forward
    const float rx = std::cos(hr), ry = std::sin(hr);   // right
    const int row = i / 4, col = i % 4;
    const float side = (col - 1.5f) * 3.6f, fwd = row == 0 ? 6.0f : -6.0f;
    if (heading) *heading = std::fmod(g_meet.heading + (row == 0 ? 180.0f : 0.0f), 360.0f);  // nose to the middle
    return V(g_meet.spot.x + fx * fwd + rx * side, g_meet.spot.y + fy * fwd + ry * side, g_meet.spot.z + 0.3f);
}

void MeetFreeze(const Ref& car, bool on) {
    if (Valid(car) && A::DOES_ENTITY_EXIST(car) && Has("FREEZE_ENTITY_POSITION")) A::FREEZE_ENTITY_POSITION(car, on);
}

Ref MeetCarAt(const Vec3& at, std::uint64_t model) {
    static std::vector<Ref> all(512);
    const int n = shvi::world_get_all(SHVI_ENTITY_VEHICLE, all.data(), static_cast<int>(all.size()));
    Ref best{};
    float bd = 6.0f;
    for (int i = 0; i < n && i < static_cast<int>(all.size()); ++i) {
        const Ref r = all[i];
        if (!Valid(r) || !SameModel(ModelOf(r), model)) continue;
        bool ours = false;
        for (const MeetCar& c : g_meet.cars) ours = ours || c.car.lo == r.lo;
        if (ours) continue;
        const float d = Dist(A::GET_ENTITY_COORDS(r, false), at);
        if (d < bd) { bd = d; best = r; }
    }
    return best;
}

void MeetEndSpawn() {
    if (g_meet.pin) shvi::script_object_unpin(g_meet.pin);
    g_meet.pin = 0;
    g_meet.spawning = false;
}

void MeetSpawnCar() {
    // a free slot
    bool used[kMeetMax] = {};
    for (std::size_t i = 0; i < g_meet.cars.size() && i < kMeetMax; ++i) used[i] = Valid(g_meet.cars[i].car);
    int slot = -1;
    for (int i = 0; i < MeetSlotCount() && slot < 0; ++i) if (!used[i]) slot = i;
    if (slot < 0) return;
    float h = 0;
    const Vec3 p = MeetSlot(slot, &h);
    const std::uint64_t model = kMeetCars[g_rng.Range(0, kMeetCarModels - 1)];
    std::uint64_t a[13] = {};
    a[0] = model;
    a[3] = 0xFFFFFFFFull << 32;
    a[4] = shvi_f2u(p.x) | (static_cast<std::uint64_t>(shvi_f2u(p.y)) << 32);
    a[5] = shvi_f2u(p.z);
    a[6] = shvi_f2u(h);
    a[7] = 1ull << 16;
    a[8] = 1ull << 40;
    a[10] = static_cast<std::uint64_t>(shvi_f2u(-1.0f)) << 32;
    std::uint64_t task = 0;
    const int rc = shvi::script_function_call(kNativeModule, kCreateVehicleWrapper, a, 13, &task, 1);
    if (rc == SHVI_E_NOT_READY) { g_meet.nextSpawnMs = g_now + 200; return; }
    if (rc != SHVI_OK || !task) {
        Log(Fmt("corner: car meet spawn failed (status %d)", rc).c_str());
        g_meet.nextSpawnMs = g_now + 15000;
        return;
    }
    std::uint64_t pin = 0;
    if (shvi::script_object_pin(task, &pin) == SHVI_OK) g_meet.pin = pin;
    g_meet.spawning = true;
    g_meet.spawnSlot = slot;
    g_meet.spawnModel = model;
    g_meet.spawnStartMs = g_now;
}

// The life layer's spawn queue found the driver (kind 5): put them behind the wheel.
void MeetDriverSpawned(const Ref& r, int idx) {
    if (idx < 0 || idx >= static_cast<int>(g_meet.cars.size()) || !Valid(g_meet.cars[idx].car)) { LetGo(r); return; }
    MeetCar& c = g_meet.cars[idx];
    if (Has("SET_ENTITY_AS_MISSION_ENTITY") && shvi::script_owner_tick() == SHVI_OK) A::SET_ENTITY_AS_MISSION_ENTITY(r, true, true);
    A::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(r, true);
    if (Has("SET_PED_INTO_VEHICLE")) A::SET_PED_INTO_VEHICLE(r, c.car, -1);
    c.driver = r;
}

void MeetRelease(MeetCar& c, bool wander) {
    MeetFreeze(c.car, false);
    if (Valid(c.driver) && A::DOES_ENTITY_EXIST(c.driver)) {
        if (wander && Valid(c.car) && Has("TASK_VEHICLE_DRIVE_WANDER")) A::TASK_VEHICLE_DRIVE_WANDER(c.driver, c.car, 18.0f, 786603u, false);
        Ref t = c.driver;
        A::SET_PED_AS_NO_LONGER_NEEDED(reinterpret_cast<std::uint64_t>(&t));
    }
    if (Valid(c.car) && A::DOES_ENTITY_EXIST(c.car) && Has("SET_VEHICLE_AS_NO_LONGER_NEEDED")) {
        Ref t = c.car;
        A::SET_VEHICLE_AS_NO_LONGER_NEEDED(reinterpret_cast<std::uint64_t>(&t));
    }
    c = MeetCar{};
}

void MeetBlip(bool on) {
    if (on && !g_meet.blip && g_showBlips && Has("BLIP_ADD_FOR_COORDS") && shvi::script_owner_tick() == SHVI_OK)
        g_meet.blip = BlipAddAt(kBcMeet, g_meet.spot);
    else if (!on && g_meet.blip) DropBlip(g_meet.blip);
}

int MeetPlayerCar() {  // your car, or 0
    if (!Valid(g_me) || !A::IS_PED_IN_ANY_VEHICLE(g_me, false, false, false) || !Has("GET_VEHICLE_PED_IS_USING")) return 0;
    return 1;
}

void MeetRaceStep() {
    if (g_meet.race < 0) return;
    if (g_meet.race >= static_cast<int>(g_meet.cars.size())) { g_meet.race = -1; return; }
    MeetCar& c = g_meet.cars[g_meet.race];
    auto lose = [](const char* why) {
        Help(Fmt("~r~%s~s~ You lost %s.", why, Money(g_meet.raceBet).c_str()), 5000);
        g_meet.race = -1;
    };
    if (!Valid(c.car) || !A::DOES_ENTITY_EXIST(c.car) || !Valid(c.driver)) { // they're gone: bet back
        g_set.earnings += g_meet.raceBet;
        Help("Race called off. Bet back.", 3000);
        g_meet.race = -1;
        return;
    }
    if (g_now < g_meet.raceGoMs) {  // countdown
        const int s = (g_meet.raceGoMs - g_now + 999) / 1000;
        static int last = 0;
        if (s != last) { last = s; Help(Fmt("~y~%d", s), 900); }
        return;
    }
    if (!g_meet.raceStartMs) {
        g_meet.raceStartMs = g_now;
        if (Has("TASK_VEHICLE_DRIVE_TO_COORD"))
            A::TASK_VEHICLE_DRIVE_TO_COORD(c.driver, c.car, g_meet.finish, 45.0f, 787004, 0u, 0, 10.0f, 10.0f);
        Help("~g~GO!", 1500);
        return;
    }
    const float me = Dist(g_pos, g_meet.finish);
    const float them = Dist(A::GET_ENTITY_COORDS(c.car, false), g_meet.finish);
    if (me < 15.0f && MeetPlayerCar()) {
        g_set.earnings += g_meet.raceBet * 2;
        Help(Fmt("~g~You won!~s~ +%s dirty cash.", Money(g_meet.raceBet * 2).c_str()), 5000);
        Log(Fmt("corner: car meet race won, bet %d", g_meet.raceBet).c_str());
        MeetRepAdd(3, "race win");
        g_meet.race = -1;
        Changed();
    } else if (them < 15.0f) {
        lose("They got there first.");
    } else if (g_now - g_meet.raceStartMs > 240000) {
        lose("Too slow.");
    }
}

void MeetStep() {
    static bool loaded = false;
    if (!loaded) { loaded = true; MeetLoad(); }
    if (!Valid(g_me)) return;
    // forget cars the game took away
    for (MeetCar& c : g_meet.cars)
        if (Valid(c.car) && !A::DOES_ENTITY_EXIST(c.car)) { c.car = Ref{}; MeetRelease(c, false); }  // let the driver go too
    while (!g_meet.cars.empty() && !Valid(g_meet.cars.back().car)) g_meet.cars.pop_back();

    const bool live = MeetLive();
    const float d = g_meet.spotSet ? Dist(g_pos, g_meet.spot) : 1e9f;
    MeetBlip(live);

    if (!live) {  // closing time: drive off, then let the cars go
        if (!g_meet.cars.empty() && g_meet.race < 0) {
            if (!g_meet.leaving) {
                g_meet.leaving = true;
                g_meet.leftAtMs = g_now;
                for (MeetCar& c : g_meet.cars) MeetFreeze(c.car, false);
                for (MeetCar& c : g_meet.cars) if (Valid(c.driver) && Has("TASK_VEHICLE_DRIVE_WANDER")) A::TASK_VEHICLE_DRIVE_WANDER(c.driver, c.car, 18.0f, 786603u, false);
                if (d < 300.0f) Help("The meet's breaking up.", 3000);
            } else if (g_now - g_meet.leftAtMs > 60000 || d > 300.0f) {
                for (MeetCar& c : g_meet.cars) MeetRelease(c, false);
                g_meet.cars.clear();
                g_meet.leaving = false;
            }
        }
        if (g_meet.spawning && g_now - g_meet.spawnStartMs > 8000) MeetEndSpawn();
        MeetRaceStep();
        return;
    }
    g_meet.leaving = false;

    // spawning a car: look for it near its slot
    if (g_meet.spawning) {
        const Vec3 at = MeetSlot(g_meet.spawnSlot, nullptr);
        const Ref r = MeetCarAt(at, g_meet.spawnModel);
        if (Valid(r)) {
            MeetEndSpawn();
            MeetCar c;
            c.car = r;
            c.model = g_meet.spawnModel;
            const int idx = g_meet.spawnSlot;
            if (static_cast<int>(g_meet.cars.size()) <= idx) g_meet.cars.resize(idx + 1);
            g_meet.cars[idx] = c;
            // snap it exactly onto its spot, settle it, then freeze it so it can't slide or get knocked around
            float sh = 0;
            const Vec3 sp = MeetSlot(idx, &sh);
            if (Has("SET_ENTITY_COORDS_NO_OFFSET")) A::SET_ENTITY_COORDS_NO_OFFSET(r, sp, false, false, false, 0.0f);
            A::SET_ENTITY_HEADING(r, sh);
            if (Has("SET_VEHICLE_ON_GROUND_PROPERLY")) A::SET_VEHICLE_ON_GROUND_PROPERLY(r, false, 0, false);
            g_meet.cars[idx].freezeAtMs = g_now + 1500;  // let it settle on its wheels first
            if (Has("SET_VEHICLE_ENGINE_ON")) A::SET_VEHICLE_ENGINE_ON(r, true, true, false);
            const Vec3 p = A::GET_ENTITY_COORDS(r, false);
            QueueSpawn(kLooks[g_rng.Range(0, kLookCount - 2)].model, V(p.x + 2.0f, p.y, p.z), 0, 5, idx);
            g_meet.cars[idx].driverAsked = true;
            g_meet.nextSpawnMs = g_now + g_rng.Range(4000, 9000);
            Log(Fmt("corner: car meet car %d parked", idx).c_str());
        } else if (g_now - g_meet.spawnStartMs > 8000) {
            MeetEndSpawn();
            g_meet.nextSpawnMs = g_now + 10000;
        }
    }
    for (MeetCar& c : g_meet.cars)
        if (c.freezeAtMs && g_now >= c.freezeAtMs && Valid(c.car)) {
            c.freezeAtMs = 0;
            if (g_meet.race < 0 || &c != &g_meet.cars[g_meet.race]) MeetFreeze(c.car, true);
        }
    // claim them as ours (needs an owner tick)
    for (MeetCar& c : g_meet.cars)
        if (Valid(c.car) && !c.mission && Has("SET_ENTITY_AS_MISSION_ENTITY") && shvi::script_owner_tick() == SHVI_OK) {
            A::SET_ENTITY_AS_MISSION_ENTITY(c.car, true, true);
            c.mission = true;
        }
    // fill the lot while you're around
    int have = 0;
    for (const MeetCar& c : g_meet.cars) have += Valid(c.car) ? 1 : 0;
    // only spawn while you're close: far away the ground isn't loaded yet and cars fell out of the sky
    if (d < 120.0f && !g_meet.spawning && have < MeetSlotCount() && g_now >= g_meet.nextSpawnMs) MeetSpawnCar();
    if (d > 500.0f && have && g_meet.race < 0) {  // you left: the lot empties, fills again when you come back
        for (MeetCar& c : g_meet.cars) MeetRelease(c, false);
        g_meet.cars.clear();
    }

    // show-off: revs and burnouts
    if (d < 120.0f && g_now >= g_meet.nextShowMs && g_meet.race < 0 && have) {
        g_meet.nextShowMs = g_now + g_rng.Range(8000, 16000);
        const int i = g_rng.Range(0, static_cast<int>(g_meet.cars.size()) - 1);
        MeetCar& c = g_meet.cars[i];
        if (Valid(c.driver) && Valid(c.car) && Has("TASK_VEHICLE_TEMP_ACTION"))
            A::TASK_VEHICLE_TEMP_ACTION(c.driver, c.car, g_rng.Chance(60) ? 31 : 30, g_rng.Range(1500, 3500));  // 31 rev, 30 burnout
    }

    // show your car: park in the ring for 10 seconds, once a night
    const int day = Has("GET_CLOCK_DAY_OF_WEEK") ? A::GET_CLOCK_DAY_OF_WEEK() : 0;
    const int night = (A::GET_CLOCK_HOURS() < 2) ? (day + 6) % 7 : day;
    if (d < 18.0f && MeetPlayerCar() && night != g_meet.shownDay && g_meet.race < 0) {
        if (!g_meet.showSince) { g_meet.showSince = g_now; Help("Park it and let them look...", 2500); }
        else if (g_now - g_meet.showSince > 10000) {
            const int tip = g_rng.Range(100, 400);
            g_set.earnings += tip;
            g_meet.shownDay = night;
            MeetRepAdd(1, "show-off");
            g_meet.showSince = 0;
            Help(Fmt("~g~The meet loves your ride.~s~ +%s in tips.~n~F9 > Flips & Side Hustles > Car Meet to race someone.", Money(tip).c_str()), 5000);
            Changed();
        }
    } else g_meet.showSince = 0;

    MeetRaceStep();
}

void MeetStartRace(int bet) {
    if (g_meetRep < MeetRepNeeded(bet)) { Help(Fmt("You need meet rep %d for that race. Show off and win smaller ones.", MeetRepNeeded(bet)), 3500); return; }
    if (!g_meet.finishSet) { Help("Set a race finish first: drive to the finish line, then F9 > Flips & Side Hustles > Car Meet > Set Race Finish Here.", 5000); return; }
    if (!MeetPlayerCar()) { Help("Get in your car first.", 2500); return; }
    if (Dist(g_pos, g_meet.spot) > 40.0f) { Help("Pull up to the meet first.", 2500); return; }
    if (g_meet.race >= 0) { Help("You're already racing.", 2000); return; }
    PullWallet();
    if (g_set.earnings < bet) { SettleClean(); Help(Fmt("You need %s for that bet.", Money(bet).c_str()), 2500); return; }
    std::vector<int> ready;
    for (int i = 0; i < static_cast<int>(g_meet.cars.size()); ++i)
        if (Valid(g_meet.cars[i].car) && Valid(g_meet.cars[i].driver)) ready.push_back(i);
    if (ready.empty()) { SettleClean(); Help("Nobody's ready to race yet.", 2500); return; }
    g_set.earnings -= bet;
    SettleClean();
    g_meet.race = ready[g_rng.Range(0, static_cast<int>(ready.size()) - 1)];
    MeetFreeze(g_meet.cars[g_meet.race].car, false);  // parked cars are frozen
    g_meet.raceBet = bet;
    g_meet.raceStartMs = 0;
    g_meet.raceGoMs = g_now + 3500;
    Help(Fmt("Race to the finish (%s) for %s. Winner takes %s.", Where(g_meet.finish).c_str(), Money(bet).c_str(), Money(bet * 2).c_str()), 3500);
    SetGps("Race finish", g_meet.finish);
    Changed();
}

void MeetMapEntry(std::vector<MapEntry>& e) {
    if (!g_meet.spotSet) return;
    e.push_back({"Car Meet" + (g_meet.spotName.empty() ? std::string() : " - " + g_meet.spotName),
                 MeetTime() ? "On now. Show your car, race for money." : "Every night, 9 pm to 2 am.", g_meet.spot, MeetTime() ? kGreen : kGrey});
    if (g_meet.finishSet && g_meet.race >= 0) e.push_back({"Race Finish", "First one here wins.", g_meet.finish, kRed});
}

void BuildMeetMenu(ui::Menu& m, ui::Page& root) {
    ui::Page& p = m.AddPage("CAR MEET");
    int have = 0;
    for (const MeetCar& c : g_meet.cars) have += Valid(c.car) ? 1 : 0;
    root.Submenu("Car Meet", p).Tag(!g_meet.spotSet ? "NO SPOT" : MeetTime() ? "ON NOW" : "9PM-2AM", MeetTime() && g_meet.spotSet ? kGreen : kGrey);
    p.Section("THE MEET")
        .Button("When", [] {}).Tag(MeetTime() ? "ON NOW" : "9 PM - 2 AM", MeetTime() ? kGreen : kGrey)
        .Button("Where", [] {}).Tag(g_meet.spotSet ? Where(g_meet.spot) : "NOT SET", g_meet.spotSet ? kGold : kRed)
        .Button("Cars here", [] {}).Tag(Fmt("%d / %d", have, MeetSlotCount()), have ? kGreen : kGrey);
    if (g_meet.spotSet) p.Button("Set GPS to the Meet", [] { SetGps("Car Meet", g_meet.spot); });
    p.Section("RACE (DIRTY CASH)");
    p.Button("Meet Rep", [] {}).Tag(Fmt("%d", g_meetRep), kGold).Hint("Show off your car (+1 a night) and win races (+3). Rep opens bigger races.");
    for (int bet : {500, 2000, 5000, 20000})
        p.Button(Fmt("Race for %s", Money(bet).c_str()), [bet] { MeetStartRace(bet); })
            .Tag(g_meetRep < MeetRepNeeded(bet) ? Fmt("REP %d", MeetRepNeeded(bet)) : Fmt("WIN %s", Money(bet * 2).c_str()),
                 g_meetRep < MeetRepNeeded(bet) ? kGrey : kGold)
            .Dim(!MeetLive() || !g_meet.finishSet || g_meet.race >= 0 || g_meetRep < MeetRepNeeded(bet))
            .Hint("Be in your car at the meet. A driver races you to the finish you set.");
    p.Section("SET UP");
    p.Button("Make the Meet Here", [] {
        if (!Valid(g_me)) return;
        g_meet.spot = g_pos;
        g_meet.heading = A::GET_ENTITY_HEADING(g_me);
        g_meet.spotSet = true;
        g_meet.spotName.clear();
        for (MeetCar& c : g_meet.cars) MeetRelease(c, false);
        g_meet.cars.clear();
        if (g_meet.blip) DropBlip(g_meet.blip);
        MeetSave();
        Log(Fmt("corner: car meet spot %.2f %.2f %.2f heading %.1f", g_pos.x, g_pos.y, g_pos.z, g_meet.heading).c_str());
        Help("Car meet set here. Cars park in two rows facing this spot (or on your own parking spots), 9 pm to 2 am. Face down the length of a big open lot.", 6000);
        g_dirty = true;
    }).Hint("Stand in the middle of a big open parking lot.");
    p.Button("Add Parking Spot Here", [] {
        if (!Valid(g_me) || !g_meet.spotSet) { Help("Make the meet first.", 2500); return; }
        if (g_meet.race >= 0) { Help("Finish the race first.", 2500); return; }
        if (static_cast<int>(g_meet.slots.size()) >= kMeetMax) { Help("All 8 parking spots are set. Clear them to start over.", 3000); return; }
        MeetEndSpawn();
        Ref at = g_me;
        if (A::IS_PED_IN_ANY_VEHICLE(g_me, false, false, false) && Has("GET_VEHICLE_PED_IS_USING")) at = A::GET_VEHICLE_PED_IS_USING(g_me, false);
        const Vec3 p = A::GET_ENTITY_COORDS(at, false);
        g_meet.slots.push_back({p, A::GET_ENTITY_HEADING(at)});
        for (MeetCar& c : g_meet.cars) MeetRelease(c, false);
        g_meet.cars.clear();
        MeetSave();
        Help(Fmt("Parking spot %d saved. Park your car where a meet car should sit, then add the next one.", static_cast<int>(g_meet.slots.size())), 4000);
        g_dirty = true;
    }).Tag(Fmt("%d / 8", static_cast<int>(g_meet.slots.size())), g_meet.slots.empty() ? kGrey : kGold)
        .Hint("Your own layout, like a garage: park your car in each spot, nose the way it should face, and press this.");
    if (!g_meet.slots.empty())
        p.Button("Clear Parking Spots", [] {
            if (g_meet.race >= 0) { Help("Finish the race first.", 2500); return; }
            MeetEndSpawn();
            g_meet.slots.clear();
            for (MeetCar& c : g_meet.cars) MeetRelease(c, false);
            g_meet.cars.clear();
            MeetSave();
            Help("Parking spots cleared: back to the two rows.", 2500);
            g_dirty = true;
        });
    p.Button("Set Race Finish Here", [] {
        g_meet.finish = g_pos;
        g_meet.finishSet = true;
        MeetSave();
        Help("Race finish set here.", 2500);
        g_dirty = true;
    }).Tag(g_meet.finishSet ? Where(g_meet.finish) : "NOT SET", g_meet.finishSet ? kGold : kRed);
}
