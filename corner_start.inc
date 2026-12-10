// corner_start.inc: "Getting Started", the guided first-time flow, plus the gas station list and the
// stand-and-press baggie prompt at any gas station. Included into corner_selling.cpp (same namespace),
// after the phone/progress/iPhone parts. Nothing here looks at the player model: Jason, Lucia, Tal KB or
// anyone else plays the same flow. The mod never teleports: every step only sets the GPS.
//
// Steps (derived from game state once a second, so reloads, deaths and model swaps can't strand it):
//   1 Go to Boobie at Jack of Hearts        -> within 35 m of him
//   2 Take the front from Boobie (F9 > Boobie) -> introStage reaches 3 (TakeFrontNow hands you the pound)
//   3 Drive to the nearest gas station      -> within 40 m of a known station / clerk (skipped if you have baggies)
//   4 Buy baggies (G / D-pad Right)         -> baggies > 0
//   5 Get to a hood block, open the corner  -> corner open
//   6 First sale, then pay Boobie back      -> units sold went up, then debt is 0 -> done

// ---- gas stations -----------------------------------------------------------------------------------------
// Built in: every gas station coordinate the repo has. As of this build that is one, scouted with F3
// (corner_scout.csv, category "Gas station"). More come from the live corner_scout.csv (any new F3 scout
// tagged Gas station counts right away), the stations you mark (F9 > Plugs & Supply > Crafting > Mark This Spot as a Gas
// Station) and any gas clerk the game has streamed in near you.
struct BuiltinGas { float x, y, z; };
constexpr BuiltinGas kBuiltinGas[] = {
    {-763.55f, 660.32f, 3.16f},  // corner_scout.csv 2026-12-09 02:04:10, Gas station, interior 00082001
};
std::atomic<bool> g_gasPrompt{false};    // standing at a station on foot: G / D-pad Right buys baggies
std::atomic<bool> g_keyGasBuy{false};

std::string GasLabel(const Vec3& at) {
    const int t = corner::TurfAt(g_set, at.x, at.y);
    if (t >= 0) return "Gas station in " + g_set.turf[t].name;
    static std::vector<MapEntry> cache;
    static int cacheAt = -100000;
    if (g_now - cacheAt > 30000 || g_now < cacheAt) { cache = MapEntries(); cacheAt = g_now; }
    float best = 700.0f;
    std::string nearName;
    for (const MapEntry& e : cache) {
        const float d = Dist(V(at.x, at.y, 0), V(e.at.x, e.at.y, 0));
        if (d < best && d > 1.0f) { best = d; nearName = e.name; }
    }
    return nearName.empty() ? std::string("Gas station") : "Gas station near " + nearName;
}

void AddGas(std::vector<GasStop>& v, const Vec3& at) {
    for (const GasStop& g2 : v)
        if (Dist(V(g2.at.x, g2.at.y, 0), V(at.x, at.y, 0)) < 30.0f) return;  // same station
    v.push_back({GasLabel(at), at});
}

// Cheap: checks once every 5 s whether the scout file or the marked list changed.
void GasListStep() {
    static int nextMs = -1;
    static long long scoutSize = -2;
    static std::size_t marked = static_cast<std::size_t>(-1);
    if (nextMs >= 0 && g_now < nextMs && g_now >= nextMs - 6000) return;
    nextMs = g_now + 5000;
    const std::string scout = PluginDir() + "corner_scout.csv";
    long long size = -1;
    WIN32_FILE_ATTRIBUTE_DATA fa;
    if (GetFileAttributesExA(scout.c_str(), GetFileExInfoStandard, &fa))
        size = (static_cast<long long>(fa.nFileSizeHigh) << 32) | fa.nFileSizeLow;
    if (size == scoutSize && marked == g_life.gasSpots.size()) return;
    scoutSize = size;
    marked = g_life.gasSpots.size();
    std::vector<GasStop> v;
    for (const BuiltinGas& b : kBuiltinGas) AddGas(v, V(b.x, b.y, b.z));
    int scouted = 0;
    if (FILE* f = std::fopen(scout.c_str(), "r")) {
        char line[512];
        while (std::fgets(line, sizeof(line), f)) {
            // when,category,x,y,z,heading,area,interior
            const char* c = std::strchr(line, ',');
            if (!c || std::strncmp(c + 1, "Gas station,", 12) != 0) continue;
            float x = 0, y = 0, z = 0;
            if (std::sscanf(c + 13, "%f,%f,%f", &x, &y, &z) == 3) { AddGas(v, V(x, y, z)); ++scouted; }
        }
        std::fclose(f);
    }
    for (const auto& sp : g_life.gasSpots) AddGas(v, V(sp.x, sp.y, sp.z));
    g_gasList.swap(v);
    Log(Fmt("corner: gas stations known: %d (built-in %d, scouted rows %d, marked %d)", static_cast<int>(g_gasList.size()),
            static_cast<int>(sizeof(kBuiltinGas) / sizeof(kBuiltinGas[0])), scouted, static_cast<int>(g_life.gasSpots.size())).c_str());
}

