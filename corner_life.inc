// corner_life.inc: the street-life layer, included into corner_selling.cpp (same anonymous namespace).
// Heat, rich and poor areas, night cover, plug rep and stock, a second plug (Big Loc) you earn your way
// into, delivery runs, property stashes, a carry limit, losing what you carry, crew posted on corners,
// robbers, rival dealers and jump-outs, sneaker flipping, a merch line, and the Map page that names every
// marker (the game's map legend can't show custom text from a plugin, so the menu does it).
// Saved in zoelife_life.ini next to the plugin.

// Crafting (defined at the end of this file).
void KitSave(FILE* f);
void KitLoad(const std::string& k, const char* c);
void KitchenMinute();
int CarryQ(int p);
void MergeCarryQ(int p, int have, int add, int q);
void StashQ(int i, bool in);
struct Kitchen;
void BuildKitchenMenu(ui::Menu& m, ui::Page& root, ui::Page& loc, ui::Page& stash, ui::Page** propPages);
void BuildSkillMenu(ui::Menu& m, ui::Page& root);
void CheckGasStation();

// ---- saved state --------------------------------------------------------------------------------------
constexpr int kPlugCount = 2;            // 0 Boobie, 1 Big Loc
constexpr int kSneakerCount = 8;
const char* const kPlugName[kPlugCount] = {"Boobie", "Big Loc"};
const int kStockCap[kPlugCount][corner::ProductCount] = {{512, 150, 100, 80}, {256, 100, 200, 200}};
const int kLocPricePct[corner::ProductCount] = {110, 100, 85, 80};  // Big Loc vs Boobie's prices
constexpr std::uint64_t kModelLoc = 0xB71CA950F8EADFE5ull;          // a La Polilla Negra face
constexpr std::uint64_t kModelHood = 0x0ABF9989288B26DFull;         // "Criminal (M)": Boobie's people
constexpr std::uint64_t kModelConnect = 0x6F4A92E77592F563ull;      // "Civilian Casual (M)": the sneaker connect
constexpr std::uint64_t kModelYaz = kModelConnect;                  // Yaz: same plain face for now
void StepShoeMeet();
struct Sneaker { const char* name; int base; };
const Sneaker kSneakers[kSneakerCount] = {
    {"Nike Air Force 1 Low 'Triple White'", 220}, {"Nike Dunk Low 'Panda'", 180}, {"Nike Air Max 95 'Neon'", 260},
    {"Reebok Club C 85 'Chalk'", 140},  {"Air Jordan 4 'Cool Grey'", 340}, {"Yeezy Slide 'Glow Green'", 90},
    {"Timberland 6-Inch 'Wheat'", 210}, {"Air Jordan 11 'Concord'", 420},
};

struct Life {
    float heat = 0;                          // you, 0..100
    std::vector<int> areaHeat, wealth;       // per turf; wealth 0 poor, 1 normal, 2 rich (-1 unset)
    std::vector<int> boostMin;               // per turf: minutes of higher demand left (rival dealer killed)
    std::vector<std::string> owner;          // per turf: the gang seen running it ("" unknown)
    std::vector<std::string> orphan;         // area_/owner_ lines for turf the turf file no longer lists (kept)
    std::string postKey[corner::kMaxCrew];   // crew posts by turf key (indices shift if the turf file changes)
    struct ShoeSpot { std::string name; float x, y, z; };
    std::vector<ShoeSpot> shoeSpots;         // backs of shoe stores where the connect meets you
    int dropSpot = 0;
    bool meet = false;                       // heading to the drop meet
    int plugRep[kPlugCount] = {};
    float stock[kPlugCount][corner::ProductCount] = {};
    bool stockInit = false;
    int locStage = 0;                        // 0 unknown, 1 heard of him, 2 owes a test run, 3 works with you
    long long locDebt = 0;
    int locDebtMin = 0;
    float locX = -4570.0f, locY = -2935.0f, locZ = 2.4f, locHeading = 0.0f;
    std::string locSpot = "Watson Bay";
    int propStash[corner::kPropertyCount][corner::ProductCount] = {};
    int jailMin[corner::kMaxCrew] = {};  // #25: minutes of play left locked up (0 = free)
    int post[corner::kMaxCrew] = {-1, -1, -1, -1, -1, -1, -1, -1};  // turf a crew member works, -1 riding with you
    int postProd[corner::kMaxCrew] = {};
    int postUnits[corner::kMaxCrew] = {};
    long long workerBank = 0;
    bool homeSet = false, spawnHome = true;  // your stash house: you wake up here when the game loads
    float homeX = 0, homeY = 0, homeZ = 0, homeH = 0;
    bool hotbarOn = false;                   // the 5-slot bar at the bottom (off: D-pad shortcuts)
    bool tipsOn = true;                      // hot tips every 10-15 minutes
    bool r3BlockLook = true;                 // holding R3 on foot doesn't turn the camera (look-behind)
    // laundering: street cash (g_set.earnings) is dirty; Yaz washes it into clean
    bool dirtyOn = false;  // off: sale cash goes to your wallet (on: only money Yaz washed does)
    long long clean = 0, washed = 0;
    long long yazWash = 0;                   // dirty cash Yaz is washing
    bool yazSet = false;                     // Yaz has a spot (F9 > Money > Yaz > Meet Yaz Here)
    float yazX = 0, yazY = 0, yazZ = 0, yazHeading = 0;
    std::string yazSpot;
    // delivery run
    bool run = false, testRun = false;
    int runPlug = 0, runMinLeft = 0, runRep = 0;
    long long runPay = 0;
    float runX = 0, runY = 0;
    std::string runTo;
    // flips
    int shoes[kSneakerCount] = {};
    int shoePrice[kSneakerCount] = {};
    int dropShoe = -1, dropMinLeft = 0, dropPairs = 0;
    int merch = 0;
    long long merchSold = 0;
    bool loseOnBust = true;
    int busts = 0;
    std::vector<ShoeSpot> gasSpots;          // gas stations you marked yourself (clerks are found on their own)
    // Getting Started guide (corner_start.inc)
    bool guideSeen = false;                  // the save has guide lines (older saves don't: offered once)
    bool guideOn = true, guideDone = false;
    int guideStep = 0, guideRep0 = 0, guideTexted = 0;
} g_life;

// Runtime only.
struct Spawn { std::uint64_t model; Vec3 at; float heading; int kind; int arg; };  // kind 0 Loc, 1 rival, 2 shooter
struct LifeRun {
    std::vector<Spawn> queue;
    bool spawning = false;
    Spawn cur{};
    std::uint64_t pin = 0;
    int startMs = 0;
    std::vector<Ref> before;
    Ref loc{};
    int locNextMs = 0;
    Ref yaz{};
    int yazNextMs = 0, blipYaz = 0;
    struct Rival { Ref ped; int turf; int look; };
    std::vector<Rival> rivals;
    std::vector<Ref> shooters;
    Ref robber{};
    Ref connect{};
    bool connectQueued = false;
    int blipMeet = 0;
    int robProd = 0, robUnits = 0, robMs = 0;
    int salesHere = 0;
    Vec3 lastSpot{};
    bool down = false;                       // busted or dead, until you're back up
    int blipLoc = 0, blipRun = 0;
    bool blipsMade = false;
    int track = -1;                          // Map entry being tracked
    std::string trackName;
    Vec3 trackAt{};
    bool atGas = false;                      // standing at a gas station (a clerk nearby, or a marked spot)
    bool hasPickup = false;                  // the sneaker plug meets you at your last F3 spot
    Life::ShoeSpot pickup{"your F3 spot", 0, 0, 0};
} g_lr;

// The sneaker pickup is wherever you last pressed F3 (zoelife_spots.txt, last line).
void SetPickup(float x, float y, float z) {
    g_lr.hasPickup = true;
    g_lr.pickup = {"your F3 spot", x, y, z};
}
void LoadPickup() {
    return;  // F3 only logs spots now; the sneaker connect meets you at a shoe store you marked
    FILE* f = std::fopen((PluginDir() + "zoelife_spots.txt").c_str(), "r");
    if (!f) return;
    char line[256];
    float x = 0, y = 0, z = 0, lx = 0, ly = 0, lz = 0;
    bool any = false;
    while (std::fgets(line, sizeof(line), f))
        if (std::sscanf(line, "%f, %f, %f", &x, &y, &z) == 3) { lx = x; ly = y; lz = z; any = true; }
    std::fclose(f);
    if (any) SetPickup(lx, ly, lz);
}

std::string g_lifePath;

bool Jailed(int i) { return i >= 0 && i < corner::kMaxCrew && g_life.jailMin[i] > 0; }
bool Posted(int i) { return i >= 0 && i < corner::kMaxCrew && g_life.post[i] >= 0; }
long long BailCost(int i) { return 1000 + 500LL * std::max(0, g_set.crewRank[i]); }
int RepLevel(int plug) {
    int l = static_cast<int>(std::sqrt(g_life.plugRep[plug] / 20.0));
    return l > 10 ? 10 : l;
}
int CarryLoad() { return g_set.stash[corner::Weed] / 8 + g_set.stash[1] + g_set.stash[2] + g_set.stash[3]; }
int CarryCap() { return 40 + 10 * g_skill[SkPockets]; }
bool Night() {
    if (!Has("GET_CLOCK_HOURS")) return false;
    const int h = A::GET_CLOCK_HOURS();
    return h >= 22 || h < 5;
}
int Wealth(int t) {
    if (t < 0 || t >= static_cast<int>(g_life.wealth.size())) return 1;
    const int w = g_life.wealth[t];
    if (w >= 0) return w;
    return g_set.turf[t].kind == corner::TurfKind::Hot ? 2 : 0;  // hood poor, hot spots rich, until you say
}
const char* WealthName(int w) { return w == 0 ? "Poor" : w == 2 ? "Rich" : "Normal"; }
const char* Compass(const Vec3& to) {
    static const char* d[8] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
    const float a = std::atan2(to.x - g_pos.x, to.y - g_pos.y) * 57.2958f;
    int i = static_cast<int>(std::floor((a + 360.0f + 22.5f) / 45.0f)) % 8;
    return d[i];
}
std::string Where(const Vec3& to) { return Fmt("%.0fm %s", Dist(V(g_pos.x, g_pos.y, 0), V(to.x, to.y, 0)), Compass(to)); }
Vec3 LocPos() { return V(g_life.locX, g_life.locY, g_life.locZ); }
float LocDist() {
    if (Valid(g_lr.loc) && A::DOES_ENTITY_EXIST(g_lr.loc)) return Dist(g_pos, A::GET_ENTITY_COORDS(g_lr.loc, false));
    return Dist(g_pos, LocPos());
}
bool WithLoc() { return LocDist() <= g_set.plugRadius; }
void FitTurf() {
    const std::size_t n = g_set.turf.size();
    g_life.areaHeat.resize(n, 0);
    g_life.wealth.resize(n, -1);
    g_life.boostMin.resize(n, 0);
    g_life.owner.resize(n);
}

// ---- save / load -----------------------------------------------------------------------------------------
bool LifeSave() {
    const std::string tmp = g_lifePath + ".tmp";
    FILE* f = std::fopen(tmp.c_str(), "w");
    if (!f) return false;
    FitTurf();
    const Life& l = g_life;
    std::fprintf(f, "; ZoeLife: street life (heat, plugs, stashes, flips)\n");
    std::fprintf(f, "heat=%.1f\nloc_stage=%d\nloc_debt=%lld\nloc_debt_min=%d\nloc_x=%.2f\nloc_y=%.2f\nloc_z=%.2f\nloc_heading=%.1f\nloc_spot=%s\n",
                 l.heat, l.locStage, l.locDebt, l.locDebtMin, l.locX, l.locY, l.locZ, l.locHeading, corner::SafeName(l.locSpot).c_str());
    for (int p = 0; p < kPlugCount; ++p) {
        std::fprintf(f, "rep%d=%d\n", p, l.plugRep[p]);
        for (int q = 0; q < corner::ProductCount; ++q) std::fprintf(f, "stock%d_%d=%.1f\n", p, q, l.stock[p][q]);
    }
    for (int i = 0; i < corner::kPropertyCount; ++i)
        for (int q = 0; q < corner::ProductCount; ++q)
            if (l.propStash[i][q]) std::fprintf(f, "pstash_%s_%d=%d\n", corner::kProperties[i].key, q, l.propStash[i][q]);
    for (int i = 0; i < corner::kPropertyCount; ++i)
        if (g_propMove[i][0] != 0.0f || g_propMove[i][1] != 0.0f)
            std::fprintf(f, "ppos_%s=%.2f,%.2f,%.2f\n", corner::kProperties[i].key, g_propMove[i][0], g_propMove[i][1], g_propMove[i][2]);
    for (int i = 0; i < corner::kMaxCrew; ++i) {
        if (l.jailMin[i] > 0) std::fprintf(f, "jail%d=%d\n", i, l.jailMin[i]);
        std::fprintf(f, "post%d=%d,%d,%d\npostkey%d=%s\n", i, l.post[i], l.postProd[i], l.postUnits[i], i,
                     l.post[i] >= 0 && l.post[i] < static_cast<int>(g_set.turf.size()) ? g_set.turf[l.post[i]].key.c_str() : "");
    }
    std::fprintf(f, "worker_bank=%lld\ntips=%d\nr3_block_look=%d\nhotbar=%d\n", l.workerBank, l.tipsOn ? 1 : 0, l.r3BlockLook ? 1 : 0, l.hotbarOn ? 1 : 0);
    std::fprintf(f, "home=%d,%.2f,%.2f,%.2f,%.1f,%d\n", l.homeSet ? 1 : 0, l.homeX, l.homeY, l.homeZ, l.homeH, l.spawnHome ? 1 : 0);
    std::fprintf(f, "dirty_on=%d\nclean=%lld\nwashed=%lld\nyaz_wash=%lld\n", l.dirtyOn ? 1 : 0, l.clean, l.washed, l.yazWash);
    if (l.yazSet)
        std::fprintf(f, "yaz=%.2f,%.2f,%.2f,%.1f\nyaz_spot=%s\n", l.yazX, l.yazY, l.yazZ, l.yazHeading, corner::SafeName(l.yazSpot).c_str());
    for (std::size_t t = 0; t < g_set.turf.size(); ++t)
        std::fprintf(f, "area_%s=%d,%d,%d\n", g_set.turf[t].key.c_str(), l.areaHeat[t], l.wealth[t], l.boostMin[t]);
    if (l.run)
        std::fprintf(f, "run=%d,%d,%d,%d,%lld,%.1f,%.1f,%s\n", l.testRun, l.runPlug, l.runMinLeft, l.runRep, l.runPay, l.runX, l.runY,
                     corner::SafeName(l.runTo).c_str());
    for (int s = 0; s < kSneakerCount; ++s) std::fprintf(f, "shoe%d=%d,%d\n", s, l.shoes[s], l.shoePrice[s]);
    for (std::size_t t = 0; t < g_set.turf.size(); ++t)
        if (!l.owner[t].empty()) std::fprintf(f, "owner_%s=%s\n", g_set.turf[t].key.c_str(), corner::SafeName(l.owner[t]).c_str());
    for (const auto& sp : l.shoeSpots) std::fprintf(f, "shoe_spot=%.2f,%.2f,%.2f,%s\n", sp.x, sp.y, sp.z, corner::SafeName(sp.name).c_str());
    std::fprintf(f, "drop_spot=%d\n", l.dropSpot);
    for (const auto& sp : l.gasSpots) std::fprintf(f, "gas_spot=%.2f,%.2f,%.2f,%s\n", sp.x, sp.y, sp.z, corner::SafeName(sp.name).c_str());
    std::fprintf(f, "guide=%d,%d,%d,%d,%d\n", l.guideOn ? 1 : 0, l.guideDone ? 1 : 0, l.guideStep, l.guideRep0, l.guideTexted);
    for (int k = 0; k < SkillCount; ++k) std::fprintf(f, "skill%d=%d\n", k, g_skill[k]);
    std::fprintf(f, "joined_model=0x%016llX\n", static_cast<unsigned long long>(g_joinedModel));
    std::fprintf(f, "keep_cash=%d\n", g_keepCash);
    std::fprintf(f, "text_size=%d\nhint_size=%d\n", g_textSize, g_hintSize);
    std::fprintf(f, "cash_method=%d\ncash_read=%d\nblind_deposit=%d\n", g_cashMethod, g_cashRead, g_blindDeposit ? 1 : 0);
    std::fprintf(f, "drop=%d,%d,%d\nmerch=%d\nmerch_sold=%lld\nlose_on_bust=%d\nbusts=%d\n", l.dropShoe, l.dropMinLeft, l.dropPairs,
                 l.merch, l.merchSold, l.loseOnBust ? 1 : 0, l.busts);
    KitSave(f);
    for (const std::string& line : l.orphan) std::fprintf(f, "%s\n", line.c_str());
    const bool ok = std::fflush(f) == 0 && !std::ferror(f);
    std::fclose(f);
    if (!ok) { std::remove(tmp.c_str()); return false; }
    return corner::CommitFile(tmp.c_str(), g_lifePath.c_str());
}

