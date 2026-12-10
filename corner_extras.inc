// ---- extras: the auditor's list (2026-12-08) ---------------------------------------------------------------
// Native check, debug page, demand by turf, haggling, undercover buyers, heat bar, phone inbox, crew loyalty,
// car meet rep. Saved in plugins\corner_extras.ini (temp file, then swapped in). Included after corner_progress.inc.
// The shared state (g_inbox, g_crewLoyal, g_meetRep, g_meetForce) is declared near PhoneText in corner_selling.cpp.

// Demand: 0..100 per turf and product. Selling pushes it down, it recovers by itself; price follows it.
std::vector<std::array<int, corner::ProductCount>> g_demand;
int g_tipMinutes = 0;
bool g_extrasLoaded = false;
std::string g_nativeReport;
int g_nativeMissing = -1;  // -1: not checked yet

std::string ExtrasPath() { return PluginDir() + "corner_extras.ini"; }

void FitDemand() {
    while (g_demand.size() < g_set.turf.size()) {
        std::array<int, corner::ProductCount> a{};
        a.fill(70);
        g_demand.push_back(a);
    }
}

void ExtrasLoad();
void ExtrasSave() {
    if (!g_extrasLoaded) ExtrasLoad();
    const std::string path = ExtrasPath(), tmp = path + ".tmp";
    FILE* f = std::fopen(tmp.c_str(), "w");
    if (!f) return;
    std::fprintf(f, "; ZoeLife extras: demand, crew loyalty, meet rep, phone inbox\n");
    std::fprintf(f, "meet_rep=%d\n", g_meetRep);
    for (int p = 0; p < corner::ProductCount; ++p)
        if (g_propOverride[p]) std::fprintf(f, "prop%d=0x%016llX\n", p, static_cast<unsigned long long>(g_propOverride[p]));
    for (int i = 0; i < corner::kMaxCrew; ++i) std::fprintf(f, "loyal%d=%d\n", i, g_crewLoyal[i]);
    for (std::size_t t = 0; t < g_demand.size(); ++t) {
        std::fprintf(f, "demand%u=", static_cast<unsigned>(t));
        for (int p = 0; p < corner::ProductCount; ++p) std::fprintf(f, p ? ",%d" : "%d", g_demand[t][p]);
        std::fputc('\n', f);
    }
    for (const InboxMsg& m : g_inbox)
        std::fprintf(f, "msg=%s|%s|%s\n", corner::SafeName(m.when).c_str(), corner::SafeName(m.sender).c_str(), corner::SafeName(m.body).c_str());
    std::fclose(f);
    corner::CommitFile(tmp.c_str(), path.c_str());
}

void ExtrasLoad() {
    g_extrasLoaded = true;
    for (int i = 0; i < corner::kMaxCrew; ++i) g_crewLoyal[i] = 60;
    FILE* f = std::fopen(ExtrasPath().c_str(), "r");
    if (!f) return;
    char line[1024];
    while (std::fgets(line, sizeof(line), f)) {
        std::string l = corner::Trim(line);
        const auto eq = l.find('=');
        if (l.empty() || l[0] == ';' || eq == std::string::npos) continue;
        const std::string k = l.substr(0, eq), v = l.substr(eq + 1);
        if (k == "meet_rep") g_meetRep = std::max(0, std::atoi(v.c_str()));
        else if (k.size() == 5 && k.rfind("prop", 0) == 0) {
            const int p = k[4] - '0';
            if (p >= 0 && p < corner::ProductCount) g_propOverride[p] = std::strtoull(v.c_str(), nullptr, 0);
        }
        else if (k.rfind("loyal", 0) == 0) {
            const int i = std::atoi(k.c_str() + 5);
            if (i >= 0 && i < corner::kMaxCrew) g_crewLoyal[i] = std::clamp(std::atoi(v.c_str()), 0, 100);
        } else if (k.rfind("demand", 0) == 0) {
            const int t = std::atoi(k.c_str() + 6);
            if (t < 0 || t > 64) continue;
            while (static_cast<int>(g_demand.size()) <= t) { std::array<int, corner::ProductCount> a{}; a.fill(70); g_demand.push_back(a); }
            int p = 0;
            for (const char* c = v.c_str(); *c && p < corner::ProductCount; ++p) {
                g_demand[t][p] = std::clamp(std::atoi(c), 0, 100);
                const char* n = std::strchr(c, ',');
                if (!n) break;
                c = n + 1;
            }
        } else if (k == "msg") {
            const auto a = v.find('|'), b = a == std::string::npos ? a : v.find('|', a + 1);
            if (b == std::string::npos) continue;
            g_inbox.push_back({v.substr(0, a), v.substr(a + 1, b - a - 1), v.substr(b + 1)});
            if (g_inbox.size() > kInboxMax) g_inbox.erase(g_inbox.begin());
        }
    }
    std::fclose(f);
}