// The nearest known station (list or a streamed-in clerk). False when none is known.
bool NearestGas(GasStop* out) {
    float best = 1e9f;
    bool found = false;
    for (const GasStop& g2 : g_gasList) {
        const float d = Dist(V(g_pos.x, g_pos.y, 0), V(g2.at.x, g2.at.y, 0));
        if (d < best) { best = d; *out = g2; found = true; }
    }
    if (g_clerkSeen && Dist(g_pos, g_clerkAt) < best) { *out = GasStop{"Gas station (clerk nearby)", g_clerkAt}; found = true; }
    return found;
}
bool GasListNear(float r) {
    for (const GasStop& g2 : g_gasList)
        if (Dist(g_pos, g2.at) < r) return true;
    return false;
}
// How far you are from the register. With a clerk streamed in, only the clerk counts (the prompt used to show
// anywhere in the store: 12 m from the station's point). No clerk: the station's own point, much tighter.
float GasPromptDist() {
    if (g_clerkSeen) return Dist(g_pos, g_clerkAt);
    float best = 1e9f;
    for (const GasStop& g2 : g_gasList) best = std::min(best, Dist(g_pos, g2.at));
    return best + 8.0f;  // station points are rough: must be within 4 m of one (12 - 8)
}

// ---- the studio: the booth in the Jack of Hearts club (scouted 2026-12-09, interior 00044F01) -------------
constexpr float kStudioX = -684.52f, kStudioY = 1199.86f, kStudioZ = 6.64f;
std::atomic<bool> g_atStudio{false};
int g_studioNextMs = 0;  // one track every few minutes
void RecordTrack() {
    if (g_studioNextMs && g_now < g_studioNextMs) {
        Help(Fmt("~y~Your voice is shot.~s~ Record again in %d min.", (g_studioNextMs - g_now) / 60000 + 1), 3500);
        return;
    }
    g_studioNextMs = g_now + 8 * 60000;
    const int rep = 2 + std::rand() % 3;
    const int pay = 250 + std::rand() % 500 + corner::Level(g_set) * 10;
    g_set.rep += rep;
    g_set.earnings += pay;
    PushWallet();
    Changed();
    g_saveDue = true;
    Log(Fmt("corner: studio: recorded a track, +%d rep, +$%d", rep, pay).c_str());
    Help(Fmt("~g~Track recorded.~s~ +%d rep, %s from streams. Next session in 8 min.", rep, Money(pay).c_str()), 6000);
}

// Every 100 ms: is the stand-and-press prompt up? It yields to the LT target menu, the hand-off check, a meet
// prompt, the menu, the inventory and the phone (they own G / D-pad Right while they're up).
void GasPromptStep() {
    bool up = Valid(g_me) && !A::IS_PED_DEAD_OR_DYING(g_me, true) && !A::IS_PED_IN_ANY_VEHICLE(g_me, false, false, false) &&
              !g_pitchUp && !(g_sc.active && g_sc.result == 0) && !g_meetPrompt && !(g_menu && g_menu->IsOpen()) && !g_inv.open &&
              !IPhoneOpen() && g.buyer.state == BuyerState::None;
    const bool studio = up && Dist(g_pos, V(kStudioX, kStudioY, kStudioZ)) < 3.5f;
    up = up && (studio || GasPromptDist() <= (g_clerkSeen ? 3.5f : 12.0f));  // at the register only
    g_atStudio = studio;
    g_gasPrompt = up;
    if (!up) { g_keyGasBuy = false; return; }
    if (!g_keyGasBuy.exchange(false)) return;
    if (studio) { RecordTrack(); return; }
    g_lr.atGas = true;
    PullWallet();
    if (g_set.earnings < kRaw[1].price) {
        Help(Fmt("~r~Baggies are %s. You have %s.~s~~n~Get cash: Boobie puts $50 on your tab at the pickup, or drop product off with him (F9 > Plugs & Supply > Boobie).",
                 Money(kRaw[1].price).c_str(), Money(g_set.earnings).c_str()), 7000);
        return;
    }
    BuyRaw(1, 1);
}