void LifeLoad() {
    Life& l = g_life;
    FitTurf();
    for (int s = 0; s < kSneakerCount; ++s) l.shoePrice[s] = kSneakers[s].base;
    FILE* f = std::fopen(g_lifePath.c_str(), "r");
    if (!f) f = std::fopen((g_lifePath + ".bak").c_str(), "r");  // the last good one
    if (!f) return;
    l.orphan.clear();
    // A save from before laundering, with Real Money on: keep sales going to the wallet (laundering stays off
    // until you turn it on in F9 > Money > Stash). Everyone else gets it.
    l.dirtyOn = !g_set.realMoney;
    char line[512];
    while (std::fgets(line, sizeof(line), f)) {
        std::string s = line;
        const auto eq = s.find('=');
        if (s.empty() || s[0] == ';' || eq == std::string::npos) continue;
        const std::string k = corner::Trim(s.substr(0, eq)), v = corner::Trim(s.substr(eq + 1));
        const char* c = v.c_str();
        int a = 0, b = 0, d = 0;
        KitLoad(k, c);
        if (k.rfind("owner_", 0) == 0) {
            bool found = false;
            for (std::size_t t = 0; t < g_set.turf.size(); ++t)
                if (g_set.turf[t].key == k.substr(6)) { l.owner[t] = v; found = true; }
            if (!found) l.orphan.push_back(k + "=" + v);
        } else if (k == "shoe_spot") {
            float x = 0, y = 0, z = 0;
            char nm[200] = {};
            if (std::sscanf(c, "%f,%f,%f,%199[^\n]", &x, &y, &z, nm) == 4) l.shoeSpots.push_back({nm, x, y, z});
        } else if (k == "gas_spot") {
            float x = 0, y = 0, z = 0;
            char nm[200] = {};
            if (std::sscanf(c, "%f,%f,%f,%199[^\n]", &x, &y, &z, nm) == 4) l.gasSpots.push_back({nm, x, y, z});
        } else if (k == "guide") {
            int on = 1, done = 0, st = 0, r0 = 0, tx = 0;
            if (std::sscanf(c, "%d,%d,%d,%d,%d", &on, &done, &st, &r0, &tx) >= 2) {
                l.guideSeen = true; l.guideOn = on != 0; l.guideDone = done != 0;
                l.guideStep = std::clamp(st, 0, 8); l.guideRep0 = std::max(0, r0); l.guideTexted = std::clamp(tx, 0, 8);
            }
        } else if (k.size() == 6 && k.rfind("skill", 0) == 0) {
            const int sk = k[5] - '0';
            if (sk >= 0 && sk < SkillCount) g_skill[sk] = std::max(0, std::min(3, std::atoi(c)));
        } else if (k == "joined_model") g_joinedModel = std::strtoull(c, nullptr, 0);
        else if (k == "keep_cash") g_keepCash = std::max(0, std::atoi(c));
        else if (k == "hint_size") g_hintSize = std::max(80, std::min(220, std::atoi(c)));
        else if (k == "text_size") g_textSize = std::max(100, std::min(170, std::atoi(c)));
        else if (k == "cash_method") ApplyCashMethod(std::atoi(c));
        else if (k == "cash_read") g_cashRead = std::atoi(c) & 3;
        else if (k == "blind_deposit") g_blindDeposit = std::atoi(c) != 0;
        else if (k == "drop_spot") l.dropSpot = std::atoi(c);
        if (k == "heat") l.heat = static_cast<float>(std::atof(c));
        else if (k == "loc_stage") l.locStage = std::clamp(std::atoi(c), 0, 3);
        else if (k == "loc_debt") l.locDebt = std::atoll(c);
        else if (k == "loc_debt_min") l.locDebtMin = std::atoi(c);
        else if (k == "loc_x") l.locX = static_cast<float>(std::atof(c));
        else if (k == "loc_y") l.locY = static_cast<float>(std::atof(c));
        else if (k == "loc_z") l.locZ = static_cast<float>(std::atof(c));
        else if (k == "loc_heading") l.locHeading = static_cast<float>(std::atof(c));
        else if (k == "loc_spot") l.locSpot = v;
        else if (k.size() == 4 && k.rfind("rep", 0) == 0) { const int p = k[3] - '0'; if (p >= 0 && p < kPlugCount) l.plugRep[p] = std::max(0, std::atoi(c)); }
        else if (k.rfind("stock", 0) == 0 && std::sscanf(k.c_str(), "stock%d_%d", &a, &b) == 2 && a >= 0 && a < kPlugCount && b >= 0 && b < 4) {
            l.stock[a][b] = static_cast<float>(std::atof(c));
            l.stockInit = true;
        } else if (k.rfind("ppos_", 0) == 0) {
            for (int i = 0; i < corner::kPropertyCount; ++i)
                if (k.substr(5) == corner::kProperties[i].key)
                    std::sscanf(c, "%f,%f,%f", &g_propMove[i][0], &g_propMove[i][1], &g_propMove[i][2]);
        } else if (k.rfind("pstash_", 0) == 0) {
            const auto us = k.find_last_of('_');
            const std::string key = k.substr(7, us - 7);
            const int q = std::atoi(k.c_str() + us + 1);
            for (int i = 0; i < corner::kPropertyCount; ++i)
                if (key == corner::kProperties[i].key && q >= 0 && q < 4) l.propStash[i][q] = std::max(0, std::atoi(c));
        } else if (k.rfind("post", 0) == 0 && k.size() == 5) {
            const int i = k[4] - '0';
            if (i >= 0 && i < corner::kMaxCrew && std::sscanf(c, "%d,%d,%d", &a, &b, &d) == 3) { l.post[i] = a; l.postProd[i] = b & 3; l.postUnits[i] = std::max(0, d); }
        } else if (k.rfind("jail", 0) == 0 && k.size() == 5) {
            const int i = k[4] - '0';
            if (i >= 0 && i < corner::kMaxCrew) l.jailMin[i] = std::max(0, std::atoi(c));
        } else if (k.rfind("postkey", 0) == 0 && k.size() == 8) {
            const int i = k[7] - '0';
            if (i >= 0 && i < corner::kMaxCrew) l.postKey[i] = v;
        } else if (k == "worker_bank") l.workerBank = std::atoll(c);
        else if (k == "dirty_on") l.dirtyOn = std::atoi(c) != 0;
        else if (k == "tips") l.tipsOn = std::atoi(c) != 0;
        else if (k == "hotbar") l.hotbarOn = std::atoi(c) != 0;
        else if (k == "r3_block_look") l.r3BlockLook = std::atoi(c) != 0;
        else if (k == "clean") l.clean = std::max(0LL, std::atoll(c));
        else if (k == "washed") l.washed = std::max(0LL, std::atoll(c));
        else if (k == "home") {
            int set = 0, sp = 1;
            if (std::sscanf(c, "%d,%f,%f,%f,%f,%d", &set, &l.homeX, &l.homeY, &l.homeZ, &l.homeH, &sp) >= 5) { l.homeSet = set != 0; l.spawnHome = sp != 0; }
        }
        else if (k == "yaz_wash" || k.rfind("wash_", 0) == 0) l.yazWash += std::max(0LL, std::atoll(c));  // wash_*: older per-property wash
        else if (k == "yaz_spot") l.yazSpot = v;
        else if (k == "yaz") {
            float x, y, z, h;
            if (std::sscanf(c, "%f,%f,%f,%f", &x, &y, &z, &h) == 4) { l.yazX = x; l.yazY = y; l.yazZ = z; l.yazHeading = h; l.yazSet = true; }
        }
        else if (k.rfind("area_", 0) == 0 && std::sscanf(c, "%d,%d,%d", &a, &b, &d) == 3) {
            bool found = false;
            for (std::size_t t = 0; t < g_set.turf.size(); ++t)
                if (g_set.turf[t].key == k.substr(5)) {
                    l.areaHeat[t] = std::clamp(a, 0, 100); l.wealth[t] = std::clamp(b, -1, 2); l.boostMin[t] = std::max(0, d);
                    found = true;
                }
            if (!found) l.orphan.push_back(k + "=" + v);
        } else if (k == "run") {
            int test = 0, plug = 0, minLeft = 0, rep = 0;
            long long pay = 0;
            float x = 0, y = 0;
            char to[200] = {};
            if (std::sscanf(c, "%d,%d,%d,%d,%lld,%f,%f,%199[^\n]", &test, &plug, &minLeft, &rep, &pay, &x, &y, to) >= 7) {
                l.run = true; l.testRun = test != 0; l.runPlug = plug & 1; l.runMinLeft = minLeft; l.runRep = rep; l.runPay = pay;
                l.runX = x; l.runY = y; l.runTo = to;
            }
        } else if (k.rfind("shoe", 0) == 0 && k.size() == 5) {
            const int i = k[4] - '0';
            if (i >= 0 && i < kSneakerCount && std::sscanf(c, "%d,%d", &a, &b) == 2) { l.shoes[i] = std::max(0, a); l.shoePrice[i] = b > 0 ? b : kSneakers[i].base; }
        } else if (k == "drop" && std::sscanf(c, "%d,%d,%d", &a, &b, &d) == 3) { l.dropShoe = a >= 0 && a < kSneakerCount ? a : -1; l.dropMinLeft = std::max(0, b); l.dropPairs = std::max(0, d); }
        else if (k == "merch") l.merch = std::max(0, std::atoi(c));
        else if (k == "merch_sold") l.merchSold = std::atoll(c);
        else if (k == "lose_on_bust") l.loseOnBust = std::atoi(c) != 0;
        else if (k == "busts") l.busts = std::atoi(c);
    }
    std::fclose(f);
    // Crew posts by turf key: the index in the file may point somewhere else if the turf file changed.
    for (int i = 0; i < corner::kMaxCrew; ++i) {
        if (l.postKey[i].empty() || l.post[i] < 0) continue;
        int found = -1;
        for (std::size_t t = 0; t < g_set.turf.size(); ++t)
            if (g_set.turf[t].key == l.postKey[i]) found = static_cast<int>(t);
        if (found < 0) {  // the turf's gone: they come back with the product
            g_set.stash[l.postProd[i] & 3] += l.postUnits[i];
            l.postUnits[i] = 0;
        }
        l.post[i] = found;
    }
    if (l.heat < 0) l.heat = 0;
    if (l.heat > 100) l.heat = 100;
}

void LifeInit() {
    g_lifePath = PluginDir() + "zoelife_life.ini";
    LifeLoad();
    LoadPickup();
    g_set.crewBonus = g_skill[SkShotCaller];
    if (!g_life.stockInit)
        for (int p = 0; p < kPlugCount; ++p)
            for (int q = 0; q < corner::ProductCount; ++q) g_life.stock[p][q] = static_cast<float>(kStockCap[p][q]);
    g_life.stockInit = true;
    if (g_life.shoeSpots.empty())
        g_life.shoeSpots = {{"Little Cuba strip (back lot)", -1230.0f, 70.0f, 0.0f},
                            {"Midtown shops (back alley)", -1022.0f, 1248.0f, 0.0f},
                            {"North Mainland plaza (loading dock)", -414.0f, 1662.0f, 0.0f}};
}

// ---- blips: pins for Big Loc and the delivery drop ---------------------------------------------------------
void DropBlip(int& h) {
    // REMOVE_BLIP on a blip the game already dropped (a pin on Boobie, gone stale) faulted inside the game
    // (shvi.log 12-10 04:18-04:26, 9 times): only remove what still exists.
    if (h && Has("REMOVE_BLIP") && (!Has("DOES_BLIP_EXIST") || A::DOES_BLIP_EXIST(h))) { std::int32_t x = h; A::REMOVE_BLIP(reinterpret_cast<std::uint64_t>(&x)); }
    h = 0;
}
void LifeBlips() {
    if (!g_showBlips || !Has("BLIP_ADD_FOR_COORDS") || shvi::script_owner_tick() != SHVI_OK) return;
    if (g_plugBlipMove) MovePlugBlip();  // Boobie's pin move that came in off an owner tick
    const bool wantLoc = g_life.locStage >= 1;
    if (wantLoc && !g_lr.blipLoc) g_lr.blipLoc = BlipAddAt(kBcLoc, LocPos());
    if (!wantLoc) DropBlip(g_lr.blipLoc);
    if (g_life.run && !g_lr.blipRun) g_lr.blipRun = BlipAddAt(kBcRun, V(g_life.runX, g_life.runY, g_pos.z));
    if (!g_life.run) DropBlip(g_lr.blipRun);
    const bool wantYaz = g_life.yazSet && g_life.dirtyOn;
    if (wantYaz && !g_lr.blipYaz) g_lr.blipYaz = BlipAddAt(kBcYaz, V(g_life.yazX, g_life.yazY, g_life.yazZ));
    if (!wantYaz) DropBlip(g_lr.blipYaz);
}
void MoveLocBlip() { DropBlip(g_lr.blipLoc); LifeBlips(); }

// ---- GPS: the game's own waypoint (road route on the minimap) + a mod pin + the bottom-right readout ------
// _SET_NEW_WAYPOINT_AT_COORD / CLEAR_GPS_PLAYER_WAYPOINT / SET_RADAR_ZOOM were added to the native table from
// VISE's 1.0.2.1 map (same RVAs as ours where both list a native). Signature per VISE: four unpacked cells
// (x, y, z as floats, then an int flag). Not yet confirmed in a running game: g_gpsRoute logs what happened.
int g_gpsBlip = 0;
bool g_gpsRoute = false;      // the game's waypoint is ours (so we may clear it)
Vec3 g_gpsWaypointAt{};       // where we put it (trackAt moves when following Boobie)
bool g_gpsFollowPlug = false; // pin follows Boobie himself while he's spawned
bool g_gpsPending = false;    // set off an owner tick (phone, menu): pin + route retried until one comes
int g_gpsPendingTries = 0;
void StopGps() {
    g_gpsPending = false; g_gpsPendingTries = 0;
    DropBlip(g_gpsBlip);
    if (g_gpsRoute && shvi::script_owner_tick() == SHVI_OK && gpsn::WaypointIsOurs(g_gpsWaypointAt)) gpsn::ClearWaypoint();
    g_gpsRoute = false;
    g_gpsFollowPlug = false;
    g_lr.track = -1;
    g_dirty = true;
}
void SetGps(const std::string& name, const Vec3& at) {
    DropBlip(g_gpsBlip);
    g_lr.track = 1; g_lr.trackName = name; g_lr.trackAt = at;
    const bool owner = shvi::script_owner_tick() == SHVI_OK;
    if (!owner && g_gpsPendingTries < 40) {  // map pins and routes need an owner tick: try again next frames
        if (!g_gpsPending) Help(Fmt("~y~Setting GPS:~s~ %s...", name.c_str()), 1500);
        g_gpsPending = true; ++g_gpsPendingTries; g_gpsWaypointAt = at; g_dirty = true;
        return;
    }
    g_gpsPending = false; g_gpsPendingTries = 0;
    const Vec3 z = V(at.x, at.y, at.z != 0.0f ? at.z : g_pos.z);
    g_gpsFollowPlug = name == "Boobie" && Valid(g_plug.ped) && A::DOES_ENTITY_EXIST(g_plug.ped);
    if (owner && g_gpsFollowPlug) g_gpsBlip = BlipAddEntity(kBcGps, g_plug.ped);
    if (owner && !g_gpsBlip && Has("BLIP_ADD_FOR_COORDS")) g_gpsBlip = BlipAddAt(kBcGps, z);
    g_gpsRoute = owner && gpsn::SetWaypoint(z);
    g_gpsWaypointAt = z;
    Log(Fmt("corner: GPS %s: route=%d pin=%d follow=%d", name.c_str(), g_gpsRoute ? 1 : 0, g_gpsBlip ? 1 : 0, g_gpsFollowPlug ? 1 : 0).c_str());
    if (g_gpsRoute)
        Help(Fmt("~y~GPS set:~s~ %s, %s.~n~Follow the route on your minimap.", name.c_str(), Where(at).c_str()), 5000);
    else if (g_gpsBlip)
        Help(Fmt("~y~Pin dropped:~s~ %s, %s.~n~No route on this game version: follow the readout at the bottom right.", name.c_str(), Where(at).c_str()), 5000);
    else
        Help(Fmt("~y~Couldn't mark the map.~s~ %s is %s: follow the readout at the bottom right.", name.c_str(), Where(at).c_str()), 5000);
    g_dirty = true;
}
// Where it is from where you face: ahead, left, right, behind.
const char* TurnTo(const Vec3& to) {
    if (!Valid(g_me)) return "";
    const float bearing = std::atan2(to.x - g_pos.x, to.y - g_pos.y) * 57.2958f;  // clockwise from north
    float rel = bearing + A::GET_ENTITY_HEADING(g_me);                         // the game's heading turns the other way
    while (rel > 180.0f) rel -= 360.0f;
    while (rel < -180.0f) rel += 360.0f;
    const float a = std::fabs(rel);
    if (a < 25.0f) return "STRAIGHT AHEAD";
    if (a > 150.0f) return "BEHIND YOU";
    if (a < 70.0f) return rel > 0 ? "AHEAD, TO YOUR RIGHT" : "AHEAD, TO YOUR LEFT";
    return rel > 0 ? "TO YOUR RIGHT" : "TO YOUR LEFT";
}
// Once a second: arrived? Clear it.
void GpsRetry() {  // every frame: finish a GPS set that came in off an owner tick
    if (g_gpsPending && g_lr.track >= 0) SetGps(g_lr.trackName, g_lr.trackAt);
}
void StepGps() {
    if (g_lr.track < 0) return;
    if (g_gpsFollowPlug && Valid(g_plug.ped) && A::DOES_ENTITY_EXIST(g_plug.ped))
        g_lr.trackAt = A::GET_ENTITY_COORDS(g_plug.ped, false);  // the readout tracks him if he moves
    if (Dist(V(g_pos.x, g_pos.y, 0), V(g_lr.trackAt.x, g_lr.trackAt.y, 0)) < 12.0f) {
        Help(Fmt("~g~You're here:~s~ %s.", g_lr.trackName.c_str()), 3500);
        StopGps();
    }
}