// ---- 1. which natives this build has ------------------------------------------------------------------------
void NativeCheck() {
    struct N { const char* name; const char* feature; };
    static const N kNatives[] = {
        {"VI_GIVE_ITEM_TO_PED_ASYNC", "wallet deposits, Fill Inventory"},
        {"_INVENTORY_GET_INVENTORY_ID_FROM_PED", "wallet read"},
        {"_INVENTORY_GET_INVENTORY_ITEM_COUNT_WITH_ITEMID", "wallet read"},
        {"GET_CURRENT_PED_WEAPON", "gun hotbar"},
        {"SET_CURRENT_PED_WEAPON", "gun hotbar"},
        {"IS_PED_ARMED", "gun hotbar"},
        {"HAS_PED_GOT_WEAPON", "gun hotbar"},
        {"ATTACH_ENTITY_TO_ENTITY", "props in hand"},
        {"GET_PED_BONE_INDEX", "props in hand"},
        {"DELETE_OBJECT", "props in hand"},
        {"TASK_VEHICLE_TEMP_ACTION", "car meet revs"},
        {"TASK_VEHICLE_DRIVE_TO_COORD", "car meet races"},
        {"TASK_VEHICLE_DRIVE_WANDER", "car meet closing"},
        {"SET_PED_INTO_VEHICLE", "car meet drivers"},
        {"FREEZE_ENTITY_POSITION", "car meet parking"},
        {"SET_ENTITY_COORDS_NO_OFFSET", "car meet parking"},
        {"SET_VEHICLE_ON_GROUND_PROPERLY", "car meet parking"},
        {"GET_VEHICLE_PED_IS_USING", "car meet parking spots"},
        {"BLIP_ADD_FOR_COORDS", "map pins"},
        {"GET_SCREEN_COORD_FROM_WORLD_COORD", "place name tags"},
        {"VI_RAISE_PLAYER_WANTED_LEVEL", "snitches and undercovers"},
        {"GET_CLOCK_HOURS", "night, car meet hours"},
    };
    g_nativeMissing = 0;
    g_nativeReport.clear();
    for (const N& n : kNatives) {
        const bool ok = Has(n.name);
        Log(Fmt("corner: native %-48s %s  (%s)", n.name, ok ? "ok" : "MISSING", n.feature).c_str());
        if (!ok) {
            ++g_nativeMissing;
            g_nativeReport += Fmt("%s~n~", n.feature);
        }
    }
    const bool calls = SHVI_API_HAS(shvi::api(), script_function_call) && SHVI_API_HAS(shvi::api(), script_object_pin);
    Log(Fmt("corner: script calls (spawns, props) %s", calls ? "ok" : "MISSING").c_str());
    if (!calls) { ++g_nativeMissing; g_nativeReport += "spawning people, cars and props~n~"; }
    if (g_nativeMissing > 0)
        Help(Fmt("~y~ZoeLife:~s~ %d game function(s) missing on this build. Off:~n~%s", g_nativeMissing, g_nativeReport.c_str()), 9000);
    else
        Log("corner: native check: everything the mod uses is there");
}

