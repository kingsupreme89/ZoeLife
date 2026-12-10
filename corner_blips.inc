// corner_blips.inc -- "Map Icons": pick the sprite and style of every mod blip in game, preview it live, save it.
// #included inside corner_selling.cpp's anonymous namespace, after corner_life.inc and before BuildMenu().
//
// The game has no blip colour native: what a blip looks like comes from its STYLE (passed to BLIP_ADD_*, the
// style hash is joaat("blip_style_<name>")) and, optionally, its SPRITE (SET_BLIP_SPRITE). A style cannot be
// changed on a live blip, so "Apply to map" removes and re-adds every mod blip.
//
// Settings live in their own keys (blip_<cat>_sprite / blip_<cat>_style, hex hashes) and BlipSave() rewrites
// only those keys in the ini, leaving every other line alone. A hash not in the table (typed by hand into the
// ini) is added to the picker as "custom", so new sprite hashes can be tried without rebuilding.

// ---- candidates --------------------------------------------------------------------------------------------
enum BlipTrust { kBlipKnown, kBlipUnnamed, kBlipGuess, kBlipCustom };
struct BlipCand {
    std::uint32_t hash;
    std::string name;
    BlipTrust trust;
};
const char* BlipTrustTag(BlipTrust t) {
    return t == kBlipKnown ? "" : t == kBlipUnnamed ? " [?]" : t == kBlipGuess ? " [guess]" : " [custom]";
}

std::vector<BlipCand>& BlipSprites() {
    static std::vector<BlipCand> v;
    if (!v.empty()) return v;
    v.push_back({0u, "Game default", kBlipKnown});  // 0: don't call SET_BLIP_SPRITE, the style's own icon
    // Seen in the game's data / research notes.
    const BlipCand known[] = {
        {0x84B5D2CCu, "blip_cash", kBlipKnown},
        {0x682549AAu, "blip_car", kBlipKnown},
        {0xB937A2EFu, "blip_taxi", kBlipKnown},
        {0x14B16077u, "blip_taxi_premium", kBlipKnown},
        {0x75AA4B2Eu, "blip_emoji_skull", kBlipKnown},
        {0x059A5169u, "blip_emoji_relationship_01", kBlipKnown},
        {0x14616EF7u, "blip_emoji_relationship_02", kBlipKnown},
        {0xD4FF11DAu, "blip_activity_racing_class_offroad", kBlipKnown},
        {0xEBF152EBu, "blip_activity_racing_class_street", kBlipKnown},
        {0x333DF4FFu, "blip_picker_lucia", kBlipKnown},
        {0x40523E2Eu, "unnamed 40523E2E", kBlipUnnamed},
        {0x057A44AFu, "unnamed 057A44AF", kBlipUnnamed},
        {0x5B9EDC8Fu, "unnamed 5B9EDC8F", kBlipUnnamed},
        {0xE33231C4u, "unnamed E33231C4", kBlipUnnamed},
    };
    for (const BlipCand& c : known) v.push_back(c);
    // Plausible names, hashed: most will show nothing (or the default icon) -- that's what the preview is for.
    static const char* const guesses[] = {
        "blip_weed", "blip_drugs", "blip_drug", "blip_pill", "blip_pills", "blip_cannabis", "blip_marijuana",
        "blip_emoji_weed", "blip_emoji_pill", "blip_emoji_leaf", "blip_emoji_money", "blip_emoji_cash",
        "blip_emoji_fire", "blip_emoji_crown", "blip_emoji_gun", "blip_emoji_eyes", "blip_emoji_diamond",
        "blip_emoji_heart", "blip_emoji_star", "blip_emoji_bag", "blip_emoji_smoke", "blip_emoji_syringe",
        "blip_emoji_house", "blip_emoji_car", "blip_emoji_phone", "blip_emoji_thumbs_up", "blip_emoji_100",
        "blip_dealer", "blip_drug_dealer", "blip_store", "blip_shop", "blip_convenience_store", "blip_gas_station",
        "blip_gas", "blip_fuel", "blip_safehouse", "blip_house", "blip_property", "blip_property_owned",
        "blip_gang", "blip_gang_member", "blip_crew", "blip_friend", "blip_contact", "blip_phone",
        "blip_mission", "blip_objective", "blip_pickup", "blip_package", "blip_bag", "blip_briefcase",
        "blip_money", "blip_dollar", "blip_atm", "blip_bank", "blip_stash", "blip_weapon", "blip_gun",
        "blip_ammunation", "blip_waypoint", "blip_destination", "blip_flag", "blip_star", "blip_crown",
        "blip_skull", "blip_heart", "blip_hood", "blip_territory", "blip_turf", "blip_bar", "blip_club",
        "blip_strip_club", "blip_hospital", "blip_police", "blip_jason", "blip_lucia", "blip_picker_jason",
        // Dunk's mission icon (pills) and a weed leaf, seen on the game map: names guessed
        "blip_dunk", "blip_contact_dunk", "blip_mission_dunk", "blip_char_dunk", "blip_story_dunk", "blip_picker_dunk",
        "blip_pharmacy", "blip_pharma", "blip_prescription", "blip_medicine", "blip_pill_bottle", "blip_capsule",
        "blip_leaf", "blip_weed_leaf", "blip_cannabis_leaf", "blip_pot", "blip_emoji_weed_leaf", "blip_emoji_plant",
        "blip_home", "blip_safehouse_jason", "blip_safehouse_lucia", "blip_motel", "blip_apartment", "blip_trap_house",
    };
    for (const char* g : guesses) {
        const std::uint32_t h = Joaat(g);
        bool dup = false;
        for (const BlipCand& c : v) dup = dup || c.hash == h;
        if (!dup) v.push_back({h, g, kBlipGuess});
    }
    return v;
}