// ---- spawning: Big Loc, rival dealers, shooters (one at a time; the game's spawn is async) ---------------
void EndLifeSpawn() {
    if (g_lr.pin) shvi::script_object_unpin(g_lr.pin);
    g_lr.pin = 0;
    g_lr.spawning = false;
}
void QueueSpawn(std::uint64_t model, const Vec3& at, float heading, int kind, int arg) {
    if (g_lr.queue.size() < 8) g_lr.queue.push_back(Spawn{model, at, heading, kind, arg});
}
void MakeHostile(const Ref& r) {
    A::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(r, false);
    A::SET_PED_FLEE_ATTRIBUTES(r, 0, false);
    A::SET_PED_COMBAT_ATTRIBUTES(r, 46, true);
    A::SET_PED_COMBAT_ATTRIBUTES(r, 5, true);
    if (Has("TASK_COMBAT_PED")) A::TASK_COMBAT_PED(r, g_me, 0, 0, 0, 0);
    A::SET_PED_KEEP_TASK(r, true);
}
void MeetDriverSpawned(const Ref& r, int idx);
// ---- your block's own soldiers: they stand on and walk your held turf, collect, and fight for it ----------------
struct BlockSoldier { Ref ped; int turf; int retaskMs; };
std::vector<BlockSoldier> g_block;
int g_blockQueuedMs[64] = {}, g_blockRespawnMs[64] = {};
std::uint64_t BackupModel();
std::uint64_t BlockModel();
void BlockSoldierSpawned(const Ref& r, int t) {
    if (t < 0 || t >= static_cast<int>(g_set.turf.size()) || t >= 64) return;
    g_blockQueuedMs[t] = 0;
    if (Has("SET_ENTITY_AS_MISSION_ENTITY")) A::SET_ENTITY_AS_MISSION_ENTITY(r, true, true);
    A::SET_PED_RELATIONSHIP_GROUP_HASH(r, A::GET_PED_RELATIONSHIP_GROUP_HASH(g_me));
    A::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(r, false);
    A::SET_PED_FLEE_ATTRIBUTES(r, 0, false);
    A::SET_PED_COMBAT_ATTRIBUTES(r, 46, true);  // they hold the block
    A::SET_PED_COMBAT_ATTRIBUTES(r, 5, true);
    g_block.push_back({r, t, 0});
    Log(Fmt("corner: block soldier on %s (%d there)", g_set.turf[t].name.c_str(),
            static_cast<int>(std::count_if(g_block.begin(), g_block.end(), [t](const BlockSoldier& b) { return b.turf == t; }))).c_str());
}
void Spawned(const Spawn& s, const Ref& r) {
    // Only Big Loc is kept as a mission entity. Rivals and shooters get no entity blip or mission flag: those
    // calls faulted on them in game (the ped found may be the game's own); the Map page lists rivals instead.
    if (s.kind == 0) {
        if (Has("SET_ENTITY_AS_MISSION_ENTITY")) A::SET_ENTITY_AS_MISSION_ENTITY(r, true, true);
        g_lr.loc = r;
        A::SET_ENTITY_HEADING(r, g_life.locHeading);
        A::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(r, true);
        A::SET_ENTITY_INVINCIBLE(r, true);
        Log("corner: Big Loc spawned");
    } else if (s.kind == 1) {
        g_lr.rivals.push_back(LifeRun::Rival{r, s.arg, 0});
        A::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(r, true);
        Help(Fmt("~r~A rival dealer set up in %s.~s~ He's cutting into your sales.~n~F9 > Map & GPS shows where.", g_set.turf[s.arg].name.c_str()), 6000);
    } else if (s.kind == 6) {  // block soldier
        BlockSoldierSpawned(r, s.arg);
    } else if (s.kind == 5) {  // car meet driver
        MeetDriverSpawned(r, s.arg);
    } else if (s.kind == 4) {  // Yaz
        if (Has("SET_ENTITY_AS_MISSION_ENTITY")) A::SET_ENTITY_AS_MISSION_ENTITY(r, true, true);
        g_lr.yaz = r;
        A::SET_ENTITY_HEADING(r, g_life.yazHeading);
        A::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(r, true);
        A::SET_ENTITY_INVINCIBLE(r, true);
        if (Has("TASK_STAND_STILL")) A::TASK_STAND_STILL(r, 600000);
        Log("corner: Yaz spawned");
    } else if (s.kind == 3) {
        g_lr.connect = r;
        A::SET_ENTITY_HEADING(r, s.heading);
        A::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(r, true);
        if (Has("TASK_STAND_STILL")) A::TASK_STAND_STILL(r, 600000);
    } else {
        g_lr.shooters.push_back(r);
        MakeHostile(r);
    }
}
void StepLifeSpawn() {
    if (g_lr.spawning) {
        for (const Ref& r : PedsOfModel(g_lr.cur.model, g_lr.cur.at, 8.0f)) {
            bool old = false;
            for (const Ref& b : g_lr.before) old = old || Same(b, r);
            if (old || A::IS_PED_DEAD_OR_DYING(r, true)) continue;
            const Spawn s = g_lr.cur;
            EndLifeSpawn();
            Spawned(s, r);
            return;
        }
        if (g_now - g_lr.startMs > 5000) EndLifeSpawn();
        return;
    }
    if (g_lr.queue.empty() || !SHVI_API_HAS(shvi::api(), script_function_call)) return;
    const Spawn s = g_lr.queue.front();
    std::uint64_t a[13] = {};
    a[0] = s.model;
    a[1] = shvi_f2u(s.at.x) | (shvi_f2u(s.at.y) << 32);
    a[2] = shvi_f2u(s.at.z);
    a[3] = shvi_f2u(s.heading);
    a[6] = 1;
    a[10] = 1;
    g_lr.before = PedsOfModel(s.model, s.at, 30.0f);
    std::uint64_t task = 0;
    const int rc = shvi::script_function_call(kNativeModule, kCreatePedWrapper, a, 13, &task, 1);
    if (rc == SHVI_E_NOT_READY) return;
    g_lr.queue.erase(g_lr.queue.begin());
    if (rc != SHVI_OK || !task) return;
    std::uint64_t pin = 0;
    if (SHVI_API_HAS(shvi::api(), script_object_pin) && shvi::script_object_pin(task, &pin) == SHVI_OK) g_lr.pin = pin;
    g_lr.cur = s;
    g_lr.spawning = true;
    g_lr.startMs = g_now;
}
Vec3 AroundMe(float dist) {
    const float a = static_cast<float>(g_rng.Range(0, 359)) * 0.0174533f;
    return V(g_pos.x + std::sin(a) * dist, g_pos.y + std::cos(a) * dist, g_pos.z);
}
bool RivalIn(int turf) {
    for (const auto& r : g_lr.rivals)
        if (r.turf == turf) return true;
    return false;
}

// ---- who runs the block --------------------------------------------------------------------------------
// While you stand in hood turf, the gang members around you are counted every 20 s; the set with the most
// becomes that turf's owner. A block you hold (50%+) is yours whoever's around.
std::string Controller(int t) {
    if (t < 0 || t >= static_cast<int>(g_set.turf.size())) return "Nobody";
    if (corner::TurfHeld(g_set.turf[t])) return g_set.gang ? g_set.gangName + " (you)" : "You";
    FitTurf();
    return g_life.owner[t].empty() ? "Unclaimed" : g_life.owner[t];
}
void SurveyTurf() {
    const int t = TurfHere();
    if (t < 0 || g_set.turf[t].kind != corner::TurfKind::Hood) return;
    static std::vector<Ref> all(512);
    const int n = shvi::world_get_all(SHVI_ENTITY_PED, all.data(), static_cast<int>(all.size()));
    std::vector<std::pair<std::string, int>> seen;
    for (int i = 0; i < n && i < static_cast<int>(all.size()); ++i) {
        const Ref r = all[i];
        if (!Valid(r) || Same(r, g_me) || IsCrew(r) || A::IS_PED_DEAD_OR_DYING(r, true)) continue;
        if (Dist(A::GET_ENTITY_COORDS(r, false), g_pos) > 90.0f) continue;
        const char* gang = GangOf(ModelOf(r));
        if (!gang) continue;
        bool hit = false;
        for (auto& x : seen) if (x.first == gang) { ++x.second; hit = true; }
        if (!hit) seen.push_back({gang, 1});
    }
    if (seen.empty()) return;
    std::sort(seen.begin(), seen.end(), [](const auto& a, const auto& b) { return a.second > b.second; });
    FitTurf();
    if (seen[0].second >= 2 && g_life.owner[t] != seen[0].first) {
        g_life.owner[t] = seen[0].first;
        Help(Fmt("%s is %s turf.", g_set.turf[t].name.c_str(), seen[0].first.c_str()), 3500);
        Log(Fmt("corner: %s controlled by %s (%d seen)", g_set.turf[t].name.c_str(), seen[0].first.c_str(), seen[0].second).c_str());
        Changed();
    }
}
// Circles on the map: your blocks, blocks a gang runs and open turf each get their own blip style (the game
// gives no colour or label native, so the style is the only thing that can differ; the Map page names them).
std::vector<int> g_turfBlip, g_turfStyle;
void TurfBlips() {
    if (!g_showBlips || !Has("BLIP_ADD_FOR_RADIUS") || shvi::script_owner_tick() != SHVI_OK) return;
    if (g_blipFocus) {  // Deal Focus: no turf circles (see corner_blips.inc)
        for (int& h : g_turfBlip) DropBlip(h);
        return;
    }
    const std::size_t n = g_set.turf.size();
    g_turfBlip.resize(n, 0);
    g_turfStyle.resize(n, -1);
    FitTurf();
    for (std::size_t t = 0; t < n; ++t) {
        const corner::Turf& u = g_set.turf[t];
        const int style = corner::TurfHeld(u) ? 1 : !g_life.owner[t].empty() ? 2 : 0;
        if (style == g_turfStyle[t] && g_turfBlip[t]) continue;
        DropBlip(g_turfBlip[t]);
        g_turfBlip[t] = BlipAddRadius(style == 1 ? kBcTurfYours : style == 2 ? kBcTurfRival : kBcTurfOpen, V(u.x, u.y, 0.0f), u.radius);
        g_turfStyle[t] = style;
        Debug(Fmt("corner: turf %s circle style %d -> %d", u.name.c_str(), style, g_turfBlip[t]).c_str());
    }
    static bool logged = false;  // once: how many circles the game made and still has
    if (!logged && n) {
        logged = true;
        int made = 0, live = 0;
        for (std::size_t t = 0; t < n; ++t) if (g_turfBlip[t]) { ++made; if (!Has("DOES_BLIP_EXIST") || A::DOES_BLIP_EXIST(g_turfBlip[t])) ++live; }
        Log(Fmt("corner: turf circles made %d of %d, %d still exist", made, static_cast<int>(n), live).c_str());
    }
}

// ---- the corner: heat, area, night, rivals change every sale ----------------------------------------------
void LifeOpenedCorner() {
    if (Dist(g_pos, g_lr.lastSpot) > 150.0f) g_lr.salesHere = 0;  // new corner, fresh faces
    g_lr.lastSpot = g_pos;
}
void GangAttention(int turf);
void LifeAdjustDeal(corner::Deal& d, int turf) {
    if (d.outcome != corner::Outcome::Sold) return;
    FitTurf();
    const int w = Wealth(turf);
    const bool hard = g.product == corner::Meth || g.product == corner::Coke;
    int pct = 100;
    if (w == 2) pct += hard ? 25 : 5;
    if (w == 0 && hard) pct -= 15;
    if (turf >= 0 && RivalIn(turf)) pct -= 10;
    if (turf >= 0 && g_life.boostMin[turf] > 0) pct += 15;
    pct += 5 * g_skill[SkTongue];
    const int q = CarryQ(g.product);
    const int paid = d.paid * pct / 100 * q / 100;
    if (q < 70 && d.regular >= 0 && g_set.loyalty[d.regular] > 0) {
        g_set.loyalty[d.regular] = std::max(0, g_set.loyalty[d.regular] - 2);
        Help(Fmt("%s: \"This stepped on. I'ma look elsewhere if it stays like this.\"", corner::kRegularNames[d.regular]), 4000);
    }
    g_set.earnings += paid - d.paid;
    d.paid = paid;
    // Heat: every sale, more for big ones, a hot spot, a stale corner, or carrying too much.
    ++g_lr.salesHere;
    float add = 2.0f + d.units / 4.0f;
    if (turf < 0 || g_set.turf[turf].kind == corner::TurfKind::Hot) add += 3.0f;
    if (g_lr.salesHere > 6) add += 2.0f;
    if (CarryLoad() > CarryCap()) add *= 1.5f;
    add *= 1.0f - 0.15f * g_skill[SkLowKey];
    g_life.heat = std::min(100.0f, g_life.heat + add);
    if (turf >= 0) g_life.areaHeat[turf] = std::min(100, g_life.areaHeat[turf] + 3);
    // People talk more when you're hot, in rich areas; less at night.
    const int area = turf >= 0 ? g_life.areaHeat[turf] : 50;
    int extra = static_cast<int>(g_set.rules[g.product].snitchPct * (g_life.heat / 100.0f + area / 150.0f));
    if (w == 2) extra = extra * 3 / 2;
    if (g_life.heat > 50) extra += static_cast<int>((g_life.heat - 50) / 5);  // a cop on foot saw it
    if (!d.snitched && g_rng.Chance(std::min(60, extra))) d.snitched = true;
    if (d.snitched && Night() && g_rng.Chance(50)) d.snitched = false;      // dark out: nobody saw
    // A rival on this block sends shooters after a sale sometimes.
    if (turf >= 0 && RivalIn(turf) && g_lr.shooters.empty() && g_rng.Chance(10 + area / 5)) {
        for (const auto& r : g_lr.rivals)
            if (r.turf == turf) {
                const std::uint64_t m = ModelOf(r.ped);
                QueueSpawn(m, AroundMe(30.0f), 0, 2, turf);
                QueueSpawn(m, AroundMe(32.0f), 0, 2, turf);
                Help("~r~Rival set's sending shooters. Watch your back.", 5000);
                break;
            }
    }
    GangAttention(turf);
}
// ---- selling off your block: the local gang notices -------------------------------------------------------
// Sell anywhere. Off your own hood (a block you hold, or one your set runs) each sale raises that gang's
// attention here; it cools a little every minute. 25: a warning text. 50: their people nearby step to you.
// 80: they send shooters. Your joined set never minds.
struct GangEye { std::string key, gang; int attn = 0; bool warned = false; };
std::vector<GangEye> g_gangEyes;
void GangAttentionMinute() {
    for (auto& e : g_gangEyes) { e.attn = std::max(0, e.attn - 2); if (e.attn < 15) e.warned = false; }
}
void GangAttention(int turf) {
    if (turf >= 0 && corner::TurfHeld(g_set.turf[turf])) return;  // your block
    // Who's around: count gang members within 70 m by set, skipping your own set and crew.
    static std::vector<Ref> all(512);
    const int n = shvi::world_get_all(SHVI_ENTITY_PED, all.data(), static_cast<int>(all.size()));
    const bool rel = Has("GET_PED_RELATIONSHIP_GROUP_HASH");
    std::vector<std::pair<std::string, int>> seen;
    std::vector<Ref> members;
    std::uint64_t model = 0;
    for (int i = 0; i < n && i < static_cast<int>(all.size()); ++i) {
        const Ref r = all[i];
        if (!Valid(r) || Same(r, g_me) || IsCrew(r) || A::IS_PED_DEAD_OR_DYING(r, true)) continue;
        if (Dist(A::GET_ENTITY_COORDS(r, false), g_pos) > 70.0f) continue;
        const char* gang = GangOf(ModelOf(r));
        if (!gang) continue;
        if (rel && g_set.joinedRel && A::GET_PED_RELATIONSHIP_GROUP_HASH(r) == g_set.joinedRel) continue;  // your set
        if (!g_set.joinedName.empty() && g_set.joinedName == gang) continue;
        bool hit = false;
        for (auto& x : seen) if (x.first == gang) { ++x.second; hit = true; }
        if (!hit) seen.push_back({gang, 1});
    }
    std::string gang = turf >= 0 && turf < static_cast<int>(g_life.owner.size()) ? g_life.owner[turf] : std::string();
    if (!gang.empty() && !g_set.joinedName.empty() && gang == g_set.joinedName) return;  // your set's block
    if (gang.empty() && !seen.empty()) {
        std::sort(seen.begin(), seen.end(), [](const auto& a, const auto& b) { return a.second > b.second; });
        gang = seen[0].first;
    }
    if (gang.empty()) return;  // nobody runs it and nobody's watching
    for (int i = 0; i < n && i < static_cast<int>(all.size()); ++i) {  // that gang's people here
        const Ref r = all[i];
        if (!Valid(r) || Same(r, g_me) || IsCrew(r) || A::IS_PED_DEAD_OR_DYING(r, true)) continue;
        if (Dist(A::GET_ENTITY_COORDS(r, false), g_pos) > 70.0f) continue;
        const char* gg = GangOf(ModelOf(r));
        if (!gg || gang != gg) continue;
        if (rel && g_set.joinedRel && A::GET_PED_RELATIONSHIP_GROUP_HASH(r) == g_set.joinedRel) continue;
        members.push_back(r);
        if (!model) model = ModelOf(r);
    }
    const std::string key = turf >= 0 ? g_set.turf[turf].key : Fmt("street_%d_%d", static_cast<int>(g_pos.x / 200), static_cast<int>(g_pos.y / 200));
    GangEye* e = nullptr;
    for (auto& x : g_gangEyes) if (x.key == key) e = &x;
    if (!e) { g_gangEyes.push_back({key, gang, 0, false}); e = &g_gangEyes.back(); }
    e->gang = gang;
    const int before = e->attn;
    e->attn = std::min(100, e->attn + 12 + static_cast<int>(members.size()) * 3);
    Log(Fmt("corner: %s attention %d -> %d (%d of them around)", gang.c_str(), before, e->attn, static_cast<int>(members.size())).c_str());
    if (e->attn >= 25 && !e->warned) {
        e->warned = true;
        PhoneText("Unknown", Fmt("Who you with? This %s block. Take that somewhere else.", gang.c_str()), 7000);
    }
    if (e->attn >= 50 && before < 50 && !members.empty()) {
        int k = 0;
        for (const Ref& r : members) { if (k++ >= 2) break; MakeHostile(r); }
        Help(Fmt("~r~%s don't like you selling here.~s~ Move, or hold it down.", gang.c_str()), 5000);
    }
    if (e->attn >= 80 && g_lr.shooters.empty() && model && g_rng.Chance(40)) {
        QueueSpawn(model, AroundMe(30.0f), 0, 2, turf);
        QueueSpawn(model, AroundMe(33.0f), 0, 2, turf);
        Help(Fmt("~r~%s sent shooters.~s~ Off your block, you're fair game.", gang.c_str()), 5000);
        e->attn = 55;
    }
}
int LifeBuyerEveryPct(int turf) { return turf >= 0 && RivalIn(turf) ? 150 : 100; }

// A buyer reaches you. Sometimes it's a jack: he takes some of your pack and runs or swings.
bool LifeRobbery(const Ref& buyer) {
    if (Valid(g_lr.robber)) return false;
    const int w = Wealth(g.turf);
    int pct = 1 + (w == 0 ? 4 : 0) + (CarryLoad() > CarryCap() ? 5 : 0) + (g.turf >= 0 && RivalIn(g.turf) ? 3 : 0);
    pct = std::max(0, pct - 2 * g_skill[SkStreetSmart]);
    if (!g_rng.Chance(pct) || g_set.stash[g.product] <= 1) return false;
    const int take = std::max(1, g_set.stash[g.product] / 4);
    g_set.stash[g.product] -= take;
    g_lr.robber = buyer;
    g_lr.robProd = g.product;
    g_lr.robUnits = take;
    g_lr.robMs = g_now;
    MakeHostile(buyer);
    Help(Fmt("~r~It's a jack!~s~ He snatched %d %s. Drop him in 90 seconds to get it back.", take, g_set.rules[g.product].name), 6000);
    Changed();
    return true;
}

