// ZoeLife: the game-independent part. Products, prices, the stash, the plug, real estate, the
// gang and the save files. Nothing here calls the game, so it can be reused on another script hook and
// tested on its own.
#pragma once

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace corner {

enum Product : int { Weed = 0, Lean = 1, Meth = 2, Coke = 3, ProductCount = 4 };

struct ProductRules {
    const char* name;
    const char* key;          // ini prefix: weed., lean., meth., coke.
    int priceMin, priceMax;   // per unit, paid by a buyer on the corner
    int buyMin, buyMax;       // units one buyer takes
    int refusePct;            // buyer changes their mind
    int snitchPct;            // buyer calls the cops after the deal
    int resupplyCost;         // per unit at the plug (Boobie)
    int buyerEveryMs;         // how often a new buyer is looked for
    int unlockLevel;          // your level before Boobie will sell you this
};

// ---- real estate ------------------------------------------------------------------------------------
// Places from the game's own safehouse list (M0 names.json "Safehouses & Motels").
struct PropertyDef {
    const char* name;
    const char* key;          // save prefix
    float x, y, z;
    int price;
    int incomePerMin;         // dirty money a minute at upgrade level 0, while the game runs
    bool mansion;             // the house: no income, boosts everything else
};

inline constexpr PropertyDef kProperties[] = {
    {"Southside Trap House", "trap_southside", -1720.61f, -2162.77f, 5.5f, 25000, 60, false},
    {"San4San Stash House", "stash_san4san", -785.29f, 1703.52f, 5.8f, 60000, 140, false},
    {"Port Gellhorn Stash House", "stash_gellhorn", -6364.7f, 4329.2f, 12.9f, 90000, 200, false},
    {"Watson Bay Safehouse", "safe_watson", -4582.7f, -2945.79f, 2.4f, 150000, 300, false},
    {"The Mansion", "mansion", -1417.3f, 3367.7f, 33.7f, 1000000, 0, true},
};
inline constexpr int kPropertyCount = static_cast<int>(sizeof(kProperties) / sizeof(kProperties[0]));

enum Upgrade : int { Security = 0, Storage = 1, Crew = 2, Lab = 3, UpgradeCount = 4 };
inline constexpr const char* kUpgradeNames[UpgradeCount] = {"Security", "Storage", "Crew", "Lab"};
inline constexpr int kMaxUpgrade = 3;

struct PropertyState {
    bool owned = false;
    int level[UpgradeCount] = {};
    long long bank = 0;       // income waiting to be collected at the property
    double carry = 0;         // fractions of a dollar between ticks
};

// ---- turf ---------------------------------------------------------------------------------------------
// Where you can sell. Circles on the map from zoelife_turf.ini. Hood turf sells normally and builds
// your control there; hot spots (malls, the beach) sell but bring far more heat; anywhere else nobody buys.
enum class TurfKind { Hood, Hot };
struct Turf {
    std::string name, key;
    float x = 0, y = 0, radius = 0;
    TurfKind kind = TurfKind::Hood;
    int control = 0;  // 0..100, saved: rises as you sell there
};

struct Settings {
    ProductRules rules[ProductCount] = {
        {"Weed", "weed", 35, 60, 1, 3, 15, 4, 20, 9000, 1},   // by the eighth
        {"Lean", "lean", 80, 150, 1, 2, 18, 6, 40, 11000, 10},
        {"Meth", "meth", 120, 250, 1, 2, 25, 10, 70, 14000, 20},
        {"Coke", "coke", 150, 300, 1, 2, 25, 12, 90, 15000, 30},
    };
    // State (saved).
    int stash[ProductCount] = {0, 0, 0, 0};   // you start with nothing: Boobie fronts you a pound
    long long earnings = 0;              // drug money made, kept by the mod
    int rep = 0;                         // units sold on corners, all time
    // Weed is sold by the eighth (3.5 g); a pound is 128 eighths.
    long long debt = 0;                  // what you owe Boobie
    int introStage = 0;                  // 0 new, 1 Boobie texted you, 2 picked up the front, 3 got baggies
    int debtMinutes = 0;                 // minutes of play since the front
    int lateFees = 0;
    // Crew: the people riding with you. Rank 0 corner boy, 1 soldier, 2 lieutenant.
    int crewCount = 0;
    int crewRank[8] = {};
    int crewName[8] = {};
    int crewNextName = 0;
    int recruitCost = 2000;
    int crewLook = -1;                   // index into the gang looks (kLooks in the plugin); -1 = not picked
    bool streetRecruits = false;         // also take people off the street who wear the look
    bool realMoneyAsked = false;
    bool realMoneyDirectAsked = false;  // the one turn-on try with the game's own wallet calls (build 11)  // the one automatic turn-on has been tried
    bool realMoney = false;              // drug money lives in your real wallet
    unsigned joinedRel = 0;              // relationship group of the street set you joined (0 = none)
    unsigned homeRel = 0;                // your own group before you joined, to go back to
    std::string joinedName;
    int crewBonus = 0;                   // extra crew room from the skill tree (set by the plugin, not saved here)
    int saveVersion = 0;                 // from the save file; 0 = older than the intro
    int regulars = 0;                    // weed regulars you've built a relationship with (max 10)
    int loyalty[10] = {};                // deals done with each regular                    // times a late fee was added
    PropertyState props[kPropertyCount];
    bool gang = false;
    std::string gangName = "Southside Kings";
    std::vector<Turf> turf;
    std::vector<std::string> orphanTurf;  // turf.*.control lines for turf the turf file no longer lists
    // Rules (settings file).
    float cornerRadius = 15.0f;          // walk further than this and the corner closes
    float buyerSearchRadius = 40.0f;     // buyers come from within this distance
    float dealDistance = 1.8f;           // a buyer this close makes the deal
    int buyerTimeoutMs = 25000;          // a buyer who can't reach you in time gives up
    int wantedLevelOnSnitch = 1;         // stars when a buyer snitches
    std::string plugSpot = "Jack of Hearts";  // what the meet spot is called
    float plugX = -676.6f, plugY = 1231.9f, plugZ = 2.8f, plugHeading = 0.0f;  // Boobie, by Jack of Hearts
    float plugRadius = 6.0f;             // how close to Boobie you have to be to deal
    bool spawnPlug = true;               // put Boobie there (else it's just his spot)
    int dropOffPct = 60;                 // Boobie buys product back at this % of its street price
    float propertyRadius = 25.0f;        // how close to a property you have to be to buy, upgrade or collect
    int raidPctPerHour = 20;             // chance an hour of an unprotected property getting raided
    int gangCost = 10000;
    int frontUnits = 128;                // a pound of weed, in eighths
    long long frontPrice = 2500;         // what you owe for it
    int frontDueMinutes = 144;            // minutes of play before Boobie wants his money (144 = 3 in-game days)
    int lateFeePct = 5;                  // % of the front added once per in-game day late (flat, no compounding)
    bool sellPrompt = true;              // sell_prompt: press the game's "Sell" prompt on a buyer (auto after 8 s)
    bool cornerStall = true;             // corner_stall: stool + cooler set down when a corner opens
    bool gameHelpBox = true;             // game_help_box: short notices in the game's own help box
    long long dirtyThreshold = 5000;     // dirty_threshold: a bust only takes half of the dirty cash ABOVE this
    bool sellAnywhere = true;            // corners work anywhere; off your block the local gang notices
    int hotSnitchMul = 3;                // snitch chance times this on a hot spot
    int hotWantedLevel = 2;              // stars when someone snitches on a hot spot
    int controlPerUnit = 1;              // turf control gained per unit sold there
    std::uint32_t keyToggle = 0x23;      // End: open or close the corner
    std::uint32_t keyProduct = 0x21;     // Page Up: next product
    std::uint32_t keyResupply = 0x22;    // Page Down: deal with the plug (when you're with him)
    std::uint32_t keyMenu = 0x78;        // F9: the menu (F10 belongs to another mod)
    std::uint32_t keyModel = 0x70;       // F1: Tal KB
    std::uint32_t sonarHash = 0x4BAA6154u;  // buyer_sonar_hash: minimap ping on a buyer walking up (0 = off; type hash is a guess)
    int radarZoomDeal = 600;             // radar_zoom_deal: minimap zoom while a corner is open (0 = leave it)
    bool debugLog = true;                // write every buyer search and deal step to shvi.log
    bool allowTeleport = false;          // menu "go there" buttons (for testing)
};

// Small, deterministic random numbers (xorshift), seeded from the game timer.
struct Rng {
    std::uint64_t s = 0x9E3779B97F4A7C15ull;
    void Seed(std::uint64_t v) { s = v ? v * 0x9E3779B97F4A7C15ull : 0x9E3779B97F4A7C15ull; }
    std::uint64_t Next() { s ^= s << 13; s ^= s >> 7; s ^= s << 17; return s; }
    int Range(int lo, int hi) { return hi <= lo ? lo : lo + static_cast<int>(Next() % static_cast<std::uint64_t>(hi - lo + 1)); }
    bool Chance(int pct) { return Range(1, 100) <= pct; }
};

// ---- the corner ---------------------------------------------------------------------------------------
enum class Outcome { Sold, Refused, OutOfStock };

struct Deal {
    Outcome outcome = Outcome::Refused;
    int units = 0;
    int paid = 0;
    bool snitched = false;
    bool newRegular = false;
    int regular = -1;                    // index into kRegularNames, or -1 for a walk-up
};

inline constexpr const char* kRegularNames[10] = {"Tay","Lil Mike","Keisha","Big Ant","Rico","Dee","Smoke","Nikki","Cash","Junior"};
inline const char* WeedSizeName(int units) {
    switch (units) { case 1: return "an eighth"; case 2: return "a quarter"; case 4: return "a half"; case 8: return "an ounce"; }
    return nullptr;  // multiple ounces
}

// Gang and mansion perks: a gang makes buyers pay a bit more (nobody haggles), the mansion more still.
inline int PricePct(const Settings& s) {
    int pct = 100;
    if (s.gang) pct += 10;
    for (int i = 0; i < kPropertyCount; ++i)
        if (kProperties[i].mansion && s.props[i].owned) pct += 15;
    return pct;
}

// The turf a point is in, or -1. The smallest circle wins where they overlap.
inline int TurfAt(const Settings& s, float x, float y) {
    int best = -1;
    for (int i = 0; i < static_cast<int>(s.turf.size()); ++i) {
        const Turf& t = s.turf[i];
        const float dx = x - t.x, dy = y - t.y;
        if (dx * dx + dy * dy > t.radius * t.radius) continue;
        if (best < 0 || t.radius < s.turf[best].radius) best = i;
    }
    return best;
}
inline bool TurfHeld(const Turf& t) { return t.kind == TurfKind::Hood && t.control >= 50; }

// One buyer reached you on turf `turf` (-1: outside any turf): decide what happens and update the stash,
// earnings, rep and turf control.
inline Deal MakeDeal(Settings& s, Product p, Rng& rng, int turf = -1) {
    Deal d;
    const ProductRules& r = s.rules[p];
    if (s.stash[p] <= 0) { d.outcome = Outcome::OutOfStock; return d; }
    if (rng.Chance(r.refusePct)) { d.outcome = Outcome::Refused; return d; }
    int want = rng.Range(r.buyMin, r.buyMax);
    int sizePct = 100;
    if (p == Weed) {
        // a regular shows up: they buy by the ounce
        if (s.regulars > 0 && rng.Chance(10 + s.regulars * 4)) {
            d.regular = rng.Range(0, s.regulars - 1);
            const int lo = s.loyalty[d.regular];
            const int maxOz = 1 + (lo >= 3) + (lo >= 8);
            want = 8 * rng.Range(1, maxOz);
            sizePct = 80;
        } else {
            const int roll = rng.Range(1, 100);
            want = roll <= 50 ? 1 : roll <= 75 ? 2 : roll <= 90 ? 4 : 8;
            sizePct = want == 1 ? 100 : want == 2 ? 90 : want == 4 ? 85 : 80;
        }
        if (want > s.stash[p]) {  // sell the biggest standard size you can cover
            want = s.stash[p] >= 8 ? 8 : s.stash[p] >= 4 ? 4 : s.stash[p] >= 2 ? 2 : 1;
            if (d.regular >= 0 && want < 8) d.regular = -1;
            sizePct = want == 1 ? 100 : want == 2 ? 90 : want == 4 ? 85 : 80;
        }
    }
    d.units = want < s.stash[p] ? want : s.stash[p];
    for (int i = 0; i < d.units; ++i) d.paid += rng.Range(r.priceMin, r.priceMax);
    d.paid = d.paid * sizePct / 100;
    if (p == Weed) {
        if (d.regular >= 0) { if (s.loyalty[d.regular] < 99) ++s.loyalty[d.regular]; }
        else if (s.regulars < 10 && rng.Chance(8)) { d.regular = s.regulars; d.newRegular = true; s.loyalty[s.regulars++] = 1; }
    }
    int pct = PricePct(s);
    const bool hot = turf < 0 || s.turf[turf].kind == TurfKind::Hot;
    if (turf >= 0 && TurfHeld(s.turf[turf])) pct += 10;  // your block: people pay what you ask
    if (hot) pct += 20;                                    // risky spot, richer buyers
    d.paid = d.paid * pct / 100;
    s.stash[p] -= d.units;
    s.earnings += d.paid;
    s.rep += d.units;
    if (turf >= 0 && !hot) {
        int& c = s.turf[turf].control;
        c += d.units * s.controlPerUnit;
        if (c > 100) c = 100;
    }
    int snitch = r.snitchPct * (hot ? s.hotSnitchMul : 1);
    if (turf >= 0 && TurfHeld(s.turf[turf])) snitch /= 2;  // people on your block keep quiet
    d.snitched = rng.Chance(snitch > 100 ? 100 : snitch);
    d.outcome = Outcome::Sold;
    return d;
}

// ---- the plug -------------------------------------------------------------------------------------------
// Your level: 1 to start, +1 for every 15 units sold. Lean at 10, meth at 20, coke at 30.
inline constexpr int kRepPerLevel = 15;
inline int Level(const Settings& s) { return 1 + s.rep / kRepPerLevel; }
inline int RepForLevel(int level) { return (level - 1) * kRepPerLevel; }
inline bool Unlocked(const Settings& s, Product p) { return Level(s) >= s.rules[p].unlockLevel; }

// ---- the front: Boobie gives you a pound on credit ------------------------------------------------------
inline void TakeFront(Settings& s) {
    s.stash[Weed] += s.frontUnits;
    s.debt += s.frontPrice;
    s.debtMinutes = 0;
    s.lateFees = 0;
    s.introStage = 2;
}
// Pay up to `amount`. Returns what was paid.
inline long long PayDebt(Settings& s, long long amount) {
    if (amount > s.debt) amount = s.debt;
    if (amount > s.earnings) amount = s.earnings;
    if (amount <= 0) return 0;
    s.debt -= amount;
    s.earnings -= amount;
    if (s.debt == 0) { s.debtMinutes = 0; s.lateFees = 0; }
    return amount;
}
inline bool Late(const Settings& s) { return s.debt > 0 && s.debtMinutes >= s.frontDueMinutes; }
// A minute of play went by. Returns true when a late fee was just added.
constexpr int kGameDayMinutes = 48;  // real minutes per in-game day (GTA standard 2 s per game minute; unverified on VI)
inline bool DebtMinute(Settings& s) {
    if (s.debt <= 0) return false;
    ++s.debtMinutes;
    const int over = s.debtMinutes - s.frontDueMinutes;
    if (over > 0 && over % kGameDayMinutes == 0 && s.lateFees < 10) {  // tester: compounding every 10 min ate sessions
        s.debt += s.frontPrice * s.lateFeePct / 100;
        ++s.lateFees;
        return true;
    }
    return false;
}

// Bulk discount: 25+ units 5% off, 50+ 10% off, 100+ 15% off.
inline int BulkDiscountPct(int units) { return units >= 100 ? 15 : units >= 50 ? 10 : units >= 25 ? 5 : 0; }
inline long long PlugCost(const Settings& s, Product p, int units) {
    const long long full = static_cast<long long>(units) * s.rules[p].resupplyCost;
    return full - full * BulkDiscountPct(units) / 100;
}

enum class PlugResult { Ok, Locked, Broke, Nothing, OwesMoney };
inline PlugResult BuyFromPlug(Settings& s, Product p, int units, long long* cost) {
    *cost = PlugCost(s, p, units);
    if (units <= 0) return PlugResult::Nothing;
    if (Late(s)) return PlugResult::OwesMoney;  // no more work until you pay
    if (!Unlocked(s, p)) return PlugResult::Locked;
    if (*cost > s.earnings) return PlugResult::Broke;
    s.earnings -= *cost;
    s.stash[p] += units;
    return PlugResult::Ok;
}

// Drop off: Boobie takes product back for a cut of street value. No buyers, no snitches.
inline long long DropOffValue(const Settings& s, Product p, int units) {
    const ProductRules& r = s.rules[p];
    return static_cast<long long>(units) * ((r.priceMin + r.priceMax) / 2) * s.dropOffPct / 100;
}
inline long long DropOff(Settings& s, Product p, int units) {
    if (units > s.stash[p]) units = s.stash[p];
    if (units <= 0) return 0;
    const long long paid = DropOffValue(s, p, units);
    s.stash[p] -= units;
    s.earnings += paid;
    return paid;
}

// ---- real estate ----------------------------------------------------------------------------------------
inline long long UpgradeCost(int property, int level) {  // cost of going from `level` to `level + 1`
    return static_cast<long long>(kProperties[property].price) * (level + 1) / 5;
}
inline long long StorageCap(const PropertyState& st) { return 5000LL + 5000LL * st.level[Storage]; }
inline int IncomePerMin(const Settings& s, int i) {
    const PropertyState& st = s.props[i];
    if (!st.owned || kProperties[i].mansion) return 0;
    int pct = 100 + 50 * st.level[Crew];
    if (s.gang) pct += 25;
    for (int m = 0; m < kPropertyCount; ++m)
        if (kProperties[m].mansion && s.props[m].owned) pct += 25;
    return kProperties[i].incomePerMin * pct / 100;
}
inline int RaidPctPerHour(const Settings& s, int i) {
    const int pct = s.raidPctPerHour - 6 * s.props[i].level[Security];
    return pct < 0 ? 0 : pct;
}
inline int OwnedCount(const Settings& s) {
    int n = 0;
    for (const PropertyState& p : s.props) n += p.owned ? 1 : 0;
    return n;
}

enum class EstateResult { Ok, Owned, NotOwned, Broke, Maxed, NeedGang };
inline EstateResult BuyProperty(Settings& s, int i) {
    if (s.props[i].owned) return EstateResult::Owned;
    if (s.earnings < kProperties[i].price) return EstateResult::Broke;
    s.earnings -= kProperties[i].price;
    s.props[i] = PropertyState{};
    s.props[i].owned = true;
    return EstateResult::Ok;
}
inline EstateResult UpgradeProperty(Settings& s, int i, Upgrade u, long long* cost) {
    PropertyState& st = s.props[i];
    *cost = 0;
    if (!st.owned) return EstateResult::NotOwned;
    if (st.level[u] >= kMaxUpgrade) return EstateResult::Maxed;
    if (u == Crew && !s.gang) return EstateResult::NeedGang;
    *cost = UpgradeCost(i, st.level[u]);
    if (s.earnings < *cost) return EstateResult::Broke;
    s.earnings -= *cost;
    ++st.level[u];
    return EstateResult::Ok;
}
inline long long Collect(Settings& s, int i) {
    const long long got = s.props[i].bank;
    s.props[i].bank = 0;
    s.earnings += got;
    return got;
}

// Time passes at the properties: `ms` of play. Returns the index of a property that got raided, or -1.
inline int TickProperties(Settings& s, int ms, Rng& rng) {
    int raided = -1;
    for (int i = 0; i < kPropertyCount; ++i) {
        PropertyState& st = s.props[i];
        if (!st.owned || kProperties[i].mansion) continue;
        st.carry += IncomePerMin(s, i) * (ms / 60000.0);
        const long long whole = static_cast<long long>(st.carry);
        st.carry -= static_cast<double>(whole);
        st.bank += whole;
        if (st.bank > StorageCap(st)) st.bank = StorageCap(st);
        // Raid chance per hour of play, spread over the tick.
        const double p = RaidPctPerHour(s, i) / 100.0 * (ms / 3600000.0);
        if (raided < 0 && st.bank > 0 && static_cast<double>(rng.Next() % 1000000) / 1000000.0 < p) {
            st.bank /= 2;
            raided = i;
        }
    }
    return raided;
}

enum class GangResult { Ok, Already, NeedProperty, Broke };
inline GangResult StartGang(Settings& s) {
    if (s.gang) return GangResult::Already;
    if (OwnedCount(s) == 0) return GangResult::NeedProperty;
    if (s.earnings < s.gangCost) return GangResult::Broke;
    s.earnings -= s.gangCost;
    s.gang = true;
    return GangResult::Ok;
}

// ---- crew: recruits who ride with you and fight for you ----------------------------------------------
enum CrewRank { CornerBoy = 0, Soldier = 1, Lieutenant = 2, RankCount = 3 };
inline constexpr const char* kRankNames[RankCount] = {"Corner Boy", "Soldier", "Lieutenant"};
inline constexpr int kRankUpkeep[RankCount] = {15, 35, 75};      // per minute of play, out of drug money
inline constexpr int kPromoteCost[RankCount] = {5000, 15000, 0};  // to go up from this rank
inline constexpr int kPromoteLevel[RankCount] = {5, 15, 99};      // your level needed to promote from this rank
inline constexpr int kMaxCrew = 8;
inline constexpr const char* kCrewNames[24] = {"Lil Dre", "Pooh", "Black", "Tank", "Boog", "Peanut", "Ju", "Spider",
                                               "Nook", "Ghost", "Bam", "Fats", "Shooter", "Kay", "Lo", "Man-Man",
                                               "Dub", "Scooter", "Trey", "Bird", "Ace", "Moe", "Hov", "Zay"};
inline const char* CrewName(const Settings& s, int i) { return kCrewNames[s.crewName[i] % 24]; }

// How many you can keep: 3 with a gang (a full four-door with you), +1 per Crew upgrade on your properties,
// +1 per lieutenant, plus the skill tree's Shot Caller.
inline int CrewCap(const Settings& s) {
    if (!s.gang) return 0;
    return kMaxCrew;  // no limit: put people on whenever you want (the game-side maximum is kMaxCrew)
    int cap = 3 + s.crewBonus;
    for (const PropertyState& st : s.props) cap += st.owned ? st.level[Crew] : 0;
    for (int i = 0; i < s.crewCount; ++i) cap += s.crewRank[i] == Lieutenant;
    return cap > kMaxCrew ? kMaxCrew : cap;
}
inline int LieutenantCount(const Settings& s) {
    int n = 0;
    for (int i = 0; i < s.crewCount; ++i) n += s.crewRank[i] == Lieutenant;
    return n;
}
inline int CrewUpkeep(const Settings& s) {
    int n = 0;
    for (int i = 0; i < s.crewCount; ++i) n += kRankUpkeep[s.crewRank[i]];
    return n;
}

enum class CrewResult { Ok, NoGang, Full, Broke, Maxed, LowLevel, OneLieutenantPerLevel };
inline CrewResult Recruit(Settings& s) {
    if (!s.gang) return CrewResult::NoGang;
    if (s.crewCount >= CrewCap(s)) return CrewResult::Full;
    if (s.earnings < s.recruitCost) return CrewResult::Broke;
    s.earnings -= s.recruitCost;
    s.crewRank[s.crewCount] = CornerBoy;
    s.crewName[s.crewCount] = s.crewNextName++ % 24;
    ++s.crewCount;
    return CrewResult::Ok;
}
inline CrewResult Promote(Settings& s, int i, int level) {
    if (i < 0 || i >= s.crewCount) return CrewResult::Maxed;
    const int r = s.crewRank[i];
    if (r >= Lieutenant) return CrewResult::Maxed;
    if (level < kPromoteLevel[r]) return CrewResult::LowLevel;
    if (r + 1 == Lieutenant && LieutenantCount(s) >= 1 + level / 20) return CrewResult::OneLieutenantPerLevel;
    if (s.earnings < kPromoteCost[r]) return CrewResult::Broke;
    s.earnings -= kPromoteCost[r];
    ++s.crewRank[i];
    return CrewResult::Ok;
}
// Someone is gone (dead or cut loose): close the gap in the roster.
inline void RemoveCrew(Settings& s, int i) {
    if (i < 0 || i >= s.crewCount) return;
    for (int j = i; j + 1 < s.crewCount; ++j) { s.crewRank[j] = s.crewRank[j + 1]; s.crewName[j] = s.crewName[j + 1]; }
    --s.crewCount;
    s.crewRank[s.crewCount] = 0;
    s.crewName[s.crewCount] = 0;
}
// Once a minute: pay the crew. Returns the index of someone who walked because you couldn't, or -1.
inline int PayCrew(Settings& s) {
    const int due = CrewUpkeep(s);
    if (due <= 0) return -1;
    if (s.earnings >= due) { s.earnings -= due; return -1; }
    const int i = s.crewCount - 1;  // the newest one leaves first
    RemoveCrew(s, i);
    return i;
}

// ---- settings and save files: `key = value` lines, `;` or `#` start a comment -------------------------

inline std::string Trim(std::string v) {
    const char* ws = " \t\r\n";
    v.erase(0, v.find_first_not_of(ws));
    v.erase(v.find_last_not_of(ws) + 1);
    return v;
}

inline void Apply(Settings& s, const std::string& key, const std::string& val) {
    // Base 10, so "010" is 10; hex only with an explicit 0x (key codes).
    const long n = val.rfind("0x", 0) == 0 || val.rfind("0X", 0) == 0 ? std::strtol(val.c_str(), nullptr, 16)
                                                                       : std::strtol(val.c_str(), nullptr, 10);
    const float f = std::strtof(val.c_str(), nullptr);
    for (int p = 0; p < ProductCount; ++p) {
        ProductRules& r = s.rules[p];
        const std::string pre = std::string(r.key) + ".";
        if (key.rfind(pre, 0) != 0) continue;
        const std::string k = key.substr(pre.size());
        if (k == "price_min") r.priceMin = n;
        else if (k == "price_max") r.priceMax = n;
        else if (k == "buy_min") r.buyMin = n;
        else if (k == "buy_max") r.buyMax = n;
        else if (k == "refuse_pct") r.refusePct = n;
        else if (k == "snitch_pct") r.snitchPct = n;
        else if (k == "resupply_cost") r.resupplyCost = n;
        else if (k == "buyer_every_ms") r.buyerEveryMs = n;
        else if (k == "unlock_level") r.unlockLevel = n;
        else if (k == "stash") s.stash[p] = n;
        return;
    }
    for (int i = 0; i < kPropertyCount; ++i) {
        const std::string pre = std::string(kProperties[i].key) + ".";
        if (key.rfind(pre, 0) != 0) continue;
        PropertyState& st = s.props[i];
        const std::string k = key.substr(pre.size());
        if (k == "owned") st.owned = n != 0;
        else if (k == "bank") st.bank = std::strtoll(val.c_str(), nullptr, 10);
        else
            for (int u = 0; u < UpgradeCount; ++u)
                if (k == std::string("level_") + kUpgradeNames[u]) st.level[u] = n;
        return;
    }
    if (key.rfind("turf.", 0) == 0 && key.size() > 13 && key.compare(key.size() - 8, 8, ".control") == 0) {
        const std::string k = key.substr(5, key.size() - 13);
        bool found = false;
        for (Turf& t : s.turf)
            if (t.key == k) { t.control = n; found = true; }
        if (!found && n > 0) s.orphanTurf.push_back(key + " = " + std::to_string(n));  // keep it for when the turf comes back
        return;
    }
    if (key == "earnings") s.earnings = std::strtoll(val.c_str(), nullptr, 10);
    else if (key == "rep") s.rep = n;
    else if (key == "debt") s.debt = std::strtoll(val.c_str(), nullptr, 10);
    else if (key == "intro_stage") s.introStage = n;
    else if (key == "debt_minutes") s.debtMinutes = n;
    else if (key == "late_fees") s.lateFees = n;
    else if (key == "crew_count") s.crewCount = n < 0 ? 0 : n > kMaxCrew ? kMaxCrew : n;
    else if (key == "crew_next_name") s.crewNextName = n < 0 ? 0 : n;
    else if (key == "recruit_cost") s.recruitCost = n < 0 ? 0 : n;
    else if (key.rfind("crew_rank_", 0) == 0) { const int i = std::atoi(key.c_str() + 10); if (i >= 0 && i < kMaxCrew) s.crewRank[i] = n < 0 ? 0 : n > 2 ? 2 : n; }
    else if (key.rfind("crew_name_", 0) == 0) { const int i = std::atoi(key.c_str() + 10); if (i >= 0 && i < kMaxCrew) s.crewName[i] = n < 0 ? 0 : n % 24; }
    else if (key == "save_version") s.saveVersion = n;
    else if (key == "crew_look") s.crewLook = n;
    else if (key == "street_recruits") s.streetRecruits = n != 0;
    else if (key == "real_money") s.realMoney = n != 0;
    else if (key == "real_money_asked") s.realMoneyAsked = n != 0;
    else if (key == "real_money_direct_asked") s.realMoneyDirectAsked = n != 0;
    else if (key == "joined_rel") s.joinedRel = static_cast<unsigned>(std::strtoul(val.c_str(), nullptr, 0));
    else if (key == "home_rel") s.homeRel = static_cast<unsigned>(std::strtoul(val.c_str(), nullptr, 0));
    else if (key == "joined_name") s.joinedName = val;
    else if (key == "regulars") s.regulars = n < 0 ? 0 : n > 10 ? 10 : n;
    else if (key.rfind("loyalty_", 0) == 0) { char* e = nullptr; const long i = std::strtol(key.c_str() + 8, &e, 10); if (e != key.c_str() + 8 && !*e && i >= 0 && i < 10) s.loyalty[i] = n; }
    else if (key == "front_units") s.frontUnits = n;
    else if (key == "front_price") s.frontPrice = std::strtoll(val.c_str(), nullptr, 10);
    else if (key == "front_due_minutes") s.frontDueMinutes = n;
    else if (key == "late_fee_pct") s.lateFeePct = n;
    else if (key == "dirty_threshold") s.dirtyThreshold = n;
    else if (key == "sell_prompt") s.sellPrompt = n != 0;
    else if (key == "corner_stall") s.cornerStall = n != 0;
    else if (key == "game_help_box") s.gameHelpBox = n != 0;
    else if (key == "gang") s.gang = n != 0;
    else if (key == "gang_name") s.gangName = val;
    else if (key == "corner_radius") s.cornerRadius = f;
    else if (key == "buyer_search_radius") s.buyerSearchRadius = f;
    else if (key == "deal_distance") s.dealDistance = f;
    else if (key == "buyer_timeout_ms") s.buyerTimeoutMs = n;
    else if (key == "wanted_level_on_snitch") s.wantedLevelOnSnitch = n;
    else if (key == "plug_x") s.plugX = f;
    else if (key == "plug_y") s.plugY = f;
    else if (key == "plug_z") s.plugZ = f;
    else if (key == "plug_heading") s.plugHeading = f;
    else if (key == "plug_spot") s.plugSpot = val;
    else if (key == "plug_radius") s.plugRadius = f;
    else if (key == "spawn_plug") s.spawnPlug = n != 0;
    else if (key == "drop_off_pct") s.dropOffPct = n;
    else if (key == "property_radius") s.propertyRadius = f;
    else if (key == "raid_pct_per_hour") s.raidPctPerHour = n;
    else if (key == "gang_cost") s.gangCost = n;
    else if (key == "sell_anywhere") s.sellAnywhere = n != 0;
    else if (key == "hot_snitch_mul") s.hotSnitchMul = n;
    else if (key == "hot_wanted_level") s.hotWantedLevel = n;
    else if (key == "control_per_unit") s.controlPerUnit = n;
    else if (key == "key_toggle") s.keyToggle = static_cast<std::uint32_t>(n);
    else if (key == "key_product") s.keyProduct = static_cast<std::uint32_t>(n);
    else if (key == "key_resupply") s.keyResupply = static_cast<std::uint32_t>(n);
    else if (key == "key_menu") s.keyMenu = static_cast<std::uint32_t>(n);
    else if (key == "key_model") s.keyModel = static_cast<std::uint32_t>(n);
    else if (key == "buyer_sonar_hash") s.sonarHash = static_cast<std::uint32_t>(std::strtoul(val.c_str(), nullptr, 0));  // full 32-bit hash
    else if (key == "radar_zoom_deal") s.radarZoomDeal = static_cast<int>(n);
    else if (key == "debug_log") s.debugLog = n != 0;
    else if (key == "allow_teleport") s.allowTeleport = n != 0;
}

// A name in the save can't hold comment marks or line breaks, or it comes back cut short.
inline std::string SafeName(std::string v) {
    for (char& ch : v)
        if (ch == ';' || ch == '#' || ch == '\r' || ch == '\n') ch = ' ';
    if (v.size() > 60) v.resize(60);
    return v;
}

inline bool Load(Settings& s, const char* path) {
    FILE* f = std::fopen(path, "r");
    if (!f) return false;
    char line[256];
    while (std::fgets(line, sizeof(line), f)) {
        std::string t = line;
        t = t.substr(0, t.find_first_of(";#"));
        const auto eq = t.find('=');
        if (eq == std::string::npos) continue;
        Apply(s, Trim(t.substr(0, eq)), Trim(t.substr(eq + 1)));
    }
    std::fclose(f);
    return true;
}

// zoelife_turf.ini: one turf a line, `name | x | y | radius | hood` (or `hot`).
inline std::string TurfKey(const std::string& name) {
    std::string k;
    for (char ch : name) {
        if (ch >= 'A' && ch <= 'Z') k += static_cast<char>(ch - 'A' + 'a');
        else if ((ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9')) k += ch;
        else if (!k.empty() && k.back() != '_') k += '_';
    }
    while (!k.empty() && k.back() == '_') k.pop_back();
    return k;
}
inline int LoadTurf(Settings& s, const char* path) {
    FILE* f = std::fopen(path, "r");
    if (!f) return -1;
    s.turf.clear();
    char line[256];
    while (std::fgets(line, sizeof(line), f)) {
        std::string t = line;
        t = t.substr(0, t.find_first_of(";#"));
        std::vector<std::string> part;
        for (std::size_t at = 0;;) {
            const std::size_t bar = t.find('|', at);
            part.push_back(Trim(t.substr(at, bar == std::string::npos ? std::string::npos : bar - at)));
            if (bar == std::string::npos) break;
            at = bar + 1;
        }
        if (part.size() < 4 || part[0].empty()) continue;
        Turf u;
        u.name = part[0];
        u.key = TurfKey(u.name);
        u.x = std::strtof(part[1].c_str(), nullptr);
        u.y = std::strtof(part[2].c_str(), nullptr);
        u.radius = std::strtof(part[3].c_str(), nullptr);
        u.kind = part.size() > 4 && (part[4] == "hot" || part[4] == "HOT") ? TurfKind::Hot : TurfKind::Hood;
        if (u.radius > 0) s.turf.push_back(u);
    }
    std::fclose(f);
    return static_cast<int>(s.turf.size());
}
inline bool AppendTurf(const char* path, const Turf& t) {
    FILE* f = std::fopen(path, "a");
    if (!f) return false;
    std::fprintf(f, "%s | %.1f | %.1f | %.0f | %s\n", t.name.c_str(), t.x, t.y, t.radius, t.kind == TurfKind::Hot ? "hot" : "hood");
    std::fclose(f);
    return true;
}

// Keep every value in a range the game logic can live with. Returns how many values were changed.
inline int Clamp(Settings& s) {
    int fixed = 0;
    auto c = [&fixed](auto& v, auto lo, auto hi) {
        if (v < lo) { v = lo; ++fixed; }
        else if (v > hi) { v = hi; ++fixed; }
    };
    for (ProductRules& r : s.rules) {
        c(r.priceMin, 1, 100000);
        c(r.priceMax, r.priceMin, 100000);
        c(r.buyMin, 1, 100);
        c(r.buyMax, r.buyMin, 100);
        c(r.refusePct, 0, 100);
        c(r.snitchPct, 0, 100);
        c(r.resupplyCost, 1, 100000);
        c(r.buyerEveryMs, 1000, 600000);
        c(r.unlockLevel, 1, 1000);
    }
    for (int& st : s.stash) c(st, 0, 1000000);
    for (PropertyState& p : s.props) {
        for (int& l : p.level) c(l, 0, kMaxUpgrade);
        c(p.bank, 0LL, 100000000LL);
    }
    c(s.earnings, 0LL, 9000000000000000LL);
    // 9: everything a hand-edited save could break
    c(s.debt, 0LL, 1000000000000LL);
    c(s.lateFeePct, 0, 100);
    c(s.frontUnits, 0, 10000);
    c(s.frontPrice, 0LL, 100000000LL);
    c(s.frontDueMinutes, 1, 100000);
    c(s.debtMinutes, 0, 10000000);
    c(s.lateFees, 0, 1000000);
    c(s.introStage, 0, 3);
    c(s.regulars, 0, 10);
    for (int& l : s.loyalty) c(l, 0, 99);
    c(s.crewCount, 0, kMaxCrew);
    for (int& r : s.crewRank) c(r, 0, 2);
    c(s.recruitCost, 0, 100000000);
    c(s.rep, 0, 100000000);
    c(s.cornerRadius, 3.0f, 200.0f);
    c(s.buyerSearchRadius, 8.0f, 200.0f);
    c(s.dealDistance, 0.8f, 5.0f);
    c(s.buyerTimeoutMs, 5000, 120000);
    c(s.wantedLevelOnSnitch, 0, 5);
    c(s.plugRadius, 2.0f, 50.0f);
    c(s.dropOffPct, 0, 100);
    c(s.propertyRadius, 5.0f, 200.0f);
    c(s.raidPctPerHour, 0, 100);
    c(s.gangCost, 0, 100000000);
    c(s.hotSnitchMul, 1, 10);
    c(s.hotWantedLevel, 0, 5);
    c(s.controlPerUnit, 0, 100);
    for (Turf& t : s.turf) {
        c(t.control, 0, 100);
        c(t.radius, 10.0f, 5000.0f);
    }
    return fixed;
}

// Only the state that changes while you play goes to the save file; the rules stay in the settings file.
// Written to a temp file first, then swapped in, so a crash mid-write can't leave an empty save.
// The previous save is kept as <path>.bak.
// Swap a finished temp file over the real one in one step (defined in corner_selling.cpp, which has windows.h).
// Keeps the previous file as <path>.bak. False if the swap failed; the old file is then untouched.
bool CommitFile(const char* tmp, const char* path);
inline bool Save(const Settings& s, const char* path) {
    const std::string tmp = std::string(path) + ".tmp", bak = std::string(path) + ".bak";
    FILE* f = std::fopen(tmp.c_str(), "w");
    if (!f) return false;
    std::fprintf(f, "; ZoeLife save: written by the mod, safe to edit while the game is closed\n");
    std::fprintf(f, "save_version = 3\n");
    for (int p = 0; p < ProductCount; ++p) std::fprintf(f, "%s.stash = %d\n", s.rules[p].key, s.stash[p]);
    std::fprintf(f, "debt = %lld\nintro_stage = %d\ndebt_minutes = %d\nlate_fees = %d\n", s.debt, s.introStage, s.debtMinutes, s.lateFees);
    std::fprintf(f, "regulars = %d\n", s.regulars);
    std::fprintf(f, "real_money = %d\n", s.realMoney ? 1 : 0);
    std::fprintf(f, "real_money_asked = %d\n", s.realMoneyAsked ? 1 : 0);
    std::fprintf(f, "real_money_direct_asked = %d\n", s.realMoneyDirectAsked ? 1 : 0);
    std::fprintf(f, "plug_x = %.2f\nplug_y = %.2f\nplug_z = %.2f\nplug_heading = %.1f\nplug_spot = %s\n", s.plugX, s.plugY, s.plugZ,
                 s.plugHeading, SafeName(s.plugSpot).c_str());
    std::fprintf(f, "crew_look = %d\nstreet_recruits = %d\n", s.crewLook, s.streetRecruits ? 1 : 0);
    std::fprintf(f, "joined_rel = 0x%08X\nhome_rel = 0x%08X\njoined_name = %s\n", s.joinedRel, s.homeRel, SafeName(s.joinedName).c_str());
    std::fprintf(f, "crew_count = %d\ncrew_next_name = %d\n", s.crewCount, s.crewNextName);
    for (int i = 0; i < s.crewCount; ++i) std::fprintf(f, "crew_rank_%d = %d\ncrew_name_%d = %d\n", i, s.crewRank[i], i, s.crewName[i]);
    for (int i = 0; i < s.regulars; ++i) std::fprintf(f, "loyalty_%d = %d\n", i, s.loyalty[i]);
    std::fprintf(f, "earnings = %lld\nrep = %d\ngang = %d\ngang_name = %s\n", s.earnings, s.rep, s.gang ? 1 : 0,
                 SafeName(s.gangName).c_str());
    for (const Turf& t : s.turf)
        if (t.control > 0) std::fprintf(f, "turf.%s.control = %d\n", t.key.c_str(), t.control);
    for (const std::string& line : s.orphanTurf) std::fprintf(f, "%s\n", line.c_str());  // turf the turf file doesn't list (kept)
    for (int i = 0; i < kPropertyCount; ++i) {
        const PropertyState& st = s.props[i];
        if (!st.owned) continue;
        std::fprintf(f, "%s.owned = 1\n%s.bank = %lld\n", kProperties[i].key, kProperties[i].key, st.bank);
        for (int u = 0; u < UpgradeCount; ++u)
            std::fprintf(f, "%s.level_%s = %d\n", kProperties[i].key, kUpgradeNames[u], st.level[u]);
    }
    const bool ok = std::fflush(f) == 0 && !std::ferror(f);
    std::fclose(f);
    if (!ok) { std::remove(tmp.c_str()); return false; }
    (void)bak;
    return CommitFile(tmp.c_str(), path);
}

}  // namespace corner