std::vector<BlipCand>& BlipStyles() {
    static std::vector<BlipCand> v;
    if (!v.empty()) return v;
    v = {{0xFAAB68A9u, "friendly", kBlipKnown},         {0x1857A152u, "objective", kBlipKnown},
         {0x318C617Cu, "enemy", kBlipKnown},            {0xA0ED772Au, "cop", kBlipKnown},
         {0x19365607u, "companion", kBlipKnown},        {0x97B6F06Cu, "neutral", kBlipKnown},
         {0x63B83205u, "mission", kBlipKnown},          {0x3EE98B8Eu, "loot_objective", kBlipKnown},
         {0x7D199FA6u, "pickup_object", kBlipKnown},    {0xD5287ECCu, "personal_vehicle", kBlipKnown},
         {0x4A60B7C0u, "area", kBlipKnown},             {0x0C19DA63u, "objective_minor", kBlipKnown},
         // names from the native DB (joaat("blip_style_" + name)), untested as blip styles
         {0x21CC972Fu, "tooltip_cash_dollar", kBlipUnnamed}, {0xF9CBFFF2u, "pickup_weapon_collectible", kBlipUnnamed}};
    const char* guesses[] = {"gang", "gang_friendly", "gang_enemy", "contact", "shop", "store", "property",
                             "safehouse", "pickup", "pickup_cash", "collectible", "waypoint", "gps"};
    for (const char* g : guesses) v.push_back({Joaat((std::string("blip_style_") + g).c_str()), g, kBlipGuess});
    return v;
}

int BlipFind(std::vector<BlipCand>& t, std::uint32_t h, const char* customName) {
    for (std::size_t i = 0; i < t.size(); ++i)
        if (t[i].hash == h) return static_cast<int>(i);
    t.push_back({h, Fmt("%s %08X", customName, h), kBlipCustom});
    return static_cast<int>(t.size()) - 1;
}

// ---- categories ------------------------------------------------------------------------------------------
struct BlipCatDef {
    const char* name;
    const char* key;          // ini: blip_<key>_sprite / blip_<key>_style
    std::uint32_t defSprite;  // 0 = game default
    std::uint32_t defStyle;
};
// Defaults reproduce what the mod drew before this file existed.
const BlipCatDef kBlipCats[kBlipCatCount] = {
    {"Boobie (plug)", "plug", 0x84B5D2CCu, 0xFAAB68A9u},           {"Big Loc", "loc", 0u, 0xFAAB68A9u},
    {"Trap houses", "property", Joaat("blip_safehouse"), 0x97B6F06Cu}, {"Turf: yours", "turf_yours", 0u, 0x85C4987Bu},
    // Turf circles: BLIP_STYLE_WAYPOINT, the only style VISE saw draw. The old guesses returned a handle and drew nothing.
    {"Turf: rival", "turf_rival", 0u, 0x85C4987Bu},       {"Turf: open", "turf_open", 0u, 0x85C4987Bu},
    {"Crew", "crew", 0u, 0xFAAB68A9u},                    {"Gas stations (baggies)", "gas", 0u, 0x7D199FA6u},
    // Meets, runs, GPS and drop-offs used to share one look ("all pins look alike"): each now has its own icon.
    {"Meets / pickups", "meet", 0x059A5169u /*blip_emoji_relationship_01*/, 0x1857A152u}, {"Runs", "run", 0x682549AAu /*blip_car*/, 0x1857A152u},
    {"GPS pin", "gps", 0xEBF152EBu /*blip_activity_racing_class_street*/, 0x0C19DA63u}, {"Yaz (washes money)", "yaz", 0x84B5D2CCu, 0x7D199FA6u},
    {"Phone: drop-offs", "phone_order", 0xB937A2EFu /*blip_taxi*/, 0x1857A152u}, {"Phone: scouted spots", "phone_scout", 0u, 0x0C19DA63u},
};