// ---- plugs: rep, stock, Big Loc ---------------------------------------------------------------------------
bool LifeStockOk(int plug, corner::Product p, int units) {
    if (g_life.stock[plug][p] >= units) return true;
    const int has = static_cast<int>(g_life.stock[plug][p]);
    if (plug == 0) {
        Help(Fmt("Boobie: \"I'm dry on %s. Only got %d.\"%s", g_set.rules[p].name, has,
                 g_life.locStage == 0 ? "~n~\"Hit my people. Big Loc. Tell him I sent you.\" Big Loc is on the map now."
                                      : "~n~Try Big Loc, or wait for Boobie to restock."), 6000);
        if (g_life.locStage == 0) { g_life.locStage = 1; LifeBlips(); }
    } else {
        Help(Fmt("Big Loc: \"I only got %d %s right now.\"", has, g_set.rules[p].name), 4000);
    }
    return false;
}
void LifeBought(int plug, corner::Product p, int units, long long cost) {
    MergeCarryQ(p, g_set.stash[p] - units, units, 100);
    g_life.stock[plug][p] -= units;
    const int before = RepLevel(plug);
    g_life.plugRep[plug] += static_cast<int>(cost / 100);
    const long long back = cost * before / 100;  // 1% off per level
    if (back > 0) g_set.earnings += back;
    if (RepLevel(plug) > before)
        Help(Fmt("~g~%s trusts you more.~s~ Level %d: %d%% off, bigger fronts, faster restock.", kPlugName[plug], RepLevel(plug), RepLevel(plug)), 5000);
}
void LifeDebtPaid(long long paid) { g_life.plugRep[0] += static_cast<int>(paid / 500); }
int LocMaxOrder() { return 10 + 20 * RepLevel(1); }
bool LocSells(corner::Product p) { return p <= corner::Lean || RepLevel(1) >= (p == corner::Meth ? 1 : 2); }
long long LocCost(corner::Product p, int units) { return corner::PlugCost(g_set, p, units) * kLocPricePct[p] / 100; }

void BuyFromLoc(corner::Product p, int units, bool tab) {
    PullWallet();
    if (!WithLoc()) { Help(Fmt("Big Loc's at %s (%s).", g_life.locSpot.c_str(), Where(LocPos()).c_str()), 3000); return; }
    if (g_life.locStage < 3) { Help("Big Loc: \"I don't know you yet. Run that pack for me first.\"", 4000); return; }
    if (!LocSells(p)) { Help(Fmt("Big Loc: \"%s? Not till I trust you more.\" (Loc level %d)", g_set.rules[p].name, p == corner::Meth ? 1 : 2), 4000); return; }
    if (units > LocMaxOrder()) { Help(Fmt("Big Loc: \"Slow down. %d max for now.\"", LocMaxOrder()), 3500); return; }
    if (!LifeStockOk(1, p, units)) return;
    const long long cost = LocCost(p, units);
    if (tab) {
        const long long limit = 2500LL * RepLevel(1);
        if (RepLevel(1) < 3) { Help("Big Loc: \"Credit? Not yet.\" (Loc level 3)", 3500); return; }
        if (g_life.locDebt + cost > limit) { Help(Fmt("Big Loc: \"Your tab's capped at %s.\"", Money(limit).c_str()), 3500); return; }
        g_life.locDebt += cost;
    } else {
        if (cost > g_set.earnings) { Help(Fmt("Big Loc: \"That's %s. Come correct.\"", Money(cost).c_str()), 3500); return; }
        g_set.earnings -= cost;
    }
    g_set.stash[p] += units;
    LifeBought(1, p, units, cost);
    Help(Fmt("Big Loc: \"Handle that.\"~n~%d %s for %s%s.", units, g_set.rules[p].name, Money(cost).c_str(), tab ? " on your tab" : ""), 4000);
    Changed();
}
void PayLoc() {
    PullWallet();
    if (!WithLoc()) { Help("Pay Big Loc in person.", 3000); return; }
    const long long pay = std::min(g_life.locDebt, g_set.earnings);
    if (pay <= 0) { Help(g_life.locDebt ? "You're broke." : "You don't owe Loc.", 3000); return; }
    g_life.locDebt -= pay;
    g_set.earnings -= pay;
    g_life.plugRep[1] += static_cast<int>(pay / 500);
    if (!g_life.locDebt) g_life.locDebtMin = 0;
    Help(Fmt("Paid Big Loc %s.%s", Money(pay).c_str(), g_life.locDebt ? Fmt(" Still owe %s.", Money(g_life.locDebt).c_str()).c_str() : " Square."), 3500);
    Changed();
}
void AskBoobieFront() {
    if (!WithPlug()) { Help("Ask Boobie in person.", 3000); return; }
    if (g_set.debt > 0) { Help("Boobie: \"Pay what you owe first.\"", 3000); return; }
    const int lv = RepLevel(0);
    if (lv < 1) { Help("Boobie: \"Spend some money with me first.\" (Boobie level 1)", 3500); return; }
    const int k = 1 + lv / 2;
    g_set.stash[corner::Weed] += g_set.frontUnits * k;
    g_set.debt += g_set.frontPrice * k;
    g_set.debtMinutes = 0;
    g_set.lateFees = 0;
    Help(Fmt("Boobie: \"%d pounds. %s. Same rules.\"", k, Money(g_set.frontPrice * k).c_str()), 5000);
    Changed();
}

// ---- delivery runs ------------------------------------------------------------------------------------------
void StartRun(int plug, bool test) {
    if (g_life.run) { Help(Fmt("Finish the run to %s first.", g_life.runTo.c_str()), 3000); return; }
    if (plug == 0 ? !WithPlug() : !WithLoc()) { Help(Fmt("Ask %s in person.", kPlugName[plug]), 3000); return; }
    if (!test && RepLevel(plug) < 1) { Help(Fmt("%s: \"I don't hand work to strangers.\" (level 1)", kPlugName[plug]), 3500); return; }
    // A turf 400-3000 m away, never the one you're in.
    std::vector<int> ok;
    for (int i = 0; i < static_cast<int>(g_set.turf.size()); ++i) {
        const float d = Dist(V(g_pos.x, g_pos.y, 0), V(g_set.turf[i].x, g_set.turf[i].y, 0));
        if (d >= 400.0f && d <= 3000.0f) ok.push_back(i);
    }
    if (ok.empty())
        for (int i = 0; i < static_cast<int>(g_set.turf.size()); ++i)
            if (i != TurfHere()) ok.push_back(i);
    if (ok.empty()) { Help("No drop spots mapped. Mark some turf first.", 3000); return; }
    const int t = ok[static_cast<std::size_t>(g_rng.Range(0, static_cast<int>(ok.size()) - 1))];
    const float dist = Dist(V(g_pos.x, g_pos.y, 0), V(g_set.turf[t].x, g_set.turf[t].y, 0));
    Life& l = g_life;
    l.run = true;
    l.testRun = test;
    l.runPlug = plug;
    l.runX = g_set.turf[t].x;
    l.runY = g_set.turf[t].y;
    l.runTo = g_set.turf[t].name;
    l.runMinLeft = 4 + static_cast<int>(dist / 350.0f);
    l.runPay = test ? 0 : 1000 + static_cast<long long>(dist * (1.0f + 0.1f * RepLevel(plug)));
    l.runRep = test ? 0 : 25;
    LifeBlips();
    Help(Fmt("%s: \"Take this to %s. %d minutes.\"~n~Drop pin on the map. %s", kPlugName[plug], l.runTo.c_str(), l.runMinLeft,
             test ? "No pay. It's a test." : Fmt("Pays %s.", Money(l.runPay).c_str()).c_str()), 7000);
    Changed();
}
void EndRun(bool ok, const char* why) {
    Life& l = g_life;
    if (!l.run) return;
    l.run = false;
    if (ok) {
        if (l.testRun) {
            l.locStage = 3;
            l.plugRep[1] += 30;
            Help("~g~Big Loc: \"Aight. You solid.\"~s~ You can buy from him now. Small at first.", 6000);
        } else {
            g_set.earnings += l.runPay;
            l.plugRep[l.runPlug] += l.runRep;
            Help(Fmt("~g~Dropped at %s.~s~ +%s, %s trusts you more.", l.runTo.c_str(), Money(l.runPay).c_str(), kPlugName[l.runPlug]), 5000);
        }
    } else {
        l.plugRep[l.runPlug] = std::max(0, l.plugRep[l.runPlug] - 15);
        if (l.testRun) l.locStage = 2;  // he'll give you another shot
        Help(Fmt("~r~Run failed: %s.~s~ %s is not happy.", why, kPlugName[l.runPlug]), 5000);
    }
    LifeBlips();
    Changed();
}

// ---- stash at your properties -------------------------------------------------------------------------------
void StashAll(int i, bool in) {
    if (!AtProperty(i) || !g_set.props[i].owned) { Help("Be at a property you own.", 3000); return; }
    int moved = 0;
    StashQ(i, in);
    for (int q = 0; q < corner::ProductCount; ++q) {
        int& from = in ? g_set.stash[q] : g_life.propStash[i][q];
        int& to = in ? g_life.propStash[i][q] : g_set.stash[q];
        moved += from;
        to += from;
        from = 0;
    }
    Help(moved ? (in ? "Stashed everything you had on you. Safe if you get busted." : "Took everything out of the stash.") : "Nothing to move.", 3000);
    Changed();
}
void LifeRaided(int i) {
    for (int q = 0; q < corner::ProductCount; ++q) g_life.propStash[i][q] /= 2;
}

// ---- laundering: Yaz --------------------------------------------------------------------------------------
// Street cash is dirty. Yaz washes it at his spot (you pick it: F9 > Money > Yaz > Meet Yaz Here), a slice each
// minute, for a fee. Clean money is safe from busts and is the only money that goes in the real wallet.
bool WashOn() { return g_life.dirtyOn; }
long long& CleanMoney() { return g_life.clean; }
Vec3 YazPos() { return V(g_life.yazX, g_life.yazY, g_life.yazZ); }
bool WithYaz() { return g_life.yazSet && Valid(g_me) && Dist(g_pos, YazPos()) < 8.0f; }
int WashFeePct() {
    int fee = 20;
    for (int m = 0; m < corner::kPropertyCount; ++m)
        if (corner::kProperties[m].mansion && g_set.props[m].owned) fee -= 5;  // a house on the water: Yaz gives you the good rate
    return fee;
}
constexpr long long kWashPerMin = 3000;
void YazText(const char* body, int ms = 7000) { Help(Fmt("~b~TEXT - Yaz~s~~n~%s", body), ms); }
void WashDrop(long long amt) {
    SettleClean();
    if (!g_life.yazSet) { Help("Yaz hasn't got a spot yet. Stand where he should be and pick F9 > Money > Yaz > Meet Yaz Here.", 5000); return; }
    if (!WithYaz()) { Help(Fmt("Yaz is at %s (%s). Bring the cash to him.", g_life.yazSpot.c_str(), Where(YazPos()).c_str()), 3500); return; }
    amt = std::min(amt, g_set.earnings);
    if (amt <= 0) { Help("No dirty cash on you.", 2500); return; }
    g_set.earnings -= amt;
    g_life.yazWash += amt;
    Help(Fmt("Yaz: \"%s. I'll have it clean for you, %d%% for me. Give me a few.\"", Money(amt).c_str(), WashFeePct()), 5000);
    SaveNow();
    Changed();
}
void WashMinute() {
    if (g_life.yazWash <= 0) return;
    const long long n = std::min(g_life.yazWash, kWashPerMin);
    const long long out = n * (100 - WashFeePct()) / 100;
    g_life.yazWash -= n;
    g_life.clean += out;
    g_life.washed += out;
    if (g_life.yazWash == 0) YazText(Fmt("It's done. You're clean. %s", Money(g_life.clean).c_str()).c_str());
    g_saveDue = true;
    Changed();
}
void StepYaz() {
    if (!g_life.yazSet || !g_life.dirtyOn) {  // laundering off: let him go
        if (Valid(g_lr.yaz)) {
            if (A::DOES_ENTITY_EXIST(g_lr.yaz)) A::SET_PED_AS_NO_LONGER_NEEDED(g_lr.yaz.lo);
            g_lr.yaz = Ref{};
        }
        return;
    }
    if (Valid(g_lr.yaz)) {
        if (!A::DOES_ENTITY_EXIST(g_lr.yaz) || A::IS_PED_DEAD_OR_DYING(g_lr.yaz, true)) { g_lr.yaz = Ref{}; g_lr.yazNextMs = g_now + 60000; }
    } else if (Dist(g_pos, YazPos()) < 150.0f && g_now >= g_lr.yazNextMs && !g_lr.spawning) {
        bool queued = false;
        for (const Spawn& s : g_lr.queue) queued = queued || s.kind == 4;
        if (!queued) QueueSpawn(kModelYaz, YazPos(), g_life.yazHeading, 4, 0);
        g_lr.yazNextMs = g_now + 8000;
    }
}
void MeetYazHere() {
    if (!Valid(g_me)) return;
    const float hd = A::GET_ENTITY_HEADING(g_me);
    const float h = hd * 0.0174533f;
    g_life.yazX = g_pos.x - std::sin(h) * 1.6f; g_life.yazY = g_pos.y + std::cos(h) * 1.6f; g_life.yazZ = g_pos.z;
    g_life.yazHeading = hd + 180.0f;
    g_life.yazSet = true;
    const int t = TurfHere();
    g_life.yazSpot = t >= 0 ? g_set.turf[t].name : Where(g_pos);
    if (Valid(g_lr.yaz) && A::DOES_ENTITY_EXIST(g_lr.yaz)) A::SET_ENTITY_COORDS(g_lr.yaz, YazPos(), false, false, false, false, 0.0f);
    DropBlip(g_lr.blipYaz);
    LifeBlips();
    LifeSave();
    Log(Fmt("corner: Yaz spot x=%.2f y=%.2f z=%.2f heading=%.1f (%s)", g_life.yazX, g_life.yazY, g_life.yazZ, g_life.yazHeading,
            g_life.yazSpot.c_str()).c_str());
    Help(Fmt("Yaz will meet you here from now on.~n~x %.1f  y %.1f  z %.1f (also in shvi.log)", g_life.yazX, g_life.yazY, g_life.yazZ), 7000);
}
void BuildYazPage(ui::Page& yaz) {
    const bool with = WithYaz();
    yaz.Section("YAZ WASHES MONEY");
    yaz.Button("Where", [] {}).Tag(!g_life.yazSet ? "NO SPOT YET" : with ? "HERE" : Where(YazPos()), with ? kGreen : kGrey);
    if (g_life.yazSet) yaz.Button("Set GPS to Yaz", [] { SetGps("Yaz", YazPos()); });
    yaz.Button("Wash $5,000", [] { WashDrop(5000); }).Tag(Fmt("%d%% fee", WashFeePct()), kGrey).Dim(!with || g_set.earnings <= 0)
        .Hint("Hand Yaz dirty cash. It comes back clean, $3,000 a minute, minus his cut. Owning the Mansion gets you a better rate.");
    yaz.Button("Wash All Dirty Cash", [] { WashDrop(g_set.earnings); }).Tag(Money(g_set.earnings), kGold).Dim(!with || g_set.earnings <= 0);
    yaz.Button("With Yaz Now", [] {}).Tag(Money(g_life.yazWash), kGreen);
    yaz.Button("Clean Money", [] {}).Tag(Money(g_life.clean), kGreen);
    yaz.Section("HIS SPOT");
    yaz.Button("Meet Yaz Here", [] { MeetYazHere(); })
        .Hint("Stand where Yaz should be, facing where he'll stand. Coordinates go in shvi.log.");
}

// ---- crew on the corners ------------------------------------------------------------------------------------
void PostCrew(int i) {
    if (Jailed(i)) { Help(Fmt("%s is locked up. Bail them out first (F9 > Gang & Crew).", corner::CrewName(g_set, i)), 3000); return; }
    const int t = TurfHere();
    if (t < 0 || g_set.turf[t].kind != corner::TurfKind::Hood) { Help("Stand on hood turf to post someone there.", 3000); return; }
    const int units = std::min(g_plugQty, g_set.stash[g.product]);
    if (units <= 0) { Help(Fmt("You have no %s to give them.", g_set.rules[g.product].name), 3000); return; }
    g_set.stash[g.product] -= units;
    g_life.post[i] = t;
    g_life.postProd[i] = g.product;
    g_life.postUnits[i] = units;
    LetGo(g_crew.ped[i]);
    g_crew.ped[i] = Ref{};
    Help(Fmt("%s is working %s with %d %s. They keep 20%%.", corner::CrewName(g_set, i), g_set.turf[t].name.c_str(), units,
             g_set.rules[g.product].name), 4000);
    Changed();
}
void BailOut(int i) {
    if (!Jailed(i)) return;
    const long long cost = BailCost(i);
    if (g_set.earnings < cost) { Help(Fmt("Bail's %s. You don't have it.", Money(cost).c_str()), 3000); return; }
    g_set.earnings -= cost;
    g_life.jailMin[i] = 0;
    Help(Fmt("Paid %s bail. %s is out.", Money(cost).c_str(), corner::CrewName(g_set, i)), 3500);
    Changed();
}
void PullCrew(int i) {
    g_set.stash[g_life.postProd[i]] += g_life.postUnits[i];
    Help(Fmt("%s is off the block. Gave back %d %s.", corner::CrewName(g_set, i), g_life.postUnits[i], g_set.rules[g_life.postProd[i]].name), 3500);
    g_life.post[i] = -1;
    g_life.postUnits[i] = 0;
    Changed();
}
void CollectWorkers() {
    if (g_life.workerBank <= 0) { Help("Nothing to pick up yet.", 2500); return; }
    const long long kept = ExtrasSkim(g_life.workerBank);
    g_set.earnings += kept;
    Help(Fmt("Picked up %s from the workers.", Money(kept).c_str()), 3500);
    g_life.workerBank = 0;
    Changed();
}
// Called before corner::RemoveCrew shifts the roster.
void LifeCrewRemoved(int i) {
    LoyaltyRemoved(i);
    if (Posted(i)) g_set.stash[g_life.postProd[i]] += g_life.postUnits[i];
    for (int j = i; j + 1 < corner::kMaxCrew; ++j) {
        g_life.post[j] = g_life.post[j + 1];
        g_life.postProd[j] = g_life.postProd[j + 1];
        g_life.postUnits[j] = g_life.postUnits[j + 1];
    }
    g_life.post[corner::kMaxCrew - 1] = -1;
    g_life.postUnits[corner::kMaxCrew - 1] = 0;
}

// ---- flips: sneakers and merch -------------------------------------------------------------------------------
void BuyShoe(int s) {
    PullWallet();
    const int price = g_life.shoePrice[s];
    if (g_set.earnings < price) { Help(Fmt("That pair is %s.", Money(price).c_str()), 2500); return; }
    g_set.earnings -= price;
    ++g_life.shoes[s];
    Help(Fmt("Bought %s at resale for %s. You have %d.", kSneakers[s].name, Money(price).c_str(), g_life.shoes[s]), 3500);
    Changed();
}