// ---- 4/5/6. demand, haggling, undercovers ----------------------------------------------------------------------
int DemandPct(int turf, int p) {  // 70..120% of the street price
    if (turf < 0) return 100;
    FitDemand();
    int pct = 70 + g_demand[turf][p] / 2;
    if (Night() && (p == corner::Weed || p == corner::Lean)) pct += 10;  // night crowd
    return pct;
}
// After LifeAdjustDeal: the price follows demand, and when you're hot some buyers are cops.
void ExtrasAdjustDeal(corner::Deal& d, int turf) {
    if (d.outcome != corner::Outcome::Sold) return;
    const int pct = DemandPct(turf, g.product);
    if (pct != 100) {
        const int paid = d.paid * pct / 100;
        g_set.earnings += paid - d.paid;
        d.paid = paid;
    }
    if (turf >= 0) {
        FitDemand();
        int& dm = g_demand[turf][g.product];
        dm = std::max(0, dm - (4 + d.units / 4));
    }
    if (g_life.heat >= 70.0f && g_rng.Chance(static_cast<int>((g_life.heat - 60.0f) / 2.0f))) {
        d.snitched = true;
        g_life.heat = std::min(100.0f, g_life.heat + 10.0f);
        Help("~r~That was an undercover.~s~ Your heat was too high. Lay low.", 5000);
        Log("corner: undercover buyer");
    }
}
// After SkillCheckApply: a clean hand-off, and they don't even haggle; fumble it, and they talk you down.
void HaggleApply(corner::Deal& d, int result) {
    if (d.outcome != corner::Outcome::Sold) return;
    if (result == 2 && g_rng.Chance(30 + 10 * g_skill[SkTongue])) {
        const int add = d.paid / 10;
        d.paid += add;
        g_set.earnings += add;
        Help(Fmt("~g~They didn't even haggle.~s~ +%s", Money(add).c_str()), 2500);
    } else if (result < 0 && g_rng.Chance(25)) {
        const int cut = static_cast<int>(std::min<long long>(d.paid / 10, std::max(0LL, g_set.earnings)));
        d.paid -= cut;
        g_set.earnings -= cut;
        Help(Fmt("~o~They haggled you down.~s~ -%s", Money(cut).c_str()), 2500);
    }
}

// ---- 9. crew loyalty ---------------------------------------------------------------------------------------
// Posted workers skim from the bank when loyalty is low; a disloyal one may talk (heat).
long long ExtrasSkim(long long bank) {
    int posted = 0, sum = 0, low = -1;
    for (int i = 0; i < g_set.crewCount && i < corner::kMaxCrew; ++i)
        if (Posted(i)) { ++posted; sum += g_crewLoyal[i]; if (g_crewLoyal[i] < 25) low = i; }
    if (!posted || bank <= 0) return bank;
    const int skimPct = (100 - sum / posted) / 8;  // loyal 100: 0%, loyal 0: 12%
    const long long skim = bank * skimPct / 100;
    if (skim > 0) Help(Fmt("Short %s. Somebody's skimming (loyalty %d).", Money(skim).c_str(), sum / posted), 3500);
    if (low >= 0 && g_rng.Chance(10)) {
        g_life.heat = std::min(100.0f, g_life.heat + 15.0f);
        PhoneText("Street", Fmt("Heard %s been running their mouth to the wrong people.", corner::CrewName(g_set, low)), 7000);
    }
    return bank - skim;
}
void LoyaltyPromoted(int i) { if (i >= 0 && i < corner::kMaxCrew) g_crewLoyal[i] = std::min(100, g_crewLoyal[i] + 20); ExtrasSave(); }
void LoyaltyRemoved(int i) {
    for (int j = i; j + 1 < corner::kMaxCrew; ++j) g_crewLoyal[j] = g_crewLoyal[j + 1];
    g_crewLoyal[corner::kMaxCrew - 1] = 60;
    ExtrasSave();
}
const char* LoyaltyWord(int v) { return v >= 80 ? "RIDE OR DIE" : v >= 55 ? "SOLID" : v >= 30 ? "SHAKY" : "SNAKE"; }