int g_blipSprite[kBlipCatCount] = {};  // index into BlipSprites()
int g_blipStyle[kBlipCatCount] = {};   // index into BlipStyles()
int g_blipCat = 0;                     // category shown on the Map Icons page
bool g_blipGasPins = false;            // pin marked gas stations on the map
bool g_blipPreviewOn = true;           // test blip while the Map Icons page is open
std::string g_blipIniPath;
std::function<void()> g_blipApplyHook;
// Size and pulse. The game's own flash/pulse natives aren't confirmed on this build, so the pulse is ours:
// SET_BLIP_SCALE (confirmed) eased up and down a few times a second on the mod's point pins.
int g_blipSize = 1;    // 0 normal, 1 bigger, 2 big
int g_blipPulse = 1;   // 0 off, 1 key spots, 2 every pin
// One style (colour) on every mod pin, so ours stand apart. 0 = off: each category's own style. Colours per style
// are unverified on this build; "companion" is the best guess for a blue the base map doesn't use.
std::uint32_t g_modStyle = 0u;  // was "companion" (teal): off, it hid which pin was which
int g_modStyleIdx = 0;  // the Map Icons choice: 0 off, 1 red (enemy), then the other styles
// Deal focus: only Boobie and Yaz are on the map until you take a deal; then that deal's pins (accepted
// drop-offs, the run, the meet, the GPS pin) show too. Properties, turf circles, crew, Big Loc, gas
// stations and scouted spots stay off while it's on.
// g_blipFocus is defined in corner_selling.cpp, next to the blip categories (corner_life.inc reads it too)
bool BlipCash(int cat) { return cat == kBcPlug || cat == kBcYaz || cat == kBcOrder; }  // + the drop-off you said yes to
// Big, always-on pins: Boobie and Yaz (cash icon) and every trap house, owned or for sale (house icon).
bool BlipKey(int cat) { return BlipCash(cat) || cat == kBcProperty; }
bool BlipAllowed(int cat) {
    if (!g_blipFocus) return true;
    return BlipCash(cat) || cat == kBcProperty || cat == kBcRun || cat == kBcMeet || cat == kBcOrder || cat == kBcGps;  // + where your GPS points
}
constexpr float kBlipKeyScale = 2.0f;  // Boobie, Yaz and the trap houses: as big as the map draws cleanly
struct LiveBlip { int h; int cat; };
std::vector<LiveBlip> g_liveBlips;
float BlipBaseScale() { return g_blipSize == 2 ? 1.5f : g_blipSize == 1 ? 1.25f : 1.0f; }
bool BlipPulses(int cat) {
    if (g_blipPulse == 2) return true;
    if (g_blipPulse == 0) return false;
    return cat == kBcPlug || cat == kBcLoc || cat == kBcYaz || cat == kBcGps || cat == kBcRun || cat == kBcMeet;
}
void BlipTrack(int h, int cat) {
    if (!h) return;
    for (std::size_t i = 0; i < g_liveBlips.size();)  // a handle can be reused after a removal
        if (g_liveBlips[i].h == h) g_liveBlips.erase(g_liveBlips.begin() + static_cast<std::ptrdiff_t>(i)); else ++i;
    g_liveBlips.push_back({h, cat});
    if (Has("SET_BLIP_SCALE")) A::SET_BLIP_SCALE(h, BlipKey(cat) ? kBlipKeyScale : BlipBaseScale());
}
// Every 50 ms: drop pins that are gone, breathe the ones that pulse (1.4 s a beat, up to +30%).
void BlipPulseStep() {
    static int lastMs = 0;
    if (g_liveBlips.empty() || !Has("SET_BLIP_SCALE") || (g_now - lastMs >= 0 && g_now - lastMs < 50)) return;
    lastMs = g_now;
    if (shvi::script_owner_tick() != SHVI_OK) return;
    const bool canCheck = Has("DOES_BLIP_EXIST");
    const float base = BlipBaseScale();
    const float beat = 0.5f + 0.5f * std::sin(static_cast<float>(((g_now % 1400) + 1400) % 1400) / 1400.0f * 6.2831853f);
    for (std::size_t i = 0; i < g_liveBlips.size();) {
        const LiveBlip& b = g_liveBlips[i];
        if (canCheck && !A::DOES_BLIP_EXIST(b.h)) { g_liveBlips.erase(g_liveBlips.begin() + static_cast<std::ptrdiff_t>(i)); continue; }
        if (BlipCash(b.cat)) A::SET_BLIP_SCALE(b.h, kBlipKeyScale * (1.0f + 0.15f * beat));
        else if (BlipPulses(b.cat)) A::SET_BLIP_SCALE(b.h, base * (1.0f + 0.3f * beat));
        ++i;
    }
}
// After a size/pulse change: every live pin back to the base size (pulsing ones pick up next step).
void BlipRescale() {
    if (!Has("SET_BLIP_SCALE") || shvi::script_owner_tick() != SHVI_OK) return;
    for (const LiveBlip& b : g_liveBlips)
        if (!Has("DOES_BLIP_EXIST") || A::DOES_BLIP_EXIST(b.h)) A::SET_BLIP_SCALE(b.h, BlipKey(b.cat) ? kBlipKeyScale : BlipBaseScale());
}  // optional: extra re-blipping after "Apply to map"
constexpr const char* kBlipPageTitle = "MAP ICONS";