// A drop: a pair is out in the city for a few minutes. Pick it in Flips and the connect waits behind the shoe
// store with it; get there before the clock runs out and it's yours at retail.
int DropPrice() { return g_life.dropShoe >= 0 ? kSneakers[g_life.dropShoe].base * 6 / 10 : 0; }
const Life::ShoeSpot& DropSpot() {
    if (g_lr.hasPickup) return g_lr.pickup;  // your last F3 spot wins
    if (g_life.dropSpot < 0 || g_life.dropSpot >= static_cast<int>(g_life.shoeSpots.size())) g_life.dropSpot = 0;
    return g_life.shoeSpots[g_life.dropSpot];
}
Vec3 DropAt() { const auto& d = DropSpot(); return V(d.x, d.y, d.z); }
void EndMeet() {
    g_life.meet = false;
    DropBlip(g_lr.blipMeet);
    if (Valid(g_lr.connect) && A::DOES_ENTITY_EXIST(g_lr.connect)) {
        A::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(g_lr.connect, false);
        if (Has("TASK_WANDER_STANDARD")) A::TASK_WANDER_STANDARD(g_lr.connect, 0.0f, 0);
    }
    g_lr.connect = Ref{};
    g_lr.connectQueued = false;
}
void StartShoeMeet() {
    if (g_life.dropShoe < 0 || g_life.dropPairs <= 0) { Help("That drop is gone.", 2500); return; }
    PullWallet();  // with Real money on, the price may be sitting in the wallet
    if (g_set.earnings < DropPrice()) { Help(Fmt("Bring %s for the pair.", Money(DropPrice()).c_str()), 3000); return; }
    g_life.meet = true;
    DropBlip(g_lr.blipMeet);
    if (g_showBlips && Has("BLIP_ADD_FOR_COORDS")) g_lr.blipMeet = BlipAddAt(kBcMeet, V(DropAt().x, DropAt().y, g_pos.z));
    SetGps("Sneaker meet: " + DropSpot().name, DropAt());
    Help(Fmt("~y~Sneaker connect:~s~ \"Meet me at %s. %d minutes or I sell 'em.\"~n~GPS is set: %s. Get within a few steps of the pin.", DropSpot().name.c_str(),
             g_life.dropMinLeft, Where(DropAt()).c_str()), 7000);
    Changed();
}
void StepShoeMeet() {
    if (!g_life.meet) { g_meetPrompt = false; g_keyAct = false; return; }
    if (g_life.dropShoe < 0) { EndMeet(); Help("Too slow. The connect sold the pair.", 3500); return; }
    const Vec3 at = DropAt();
    const float d = Dist(V(g_pos.x, g_pos.y, 0), V(at.x, at.y, 0));
    if (d < 40.0f && !g_lr.connectQueued) {
        g_lr.connectQueued = true;
        QueueSpawn(kModelConnect, V(at.x, at.y, at.z != 0.0f ? at.z : g_pos.z), 0.0f, 3, 0);
    }
    // Reaching the pin is enough (the saved spots are rough, and the connect may not show where you expect).
    const bool close = d < 12.0f || (Valid(g_lr.connect) && A::DOES_ENTITY_EXIST(g_lr.connect) &&
                                    Dist(A::GET_ENTITY_COORDS(g_lr.connect, false), g_pos) < 2.5f);
    static ULONGLONG logAt = 0;
    if (g_now >= logAt) {
        logAt = g_now + 5000;
        Log(Fmt("corner: shoe meet: %.1f m from pin %s (%.0f,%.0f), connect %s%s", d, DropSpot().name.c_str(), at.x, at.y,
                g_lr.connectQueued ? "queued" : "not yet", Valid(g_lr.connect) ? ", spawned" : "").c_str());
    }
    g_meetPrompt = close;
    if (!close) { g_keyAct = false; return; }  // a press from before you walked off doesn't buy later
    static ULONGLONG promptAt = 0;
    if (!g_keyAct.exchange(false)) {
        if (g_now >= promptAt) {
            promptAt = g_now + 2500;
            Help(Fmt("~y~Sneaker connect:~s~ \"%s, %s. You want 'em?\"~n~G / D-pad Right: cop the pair", kSneakers[g_life.dropShoe].name,
                     Money(DropPrice()).c_str()), 2600);
        }
        return;
    }
    g_meetPrompt = false;
    Log("corner: shoe meet: bought");
    PullWallet();
    const int s = g_life.dropShoe;
    if (g_set.earnings < DropPrice()) { Help(Fmt("\"%s. You short.\"", Money(DropPrice()).c_str()), 3000); return; }
    g_set.earnings -= DropPrice();
    ++g_life.shoes[s];
    if (--g_life.dropPairs <= 0) g_life.dropMinLeft = 0;
    Help(Fmt("~g~Copped %s~s~ at retail (%s). Resale's %s right now.", kSneakers[s].name, Money(DropPrice()).c_str(),
             Money(g_life.shoePrice[s]).c_str()), 5000);
    EndMeet();
    Changed();
}
// Inside a shoe store you marked: general-release pairs at the shelf price. Limited drops are never on the
// shelf; those still come from the connect out back.
int StoreHere() {
    for (std::size_t i = 0; i < g_life.shoeSpots.size(); ++i) {
        const auto& s = g_life.shoeSpots[i];
        if (Dist(V(g_pos.x, g_pos.y, 0), V(s.x, s.y, 0)) < 30.0f) return static_cast<int>(i);
    }
    return -1;
}
int ShelfPrice(int s) { return kSneakers[s].base; }
void BuyShoeInStore(int s) {
    if (StoreHere() < 0) { Help("Go inside a shoe store you marked first.", 3000); return; }
    if (s == g_life.dropShoe) { Help("That one's a limited drop. Only the connect has it.", 3000); return; }
    PullWallet();
    const int price = ShelfPrice(s);
    if (g_set.earnings < price) { Help(Fmt("That pair is %s on the shelf.", Money(price).c_str()), 2500); return; }
    g_set.earnings -= price;
    ++g_life.shoes[s];
    Help(Fmt("Bought %s off the shelf for %s. You have %d.", kSneakers[s].name, Money(price).c_str(), g_life.shoes[s]), 3500);
    Changed();
}
void MarkShoeSpot() {
    const float h = A::GET_ENTITY_HEADING(g_me);
    (void)h;
    const int t = TurfHere();
    g_life.shoeSpots.push_back({t >= 0 ? "Foot Locker by " + g_set.turf[t].name : Fmt("Foot Locker #%d", static_cast<int>(g_life.shoeSpots.size()) + 1),
                                g_pos.x, g_pos.y, g_pos.z});
    LifeSave();
    Help("Saved. Buy off the shelf here, and limited drops meet you out back.", 3500);
    g_dirty = true;
}
void SellShoe(int s) {
    if (g_life.shoes[s] <= 0) { Help("You don't have that pair.", 2500); return; }
    const int net = g_life.shoePrice[s] * 9 / 10;  // the app takes 10%
    --g_life.shoes[s];
    g_set.earnings += net;
    Help(Fmt("Sold a pair of %s for %s after fees.", kSneakers[s].name, Money(net).c_str()), 3500);
    Changed();
}
void BuyMerch() {
    PullWallet();
    if (corner::OwnedCount(g_set) == 0) { Help("You need a property to run a merch table out of.", 3000); return; }
    if (g_set.earnings < 1500) { Help("A batch of 50 shirts and hoodies is $1,500.", 3000); return; }
    g_set.earnings -= 1500;
    g_life.merch += 50;
    Help(Fmt("Printed 50 pieces of %s merch. They sell on their own from your spots.", g_set.gangName.c_str()), 4000);
    Changed();
}

// ---- every frame-ish (100 ms) and every second / minute --------------------------------------------------------
// Within 200 m of a block you hold, 3 of your people (plus anyone you posted there) show up and walk it.
// Leave (280 m+) and they go inside; a dead one is replaced after 3 minutes.
void StepBlockCrew() {
    static int nextMs = 0;
    if (nextMs - g_now > 2000) {  // the game timer went back (load): don't wait out the old clock
        nextMs = 0;
        for (int t = 0; t < 64; ++t) g_blockQueuedMs[t] = g_blockRespawnMs[t] = 0;
    }
    if (g_now < nextMs) return;
    nextMs = g_now + 2000;
    const int n = std::min(64, static_cast<int>(g_set.turf.size()));
    for (std::size_t i = 0; i < g_block.size();) {
        BlockSoldier& b = g_block[i];
        const bool gone = !Valid(b.ped) || !A::DOES_ENTITY_EXIST(b.ped);
        const bool dead = !gone && A::IS_PED_DEAD_OR_DYING(b.ped, true);
        const bool lost = b.turf >= n || !corner::TurfHeld(g_set.turf[b.turf]);
        const bool away = !gone && !lost && Dist(g_pos, V(g_set.turf[b.turf].x, g_set.turf[b.turf].y, g_pos.z)) > 280.0f;
        if (gone || dead || lost || away) {
            if (dead && b.turf < 64) { g_blockRespawnMs[b.turf] = g_now + 180000; Log("corner: block soldier down; another in 3 min"); }
            if (!gone) A::SET_PED_AS_NO_LONGER_NEEDED(b.ped.lo);
            g_block.erase(g_block.begin() + static_cast<long>(i));
            continue;
        }
        if (g_now >= b.retaskMs && !A::IS_PED_IN_COMBAT(b.ped, Ref{})) {  // keep them walking the block
            b.retaskMs = g_now + g_rng.Range(20000, 40000);
            if (Has("TASK_WANDER_IN_AREA"))
                A::TASK_WANDER_IN_AREA(b.ped, V(g_set.turf[b.turf].x, g_set.turf[b.turf].y, g_pos.z), 35.0f, 2.0f, 8.0f, false);
            else if (Has("TASK_WANDER_STANDARD")) A::TASK_WANDER_STANDARD(b.ped, 0.0f, 0);
        }
        ++i;
    }
    const std::uint64_t model = BlockModel();
    if (!model) return;
    for (int t = 0; t < n; ++t) {
        const corner::Turf& u = g_set.turf[t];
        if (!corner::TurfHeld(u) || g_now < g_blockRespawnMs[t]) continue;
        if (Dist(g_pos, V(u.x, u.y, g_pos.z)) > 200.0f) continue;
        if (g_blockQueuedMs[t] && g_now - g_blockQueuedMs[t] < 10000) continue;  // one at a time
        int have = 0, posted = 0;
        for (const auto& b : g_block) have += b.turf == t ? 1 : 0;
        for (int i = 0; i < g_set.crewCount; ++i) posted += Posted(i) && g_life.post[i] == t ? 1 : 0;
        if (have >= std::min(6, 3 + posted)) continue;
        const float a = static_cast<float>(g_rng.Range(0, 359)) * 0.0174533f, r = static_cast<float>(g_rng.Range(8, 25));
        const Vec3 at = V(u.x + std::sin(a) * r, u.y + std::cos(a) * r, g_pos.z);
        QueueSpawn(model, at, static_cast<float>(g_rng.Range(0, 359)), 6, t);
        g_blockQueuedMs[t] = g_now;
        return;
    }
}
void LifeStep() {
    if (!Valid(g_me)) return;
    StepLifeSpawn();
    StepBlockCrew();
    // Busted or dead: you lose what's on you (stash at your properties is safe).
    const bool dead = A::IS_PED_DEAD_OR_DYING(g_me, true);
    const bool busted = Has("IS_PLAYER_BEING_ARRESTED") && A::IS_PLAYER_BEING_ARRESTED(g_me, true);
    if ((dead || busted) && !g_lr.down) {
        g_lr.down = true;
        int lost = 0;
        if (g_life.loseOnBust)
            for (int q = 0; q < corner::ProductCount; ++q) { lost += g_set.stash[q]; g_set.stash[q] = 0; }
        long long cashLost = 0;
        if (g_life.loseOnBust && WashOn()) {  // dirty cash on you: half of it is gone. Clean money is in the bank.
            SettleClean();
            cashLost = std::max(0LL, g_set.earnings - g_set.dirtyThreshold) / 2;  // pocket money under the threshold is safe
            g_set.earnings -= cashLost;
        }
        if (cashLost) Help(Fmt("~r~%s %s of your dirty cash.~s~ Get it to Yaz to wash it.", busted ? "The cops took" : "You dropped",
                               Money(cashLost).c_str()), 6000);
        if (busted) { g_life.heat = 0; ++g_life.busts; }
        if (g_life.run) EndRun(false, busted ? "you got knocked" : "you got dropped");
        if (lost) Help(Fmt("~r~%s.~s~ Everything on you is gone (%d units). Keep the rest in a stash.", busted ? "Busted" : "Wasted", lost), 7000);
        Changed();
    } else if (!dead && !busted && g_lr.down && A::GET_PLAYER_WANTED_LEVEL(g_me) == 0) {
        g_lr.down = false;
    }
    // Delivery arrival.
    if (g_life.run && Dist(V(g_pos.x, g_pos.y, 0), V(g_life.runX, g_life.runY, 0)) < 25.0f && !A::IS_PED_DEAD_OR_DYING(g_me, true))
        EndRun(true, "");
    // The jack: kill him, get it back.
    if (Valid(g_lr.robber)) {
        const bool gone = !A::DOES_ENTITY_EXIST(g_lr.robber);
        if (!gone && A::IS_PED_DEAD_OR_DYING(g_lr.robber, true)) {
            g_set.stash[g_lr.robProd] += g_lr.robUnits;
            Help(Fmt("~g~Got it back.~s~ %d %s.", g_lr.robUnits, g_set.rules[g_lr.robProd].name), 3500);
            g_lr.robber = Ref{};
            Changed();
        } else if (gone || g_now - g_lr.robMs > 90000 || Dist(A::GET_ENTITY_COORDS(g_lr.robber, false), g_pos) > 120.0f) {
            Help(Fmt("He got away with %d %s.", g_lr.robUnits, g_set.rules[g_lr.robProd].name), 3500);
            if (!gone) A::SET_PED_AS_NO_LONGER_NEEDED(g_lr.robber.lo);
            g_lr.robber = Ref{};
        }
    }
}

void StepLoc() {
    if (g_life.locStage < 1) return;
    if (Valid(g_lr.loc)) {
        if (!A::DOES_ENTITY_EXIST(g_lr.loc) || A::IS_PED_DEAD_OR_DYING(g_lr.loc, true)) { g_lr.loc = Ref{}; g_lr.locNextMs = g_now + 60000; }
    } else if (Dist(g_pos, LocPos()) < 150.0f && g_now >= g_lr.locNextMs && !g_lr.spawning) {
        bool queued = false;
        for (const Spawn& s : g_lr.queue) queued = queued || s.kind == 0;
        if (!queued) QueueSpawn(kModelLoc, LocPos(), g_life.locHeading, 0, 0);
        g_lr.locNextMs = g_now + 8000;
    }
    // First time you walk up to him.
    if (g_life.locStage == 1 && WithLoc()) {
        g_life.locStage = 2;
        Help("Big Loc: \"Boobie sent you? I don't know you. Run this pack and we'll talk.\"~n~F9 > Plugs & Supply > Big Loc > Take the Test Run.", 7000);
        Changed();
    }
}

// Any gas station: the game puts a clerk (or gas-station locals) at every one, so look for those faces close by.
// Spots you mark yourself count too, for a station whose clerk isn't out.
constexpr std::uint64_t kGasModels[] = {0x8E717F7A58C010DDull, 0xAC4F704F4B7536B6ull, 0xE06B49C0F202D12Eull,
                                        0xBA44DC4F5F1521FAull, 0x424FC7F72D736DD8ull};
struct GasStop { std::string name; Vec3 at; };
std::vector<GasStop> g_gasList;          // built-in + scouted + marked (corner_start.inc keeps it)
bool g_clerkSeen = false;                // the nearest streamed-in gas clerk
Vec3 g_clerkAt{};
bool GasListNear(float r);
void CheckGasStation() {
    bool at = GasListNear(40.0f);  // built-in, scouted (F3) and marked stations
    // Also keep the nearest streamed-in clerk: the baggie prompt and the guide's GPS use it.
    static std::vector<Ref> all(512);
    const int n = shvi::world_get_all(SHVI_ENTITY_PED, all.data(), static_cast<int>(all.size()));
    float best = 400.0f;
    bool seen = false;
    for (int i = 0; i < n && i < static_cast<int>(all.size()); ++i) {
        if (!Valid(all[i])) continue;
        const std::uint64_t m = ModelOf(all[i]);
        bool gas = false;
        for (std::uint64_t g2 : kGasModels) gas = gas || SameModel(m, g2);
        if (!gas) continue;
        const Vec3 p = A::GET_ENTITY_COORDS(all[i], false);
        const float d = Dist(p, g_pos);
        if (d < best) { best = d; g_clerkAt = p; seen = true; }
    }
    g_clerkSeen = seen;
    // Remember every station whose clerk you've walked up to: it counts from then on, even with the clerk gone.
    if (seen && best < 15.0f && !GasListNear(30.0f)) {
        g_life.gasSpots.push_back({Fmt("Gas station %d", static_cast<int>(g_life.gasSpots.size()) + 1), g_clerkAt.x, g_clerkAt.y, g_clerkAt.z});
        Log(Fmt("corner: gas station learned at %.0f,%.0f (clerk)", g_clerkAt.x, g_clerkAt.y).c_str());
        Changed();
        LifeSave();
    }
    at = at || (seen && best < (g_lr.atGas ? 45.0f : 35.0f));  // leave at 45 m, so the edge doesn't flicker
    if (at && !g_lr.atGas)
        Help("~g~Gas station.~s~ Baggies are at the counter: walk up to the clerk and press ~b~G~s~ (D-pad Right). 100 for $25.", 6000);
    if (at != g_lr.atGas) { g_lr.atGas = at; g_dirty = true; }
}
bool IsClerk(const Ref& r) {
    const std::uint64_t m = ModelOf(r);
    for (std::uint64_t g2 : kGasModels) if (SameModel(m, g2)) return true;
    return false;
}
// The closest gas clerk the game has streamed in (a few hundred meters around you), or false.
bool NearestClerk(Vec3* at, float maxD) {
    static std::vector<Ref> all(512);
    const int n = shvi::world_get_all(SHVI_ENTITY_PED, all.data(), static_cast<int>(all.size()));
    float best = maxD;
    bool found = false;
    for (int i = 0; i < n && i < static_cast<int>(all.size()); ++i) {
        if (!Valid(all[i]) || !IsClerk(all[i])) continue;
        const Vec3 p = A::GET_ENTITY_COORDS(all[i], false);
        const float d = Dist(p, g_pos);
        if (d < best) { best = d; *at = p; found = true; }
    }
    return found;
}
void MarkGasStation() {
    if (!Valid(g_me)) return;
    g_life.gasSpots.push_back({Fmt("Gas station %d", static_cast<int>(g_life.gasSpots.size()) + 1), g_pos.x, g_pos.y, g_pos.z});
    g_lr.atGas = true;
    Help("Marked. You can buy baggies, soda and candy here from now on.", 3000);
    LifeSave();
    Changed();
}