// ---- every minute ------------------------------------------------------------------------------------------
void ExtrasMinute() {
    FitDemand();
    for (auto& t : g_demand)
        for (int& v : t) v = std::min(100, v + 2);
    static int loyalTick = 0;
    if (++loyalTick >= 5) {  // time on the team builds loyalty, up to SOLID; promotions take it higher
        loyalTick = 0;
        for (int i = 0; i < g_set.crewCount && i < corner::kMaxCrew; ++i)
            if (g_crewLoyal[i] < 70) ++g_crewLoyal[i];
    }
    if (++g_tipMinutes >= 15 && !g_set.turf.empty()) {  // a hot tip: where demand is highest
        g_tipMinutes = 0;
        int bt = -1, bp = 0, best = -1;
        for (std::size_t t = 0; t < g_set.turf.size() && t < g_demand.size(); ++t)
            for (int p = 0; p < corner::ProductCount; ++p)
                if (g_set.stash[p] > 0 && g_demand[t][p] > best) { best = g_demand[t][p]; bt = static_cast<int>(t); bp = p; }
        if (bt >= 0 && best >= 85)
            PhoneText("Street", Fmt("%s is starving for %s right now. Prices up.", g_set.turf[bt].name.c_str(), g_set.rules[bp].name), 8000);
    }
    ExtrasSave();
}

// Every frame from the main loop: load once, check natives once you're in the world.
void ExtrasTick() {
    if (!g_extrasLoaded) ExtrasLoad();
    if (g_nativeMissing < 0 && Valid(g_me)) NativeCheck();
    static std::size_t inboxSaved = 0;
    if (g_inboxAdded != inboxSaved) { inboxSaved = g_inboxAdded; ExtrasSave(); }
}

// ---- 10. car meet rep --------------------------------------------------------------------------------------
int MeetRepNeeded(int bet) { return bet >= 20000 ? 15 : bet >= 5000 ? 8 : bet >= 2000 ? 3 : 0; }
void MeetRepAdd(int n, const char* why) {
    const int before = g_meetRep;
    g_meetRep += n;
    for (int bet : {2000, 5000, 20000})
        if (before < MeetRepNeeded(bet) && g_meetRep >= MeetRepNeeded(bet))
            Help(Fmt("~g~Meet rep %d.~s~ %s races are open to you now.", g_meetRep, Money(bet).c_str()), 5000);
    Log(Fmt("corner: meet rep +%d (%s) -> %d", n, why, g_meetRep).c_str());
    ExtrasSave();
}