void BlipDefaults() {
    for (int c = 0; c < kBlipCatCount; ++c) {
        g_blipSprite[c] = BlipFind(BlipSprites(), kBlipCats[c].defSprite, "custom");
        g_blipStyle[c] = BlipFind(BlipStyles(), kBlipCats[c].defStyle, "custom");
    }
}

std::uint32_t BlipSprite(int cat) {
    if (cat < 0 || cat >= kBlipCatCount) return 0u;
    if (BlipCash(cat)) return 0x84B5D2CCu;  // Boobie and Yaz are always the cash icon
    // Deal objectives (meets, runs, drop-offs) and trap houses: a house, never the cash icon.
    if ((cat == kBcProperty || cat == kBcMeet || cat == kBcRun) && BlipSprites()[static_cast<std::size_t>(std::clamp(g_blipSprite[cat], 0, static_cast<int>(BlipSprites().size()) - 1))].hash == 0x84B5D2CCu)
        return Joaat("blip_safehouse");  // trap houses: never the cash icon (house sprite name is a guess; pick another in Map Icons)
    const auto& t = BlipSprites();
    return t[static_cast<std::size_t>(std::clamp(g_blipSprite[cat], 0, static_cast<int>(t.size()) - 1))].hash;
}
std::uint32_t BlipStyleRaw(int cat) {  // what the picker says, before the red override
    const auto& t = BlipStyles();
    return t[static_cast<std::size_t>(std::clamp(g_blipStyle[cat], 0, static_cast<int>(t.size()) - 1))].hash;
}
std::uint32_t BlipStyle(int cat) {
    if (cat < 0 || cat >= kBlipCatCount) return kBlipObjective;
    // The current objective (GPS pin) always stands out: the game's mission style, its own colour and name,
    // even with Mod Pin Color on. Pick another style for it in Map Icons > GPS pin if you like.
    if (cat == kBcGps && BlipStyleRaw(cat) == 0x1857A152u) return 0x63B83205u;
    if (cat == kBcGps) return BlipStyleRaw(cat);
    if (BlipCash(cat)) return 0x7D199FA6u;  // Boobie and Yaz: the black-and-pink pin from before
    if (g_modStyle && !BlipKey(cat)) return g_modStyle;  // the Mod Pin Color pick, on every mod pin, crew and turf circles too
    const auto& t = BlipStyles();
    return t[static_cast<std::size_t>(std::clamp(g_blipStyle[cat], 0, static_cast<int>(t.size()) - 1))].hash;
}