// ---- the guide ---------------------------------------------------------------------------------------------
struct GuideRun {
    bool init = false;
    int step = 0;        // 0 none, 1..6, 7 = step 6's pay-back half
    int prev = 0;
    int best = 0;        // furthest step reached this session: "Step done" shows once per step
    bool outOfStock = false;
    bool gpsPending = false;  // step 3 began with no station known: route once one is
    bool hasTarget = false;
    Vec3 target{};
    std::string targetName;
    std::vector<std::string> lines;  // goal + how, wrapped once a second
} g_gd;

std::string KeyLabel(std::uint32_t vk) {
    if (vk >= 0x70 && vk <= 0x87) return Fmt("F%d", static_cast<int>(vk - 0x6F));
    if (vk >= 0x30 && vk <= 0x5A) return std::string(1, static_cast<char>(vk));
    if (vk == 0x21) return "Page Up";
    if (vk == 0x22) return "Page Down";
    return Fmt("key 0x%02X", vk);
}

const char* ModelLabel(std::uint64_t m) {
    if (SameModel(m, kModelDreQuan)) return "Tal KB";
    if (SameModel(m, kModelJason)) return "Jason";
    const char* n = PedNameOf(m);
    return n ? n : "unknown model";
}

bool NearestHood(Vec3* at, std::string* name) {
    float best = 1e9f;
    bool found = false;
    for (const corner::Turf& t : g_set.turf) {
        if (t.kind != corner::TurfKind::Hood) continue;
        const float d = Dist(V(g_pos.x, g_pos.y, 0), V(t.x, t.y, 0));
        if (d < best) { best = d; *at = V(t.x, t.y, 0.0f); *name = t.name; found = true; }
    }
    return found;
}

void GuideGps() {
    if (!g_gd.hasTarget || g_life.run) return;  // a delivery run keeps its own GPS
    if (g_lr.track >= 0 && g_lr.trackName == g_gd.targetName) return;
    if (Dist(V(g_pos.x, g_pos.y, 0), V(g_gd.target.x, g_gd.target.y, 0)) < 40.0f) return;  // already there
    SetGps(g_gd.targetName, g_gd.target);
}

int GuideCompute() {
    if (g_set.introStage < 3) return PlugDist() > 35.0f ? 1 : 2;
    if (g_set.rep <= g_life.guideRep0) {
        if (NeedsBag(g.product) && g_kit.raw[1] <= 0) {
            GasStop gs;
            const bool close = g_gasPrompt || (NearestGas(&gs) && Dist(V(g_pos.x, g_pos.y, 0), V(gs.at.x, gs.at.y, 0)) <= 40.0f);
            return close ? 4 : 3;
        }
        return g.open ? 6 : 5;
    }
    return g_set.debt > 0 ? 7 : 8;  // 8: finished
}

void GuideText(int step) {
    if (g_life.guideTexted >= step) return;
    g_life.guideTexted = step;
    switch (step) {
        case 3: Text("You need baggies before you sell anything. Every sale goes out in one. Nearest gas station's on your GPS, 100 for $25."); break;
        case 5: Text(Fmt("Bet, you got bags. Now hit the block, it's on your GPS. Press %s (or hold R3 + D-pad Up) to open up.",
                         KeyLabel(g_set.keyToggle).c_str()).c_str()); break;
        case 6: Text("You open. Stand still and let 'em come to you, or step to somebody (aim LT) and sell."); break;
        case 7: Text(Fmt("That's your first sale. Now bring me my %s. F9 > Plugs & Supply > Boobie > Pay What You Owe, in person.",
                         Money(g_set.debt).c_str()).c_str()); break;
        case 8: Text("We square. That's how it go. Keep it moving and come see me when you need more."); break;
        default: break;
    }
}