// ---- capture a prop from the world: stand next to it (lean in a house, a bag on a table) --------------------------
// Every object within 4 m goes to shvi.log with its model key; the nearest becomes that product's hand prop.
std::uint64_t NearestObjectModel(bool logAll) {
    static std::vector<Ref> all(2048);
    const int n = shvi::world_get_all(SHVI_ENTITY_OBJECT, all.data(), static_cast<int>(all.size()));
    std::uint64_t best = 0;
    float bd = 4.0f;
    int seen = 0;
    for (int i = 0; i < n && i < static_cast<int>(all.size()); ++i) {
        const Ref r = all[i];
        if (!Valid(r)) continue;
        bool ours = false;
        for (const LiveProp& lp : g_props) ours = ours || lp.obj.lo == r.lo;
        if (ours) continue;
        const float d = Dist(A::GET_ENTITY_COORDS(r, false), g_pos);
        if (d > 4.0f) continue;
        const std::uint64_t m = ModelOf(r);
        if (logAll) Log(Fmt("corner: object near you: model 0x%016llX at %.1f m", static_cast<unsigned long long>(m), d).c_str());
        ++seen;
        if (d < bd && m) { bd = d; best = m; }
    }
    if (logAll) Help(Fmt("%d objects within 4 m written to shvi.log (model keys).", seen), 3000);
    return best;
}
void CaptureProp(int p) {
    if (!Valid(g_me)) return;
    const std::uint64_t m = NearestObjectModel(true);
    if (!m) { Help("Nothing within 4 m. Stand right next to it.", 3000); return; }
    g_propOverride[p] = m;
    ExtrasSave();
    Log(Fmt("corner: %s prop is now model 0x%016llX", g_set.rules[p].name, static_cast<unsigned long long>(m)).c_str());
    Help(Fmt("~g~%s prop captured.~s~ Holding it now to test; deals use it from here on.", g_set.rules[p].name), 4000);
    g_propsOff = false;
    DropProp(HoldProp(m, g_me), 4000);
}

// ---- 3. debug page and 8. inbox page ----------------------------------------------------------------------
// Debug: every running game script (by hash) plus where you stand. Press at the studio mic, then outside:
// the script only in the first dump runs the studio.
void LogScriptsHere() {
    if (!Valid(g_me)) return;
    const Vec3 p = A::GET_ENTITY_COORDS(g_me, false);
    const int interior = Has("GET_INTERIOR_FROM_ENTITY") ? A::GET_INTERIOR_FROM_ENTITY(g_me) : -1;
    const unsigned room = Has("GET_ROOM_KEY_FROM_ENTITY") ? A::GET_ROOM_KEY_FROM_ENTITY(g_me) : 0u;
    Log(Fmt("corner: scripts dump at %.2f,%.2f,%.2f heading %.1f interior %d room 0x%08X", p.x, p.y, p.z,
            A::GET_ENTITY_HEADING(g_me), interior, room).c_str());
    int n = 0;
    if (Has("SCRIPT_THREAD_ITERATOR_RESET") && Has("SCRIPT_THREAD_ITERATOR_GET_NEXT_THREAD_ID") && Has("_GET_HASH_OF_THREAD")) {
        A::SCRIPT_THREAD_ITERATOR_RESET();
        for (int id = A::SCRIPT_THREAD_ITERATOR_GET_NEXT_THREAD_ID(); id > 0 && n < 400; id = A::SCRIPT_THREAD_ITERATOR_GET_NEXT_THREAD_ID(), ++n)
            Log(Fmt("corner:   script thread %d hash 0x%08X", id, A::_GET_HASH_OF_THREAD(id)).c_str());
    }
    Help(Fmt("~g~Logged %d running scripts~s~ and your spot (interior %d). Do it once at the mic and once outside.", n, interior), 5000);
}

// Debug: which bone id is the right hand on this build? Logs each candidate's index and where it sits
// relative to you (right/forward/up in meters). A hand hangs ~0.2-0.4 m to the side, ~0.1-0.3 m below the hips.
void TestHandBones() {
    if (!Valid(g_me)) return;
    const Vec3 c = A::GET_ENTITY_COORDS(g_me, false);
    const float h = A::GET_ENTITY_HEADING(g_me) * 3.14159265f / 180.0f;
    const float fx = -std::sin(h), fy = std::cos(h), rx = std::cos(h), ry = std::sin(h);
    auto show = [&](const char* what, int idx) {
        if (idx < 0) { Log(Fmt("corner: hand test: %s -> index %d (none)", what, idx).c_str()); return; }
        const Vec3 p = A::GET_WORLD_POSITION_OF_ENTITY_BONE(g_me, idx);
        const float dx = p.x - c.x, dy = p.y - c.y;
        Log(Fmt("corner: hand test: %s -> index %d at right %.2f fwd %.2f up %.2f", what, idx, dx * rx + dy * ry, dx * fx + dy * fy, p.z - c.z).c_str());
    };
    const int ids[] = {57005, 28422, 18905, 60309, 64729, 6286, 26610, 58866};
    for (int id : ids) show(Fmt("bone id %d", id).c_str(), A::GET_PED_BONE_INDEX(g_me, id));
    const char* names[] = {"SKEL_R_Hand", "PH_R_Hand", "skel_r_hand", "ph_r_hand", "IK_R_Hand", "SKEL_L_Hand"};
    if (Has("GET_ENTITY_BONE_INDEX_BY_NAME"))
        for (const char* n : names) show(n, A::GET_ENTITY_BONE_INDEX_BY_NAME(g_me, static_cast<int>(Joaat(n))));
    Help("~g~Hand test logged.~s~ Stand still with empty hands when you press it. Send me the shvi.log lines.", 5000);
}