// Put the category's sprite on a blip (no-op for "Game default").
void BlipDress(int h, int cat) {
    const std::uint32_t s = BlipSprite(cat);
    if (h && s && Has("SET_BLIP_SPRITE")) A::SET_BLIP_SPRITE(h, s, false);
}
// BLIP_ADD_FOR_COORDS with the category's style + sprite. Falls back to the default style if the game refuses.
int BlipAddAt(int cat, const Vec3& at) {
    if (!Has("BLIP_ADD_FOR_COORDS") || !BlipAllowed(cat)) return 0;
    int h = A::BLIP_ADD_FOR_COORDS(BlipStyle(cat), at);
    if (!h && BlipStyle(cat) != kBlipCats[cat].defStyle) h = A::BLIP_ADD_FOR_COORDS(kBlipCats[cat].defStyle, at);
    BlipDress(h, cat);
    BlipTrack(h, cat);
    return h;
}
// BLIP_ADD_FOR_RADIUS likewise (turf circles).
int BlipAddRadius(int cat, const Vec3& at, float radius) {
    if (!Has("BLIP_ADD_FOR_RADIUS") || !BlipAllowed(cat)) return 0;
    int h = A::BLIP_ADD_FOR_RADIUS(BlipStyle(cat), at, radius, false);
    if (!h) h = A::BLIP_ADD_FOR_RADIUS(kBlipCats[cat].defStyle, at, radius, false);
    if (!h) h = A::BLIP_ADD_FOR_RADIUS(kBlipArea, at, radius, false);
    BlipDress(h, cat);
    // One style for all turf now (the only one that draws), so colour tells them apart: yours green, rival red, open white.
    if (h && Has("_BLIP_OVERRIDE_COLOUR")) {
        const std::uint32_t col = cat == kBcTurfYours ? 0x30A77F66u : cat == kBcTurfRival ? 0x333FC632u : 0x41DD2EAFu;
        const shvi_api* a = shvi::api();
        a->native_init(shvi::sdk::EngineHash("_BLIP_OVERRIDE_COLOUR"));
        a->native_push64(static_cast<std::uint32_t>(h));
        a->native_push64(1);
        a->native_push64(col);
        a->native_call();
    }
    return h;
}
// BLIP_ADD_FOR_ENTITY likewise (crew).
int BlipAddEntity(int cat, const Ref& r) {
    if (!Has("BLIP_ADD_FOR_ENTITY") || !BlipAllowed(cat)) return 0;
    int h = A::BLIP_ADD_FOR_ENTITY(BlipStyle(cat), r, kBlipEntityKey, 0, V(0.0f, 0.0f, 0.0f), false);
    if (!h && BlipStyle(cat) != kBlipCats[cat].defStyle)
        h = A::BLIP_ADD_FOR_ENTITY(kBlipCats[cat].defStyle, r, kBlipEntityKey, 0, V(0.0f, 0.0f, 0.0f), false);
    BlipDress(h, cat);
    BlipTrack(h, cat);
    return h;
}

// ---- ini -------------------------------------------------------------------------------------------------
void BlipLoad(const std::string& path) {
    g_blipIniPath = path;
    BlipDefaults();
    FILE* f = std::fopen(path.c_str(), "r");
    if (!f) return;
    char line[256];
    bool modSeen = false;
    while (std::fgets(line, sizeof(line), f)) {
        std::string t = line;
        t = t.substr(0, t.find_first_of(";#"));
        const auto eq = t.find('=');
        if (eq == std::string::npos) continue;
        const std::string key = corner::Trim(t.substr(0, eq));
        const std::string val = corner::Trim(t.substr(eq + 1));
        if (key.rfind("blip_", 0) != 0) continue;
        const std::uint32_t h = static_cast<std::uint32_t>(std::strtoul(val.c_str(), nullptr, 0));  // 0x.. or decimal
        if (key == "blip_gas_pins") { g_blipGasPins = h != 0; continue; }
        if (key == "blip_preview") { g_blipPreviewOn = h != 0; continue; }
        if (key == "blip_size") { g_blipSize = std::clamp(static_cast<int>(h), 0, 2); continue; }
        if (key == "blip_pulse") { g_blipPulse = std::clamp(static_cast<int>(h), 0, 2); continue; }
        if (key == "blip_mod_red") { if (!modSeen) g_modStyle = h ? 0x318C617Cu : 0u; continue; }  // old toggle: migrate
        if (key == "blip_mod_style") { g_modStyle = h == 0x19365607u ? 0u : h; modSeen = true; continue; }  // teal: off
        if (key == "blip_focus") { g_blipFocus = h != 0; continue; }
        for (int c = 0; c < kBlipCatCount; ++c) {
            const std::string k = std::string("blip_") + kBlipCats[c].key;
            if (key == k + "_sprite") g_blipSprite[c] = BlipFind(BlipSprites(), h, "custom");
            else if (key == k + "_style" && h) g_blipStyle[c] = BlipFind(BlipStyles(), h, "custom");
        }
    }
    std::fclose(f);
}