void GuideLines() {
    std::string goal, how;
    const std::string corner = KeyLabel(g_set.keyToggle);
    g_gd.hasTarget = false;
    switch (g_gd.step) {
        case 1:
            goal = "Go meet Boobie at Jack of Hearts.";
            how = "Follow the route on your minimap and the BOOBIE name tag. Drive there yourself.";
            g_gd.hasTarget = true; g_gd.target = PlugPos(); g_gd.targetName = "Boobie (Jack of Hearts)";
            break;
        case 2:
            goal = "Get the front from Boobie.";
            how = Fmt("Walk right up to him (within %.0f m), then open F9 > Boobie > Take The Front.", g_set.plugRadius);
            g_gd.hasTarget = true; g_gd.target = PlugPos(); g_gd.targetName = "Boobie (Jack of Hearts)";
            break;
        case 3: {
            GasStop gs;
            goal = "Get baggies at a gas station. Every sale needs a baggie.";
            if (NearestGas(&gs)) {
                how = "Follow the GPS to " + gs.name + ". 100 baggies cost " + Money(kRaw[1].price) + ".";
                g_gd.hasTarget = true; g_gd.target = gs.at; g_gd.targetName = gs.name;
            } else {
                how = "No gas station known yet: drive to any one. At it, use F9 > Plugs & Supply > Crafting > Mark This Spot as a Gas Station.";
            }
            break;
        }
        case 4: {
            GasStop gs;
            goal = Fmt("Buy 100 baggies for %s.", Money(kRaw[1].price).c_str());
            how = g_gasPrompt ? "Press G (keyboard) / D-pad Right (controller) now."
                              : "Walk up to the store (within 12 m) on foot, then press G / D-pad Right. Or aim LT at the clerk.";
            if (NearestGas(&gs)) { g_gd.hasTarget = true; g_gd.target = gs.at; g_gd.targetName = gs.name; }
            break;
        }
        case 5: {
            std::string hood;
            const int t = TurfHere();
            if (g_gd.outOfStock) {
                goal = "You lost what was on you. Get more from Boobie.";
                how = "At Jack of Hearts: F9 > Plugs & Supply > Boobie. Pay What You Owe first if he asks, then buy.";
                g_gd.hasTarget = true; g_gd.target = PlugPos(); g_gd.targetName = "Boobie (Jack of Hearts)";
            } else if ((t >= 0 || g_set.sellAnywhere) && !WithPlug()) {  // not in front of Boobie: he won't have it
                goal = "Open your corner right here.";
                how = Fmt("On foot, press %s (keyboard) / hold R3 + D-pad Up (controller).", corner.c_str());
            } else {
                goal = "Go to a hood block.";
                how = Fmt("Follow the GPS. There, on foot: %s / hold R3 + D-pad Up opens your corner.", corner.c_str());
                Vec3 at;
                if (NearestHood(&at, &hood)) { g_gd.hasTarget = true; g_gd.target = at; g_gd.targetName = hood; }
            }
            break;
        }
        case 6:
            if (g_gd.outOfStock) {
                goal = "You're out of product. Get more from Boobie.";
                how = "At Jack of Hearts: F9 > Plugs & Supply > Boobie. Pay What You Owe first if he asks, then buy.";
                g_gd.hasTarget = true; g_gd.target = PlugPos(); g_gd.targetName = "Boobie (Jack of Hearts)";
            } else {
                goal = "Make your first sale.";
                how = "Stay put, buyers walk up. Or aim LT at someone, pick Sell, press G / D-pad Right.";
            }
            break;
        case 7:
            goal = Fmt("Pay Boobie %s back.", Money(g_set.debt).c_str());
            how = "At Jack of Hearts: F9 > Plugs & Supply > Boobie > Pay What You Owe.";
            g_gd.hasTarget = true; g_gd.target = PlugPos(); g_gd.targetName = "Boobie (Jack of Hearts)";
            break;
        default: break;
    }
    const float k = TS(), w = std::min(0.26f * k, 0.40f), scale = 0.25f * k;
    ui::Color tint{};
    g_gd.lines = ToastLines(goal, w - 0.02f, scale * 1.08f, &tint);
    const std::size_t goalN = g_gd.lines.size();
    for (const std::string& s : ToastLines("HOW: " + how, w - 0.02f, scale, &tint)) g_gd.lines.push_back(s);
    g_gd.lines.insert(g_gd.lines.begin(), Fmt("%zu", goalN));  // first entry: how many goal lines (bold)
}