// Debug: try the unnamed natives that might draw a road route (research\gps_route.md). One try per press,
// on the current GPS target (or a point 300 m ahead). Logs the waypoint/route readouts before and after.
void GpsProbe() {
    static int step = 0;
    static int blip = 0;
    if (!Valid(g_me) || shvi::script_owner_tick() != SHVI_OK) { Help("Try again in a second.", 2000); return; }
    Vec3 at = g_lr.track >= 0 ? g_lr.trackAt : g_pos;
    if (g_lr.track < 0) { const float h = A::GET_ENTITY_HEADING(g_me) * 3.14159265f / 180.0f; at.x -= std::sin(h) * 300.0f; at.y += std::cos(h) * 300.0f; }
    auto E = [](const char* n) { return shvi::sdk::EngineHash(n); };
    auto readout = [&](const char* when) {
        const bool wp = shvi::native_exists(E("IS_WAYPOINT_ACTIVE")) && shvi::invoke<bool>(E("IS_WAYPOINT_ACTIVE"));
        const bool found = shvi::native_exists(E("GET_GPS_BLIP_ROUTE_FOUND")) && shvi::invoke<bool>(E("GET_GPS_BLIP_ROUTE_FOUND"));
        const int len = shvi::native_exists(E("GET_GPS_BLIP_ROUTE_LENGTH")) ? shvi::invoke<int>(E("GET_GPS_BLIP_ROUTE_LENGTH")) : -1;
        Log(Fmt("corner: gps probe %d %s: waypoint %d, route found %d, length %d", step, when, wp, found, len).c_str());
    };
    if (!blip) blip = BlipAddAt(kBcGps, V(at.x, at.y, at.z != 0.0f ? at.z : g_pos.z));
    const char* names[] = {"_0x43D5F41AED047FF0", "_0xB8122E322D15FD34", "_0x432C7F795B63E048", "_0x054A6C54798FC8A8"};
    const int k = step % 4;
    if (!shvi::native_exists(E(names[k]))) { Log(Fmt("corner: gps probe %d: %s isn't there", step, names[k]).c_str()); ++step; return; }
    readout("before");
    if (k == 0) shvi::invoke<void>(E(names[0]), at.x, at.y, at.z, 0);
    else if (k == 1) Log(Fmt("corner: gps probe ret %d", shvi::invoke<bool>(E(names[1]), blip, true, 0)).c_str());
    else if (k == 2) Log(Fmt("corner: gps probe ret %d", shvi::invoke<bool>(E(names[2]), blip, true, false)).c_str());
    else Log("corner: gps probe 4 skipped (needs a Vector3 arg layout)");
    for (int t = 0; t < 30; ++t) shvi::wait(0);
    readout("after");
    Help(Fmt("~g~GPS probe %d (%s) done.~s~ Is there a purple route line on the minimap? Tell me which number.", k + 1, names[k]), 7000);
    ++step;
}