// Rewrites only the blip_* keys; every other line of the ini is kept as it was.
void BlipSave() {
    if (g_blipIniPath.empty()) return;
    std::vector<std::string> keep;
    if (FILE* f = std::fopen(g_blipIniPath.c_str(), "r")) {
        char line[512];
        while (std::fgets(line, sizeof(line), f)) {
            std::string s = line;
            while (!s.empty() && (s.back() == '\n' || s.back() == '\r')) s.pop_back();
            const std::string k = corner::Trim(s.substr(0, s.find('=')));
            if (s.find('=') != std::string::npos && k.rfind("blip_", 0) == 0) continue;
            if (s == "; map icons (Map Icons page; hashes are hex)") continue;
            keep.push_back(s);
        }
        std::fclose(f);
    }
    while (!keep.empty() && keep.back().empty()) keep.pop_back();
    const std::string tmp = g_blipIniPath + ".tmp";
    FILE* f = std::fopen(tmp.c_str(), "w");
    if (!f) return;
    for (const std::string& s : keep) std::fprintf(f, "%s\n", s.c_str());
    if (!keep.empty()) std::fprintf(f, "\n");
    std::fprintf(f, "; map icons (Map Icons page; hashes are hex)\n");
    std::fprintf(f, "blip_gas_pins=%d\nblip_preview=%d\n", g_blipGasPins ? 1 : 0, g_blipPreviewOn ? 1 : 0);
    std::fprintf(f, "blip_size=%d\nblip_pulse=%d\n", g_blipSize, g_blipPulse);
    std::fprintf(f, "blip_mod_style=0x%08X\nblip_focus=%d\n", g_modStyle, g_blipFocus ? 1 : 0);
    for (int c = 0; c < kBlipCatCount; ++c)
        std::fprintf(f, "blip_%s_sprite=0x%08X\nblip_%s_style=0x%08X\n", kBlipCats[c].key, BlipSprite(c), kBlipCats[c].key, BlipStyleRaw(c));
    const bool ok = std::fflush(f) == 0 && !std::ferror(f);
    std::fclose(f);
    if (ok) corner::CommitFile(tmp.c_str(), g_blipIniPath.c_str());
    else std::remove(tmp.c_str());
}

// ---- gas station pins (new: the mod never pinned these before) ----------------------------------------------
std::vector<int> g_gasBlip;
void GasBlipsDrop() {
    for (int& h : g_gasBlip) DropBlip(h);
    g_gasBlip.clear();
}
// Call every tick or so; cheap when nothing changed.
void GasBlipsStep() {
    if (!g_showBlips || !g_blipGasPins) { if (!g_gasBlip.empty()) GasBlipsDrop(); return; }
    if (g_gasBlip.size() == g_gasList.size()) return;  // built-in, scouted and marked stations
    if (shvi::script_owner_tick() != SHVI_OK) return;
    GasBlipsDrop();
    for (const auto& sp : g_gasList) g_gasBlip.push_back(BlipAddAt(kBcGas, sp.at));
}

// ---- apply: re-add every mod blip with the current picks ---------------------------------------------------
void BlipApplyAll() {
    if (shvi::script_owner_tick() != SHVI_OK) { Help("Couldn't redraw the map right now. Try again.", 2500); return; }
    // Boobie + properties
    if (g_blips.made) {
        DropBlip(g_blips.plug);
        for (int& h : g_blips.props) DropBlip(h);
        g_blips.made = false;
    }
    MakeBlips();
    // Big Loc + run
    DropBlip(g_lr.blipLoc);
    DropBlip(g_lr.blipRun);
    DropBlip(g_lr.blipYaz);
    LifeBlips();
    // turf circles
    for (int& h : g_turfBlip) DropBlip(h);
    std::fill(g_turfStyle.begin(), g_turfStyle.end(), -1);
    TurfBlips();
    // meet
    if (g_lr.blipMeet) { DropBlip(g_lr.blipMeet); if (g_showBlips) g_lr.blipMeet = BlipAddAt(kBcMeet, V(DropAt().x, DropAt().y, g_pos.z)); }
    // GPS pin
    if (g_gpsBlip) {
        DropBlip(g_gpsBlip);
        const Vec3& at = g_lr.trackAt;
        if (g_gpsFollowPlug && Valid(g_plug.ped) && A::DOES_ENTITY_EXIST(g_plug.ped)) g_gpsBlip = BlipAddEntity(kBcGps, g_plug.ped);
        if (!g_gpsBlip) g_gpsBlip = BlipAddAt(kBcGps, V(at.x, at.y, at.z != 0.0f ? at.z : g_pos.z));
    }
    // crew + backup
    auto reblip = [](const Ref& r) {
        if (!Valid(r) || !A::DOES_ENTITY_EXIST(r)) return;
        RemoveBlipOf(r);
        if (g_showBlips) BlipAddEntity(kBcCrew, r);
    };
    for (const Ref& r : g_crew.ped) reblip(r);
    for (const Ref& r : g_backup) reblip(r);
    // gas
    GasBlipsDrop();
    GasBlipsStep();
    if (g_blipApplyHook) g_blipApplyHook();
    Help("~g~Map icons redrawn.~s~ Open the map to check them.", 3000);
}