// ---- Start New Life without restarting the game -----------------------------------------------------------
std::atomic<bool> g_newLifeDue{false};
void ReadPluginKeys(const char* path);
// Moves every save file into plugins\zoelife\newlife-backup\<time>. Settings (zoelife.ini) and turf stay.
// True only if every save file that exists was moved (nothing may be saved over otherwise).
// M0's protagonist-swap.ini: next to the exe, or one or two folders up (Larp\bin\larp.exe -> Larp\M0ModMenu).
std::string PswapIni();
std::string M0SwapPath() {
    {   // the Protagonist Swap Mod (Larp\mods) uses the same keys and re-reads its ini every second
        const std::string p = PswapIni();
        if (!p.empty()) return p;
    }
    char exe[MAX_PATH] = {};
    GetModuleFileNameA(nullptr, exe, MAX_PATH);
    std::string dir = exe;
    for (int up = 0; up < 3; ++up) {
        const auto cut = dir.find_last_of('\\');
        if (cut == std::string::npos) break;
        dir.resize(cut);
        const std::string p = dir + "\\M0ModMenu\\trainer\\protagonist-swap.ini";
        if (GetFileAttributesA(p.c_str()) != INVALID_FILE_ATTRIBUTES) return p;
    }
    return {};
}
// "key = value" with exactly this key (not jason_look_x), leading spaces allowed.
bool M0KeyIs(const std::string& line, const char* key, std::string* value) {
    std::size_t i = line.find_first_not_of(" \t");
    if (i == std::string::npos || line.compare(i, std::strlen(key), key) != 0) return false;
    i += std::strlen(key);
    i = line.find_first_not_of(" \t", i);
    if (i == std::string::npos || line[i] != '=') return false;
    if (value) { *value = corner::Trim(line.substr(i + 1)); if (!value->empty() && value->back() == '\r') value->pop_back(); *value = corner::Trim(*value); }
    return true;
}
bool M0ReadAll(const std::string& path, std::string* text) {
    std::FILE* f = std::fopen(path.c_str(), "rb");
    if (!f) return false;
    char buf[4096]; std::size_t n;
    while ((n = std::fread(buf, 1, sizeof buf, f)) > 0) text->append(buf, n);
    std::fclose(f);
    return true;
}
// The menu shows what M0 has now.
void M0ReadSwap(int* look, bool* wardrobe) {
    const std::string path = M0SwapPath();
    std::string text;
    if (path.empty() || !M0ReadAll(path, &text)) return;
    std::size_t pos = 0;
    while (pos < text.size()) {
        std::size_t e = text.find('\n', pos); if (e == std::string::npos) e = text.size();
        const std::string line = text.substr(pos, e - pos);
        std::string v;
        if (M0KeyIs(line, "jason_look", &v)) *look = std::clamp(std::atoi(v.c_str()), 0, 3);
        else if (M0KeyIs(line, "jason_wardrobe", &v)) *wardrobe = v == "on";
        pos = e + 1;
    }
}
// Rewrites one key (jason_look or jason_wardrobe) and leaves every other line alone; adds it if missing.
void M0WriteKey(const char* key, const std::string& value) {
    const std::string path = M0SwapPath();
    std::string text;
    if (path.empty() || !M0ReadAll(path, &text)) { Help("M0's settings file wasn't found (M0ModMenu > trainer > protagonist-swap.ini).", 4000); return; }
    std::string out;
    bool done = false;
    std::size_t pos = 0;
    while (pos < text.size()) {
        std::size_t e = text.find('\n', pos); if (e == std::string::npos) e = text.size();
        std::string line = text.substr(pos, e - pos);
        if (!done && M0KeyIs(line, key, nullptr)) {
            const bool cr = !line.empty() && line.back() == '\r';
            line = std::string(key) + " = " + value + (cr ? "\r" : "");
            done = true;
        }
        out += line; if (e < text.size()) out += '\n';
        pos = e + 1;
    }
    if (!done) { if (!out.empty() && out.back() != '\n') out += "\r\n"; out += std::string(key) + " = " + value + "\r\n"; }
    const std::string tmp = path + ".zoelife.tmp";
    std::FILE* f = std::fopen(tmp.c_str(), "wb");
    if (!f) { Help("Couldn't write M0's settings.", 3000); return; }
    const bool ok = std::fwrite(out.data(), 1, out.size(), f) == out.size();
    std::fclose(f);
    if (!ok || !MoveFileExA(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING)) {
        DeleteFileA(tmp.c_str());
        Help("Couldn't write M0's settings.", 3000);
        return;
    }
    Log(Fmt("corner: swap ini (%s): %s = %s", path.c_str(), key, value.c_str()).c_str());
    if (!PswapIni().empty())
        Help(Fmt("~g~Saved:~s~ %s = %s. Applies in a second%s.", key, value.c_str(),
                 std::strcmp(key, "jason_wardrobe") == 0 ? "; save and load once before the wardrobe works" : ""), 4500);
    else
        Help(Fmt("~g~Saved to M0:~s~ %s = %s. Restart the game to apply.", key, value.c_str()), 4500);
}