void LifeTick1s() {
    // Heat cools off: fast when you're not working, slow on a corner you've worn out.
    if (!g.open) g_life.heat -= 0.25f;
    else if (g_lr.salesHere <= 6) g_life.heat -= 0.03f;
    if (g_life.run) g_life.heat += 0.05f;
    g_life.heat = std::max(0.0f, std::min(100.0f, g_life.heat));
    if (g_life.locStage == 0 && corner::Level(g_set) >= 8) {
        g_life.locStage = 1;
        Help("~b~TEXT - Boobie~s~~n~You moving weight now. Link with my people, Big Loc. He's on your map.", 7000);
        Changed();
    }
    StepLoc();
    StepYaz();
    LifeBlips();
    static int tick = 0;
    if (++tick % 20 == 0) SurveyTurf();
    if (tick % 10 == 0) TurfBlips();
    StepShoeMeet();
    StepGps();
    if (tick % 2 == 0) CheckGasStation();
    // Rival dealers: dead ones pay out, far ones are let go.
    for (std::size_t i = 0; i < g_lr.rivals.size();) {
        auto& r = g_lr.rivals[i];
        const bool exists = A::DOES_ENTITY_EXIST(r.ped);
        if (exists && A::IS_PED_DEAD_OR_DYING(r.ped, true)) {
            const int cash = g_rng.Range(300, 1500);
            g_set.earnings += cash;
            FitTurf();
            g_life.boostMin[r.turf] = 10;
            g_life.areaHeat[r.turf] = std::min(100, g_life.areaHeat[r.turf] + 10);
            Help(Fmt("~g~Rival dealer's done.~s~ Took %s off him. %s wants product: +15%% for 10 minutes.", Money(cash).c_str(),
                     g_set.turf[r.turf].name.c_str()), 6000);
            g_lr.rivals.erase(g_lr.rivals.begin() + static_cast<long>(i));
            Changed();
            continue;
        }
        if (!exists || Dist(A::GET_ENTITY_COORDS(r.ped, false), g_pos) > 500.0f) {
            g_lr.rivals.erase(g_lr.rivals.begin() + static_cast<long>(i));
            continue;
        }
        ++i;
    }
    for (std::size_t i = 0; i < g_lr.shooters.size();) {
        const Ref r = g_lr.shooters[i];
        if (!A::DOES_ENTITY_EXIST(r) || A::IS_PED_DEAD_OR_DYING(r, true) || Dist(A::GET_ENTITY_COORDS(r, false), g_pos) > 200.0f) {
            g_lr.shooters.erase(g_lr.shooters.begin() + static_cast<long>(i));
            continue;
        }
        ++i;
    }
}

void LifeMinute() {
    GangAttentionMinute();
    Life& l = g_life;
    ExtrasMinute();
    WashMinute();
    FitTurf();
    // Plugs restock; better with rep.
    for (int p = 0; p < kPlugCount; ++p)
        for (int q = 0; q < corner::ProductCount; ++q)
            l.stock[p][q] = std::min(static_cast<float>(kStockCap[p][q]), l.stock[p][q] + kStockCap[p][q] / 30.0f * (1.0f + 0.1f * RepLevel(p)));
    for (std::size_t t = 0; t < g_set.turf.size(); ++t) {
        if (l.areaHeat[t] > 0) --l.areaHeat[t];
        if (l.boostMin[t] > 0) --l.boostMin[t];
    }
    // Big Loc's tab: 5% every 30 minutes.
    if (l.locDebt > 0 && ++l.locDebtMin % 30 == 0) {
        l.locDebt += l.locDebt / 20;
        Help(Fmt("~b~TEXT - Big Loc~s~~n~Tab's at %s. Don't make me come find you.", Money(l.locDebt).c_str()), 6000);
    }
    // Not paying Boobie: 15 minutes late his people come looking, again every 10 minutes, more of them later.
    if (corner::Late(g_set)) {
        const int over = g_set.debtMinutes - g_set.frontDueMinutes;
        if (over >= 15 && (over - 15) % 10 == 0 && g_lr.shooters.empty()) {
            const int n = over >= 60 ? 3 : 2;
            for (int i = 0; i < n; ++i) QueueSpawn(kModelHood, AroundMe(35.0f + i * 3.0f), 0, 2, -1);
            Help(Fmt("~b~TEXT - Boobie~s~~n~I told you. My people on the way. %s and this stops.", Money(g_set.debt).c_str()), 7000);
        }
    }
    // Delivery clock.
    if (l.run && --l.runMinLeft <= 0) EndRun(false, "too slow");
    // Your blocks pay: the people on them collect from the corners around them (more with your people standing there).
    {
        long long blockTake = 0;
        for (int t = 0; t < static_cast<int>(g_set.turf.size()); ++t) {
            if (!corner::TurfHeld(g_set.turf[t]) || RivalIn(t)) continue;
            int there = 0;
            for (const auto& b : g_block) there += b.turf == t ? 1 : 0;
            const int heat = l.areaHeat[t];
            blockTake += static_cast<long long>(g_rng.Range(20, 45)) * (100 - std::min(80, heat)) / 100 + there * 10;
        }
        if (blockTake > 0) {
            l.workerBank += blockTake;
            static int sinceText = 0;
            if (++sinceText >= 20 && l.workerBank >= 500) {
                sinceText = 0;
                PhoneText("Your block", Fmt("Block's been jumping. Holding %s for you. Come collect (F9 > Gang & Crew).", Money(l.workerBank).c_str()), 5000);
            }
        }
    }
    // #25: time served.
    for (int i = 0; i < corner::kMaxCrew; ++i)
        if (l.jailMin[i] > 0 && --l.jailMin[i] == 0)
            Help(Fmt("~b~TEXT - %s~s~~n~I'm out. Did my time. Hit me when you need me.", corner::CrewName(g_set, i)), 6000);
    // Workers on the corners.
    for (int i = 0; i < g_set.crewCount; ++i) {
        if (!Posted(i) || l.postUnits[i] <= 0) continue;
        const int t = l.post[i];
        if (t < 0 || t >= static_cast<int>(g_set.turf.size())) {  // that turf is gone: they come back with the product
            g_set.stash[l.postProd[i]] += l.postUnits[i];
            l.postUnits[i] = 0;
            l.post[i] = -1;
            continue;
        }
        if (l.areaHeat[t] > 60 && g_rng.Chance(8)) {
            l.postUnits[i] = 0;
            l.post[i] = -1;
            l.jailMin[i] = 3 * corner::kGameDayMinutes;  // #25: locked up 3 game days unless you bail them out
            Help(Fmt("~r~%s got picked up on %s.~s~ Bail's %s (F9 > Gang & Crew), or they sit 3 days.", corner::CrewName(g_set, i),
                     g_set.turf[t].name.c_str(), Money(BailCost(i)).c_str()), 7000);
            continue;
        }
        const corner::ProductRules& r = g_set.rules[l.postProd[i]];
        int sold = std::min(l.postUnits[i], g_rng.Range(1, 3) + (corner::TurfHeld(g_set.turf[t]) ? 1 : 0) - (RivalIn(t) ? 1 : 0));
        if (sold <= 0) continue;
        l.postUnits[i] -= sold;
        const long long take = static_cast<long long>(sold) * ((r.priceMin + r.priceMax) / 2) * corner::PricePct(g_set) / 100 * 80 / 100;
        l.workerBank += take;
        l.areaHeat[t] = std::min(100, l.areaHeat[t] + 2);
        if (l.postUnits[i] == 0) Help(Fmt("~b~TEXT - %s~s~~n~I'm out. Come grab the money and bring more.", corner::CrewName(g_set, i)), 5000);
    }
    // Sneaker market moves, with drops now and then.
    for (int s = 0; s < kSneakerCount; ++s) {
        int& p = l.shoePrice[s];
        const int base = kSneakers[s].base;
        p += p * g_rng.Range(-8, 8) / 100 + (base - p) / 10;
        if (g_rng.Chance(2)) { p = p * 3 / 2; Help(Fmt("~y~Hype:~s~ %s prices just jumped.", kSneakers[s].name), 4000); }
        p = std::max(base / 2, std::min(base * 4, p));
    }
    if (l.dropShoe >= 0 && --l.dropMinLeft <= 0) {
        l.shoePrice[l.dropShoe] = l.shoePrice[l.dropShoe] * 2;  // sold out: resale goes up
        l.dropShoe = -1;
    } else if (l.dropShoe < 0 && g_rng.Chance(10)) {
        l.dropShoe = g_rng.Range(0, kSneakerCount - 1);
        l.dropMinLeft = g_rng.Range(5, 8);
        l.dropPairs = 2;
        l.dropSpot = g_rng.Range(0, static_cast<int>(l.shoeSpots.size()) - 1);
        Help(Fmt("~y~Drop in the city:~s~ %s at retail, %d minutes. F9 > Flips & Side Hustles > Flips to link with the connect.", kSneakers[l.dropShoe].name,
                 l.dropMinLeft), 6000);
    }
    // Merch sells itself from your spots: clean money.
    if (l.merch > 0) {
        int held = 0;
        for (const corner::Turf& t : g_set.turf) held += corner::TurfHeld(t) ? 1 : 0;
        const int n = std::min(l.merch, 1 + held + corner::OwnedCount(g_set));
        l.merch -= n;
        (WashOn() ? l.clean : g_set.earnings) += n * 40;
        l.merchSold += n;
    }
    // A rival dealer may move into hood turf you don't hold, while you're there.
    const int here = TurfHere();
    if (here >= 0 && g_set.turf[here].kind == corner::TurfKind::Hood && !corner::TurfHeld(g_set.turf[here]) && !RivalIn(here) &&
        g_lr.rivals.size() < 3 && g_rng.Chance(Wealth(here) == 0 ? 10 : 5)) {
        const int look = g_rng.Range(0, kLookCount - 2);
        QueueSpawn(kLooks[look].model, AroundMe(35.0f), 0, 1, here);
    }
    KitchenMinute();
    LifeSave();
    Changed();
}

// ---- the menu -------------------------------------------------------------------------------------------------
struct MapEntry { std::string name, who; Vec3 at; ui::Color c; };
void MeetMapEntry(std::vector<MapEntry>& e);
std::vector<MapEntry> MapEntries() {
    std::vector<MapEntry> e;
    e.push_back({"Boobie - " + g_set.plugSpot, Fmt("Your plug. Re-ups, drop-offs, work. Stock: %s", g_life.stock[0][g.product] < 1 ? "dry" : "has product"), PlugPos(), kGreen});
    if (g_life.locStage >= 1)
        e.push_back({"Big Loc - " + g_life.locSpot, g_life.locStage < 3 ? "Second plug. Wants you to prove yourself." : "Second plug. Cheaper hard stuff.", LocPos(), kGold});
    if (g_life.run) e.push_back({"Drop - " + g_life.runTo, Fmt("Delivery for %s. %d min left.", kPlugName[g_life.runPlug], g_life.runMinLeft), V(g_life.runX, g_life.runY, 0), kRed});
    if (g_life.yazSet) e.push_back({"Yaz - " + g_life.yazSpot, Fmt("Washes dirty cash. Keeps %d%%.", WashFeePct()), YazPos(), kGold});
    if (g_lr.blipMeet) e.push_back({"Meet", "Your pickup / meet spot.", DropAt(), kGold});
    MeetMapEntry(e);
    for (int i = 0; i < corner::kPropertyCount; ++i) {
        const auto& p = corner::kProperties[i];
        e.push_back({p.name, g_set.props[i].owned ? Fmt("Yours. %s waiting.", Money(g_set.props[i].bank).c_str()) : Fmt("For sale: %s", Money(p.price).c_str()),
                     PropPos(i), g_set.props[i].owned ? kGreen : kGrey});
    }
    for (const auto& r : g_lr.rivals)
        if (A::DOES_ENTITY_EXIST(r.ped)) e.push_back({"Rival Dealer - " + g_set.turf[r.turf].name, "Cutting into your sales. Take him out.", A::GET_ENTITY_COORDS(r.ped, false), kRed});
    for (int i = 0; i < g_set.crewCount; ++i)
        if (Posted(i) && g_life.post[i] < static_cast<int>(g_set.turf.size())) {
            const auto& t = g_set.turf[g_life.post[i]];
            e.push_back({Fmt("%s (working)", corner::CrewName(g_set, i)), Fmt("%d %s left on %s", g_life.postUnits[i], g_set.rules[g_life.postProd[i]].name, t.name.c_str()), V(t.x, t.y, 0), kGreen});
        }
    for (int i = 0; i < static_cast<int>(g_set.turf.size()); ++i) {
        const auto& t = g_set.turf[i];
        const bool hot = t.kind == corner::TurfKind::Hot;
        e.push_back({t.name, Fmt("Run by %s. %s, %s. %s Heat %d.", Controller(i).c_str(), hot ? "Hot spot" : corner::TurfHeld(t) ? "Your block" : Fmt("%d%% yours", t.control).c_str(),
                                 WealthName(Wealth(i)), RivalIn(i) ? "Rival dealer here." : "", i < static_cast<int>(g_life.areaHeat.size()) ? g_life.areaHeat[i] : 0),
                     V(t.x, t.y, 0), hot ? kRed : corner::TurfHeld(t) ? kGreen : kGold});
    }
    return e;
}

// Name tags floating over every place on the map list, so you know what each pin is when you get close.
bool g_placeTags = true;
void DrawPlaceTags(ui::Backend& b) {
    if (!g_placeTags || !Valid(g_me) || !Has("GET_SCREEN_COORD_FROM_WORLD_COORD")) return;
    static std::vector<MapEntry> cache;
    static int at = 0;
    if (g_now - at > 1000 || g_now < at) { cache = MapEntries(); at = g_now; }
    // Nearest first; a tag that would sit on one already drawn moves up above it (no stacked, unreadable tags).
    std::vector<const MapEntry*> order;
    for (const MapEntry& e : cache) order.push_back(&e);
    std::sort(order.begin(), order.end(), [](const MapEntry* a, const MapEntry* b) { return Dist(g_pos, a->at) < Dist(g_pos, b->at); });
    struct Box { float x, y, w, h; };
    std::vector<Box> placed;
    for (const MapEntry* ep : order) {
        const MapEntry& e = *ep;
        Vec3 p = e.at;
        if (p.z == 0.0f) p.z = g_pos.z;
        const float d = Dist(g_pos, p);
        bool turf = false;  // turf names only show close up, or the screen fills with them
        for (const auto& t : g_set.turf) if (t.name == e.name) turf = d > 150.0f;
        if (d > 600.0f || d < 3.0f || turf) continue;
        std::uint64_t bx = 0, by = 0;  // float*: full cells, read the low float
        const Vec3 head = V(p.x, p.y, p.z + 2.5f + d * 0.01f);
        if (!A::GET_SCREEN_COORD_FROM_WORLD_COORD(head, reinterpret_cast<std::uint64_t>(&bx), reinterpret_cast<std::uint64_t>(&by))) continue;
        float sx = 0, sy = 0;
        std::memcpy(&sx, &bx, 4); std::memcpy(&sy, &by, 4);
        if (sx <= 0.0f || sx >= 1.0f || sy <= 0.0f || sy >= 1.0f) continue;
        const float sc = d < 60.0f ? 0.36f : d < 200.0f ? 0.30f : 0.26f;
        const std::string txt = Fmt("%s  %.0fm", e.name.c_str(), d);
        const float w = ui::TextWidth(txt, sc, ui::font::Bold, g_style) + 0.012f, h = sc * g_style.textHeight + 0.008f;
        for (int tries = 0; tries < 8; ++tries) {
            bool hit = false;
            for (const Box& o : placed)
                if (sx - w / 2 < o.x + o.w && sx + w / 2 > o.x && sy - h < o.y + o.h && sy > o.y) { sy = o.y - 0.003f; hit = true; }
            if (!hit) break;
        }
        if (sy - h <= 0.0f) continue;
        placed.push_back({sx - w / 2, sy - h, w, h});
        ui::DrawCmd r; r.kind = ui::DrawCmd::Rect;
        r.x = sx - w / 2; r.y = sy - h; r.w = w; r.h = h; r.color = {0, 0, 0, 170}; b.Draw(r);
        r.y = sy - h; r.w = 0.003f; r.color = {e.c.r, e.c.g, e.c.b, 255}; b.Draw(r);
        ui::DrawCmd t; t.kind = ui::DrawCmd::Text;
        t.x = sx; t.y = sy - h + 0.003f; t.scale = sc; t.font = ui::font::Bold; t.align = ui::Align::Center;
        t.text = txt; t.color = {255, 255, 255, 255}; b.Draw(t);
    }
}