// ---- preview -----------------------------------------------------------------------------------------------
int g_blipPreview = 0;
std::uint32_t g_blipPrevSprite = 0, g_blipPrevStyle = 0;
int g_blipPrevCat = -1;
void BlipPreviewDrop() {
    DropBlip(g_blipPreview);
    g_blipPrevCat = -1;
}
// Call every script tick. Keeps one test blip ~20 m north of the player with the picks of the category on the
// Map Icons page (so it's not hidden under the player arrow), and removes it once that page isn't showing.
void BlipPreviewStep(const Ref& me) {
    const bool showing = g_blipPreviewOn && g_menu && g_menu->IsOpen() && g_menu->Current().Title() == kBlipPageTitle;
    if (!showing || !Valid(me) || !Has("BLIP_ADD_FOR_COORDS")) { if (g_blipPreview) BlipPreviewDrop(); return; }
    const std::uint32_t sp = BlipSprite(g_blipCat), st = BlipStyle(g_blipCat);
    if (g_blipPreview && sp == g_blipPrevSprite && st == g_blipPrevStyle && g_blipCat == g_blipPrevCat) return;
    if (shvi::script_owner_tick() != SHVI_OK) return;
    DropBlip(g_blipPreview);
    const Vec3 p = A::GET_ENTITY_COORDS(me, false);
    g_blipPreview = A::BLIP_ADD_FOR_COORDS(st, V(p.x, p.y + 20.0f, p.z));
    if (g_blipPreview && sp && Has("SET_BLIP_SPRITE")) A::SET_BLIP_SPRITE(g_blipPreview, sp, false);
    g_blipPrevSprite = sp;
    g_blipPrevStyle = st;
    g_blipPrevCat = g_blipCat;
    Debug(Fmt("corner: blip preview style %08X sprite %08X -> %d", st, sp, g_blipPreview).c_str());
}