bool MoveSavesAside(const std::string& dir) {
    SYSTEMTIME t; GetLocalTime(&t);
    const std::string root = dir + "zoelife\\newlife-backup";
    const std::string bak = root + "\\" + Fmt("%04d-%02d-%02d_%02d-%02d-%02d", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
    CreateDirectoryA((dir + "zoelife").c_str(), nullptr);
    CreateDirectoryA(root.c_str(), nullptr);
    CreateDirectoryA(bak.c_str(), nullptr);
    static const char* const kSaves[] = {"zoelife_save.ini", "zoelife_save.ini.bak", "zoelife_life.ini", "zoelife_life.ini.bak", "corner_phone.ini",
                                         "corner_meet.ini", "corner_extras.ini", "zoelife_spots.txt", "zoelife_blips.ini"};
    int moved = 0, failed = 0;
    for (const char* n : kSaves) {
        const std::string from = dir + n;
        if (GetFileAttributesA(from.c_str()) == INVALID_FILE_ATTRIBUTES) continue;
        if (MoveFileExA(from.c_str(), (bak + "\\" + n).c_str(), MOVEFILE_COPY_ALLOWED | MOVEFILE_REPLACE_EXISTING)) ++moved;
        else { ++failed; Log(Fmt("corner: new life: couldn't move %s (error %lu)", n, GetLastError()).c_str()); }
    }
    Log(Fmt("corner: new life: %d save file(s) moved to %s, %d failed", moved, bak.c_str(), failed).c_str());
    return failed == 0;
}
void GuideStart(bool announce);
// Script thread: back up the saves, reset the mod's state to a fresh start and redraw the map.
void SendCrewHome();
void EndMeet();
void NewLifeNow() {
    g_newLifeDue = false;
    const std::string dir = PluginDir();
    SaveNow();  // the old life, complete, is what gets backed up
    if (!MoveSavesAside(dir)) {
        Help("~r~Couldn't back up your save~s~, so New Life was cancelled. Nothing was reset. Details in shvi.log.", 8000);
        return;
    }
    // Let go of everything the old life had out in the world first.
    SendCrewHome();
    EndMeet();
    StopGps();
    ip::PinsDrop();
    g_set = corner::Settings{};
    corner::Load(g_set, g_settingsPath.c_str());
    corner::LoadTurf(g_set, g_turfPath.c_str());
    g_set.saveVersion = 3;
    g_set.allowTeleport = false;
    g_life = Life{};
    LifeInit();
    ip::g = ip::Phone{};
    ip::Load();
    ip::ScoutLoad();
    ip::g_ch = ip::ChirpState{};
    // extras / meet state the old life saved
    g_inbox.clear();
    g_inboxUnread = 0;
    for (int& v : g_crewLoyal) v = 0;
    g_meetRep = 0;
    g_demand.clear();
    for (auto& o : g_propOverride) o = 0;
    g_extrasLoaded = false;
    for (auto& c : g_meet.cars) MeetRelease(c, true);
    g_meet = decltype(g_meet){};
    ReadPluginKeys(g_settingsPath.c_str());
    BlipLoad(dir + "zoelife_blips.ini");
    corner::Clamp(g_set);
    GuideStart(false);
    Changed();
    SaveNow();
    BlipApplyAll();
    Log("corner: new life started in game");
    Help("~g~New life.~s~ Fresh start: the Getting Started guide is on. Your old save is in plugins\\zoelife\\newlife-backup.", 9000);
}

void GuideStart(bool announce) {
    g_life.guideOn = true;
    g_life.guideDone = false;
    // "first sale" = units sold goes up from here; someone who already sold has done that step (re-enable skips it)
    g_life.guideRep0 = g_set.introStage >= 3 && g_set.rep > 0 ? g_set.rep - 1 : g_set.rep;
    g_life.guideTexted = g_set.introStage >= 1 ? 2 : 0;
    g_gd.prev = 0;
    g_gd.best = 0;
    LifeSave();
    if (announce) Help("~y~Getting Started~s~ guide is on: follow the card at the top left.~n~F9 > Street > Getting Started to skip it.", 7000);
}

// Once a second.
void GuideTick() {
    if (!Valid(g_me)) return;
    {   // which character: logged on change only (the flow never depends on it)
        static std::uint64_t last = 0;
        const std::uint64_t m = ModelOf(g_me);
        if (m && !SameModel(m, last)) {
            Log(Fmt("corner: guide: player model 0x%016llX (%s)", static_cast<unsigned long long>(m), ModelLabel(m)).c_str());
            last = m;
        }
    }
    if (!g_gd.init) {
        g_gd.init = true;
        if (g_life.guideRep0 > g_set.rep) g_life.guideRep0 = g_set.rep;  // the save fell back to an older .bak
        if (!g_life.guideSeen) {  // no guide line in the save yet: new save, or an older one
            g_life.guideSeen = true;
            if (g_set.introStage < 3 || g_set.rep == 0) GuideStart(true);  // new, or never finished: offer it once
            else { g_life.guideOn = true; g_life.guideDone = true; LifeSave(); }
        }
        Log(Fmt("corner: guide %s (intro stage %d, sold %d, baggies %d)", !g_life.guideOn ? "off" : g_life.guideDone ? "done" : "on",
                g_set.introStage, g_set.rep, g_kit.raw[1]).c_str());
    }
    if (!g_life.guideOn || g_life.guideDone) { g_gd.step = 0; return; }
    if (A::IS_PED_DEAD_OR_DYING(g_me, true) || g_lr.down) { g_gd.step = 0; return; }  // back up first, then recompute
    int s = GuideCompute();
    int have = 0;
    for (int q = 0; q < corner::ProductCount; ++q) have += g_set.stash[q];
    g_gd.outOfStock = (s == 5 || s == 6) && g_set.stash[g.product] <= 0 && have <= 0;
    if (s == 8) {
        g_life.guideDone = true;
        g_gd.step = 0;
        GuideText(8);
        Help("~g~Getting Started done.~s~ You're in business. F9 has everything else.", 6000);
        Log("corner: guide finished");
        LifeSave();
        g_dirty = true;
        return;
    }
    g_gd.step = s;
    GuideLines();
    if (s != g_gd.prev) {
        if (g_gd.prev > 0 && s > g_gd.prev && s > g_gd.best)
            Help(Fmt("~g~Step %d done.~s~ Next: %s", std::min(g_gd.prev, 6), g_gd.lines.size() > 1 ? g_gd.lines[1].c_str() : ""), 4000);
        Log(Fmt("corner: guide step %d -> %d", g_gd.prev, s).c_str());
        GuideText(s);
        GuideGps();
        g_gd.gpsPending = s == 3 && !g_gd.hasTarget;
        g_gd.prev = s;
        g_gd.best = std::max(g_gd.best, s);
        g_life.guideStep = s;
        LifeSave();
        g_dirty = true;
    } else if (g_gd.gpsPending && g_gd.hasTarget) {
        GuideGps();  // no station was known when the step began: route as soon as one is
        g_gd.gpsPending = false;
    }
}

// Every frame, cheap: the card and the gas prompt.
void DrawGuide(ui::Backend& b) {
    const float k = TS();
    auto text = [&](const std::string& s, float x, float y, float sc, int f, ui::Color c, ui::Align al = ui::Align::Left) {
        ui::DrawCmd t; t.kind = ui::DrawCmd::Text; t.x = x; t.y = y; t.text = s; t.scale = sc; t.font = f; t.color = c; t.align = al; b.Draw(t);
    };
    if (g_gasPrompt && g_atStudio && !(g_sc.active || g_prog.on)) {
        const float sc = 0.30f * k, h = 0.032f * k, w = 0.36f, y = 0.66f;
        RRect(b, 0.5f - w / 2, y, w, h, 0.01f, {12, 12, 16, 220});
        text("G / D-pad Right: Record a track", 0.5f, y + h * 0.18f, sc, ui::font::Bold, ui::Color{253, 224, 71, 255}, ui::Align::Center);
    } else if (g_gasPrompt && !(g_sc.active || g_prog.on)) {
        const bool big = g_gd.step == 4;
        const std::string s = big ? Fmt("Press G (keyboard) / D-pad Right (controller) to buy 100 baggies for %s", Money(kRaw[1].price).c_str())
                                  : Fmt("G / D-pad Right: Buy 100 baggies (%s)   -   Soda and Candy (%s): aim LT at the clerk",
                                        Money(kRaw[1].price).c_str(), Money(kRaw[4].price).c_str());
        const float sc = (big ? 0.34f : 0.25f) * k, h = (big ? 0.036f : 0.026f) * k, w = big ? 0.50f : 0.44f, y = 0.66f;
        RRect(b, 0.5f - w / 2, y, w, h, 0.01f, {12, 12, 16, static_cast<std::uint8_t>(big ? 230 : 200)});
        text(s, 0.5f, y + h * 0.18f, sc, big ? ui::font::Bold : ui::font::Regular, big ? ui::Color{253, 224, 71, 255} : ui::Color{235, 235, 240, 255},
             ui::Align::Center);
    }
    if (g_gd.step <= 0 || g_gd.lines.size() < 2) return;
    const float w = std::min(0.26f * k, 0.40f), pad = 0.007f * k, scale = 0.25f * k, lineH = 0.019f * k, x = 0.012f, y = 0.025f;
    const std::size_t goalN = static_cast<std::size_t>(std::atoi(g_gd.lines[0].c_str()));
    const std::size_t n = g_gd.lines.size() - 1;
    const float h = pad * 2 + lineH * static_cast<float>(n + 1 + (g_gd.hasTarget ? 1 : 0));
    RRect(b, x, y, w, h, 0.01f, {14, 14, 18, 215});
    RRect(b, x + 0.003f, y + 0.006f, 0.0026f, h - 0.012f, 0.003f, {253, 186, 116, 255});
    float ty = y + pad;
    text(Fmt("GETTING STARTED  -  Step %d of 6", std::min(g_gd.step, 6)), x + 0.011f, ty, scale * 0.92f, ui::font::Bold, {253, 186, 116, 255});
    ty += lineH;
    for (std::size_t i = 1; i <= n; ++i, ty += lineH)
        text(g_gd.lines[i], x + 0.011f, ty, i <= goalN ? scale * 1.08f : scale, i <= goalN ? ui::font::Bold : ui::font::Regular,
             i <= goalN ? ui::Color{255, 255, 255, 255} : ui::Color{205, 205, 212, 255});
    if (g_gd.hasTarget) {
        const float d = Dist(V(g_pos.x, g_pos.y, 0), V(g_gd.target.x, g_gd.target.y, 0));
        text(d < 15.0f ? std::string("You're here.") : Fmt("%.0f m %s  -  %s", d, Compass(g_gd.target), TurnTo(g_gd.target)), x + 0.011f, ty,
             scale, ui::font::Bold, {134, 239, 172, 255});
    }
}

// F9: Street > Getting Started (also on top of the main page while it runs) and the settings toggle.
void BuildGuideMenu(ui::Menu& m, ui::Page& root, ui::Page& street, ui::Page& settings) {
    if (g_life.guideOn && !g_life.guideDone && g_gd.step > 0) {
        ui::Page& pg = m.AddPage("GETTING STARTED");
        root.Section("GETTING STARTED").Submenu("Getting Started", pg).Tag(Fmt("STEP %d/6", std::min(g_gd.step, 6)), kGold);
        street.Submenu("Getting Started", pg).Tag(Fmt("STEP %d/6", std::min(g_gd.step, 6)), kGold);
        for (std::size_t i = 1; i < g_gd.lines.size(); ++i) pg.Button(g_gd.lines[i], [] {});
        pg.Button("Set GPS", [] {
              if (g_gd.hasTarget) SetGps(g_gd.targetName, g_gd.target);
              else Help("This step has no place to drive to. Do it where you are.", 3000);
          }).Hint("Routes you to this step's target. You drive.");
        pg.Button("Skip guide", [] {
              g_life.guideOn = false; g_gd.step = 0; LifeSave(); g_dirty = true;
              Help("Guide off. Turn it back on in F9 > Settings > Getting Started guide.", 4000);
          }).Hint("Hides the card. Your progress is untouched.");
    }
    // Start New Life: press twice. The saves move to a backup folder and the mod starts over right here,
    // no game restart. Settings and turf are kept.
    auto newLife = [] {
        static unsigned long long armed = 0;
        const unsigned long long now = GetTickCount64();
        if (now - armed > 5000) { armed = now; Help("~r~Start a new life?~s~ Press again. Money, stash, rep and progress reset right now (backed up, not deleted).", 6000); return; }
        armed = 0;
        g_newLifeDue = true;  // done on the script thread (it redraws the map)
    };
    root.Section("NEW HERE?").Button("Start New Life", newLife).Hint("Fresh start right now, no restart: money, stash, rep and progress reset. Your old save is backed up.");
    settings.Button("Start New Life", newLife).Hint("Fresh start right now, no restart. The old save is backed up in plugins\\zoelife\\newlife-backup.");
    // M0's Tal KB settings (written to M0's protagonist-swap.ini; M0 reads it at the next game start).
    static int talLook = 0;
    static bool jasonWardrobe = true;
    M0ReadSwap(&talLook, &jasonWardrobe);  // show what M0 has now
    settings.Choice("Tal KB look", &talLook, {"Look 1", "Look 2", "Look 3", "Look 4"}, [] {
        M0WriteKey("jason_look", std::to_string(talLook));
        if (jasonWardrobe) { jasonWardrobe = false; M0WriteKey("jason_wardrobe", "off"); }  // a picked look wins over the wardrobe
    }).Hint("Which of Tal KB's own outfits you wear (turns Wardrobe off). Protagonist Swap Mod: right away. M0: next game start.");
    settings.Toggle("Jason's Wardrobe", &jasonWardrobe, [] { M0WriteKey("jason_wardrobe", jasonWardrobe ? "on" : "off"); })
        .Hint("On: clothing stores and the wardrobe dress Tal KB (save and load once after turning it on). Off: keep the Tal KB look above.");
    settings.Toggle("Getting Started guide", &g_life.guideOn, [] {
        if (g_life.guideOn) GuideStart(false);  // steps you've done are skipped
        else { g_gd.step = 0; LifeSave(); }
        g_dirty = true;
    }).Hint("The step card at the top left for new players. Steps you already did are skipped.");
}

// StepIntro's pickup text already says what step 3 says.
void GuideFrontTexted() { g_life.guideTexted = std::max(g_life.guideTexted, 3); }