void BuildExtrasMenu(ui::Menu& m, ui::Page& settings, ui::Page& root) {
    ui::Page& dbg = m.AddPage("DEBUG / TEST");
    settings.Submenu("Debug / Test", dbg).Hint("Buttons for testing the risky parts. Each one writes what happened to shvi.log.");
    dbg.Button("Check Game Functions", [] { NativeCheck(); if (g_nativeMissing == 0) Help("~g~Every game function the mod uses is there.", 3000); })
        .Tag(g_nativeMissing < 0 ? "?" : g_nativeMissing == 0 ? "ALL OK" : Fmt("%d MISSING", g_nativeMissing), g_nativeMissing == 0 ? kGreen : kRed);
    dbg.Button("Fill Inventory", [] { FillInventory(); });
    dbg.Button("Props In Hand", [] { PropTestStart(); });
    dbg.Button("Money Probe (pays up to $800)", [] { MoneyProbe(); });
    dbg.Button("Test Hand Position", [] { TestHandBones(); })
        .Hint("Logs where each possible right-hand bone sits, so props can stay in hands. Stand still, empty hands.");
    dbg.Button("GPS Route Probe", [] { GpsProbe(); })
        .Hint("Tries one possible road-route call per press (1 to 4) on your GPS target. Watch the minimap for a route line.");
    dbg.Button("Log Scripts Here", [] { LogScriptsHere(); })
        .Hint("Writes every running game script and your exact spot to shvi.log. Press at the studio mic, then outside.");
    dbg.Button("Log Objects Near Me", [] { NearestObjectModel(true); })
        .Hint("Writes every object within 4 m to shvi.log with its model key. Send those lines to get them named.");
    for (int p = 0; p < corner::ProductCount; ++p)
        dbg.Button(Fmt("Capture Nearest Prop As %s", g_set.rules[p].name), [p] { CaptureProp(p); })
            .Tag(g_propOverride[p] ? "CUSTOM" : "DEFAULT", g_propOverride[p] ? kGold : kGrey)
            .Hint("Stand right next to the item (like the lean you saw in a house) and press. Small deals hand that over.");
    dbg.Button("Reset Captured Props", [] { for (auto& m : g_propOverride) m = 0; ExtrasSave(); Help("Props back to defaults.", 2500); g_dirty = true; });
    dbg.Button("Write Inventory To Log", [] { if (Valid(g_me)) LogInventory(g_me); Help("Written to shvi.log.", 2000); });
    dbg.Button(g_meetForce ? "Car Meet Forced On: YES" : "Car Meet Forced On: NO", [] { g_meetForce = !g_meetForce; g_dirty = true; })
        .Hint("Runs the car meet now, whatever the time. Cars appear once you're within 120 m of the spot.");
    dbg.Button("Max Heat (test undercovers)", [] { g_life.heat = 90.0f; Help("Heat set to 90%.", 2000); g_dirty = true; });
    dbg.Button("Cool Off", [] { g_life.heat = 0.0f; Help("Heat set to 0.", 2000); g_dirty = true; });

    ui::Page& inbox = m.AddPage("MESSAGES");
    root.Submenu("Phone Messages", inbox).Tag(g_inboxUnread ? Fmt("%d NEW", g_inboxUnread) : Fmt("%d", static_cast<int>(g_inbox.size())),
                                              g_inboxUnread ? kGold : kGrey);
    if (g_inboxUnread) inbox.Button("Mark All Read", [] { g_inboxUnread = 0; g_dirty = true; }).Tag(Fmt("%d NEW", g_inboxUnread), kGold);
    if (g_inbox.empty()) inbox.Button("No messages yet", [] {});
    for (auto it = g_inbox.rbegin(); it != g_inbox.rend(); ++it)
        inbox.Button(ui::FitText(it->sender + ": " + it->body, g_style.width * 0.95f, g_style.itemScale, ui::font::Regular, g_style), [] {})
            .Tag(it->when, kGrey).Hint(it->body);
}