// ---- menu --------------------------------------------------------------------------------------------------
// Adds the MAP ICONS page and a "Map Icons" entry on `parent` (e.g. SETTINGS). Call from BuildMenu().
void BuildBlipPage(ui::Menu& m, ui::Page& parent) {
    ui::Page& pg = m.AddPage(kBlipPageTitle);
    const int c = std::clamp(g_blipCat, 0, kBlipCatCount - 1);
    g_blipCat = c;
    std::vector<std::string> cats;
    for (const BlipCatDef& d : kBlipCats) cats.push_back(d.name);
    std::vector<std::string> sprites, styles;
    for (const BlipCand& s : BlipSprites()) sprites.push_back(s.name + BlipTrustTag(s.trust));
    for (const BlipCand& s : BlipStyles()) styles.push_back(s.name + BlipTrustTag(s.trust));
    const BlipCand& curS = BlipSprites()[static_cast<std::size_t>(std::clamp(g_blipSprite[c], 0, static_cast<int>(sprites.size()) - 1))];
    const BlipCand& curT = BlipStyles()[static_cast<std::size_t>(std::clamp(g_blipStyle[c], 0, static_cast<int>(styles.size()) - 1))];

    pg.Section("PICK");
    pg.Choice("Icon For", &g_blipCat, cats, [] { g_dirty = true; })
        .Hint("Which of the mod's pins you're styling. The test pin 20 m north of you shows the picks live.");
    pg.Choice("Sprite", &g_blipSprite[c], sprites, [] { BlipSave(); g_dirty = true; })
        .Tag(curS.trust == kBlipKnown ? "KNOWN" : curS.trust == kBlipGuess ? "GUESS" : curS.trust == kBlipCustom ? "INI" : "?",
             curS.trust == kBlipKnown ? kGreen : curS.trust == kBlipGuess ? kGold : kGrey)
        .Hint(Fmt("0x%08X. [guess] names are hashed blind: if the test pin looks plain or vanishes, it doesn't exist.", curS.hash));
    pg.Choice("Style (colour)", &g_blipStyle[c], styles, [] { BlipSave(); g_dirty = true; })
        .Tag(Fmt("%08X", curT.hash), kGrey)
        .Hint("The game has no colour native: the style sets the colour (green friendly, red enemy, yellow objective...).");
    pg.Toggle("Test Pin Near You", &g_blipPreviewOn, [] { BlipSave(); g_dirty = true; })
        .Hint("Only while this page is open. Open the pause map or watch the minimap.");
    pg.Section("STAND OUT");
    {   // Mod Pin Color: 0 off, 1 red (enemy), then every other style (guesses included)
        static std::vector<std::uint32_t> hashes;
        static std::vector<std::string> names;
        hashes = {0u, 0x318C617Cu}; names = {"Off (per category)", "Red (enemy)"};
        for (const BlipCand& s : BlipStyles()) if (s.hash != 0x318C617Cu) { hashes.push_back(s.hash); names.push_back(s.name + BlipTrustTag(s.trust)); }
        g_modStyleIdx = 0;
        for (std::size_t i = 0; i < hashes.size(); ++i) if (hashes[i] == g_modStyle) g_modStyleIdx = static_cast<int>(i);
        if (g_modStyle && g_modStyleIdx == 0) { hashes.push_back(g_modStyle); names.push_back(Fmt("custom %08X", g_modStyle)); g_modStyleIdx = static_cast<int>(hashes.size()) - 1; }
        pg.Choice("Mod Pin Color", &g_modStyleIdx, names, [] {
                g_modStyle = hashes[static_cast<std::size_t>(std::clamp(g_modStyleIdx, 0, static_cast<int>(hashes.size()) - 1))];
                Log(Fmt("corner: blip: mod pin style %08X", g_modStyle).c_str());
                BlipSave(); BlipApplyAll(); g_dirty = true;
            })
            .Tag(Fmt("%08X", g_modStyle), kGrey)
            .Hint("One style on every mod pin (Boobie, Yaz, meets, GPS, phone pins, crew, turf). Colours per style are unverified: scroll and watch the test pin.");
    }
    static const std::vector<std::string> kSizes = {"Normal", "Bigger", "Big"};
    static const std::vector<std::string> kPulses = {"Off", "Key Spots", "Every Pin"};
    pg.Toggle("Deal Focus", &g_blipFocus, [] { BlipSave(); BlipApplyAll(); g_dirty = true; })
        .Hint("On: only Boobie and Yaz (big cash icons) until you take a deal, then that deal's pins. Off: every mod pin.");
    pg.Choice("Icon Size", &g_blipSize, kSizes, [] { BlipSave(); BlipRescale(); g_dirty = true; })
        .Hint("Makes the mod's pins larger than the game's own.");
    pg.Choice("Pulse", &g_blipPulse, kPulses, [] { BlipSave(); BlipRescale(); g_dirty = true; })
        .Hint("Pins grow and shrink so you spot them. Key spots: Boobie, Big Loc, Yaz, GPS, runs and meets.");
    pg.Section("MAP");
    pg.Button("Apply to Map", [] { BlipSave(); BlipApplyAll(); g_dirty = true; })
        .Hint("Redraws every mod pin with these picks.");
    pg.Button("Reset This One", [c] {
            g_blipSprite[c] = BlipFind(BlipSprites(), kBlipCats[c].defSprite, "custom");
            g_blipStyle[c] = BlipFind(BlipStyles(), kBlipCats[c].defStyle, "custom");
            BlipSave(); g_dirty = true;
        })
        .Hint("Back to how the mod drew it before.");
    pg.Button("Reset All", [] { BlipDefaults(); BlipSave(); g_dirty = true; });
    pg.Toggle("Pin Gas Stations You Marked", &g_blipGasPins, [] { BlipSave(); GasBlipsStep(); g_dirty = true; })
        .Tag(Fmt("%d", static_cast<int>(g_life.gasSpots.size())), kGrey)
        .Hint("Baggies, soda and candy. Uses the Gas stations icon.");

    parent.Submenu("Map Icons", pg)
        .Hint("Pick how the mod's pins look on the map, so they stand out from the game's own.");
}