// F9 categories: street (heat, a run), plugs (Big Loc, crafting), money (Yaz), side hustles (flips),
// map (filled here), player (skill tree).
void BuildLifeMenu(ui::Menu& m, ui::Page& street, ui::Page& plugs, ui::Page& money, ui::Page& hustle, ui::Page& map,
                   ui::Page& player, ui::Page& plug, ui::Page& territory, ui::Page& gang, ui::Page& stash, ui::Page** propPages) {
    FitTurf();
    const int here = TurfHere();
    ui::Page& loc = m.AddPage("BIG LOC");
    ui::Page& flips = m.AddPage("FLIPS");
    street.Button("Heat", [] {})
        .Tag(Fmt("%.0f%%", g_life.heat), g_life.heat > 50 ? kRed : g_life.heat > 25 ? kGold : kGreen)
        .Hint(Fmt("Every sale adds heat; it cools when you stop. Over 50%% cops notice handoffs. %s", Night() ? "It's night: half as likely to be seen." : ""));
    plugs.Submenu("Big Loc (Second Plug)", loc)
        .Tag(g_life.locStage == 0 ? "UNKNOWN" : g_life.locStage < 3 ? "PROVE IT" : WithLoc() ? "HERE" : Where(LocPos()),
             g_life.locStage >= 3 ? kGreen : kGrey);
    hustle.Submenu("Flips: Sneakers and Merch", flips);
    if (g_life.dirtyOn) {
        ui::Page& yaz = m.AddPage("YAZ");
        money.Submenu("Yaz (Wash Money)", yaz)
            .Tag(!g_life.yazSet ? "NO SPOT" : WithYaz() ? "HERE" : Where(YazPos()), WithYaz() ? kGreen : kGrey);
        BuildYazPage(yaz);
    }
    if (g_life.run)
        street.Button(Fmt("Run to %s", g_life.runTo.c_str()), [] {})
            .Tag(Fmt("%s, %d MIN", Where(V(g_life.runX, g_life.runY, 0)).c_str(), g_life.runMinLeft), kRed)
            .Hint("Get there before the clock runs out. Getting busted or dropped fails it.");

    // Map: every marker, named, with who's there and which way.
    if (g_lr.track >= 0)
        map.Button("Clear GPS", [] { StopGps(); Help("GPS cleared.", 2000); })
            .Tag(Fmt("%s %s", g_lr.trackName.c_str(), Where(g_lr.trackAt).c_str()), kGold);
    map.Section("SELECT ONE TO SET GPS");
    const auto entries = MapEntries();
    for (int i = 0; i < static_cast<int>(entries.size()); ++i) {
        const MapEntry& e = entries[i];
        const std::string name = e.name;
        const Vec3 at = e.at;
        const bool on = g_lr.track >= 0 && g_lr.trackName == name;
        map.Button(e.name, [name, at] { SetGps(name, at); })
            .Tag(on ? Fmt("GPS  %s", Where(e.at).c_str()) : Where(e.at), on ? kGold : e.c)
            .Hint(e.who + "  Select to set GPS; drive there.");
    }

    // Boobie: rep, stock, work, fronts.
    plug.Section("RELATIONSHIP");
    plug.Button("Boobie Level", [] {}).Tag(Fmt("%d (%d rep)", RepLevel(0), g_life.plugRep[0]), kGold)
        .Hint(Fmt("$100 spent = 1 rep. Each level: 1%% off, faster restock, bigger fronts. Next at %d rep.", 20 * (RepLevel(0) + 1) * (RepLevel(0) + 1)));
    {
        std::string s;
        for (int q = 0; q < corner::ProductCount; ++q) s += Fmt("%s%s %d", q ? ", " : "", g_set.rules[q].name, static_cast<int>(g_life.stock[0][q]));
        plug.Button("His Stock", [] {}).Tag(g_life.stock[0][g.product] < 1 ? "DRY" : "", kRed).Hint(s + ". Restocks every minute.");
    }
    plug.Button("Ask For Work (Delivery)", [] { StartRun(0, false); }).Dim(g_life.run || RepLevel(0) < 1)
        .Hint("Level 1+. Drive a pack across town for cash and rep.");
    plug.Button("Ask For Another Front", [] { AskBoobieFront(); }).Dim(g_set.debt > 0 || RepLevel(0) < 1)
        .Hint("When you're square. Bigger fronts as he trusts you more.");

    // Big Loc.
    if (g_life.locStage == 0) {
        loc.Button("Who's Big Loc?", [] {}).Hint("Boobie's people. He'll point you there when he runs dry, or at level 8.");
    } else {
        const bool with = WithLoc();
        loc.Section(with ? "Big Loc's Here" : "Big Loc");
        loc.Button(g_life.locSpot, [] {}).Tag(with ? "HERE" : Where(LocPos()), with ? kGreen : kGrey);
        loc.Button("Trust", [] {}).Tag(g_life.locStage < 3 ? "STRANGER" : Fmt("LEVEL %d", RepLevel(1)), g_life.locStage < 3 ? kRed : kGold)
            .Hint("Weed and lean to start. Meth at level 1, coke at 2, a tab at 3. Order cap grows each level.");
        if (g_life.locStage == 2)
            loc.Button("Take the Test Run", [] { StartRun(1, true); }).Tag("PROVE IT", kGold).Dim(!with || g_life.run)
                .Hint("Run his pack across town. No pay. Pass and he'll sell to you.");
        loc.Button("Meet Big Loc Here", [] {
                const float h = A::GET_ENTITY_HEADING(g_me) * 0.0174533f;
                g_life.locX = g_pos.x - std::sin(h) * 1.6f; g_life.locY = g_pos.y + std::cos(h) * 1.6f; g_life.locZ = g_pos.z;
                g_life.locHeading = A::GET_ENTITY_HEADING(g_me) + 180.0f;
                const int t = TurfHere();
                g_life.locSpot = t >= 0 ? g_set.turf[t].name : "your spot";
                if (Valid(g_lr.loc) && A::DOES_ENTITY_EXIST(g_lr.loc)) A::SET_ENTITY_COORDS(g_lr.loc, LocPos(), false, false, false, false, 0.0f);
                MoveLocBlip(); LifeSave();
                Help("Big Loc will meet you here from now on.", 3000);
            }).Dim(g_life.locStage < 3);
        if (g_life.locStage >= 3) {
            loc.Section("BUY (USES THE AMOUNT ON BOOBIE'S PAGE)");
            for (int q = 0; q < corner::ProductCount; ++q) {
                const auto p = static_cast<corner::Product>(q);
                loc.Button(Fmt("Buy %d %s", g_plugQty, g_set.rules[q].name), [p] { BuyFromLoc(p, g_plugQty, false); })
                    .Tag(LocSells(p) ? Money(LocCost(p, g_plugQty)) : "LOCKED", LocSells(p) ? kGold : kRed)
                    .Dim(!with || !LocSells(p) || g_plugQty > LocMaxOrder())
                    .Hint(Fmt("Stock %d. Max order %d.", static_cast<int>(g_life.stock[1][q]), LocMaxOrder()));
            }
            loc.Button(Fmt("Put %d %s On the Tab", g_plugQty, g_set.rules[g.product].name), [] { BuyFromLoc(g.product, g_plugQty, true); })
                .Dim(!with || RepLevel(1) < 3).Hint(Fmt("Level 3+. Limit %s. 5%% every 30 minutes.", Money(2500LL * RepLevel(1)).c_str()));
            if (g_life.locDebt > 0) loc.Button("Pay Big Loc", [] { PayLoc(); }).Tag(Money(g_life.locDebt), kRed).Dim(!with);
            loc.Button("Ask For Work (Delivery)", [] { StartRun(1, false); }).Dim(!with || g_life.run || RepLevel(1) < 1);
        }
    }

    // Stash: what you carry.
    stash.Section("ON YOU");
    stash.Button("Carry Load", [] {}).Tag(Fmt("%d / %d", CarryLoad(), CarryCap()), CarryLoad() > CarryCap() ? kRed : kGreen)
        .Hint("Weed counts by the ounce. Over the limit: more heat, more jacks. Stash the rest at a property.");
    stash.Toggle("Dirty Money (Laundering)", &g_life.dirtyOn, [] {
        SettleClean();
        if (!g_life.dirtyOn) {  // off: all money is one pile again
            g_set.earnings += g_life.clean;
            g_life.clean = 0;
            g_set.earnings += g_life.yazWash;
            g_life.yazWash = 0;
            LifeBlips();
        }
        SaveNow();
        Changed();
    })
        .Hint("On: street cash is dirty. Busts take half; Yaz washes it. With Real Money on, only clean money goes to your wallet.");
    stash.Toggle("Lose What You Carry If Busted", &g_life.loseOnBust, [] { LifeSave(); })
        .Hint("On: busted or dropped, the product on you is gone. Property stashes are safe.");

    // Territory: area wealth and heat.
    if (here >= 0) {
        territory.Section("THIS AREA");
        territory.Button(Fmt("Area: %s", WealthName(Wealth(here))), [here] {
                g_life.wealth[here] = (Wealth(here) + 1) % 3; LifeSave(); g_dirty = true;
            })
            .Tag("CHANGE", kGrey).Hint("Rich: coke and meth pay more, people snitch more. Poor: cheaper hard stuff, more jacks.");
        territory.Button("Run By", [] {}).Tag(Controller(here), corner::TurfHeld(g_set.turf[here]) ? kGreen : kRed)
            .Hint("Who holds this block. Sell here past 50% and it's yours.");
        territory.Button("Area Heat", [] {}).Tag(Fmt("%d", g_life.areaHeat[here]), g_life.areaHeat[here] > 60 ? kRed : kGrey)
            .Hint("Goes up with every sale here, cools a point a minute.");
        if (RivalIn(here)) territory.Button("Rival Dealer Here", [] {}).Tag("TAKE HIM OUT", kRed).Hint("-10% prices, slower buyers. Killing him pays.");
    }

    // Properties: stash.
    for (int i = 0; i < corner::kPropertyCount; ++i) {
        if (!g_set.props[i].owned || corner::kProperties[i].mansion) continue;
        ui::Page& pp = *propPages[i];
        int in = 0;
        for (int q = 0; q < corner::ProductCount; ++q) in += g_life.propStash[i][q];
        pp.Section("STASH");
        pp.Button("Stash Everything On You", [i] { StashAll(i, true); }).Tag(Fmt("%d inside", in), kGrey).Dim(!AtProperty(i));
        pp.Button("Take Everything Out", [i] { StashAll(i, false); }).Dim(!AtProperty(i) || in == 0);
    }

    // Gang: workers.
    if (g_set.gang && g_set.crewCount > 0) {
        gang.Section("Workers");
        gang.Button("Collect From Workers", [] { CollectWorkers(); }).Tag(Money(g_life.workerBank), kGreen).Dim(g_life.workerBank <= 0)
            .Hint("They keep 20%. Their money waits here.");
        for (int i = 0; i < g_set.crewCount; ++i) {
            if (Jailed(i))
                gang.Button(Fmt("Bail Out %s", corner::CrewName(g_set, i)), [i] { BailOut(i); })
                    .Tag(Money(BailCost(i)), kGold).Dim(g_set.earnings < BailCost(i))
                    .Hint(Fmt("Locked up. Out on their own in %s.", DueText(g_life.jailMin[i]).c_str()));
            else if (Posted(i))
                gang.Button(Fmt("Pull %s Off the Block", corner::CrewName(g_set, i)), [i] { PullCrew(i); })
                    .Tag(Fmt("%d %s", g_life.postUnits[i], g_set.rules[g_life.postProd[i]].name), kGreen);
            else
                gang.Button(Fmt("Post %s Here", corner::CrewName(g_set, i)), [i] { PostCrew(i); })
                    .Tag(Fmt("%d %s", std::min(g_plugQty, g_set.stash[g.product]), g_set.rules[g.product].name), kGrey)
                    .Dim(here < 0).Hint("They work this block with the amount from Boobie's page of what you're selling.");
        }
    }

    // Flips.
    flips.Section("AVAILABLE IN THE CITY NOW");
    if (g_life.dropShoe >= 0 && g_life.dropPairs > 0) {
        flips.Button(Fmt("%s", kSneakers[g_life.dropShoe].name), [] { StartShoeMeet(); })
            .Tag(Fmt("%s, %d MIN LEFT", Money(DropPrice()).c_str(), g_life.dropMinLeft), kGold)
            .Hint(Fmt("Retail. %d pairs. Select it and the connect waits behind %s (%s). Resale %s.", g_life.dropPairs,
                      DropSpot().name.c_str(), Where(DropAt()).c_str(), Money(g_life.shoePrice[g_life.dropShoe]).c_str()));
        if (g_life.meet) flips.Button("Meet Is On", [] {}).Tag(Where(DropAt()), kGreen).Hint("Go to the pin behind the store.");
    } else {
        flips.Button("Nothing Dropping Right Now", [] {}).Tag("CHECK BACK", kGrey).Hint("Drops pop up every few minutes and don't last long.");
    }
    {
        const int st = StoreHere();
        flips.Section(st >= 0 ? "IN THE STORE: " + g_life.shoeSpots[st].name : std::string("IN THE STORE (GO TO A SHOE STORE)"));
        for (int s = 0; s < kSneakerCount; ++s) {
            if (s == g_life.dropShoe) continue;  // limited: connect only
            flips.Button(Fmt("Buy %s", kSneakers[s].name), [s] { BuyShoeInStore(s); })
                .Tag(Money(ShelfPrice(s)), st >= 0 ? kGreen : kGrey)
                .Dim(st < 0)
                .Hint("Shelf price. Walk into a shoe store you marked to buy. Limited drops aren't on the shelf: meet the connect for those.");
        }
    }
    flips.Button("Mark This Spot: Shoe Store", [] { MarkShoeSpot(); })
        .Tag(Fmt("%d SPOTS", static_cast<int>(g_life.shoeSpots.size())), kGrey)
        .Hint("Stand at a real shoe store. You can buy off the shelf there, and the connect meets you out back for limited drops.");
    flips.Section("RESALE APP (BUY ANYTIME)");
    for (int s = 0; s < kSneakerCount; ++s) {
        flips.Button(kSneakers[s].name, [s] { BuyShoe(s); })
            .Tag(Fmt("%s  x%d", Money(g_life.shoePrice[s]).c_str(), g_life.shoes[s]), g_life.shoePrice[s] > kSneakers[s].base ? kGreen : kGrey)
            .Hint("Buy a pair at resale. Prices move every minute.");
        if (g_life.shoes[s] > 0)
            flips.Button(Fmt("  Sell %s", kSneakers[s].name), [s] { SellShoe(s); }).Tag(Money(g_life.shoePrice[s] * 9 / 10), kGreen);
    }
    flips.Section("MERCH");
    flips.Button("Print 50 Pieces", [] { BuyMerch(); }).Tag("$1,500", kGold).Dim(corner::OwnedCount(g_set) == 0)
        .Hint("Sells $40 a piece on its own, faster with more blocks and properties. Clean money.");
    flips.Button("Merch Left / Sold", [] {}).Tag(Fmt("%d / %lld", g_life.merch, g_life.merchSold), kGrey);
    BuildKitchenMenu(m, plugs, loc, stash, propPages);
    BuildSkillMenu(m, player);
}

// ---- crafting: the kitchen at your properties -----------------------------------------------------------------
// Buy raw goods from a plug, start a batch at a property you own, and the product lands in that property's
// stash when the timer is done. Every batch has a quality that follows the product to the corner.
constexpr int kRawCount = 6;
struct RawDef { const char* name; const char* unit; int price; int per; };  // price buys `per` units
const RawDef kRaw[kRawCount] = {
    {"Loose Weed", "lb", 1600, 1}, {"Baggies", "bags", 25, 100}, {"Cut", "box", 100, 1},
    {"Codeine Syrup", "pint", 150, 1}, {"Soda and Candy", "pack", 20, 1}, {"Precursor Kit", "kit", 1800, 1},
};
struct Recipe {
    const char* name;
    int raw[2][2];          // {raw index, count}, -1 = none
    int prodIn, prodInUnits; // product used from the property stash, -1 = none
    int out, outUnits;
    int minutes, lab, heat, failPct, quality;  // quality < 0: lowers the batch by that much instead
};
const Recipe kRecipes[] = {
    {"Bag Weed", {{0, 1}, {1, 128}}, -1, 0, corner::Weed, 128, 10, 0, 2, 0, 90},
    {"Mix Lean", {{3, 4}, {4, 2}}, -1, 0, corner::Lean, 20, 8, 0, 3, 0, 95},
    {"Cut Coke", {{2, 1}, {-1, 0}}, corner::Coke, 20, corner::Coke, 30, 5, 1, 4, 0, -25},
    {"Cook Meth", {{5, 1}, {-1, 0}}, -1, 0, corner::Meth, 40, 20, 1, 10, 15, 85},
};
constexpr int kRecipeCount = static_cast<int>(sizeof(kRecipes) / sizeof(kRecipes[0]));

struct Kitchen {
    int raw[kRawCount] = {};
    int cook[corner::kPropertyCount] = {-1, -1, -1, -1, -1};
    int cookLeft[corner::kPropertyCount] = {};
    int cookQ[corner::kPropertyCount] = {};
    int q[corner::kPropertyCount][corner::ProductCount] = {};  // stash quality, 0 = 100
    int carryQ[corner::ProductCount] = {};                     // what you carry, 0 = 100
} g_kit;

int Q(int v) { return v <= 0 ? 100 : v; }
void MergeQ(int& q, int have, int add, int addQ) {
    if (have < 0) have = 0;
    q = have + add > 0 ? (Q(q) * have + addQ * add) / (have + add) : 100;
}
int CookMinutes(int i, int r) {
    const int lab = g_set.props[i].level[corner::Lab];
    return std::max(2, kRecipes[r].minutes * (100 - 20 * lab - 10 * g_skill[SkFastHands]) / 100);
}
int TurfOfProperty(int i) { const Vec3 p = PropPos(i); return corner::TurfAt(g_set, p.x, p.y); }
bool CanSupply() { return (WithPlug() && RepLevel(0) >= 3) || (WithLoc() && g_life.locStage >= 3); }
// Baggies and soda/candy are corner-store goods: any gas station. The rest only comes from a plug.
bool GasGood(int r) { return r == 1 || r == 4; }
bool CanBuyRaw(int r) { return GasGood(r) ? g_lr.atGas : CanSupply(); }
// Every corner sale goes out in a baggie (lean goes in a cup, so it doesn't need one).
bool NeedsBag(int p) { return p != corner::Lean; }
bool HaveBag(int p) { return !NeedsBag(p) || g_kit.raw[1] > 0; }
void UseBag(int p) { if (NeedsBag(p) && g_kit.raw[1] > 0) --g_kit.raw[1]; }
const char* RawSource(int r) { return GasGood(r) ? "any gas station" : "Big Loc, or Boobie once he's level 3"; }

void KitSave(FILE* f) {
    for (int r = 0; r < kRawCount; ++r) std::fprintf(f, "raw%d=%d\n", r, g_kit.raw[r]);
    for (int i = 0; i < corner::kPropertyCount; ++i) {
        std::fprintf(f, "cook_%s=%d,%d,%d\n", corner::kProperties[i].key, g_kit.cook[i], g_kit.cookLeft[i], g_kit.cookQ[i]);
        std::fprintf(f, "q_%s=%d,%d,%d,%d\n", corner::kProperties[i].key, g_kit.q[i][0], g_kit.q[i][1], g_kit.q[i][2], g_kit.q[i][3]);
    }
    std::fprintf(f, "carryq=%d,%d,%d,%d\n", g_kit.carryQ[0], g_kit.carryQ[1], g_kit.carryQ[2], g_kit.carryQ[3]);
}
void KitLoad(const std::string& k, const char* c) {
    int a = 0, b = 0, d = 0, e = 0;
    if (k.size() == 4 && k.rfind("raw", 0) == 0) { const int r = k[3] - '0'; if (r >= 0 && r < kRawCount) g_kit.raw[r] = std::max(0, std::atoi(c)); return; }
    if (k == "carryq" && std::sscanf(c, "%d,%d,%d,%d", &a, &b, &d, &e) == 4) { g_kit.carryQ[0] = std::clamp(a, 0, 100); g_kit.carryQ[1] = std::clamp(b, 0, 100); g_kit.carryQ[2] = std::clamp(d, 0, 100); g_kit.carryQ[3] = std::clamp(e, 0, 100); return; }
    for (int i = 0; i < corner::kPropertyCount; ++i) {
        const std::string key = corner::kProperties[i].key;
        if (k == "cook_" + key && std::sscanf(c, "%d,%d,%d", &a, &b, &d) == 3) {
            g_kit.cook[i] = a >= 0 && a < kRecipeCount ? a : -1; g_kit.cookLeft[i] = std::max(0, b); g_kit.cookQ[i] = std::clamp(d, 0, 100);
        } else if (k == "q_" + key && std::sscanf(c, "%d,%d,%d,%d", &a, &b, &d, &e) == 4) {
            g_kit.q[i][0] = std::clamp(a, 0, 100); g_kit.q[i][1] = std::clamp(b, 0, 100); g_kit.q[i][2] = std::clamp(d, 0, 100); g_kit.q[i][3] = std::clamp(e, 0, 100);
        }
    }
}

void BuyRaw(int r, int n) {
    PullWallet();
    if (!CanBuyRaw(r)) { Help(Fmt("%s: buy it at %s. Be there.", kRaw[r].name, RawSource(r)), 4000); return; }
    const long long cost = static_cast<long long>(kRaw[r].price) * n;
    if (cost > g_set.earnings) { Help(Fmt("%d %s of %s is %s.", n * kRaw[r].per, kRaw[r].unit, kRaw[r].name, Money(cost).c_str()), 3000); return; }
    g_set.earnings -= cost;
    g_kit.raw[r] += n * kRaw[r].per;
    if (!GasGood(r)) g_life.plugRep[WithLoc() ? 1 : 0] += static_cast<int>(cost / 100);
    Help(Fmt("Picked up %d %s (%s). You have %d.", n * kRaw[r].per, kRaw[r].name, Money(cost).c_str(), g_kit.raw[r]), 3000);
    Changed();
}

std::string RecipeNeeds(int r) {
    const Recipe& x = kRecipes[r];
    std::string s;
    for (int j = 0; j < 2; ++j)
        if (x.raw[j][0] >= 0) s += Fmt("%s%d %s", s.empty() ? "" : " + ", x.raw[j][1], kRaw[x.raw[j][0]].name);
    if (x.prodIn >= 0) s += Fmt("%s%d %s from the stash", s.empty() ? "" : " + ", x.prodInUnits, g_set.rules[x.prodIn].name);
    return s;
}
bool HasInputs(int i, int r) {
    const Recipe& x = kRecipes[r];
    for (int j = 0; j < 2; ++j)
        if (x.raw[j][0] >= 0 && g_kit.raw[x.raw[j][0]] < x.raw[j][1]) return false;
    return x.prodIn < 0 || g_life.propStash[i][x.prodIn] >= x.prodInUnits;
}

void StartBatch(int i, int r) {
    const Recipe& x = kRecipes[r];
    // Cooking only happens at home (your safe house); the batch lands in this property's stash.
    if (!g_set.props[i].owned) { Help("You don't own this property.", 3000); return; }
    if (!g_life.homeSet) { Help("~y~Set your safe house first.~s~ Stand inside it and pick F9 > Player > Set Home Here. You cook there.", 6000); return; }
    if (Dist(g_pos, V(g_life.homeX, g_life.homeY, g_life.homeZ)) > 30.0f) { Help("~y~Go home to cook.~s~ Crafting only happens at your safe house.", 4000); return; }
    if (g_kit.cook[i] >= 0) { Help("The kitchen's busy. Wait for this batch.", 3000); return; }
    if (g_set.props[i].level[corner::Lab] < x.lab) { Help(Fmt("%s needs a Lab upgrade here.", x.name), 3000); return; }
    if (!HasInputs(i, r)) { Help(Fmt("Need %s.", RecipeNeeds(r).c_str()), 4000); return; }
    for (int j = 0; j < 2; ++j)
        if (x.raw[j][0] >= 0) g_kit.raw[x.raw[j][0]] -= x.raw[j][1];
    int q = x.quality;
    if (x.prodIn >= 0) {
        q = std::max(40, Q(g_kit.q[i][x.prodIn]) + x.quality);  // cutting: worse than what went in
        g_life.propStash[i][x.prodIn] -= x.prodInUnits;
    }
    q += g_set.props[i].level[corner::Lab] * 2 + g_skill[SkClean] * 4;
    g_kit.cook[i] = r;
    g_kit.cookLeft[i] = CookMinutes(i, r);
    g_kit.cookQ[i] = std::min(100, q);
    const int t = TurfOfProperty(i);
    FitTurf();
    if (t >= 0) g_life.areaHeat[t] = std::min(100, g_life.areaHeat[t] + x.heat);
    Help(Fmt("%s started. Ready in %d minutes. It goes in the stash here.", x.name, g_kit.cookLeft[i]), 4000);
    Changed();
}

void KitchenMinute() {
    for (int i = 0; i < corner::kPropertyCount; ++i) {
        const int r = g_kit.cook[i];
        if (r < 0) continue;
        const Recipe& x = kRecipes[r];
        const int lab = g_set.props[i].level[corner::Lab] + g_skill[SkSteady];  // Steady Hands counts like a lab level for risk
        // Hard stuff draws attention while it cooks.
        if (x.heat >= 4 && g_rng.Chance(std::max(0, x.heat / 5 - lab))) {
            g_kit.cook[i] = -1;
            g_life.heat = std::min(100.0f, g_life.heat + 15.0f);
            Help(Fmt("~r~Lab bust at %s.~s~ The %s batch is gone.", corner::kProperties[i].name, x.name), 6000);
            continue;
        }
        if (--g_kit.cookLeft[i] > 0) continue;
        g_kit.cook[i] = -1;
        if (x.failPct > 0 && g_rng.Chance(std::max(0, x.failPct - 4 * lab))) {
            g_set.props[i].bank /= 2;
            g_life.heat = std::min(100.0f, g_life.heat + 20.0f);
            Help(Fmt("~r~The %s batch at %s blew up.~s~ Half the money there burned. Lab upgrades help.", x.name, corner::kProperties[i].name), 7000);
            continue;
        }
        MergeQ(g_kit.q[i][x.out], g_life.propStash[i][x.out], x.outUnits, g_kit.cookQ[i]);
        g_life.propStash[i][x.out] += x.outUnits;
        Help(Fmt("~b~TEXT - Kitchen~s~~n~%s done at %s: %d %s, %d%% quality.", x.name, corner::kProperties[i].name, x.outUnits,
                 g_set.rules[x.out].name, g_kit.cookQ[i]), 6000);
    }
}

void BuildKitchenMenu(ui::Menu& m, ui::Page& root, ui::Page& loc, ui::Page& stash, ui::Page** propPages) {
    // Crafting: one page that says, for each product, exactly what it takes, what you have, and where to get
    // the rest. Ingredients can be bought right from their line when you're at the place that sells them.
    ui::Page& craft = m.AddPage("CRAFTING");
    int ready = 0;
    for (int r = 0; r < kRecipeCount; ++r) {
        bool ok = true;
        for (int j = 0; j < 2; ++j)
            if (kRecipes[r].raw[j][0] >= 0 && g_kit.raw[kRecipes[r].raw[j][0]] < kRecipes[r].raw[j][1]) ok = false;
        ready += ok;
    }
    root.Submenu("Crafting: What You Need", craft).Tag(ready ? Fmt("%d READY", ready) : "", kGreen)
        .Hint("What each product takes, what you've got, and where to buy the rest. Cook at a property you own.");
    if (g_life.locStage >= 3) loc.Submenu("Crafting: What You Need", craft);
    craft.Button("How It Works", [] {}).Hint("1. Get the ingredients below.  2. Go home to your safe house (F9 > Player > Set Home Here, once).  3. Real Estate > a property you own > Kitchen > Start.  It lands in that property's stash when it's done.");
    for (int r = 0; r < kRecipeCount; ++r) {
        const Recipe& x = kRecipes[r];
        craft.Section(Fmt("%s = %d %s, %d MIN%s", x.name, x.outUnits, g_set.rules[x.out].name, x.minutes, x.lab ? ", NEEDS LAB" : ""));
        for (int j = 0; j < 2; ++j) {
            const int raw = x.raw[j][0], need = x.raw[j][1];
            if (raw < 0) continue;
            const bool can = CanBuyRaw(raw);
            craft.Button(Fmt("  %d %s %s", need, kRaw[raw].unit, kRaw[raw].name), [raw] { BuyRaw(raw, 1); })
                .Tag(Fmt("HAVE %d", g_kit.raw[raw]), g_kit.raw[raw] >= need ? kGreen : kRed)
                .Dim(!can)
                .Hint(Fmt("%s for %d at %s. %s", Money(kRaw[raw].price).c_str(), kRaw[raw].per, RawSource(raw),
                          can ? "Select to buy one." : "Go there to buy it."));
        }
        if (x.prodIn >= 0)
            craft.Button(Fmt("  %d %s in that property's stash", x.prodInUnits, g_set.rules[x.prodIn].name), [] {})
                .Hint("Stash it at the property first: Real Estate > the property > Stash.");
    }
    craft.Section("WHERE TO BUY");
    craft.Button("Gas Station: Baggies, Soda and Candy", [] {})
        .Tag(g_lr.atGas ? "YOU'RE AT ONE" : "ANY STATION", g_lr.atGas ? kGreen : kGrey)
        .Hint("Any gas station on the map. Walk up near the store and open this page.");
    craft.Button("Mark This Spot as a Gas Station", [] { MarkGasStation(); })
        .Dim(g_lr.atGas)
        .Hint("Only if you're at a station and it doesn't say YOU'RE AT ONE (nobody behind the counter).");
    craft.Button("Plug: Loose Weed, Cut, Syrup, Precursor Kit", [] {})
        .Tag(CanSupply() ? "PLUG HERE" : "BIG LOC / BOOBIE LV 3", CanSupply() ? kGreen : kGrey)
        .Hint("Be with Big Loc (once he works with you) or Boobie at his level 3.");

    stash.Button("Baggies", [] {}).Tag(Fmt("%d", g_kit.raw[1]), g_kit.raw[1] > 0 ? kGreen : kRed)
        .Hint("One per sale (not lean). 100 for $25 at any gas station.");
    stash.Section("QUALITY");
    for (int p = 0; p < corner::ProductCount; ++p)
        if (g_set.stash[p] > 0) stash.Button(g_set.rules[p].name, [] {}).Tag(Fmt("%d%%", Q(g_kit.carryQ[p])), Q(g_kit.carryQ[p]) < 70 ? kRed : kGreen)
            .Hint("Buyers pay by quality. Regulars leave if it's weak.");

    for (int i = 0; i < corner::kPropertyCount; ++i) {
        if (!g_set.props[i].owned || corner::kProperties[i].mansion) continue;
        ui::Page& pp = *propPages[i];
        const bool at = AtProperty(i);
        pp.Section("KITCHEN");
        if (g_kit.cook[i] >= 0)
            pp.Button(Fmt("Cooking: %s", kRecipes[g_kit.cook[i]].name), [] {}).Tag(Fmt("%d MIN", g_kit.cookLeft[i]), kGold)
                .Hint(Fmt("%d%% quality. Lands in this stash.", g_kit.cookQ[i]));
        for (int r = 0; r < kRecipeCount; ++r) {
            const bool lab = g_set.props[i].level[corner::Lab] >= kRecipes[r].lab;
            pp.Button(Fmt("Start: %s", kRecipes[r].name), [i, r] { StartBatch(i, r); })
                .Tag(!lab ? "NEEDS LAB" : HasInputs(i, r) ? Fmt("%d MIN", CookMinutes(i, r)) : "MISSING", !lab || !HasInputs(i, r) ? kRed : kGreen)
                .Dim(!at || g_kit.cook[i] >= 0 || !lab || !HasInputs(i, r))
                .Hint(RecipeNeeds(r));
        }
    }
}

// ---- skill tree ---------------------------------------------------------------------------------------------
// One point per level. Three branches of three skills, 3 ranks each; a skill opens once the one above it in
// its branch has a rank.
struct SkillDef { const char* name; const char* perRank; };
const SkillDef kSkills[SkillCount] = {
    {"Silver Tongue", "+5% street pay"},           {"Low Key", "-15% heat from sales"},
    {"Deep Pockets", "+10 carry before it's too much"},
    {"Fast Hands", "batches 10% faster"},          {"Clean Product", "+4% batch quality"},
    {"Steady Burner", "fewer blow-ups and lab busts"},
    {"Shot Caller", "+1 crew spot"},               {"Hard Bodies", "+75 health for crew and backup"},
    {"Street Smart", "-2% chance of getting jacked"},
};
const char* kBranches[3] = {"HUSTLE", "COOK", "MUSCLE"};
int SkillPoints() {
    int spent = 0;
    for (int k = 0; k < SkillCount; ++k) spent += g_skill[k];
    return corner::Level(g_set) - spent;
}
bool SkillOpen(int k) { return k % 3 == 0 || g_skill[k - 1] > 0; }
void BuySkill(int k) {
    if (g_skill[k] >= 3) { Help(Fmt("%s is maxed.", kSkills[k].name), 2500); return; }
    if (!SkillOpen(k)) { Help(Fmt("Put a point in %s first.", kSkills[k - 1].name), 3000); return; }
    if (SkillPoints() <= 0) { Help("No skill points. You get one every level.", 3000); return; }
    ++g_skill[k];
    g_set.crewBonus = g_skill[SkShotCaller];
    Help(Fmt("~g~%s~s~ rank %d: %s.", kSkills[k].name, g_skill[k], kSkills[k].perRank), 3500);
    LifeSave();
    Changed();
}
void BuildSkillMenu(ui::Menu& m, ui::Page& root) {
    ui::Page& sk = m.AddPage("SKILLS");
    const int pts = SkillPoints();
    root.Submenu("Skill Tree", sk).Tag(pts > 0 ? Fmt("%d POINT%s", pts, pts == 1 ? "" : "S") : "", kGreen)
        .Hint("Spend a point every level on selling, cooking or your crew.");
    sk.Button("Skill Points", [] {}).Tag(Fmt("%d", pts), pts > 0 ? kGreen : kGrey).Hint("One per level. Level up by selling.");
    for (int b = 0; b < 3; ++b) {
        sk.Section(kBranches[b]);
        for (int k = b * 3; k < b * 3 + 3; ++k) {
            const bool open = SkillOpen(k);
            sk.Button(Fmt("%s%s", k % 3 ? "  > " : "", kSkills[k].name), [k] { BuySkill(k); })
                .Tag(Fmt("%d / 3", g_skill[k]), g_skill[k] >= 3 ? kGold : g_skill[k] > 0 ? kGreen : kGrey)
                .Dim(!open || g_skill[k] >= 3 || pts <= 0)
                .Hint(open ? Fmt("Each rank: %s.", kSkills[k].perRank) : Fmt("Each rank: %s. Opens after a point in %s.", kSkills[k].perRank, kSkills[k - 1].name));
        }
    }
}

int CarryQ(int p) { return Q(g_kit.carryQ[p]); }
void MergeCarryQ(int p, int have, int add, int q) { MergeQ(g_kit.carryQ[p], have, add, q); }
void StashQ(int i, bool in) {
    for (int p = 0; p < corner::ProductCount; ++p) {
        if (in) MergeQ(g_kit.q[i][p], g_life.propStash[i][p], g_set.stash[p], CarryQ(p));
        else MergeQ(g_kit.carryQ[p], g_set.stash[p], g_life.propStash[i][p], Q(g_kit.q[i][p]));
    }
}

// ---- play as Tal KB for everyone: Larp's built-in trainer has a protagonist swap (Larp Boost trainer, F4),
// configured by M0ModMenu\trainer\protagonist-swap.ini next to the game. The mod switches it on with Jason as
// Tal KB and the in-game wardrobe on (an older build locked it because a hat change could put Jason back). The trainer
// reads the file at launch, so it takes effect the next time the game starts.
void EnsureSwapIni() {
    const std::string path = PluginDir() + "..\\..\\..\\M0ModMenu\\trainer\\protagonist-swap.ini";
    FILE* f = std::fopen(path.c_str(), "r");
    if (!f) { Log("corner: no protagonist-swap.ini (Larp's trainer); can't auto-switch to Tal KB"); return; }
    std::vector<std::string> lines;
    char buf[512];
    while (std::fgets(buf, sizeof(buf), f)) lines.push_back(buf);
    std::fclose(f);
    struct Want { const char* key; const char* val; bool seen; };
    // Wardrobe off: with it on, the swapped character's body didn't draw (Jason was invisible). Outfits are
    // picked in the trainer instead (F4 > Protagonist Swap > look). The character you picked in the trainer
    // is kept: only a plain "jason" or old "drequan" is turned into Tal KB.
    Want want[] = {{"mod", "on", false}, {"jason", "tal_kb", false}};  // wardrobe is left to you (F4): forcing it off blocked clothes
    bool changed = false;
    for (std::string& l : lines) {
        if (l.empty() || l[0] == ';') continue;
        const auto eq = l.find('=');
        if (eq == std::string::npos) continue;
        std::string k = corner::Trim(l.substr(0, eq));
        const std::string v = corner::Trim(l.substr(eq + 1));
        for (char& ch : k) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
        for (Want& w : want)
            if (k == w.key) {
                w.seen = true;
                if (std::string(w.key) == "jason" && v != "jason" && v != "drequan") continue;  // keep the trainer's pick
                if (v != w.val) { l = std::string(w.key) + " = " + w.val + "\n"; changed = true; }
            }
    }
    if (!lines.empty() && (lines.back().empty() || lines.back().back() != '\n')) lines.back() += "\n";  // no glued keys
    for (Want& w : want)
        if (!w.seen) { lines.push_back(std::string(w.key) + " = " + w.val + "\n"); changed = true; }
    if (!changed) return;
    if (FILE* o = std::fopen(path.c_str(), "w")) {
        for (const std::string& l : lines) std::fputs(l.c_str(), o);
        std::fclose(o);
        Log("corner: turned on Larp's protagonist swap with the wardrobe on; restart the game once");
        Help("~g~Tal KB is set up.~s~ Restart the game once and you'll be him from then on.", 8000);
    }
}

