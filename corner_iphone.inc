// ---- the trap phone: an iPhone-style hub for everything the base game doesn't have ---------------------------
// Opens with D-pad Left (shortcut mode) or F2. While it's up: D-pad / arrows move, A / Enter select, B / Backspace
// back, Y / Space the second action, L1-R1 / Q-E change tabs. Lock screen -> home screen -> apps, each zooming out
// of its icon. Drawn with the core's UI_DRAW_SHAPE (rounded, gradient, circle, shadow, clip). Sounds are made in
// memory and played with winmm (the game has no sound natives); rumble goes to Xbox pads through XInput.
// Saved in corner_phone.ini. Everything it does is logged with "phone:" in shvi.log.
// Included after corner_extras.inc, before DrawHud.

namespace ip {

// ---- drawing ----------------------------------------------------------------------------------------------
ui::Backend* g_b = nullptr;
float g_fade = 1.0f;  // whole-phone alpha (slide in/out)
ui::Color A(ui::Color c, float a = 1.0f) {
    c.a = static_cast<std::uint8_t>(std::clamp(c.a * a * g_fade, 0.0f, 255.0f));
    return c;
}
void Sh(int shape, float x, float y, float w, float h, ui::Color c, ui::Color c2, float r, float t) {
    ui::DrawCmd d; d.kind = ui::DrawCmd::Shape; d.shape = shape; d.x = x; d.y = y; d.w = w; d.h = h;
    d.color = c; d.color2 = c2; d.radius = r; d.thick = t; g_b->Draw(d);
}
void Fill(float x, float y, float w, float h, float r, ui::Color c) { Sh(ui::shape::RoundFill, x, y, w, h, A(c), {}, r, 0); }
void Grad(float x, float y, float w, float h, float r, ui::Color a, ui::Color b) { Sh(ui::shape::RoundGradientV, x, y, w, h, A(a), A(b), r, 0); }
void GradH(float x, float y, float w, float h, ui::Color a, ui::Color b) { Sh(ui::shape::GradientH, x, y, w, h, A(a), A(b), 0, 0); }
void Line(float x, float y, float w, float h, float r, ui::Color c, float t) { Sh(ui::shape::RoundOutline, x, y, w, h, A(c), {}, r, t); }
void Shadow(float x, float y, float w, float h, float r, ui::Color c, float t) { Sh(ui::shape::Shadow, x, y, w, h, A(c), {}, r, t); }
void Dot(float cx, float cy, float r, ui::Color c) { Sh(ui::shape::CircleFill, cx, cy, 0, 0, A(c), {}, r, 0); }
void Ring(float cx, float cy, float r, ui::Color c, float t) { Sh(ui::shape::CircleOutline, cx, cy, 0, 0, A(c), {}, r, t); }
void Clip(float x, float y, float w, float h) { Sh(ui::shape::ClipPush, x, y, w, h, {}, {}, 0, 0); }
void Unclip() { Sh(ui::shape::ClipPop, 0, 0, 0, 0, {}, {}, 0, 0); }
// y units -> x units for squares: the real screen shape, read from the game window (16:9 if unknown).
float g_kX = 9.0f / 16.0f;
float kXv() { return g_kX; }
#define kX g_kX
float PhoneH();  // the phone's height, for sizing text against it
// Helvetica Neue (if the player dropped it in phoneonts) or Arial, like iOS's SF/Helvetica look.
int Face(int f) { return f == ui::font::Regular ? ui::font::Phone : ui::font::PhoneBold; }
// Body and caption text grow ~40% (to iOS proportions); big titles and the clock keep their size.
float Sz(float sc) {
    const float ph = PhoneH();
    if (ph <= 0) return sc;
    const float rel = sc / ph;  // 0.2 = body, 0.55 = large title
    const float k = rel >= 0.5f ? 1.0f : rel <= 0.32f ? 1.55f : 1.55f - 0.55f * (rel - 0.32f) / 0.18f;  // body text a touch bigger than iOS: it is read across a room
    return sc * k;
}
void Txt(const std::string& s, float x, float y, float sc, int f, ui::Color c, ui::Align al = ui::Align::Left) {
    if (s.empty()) return;
    ui::DrawCmd t; t.kind = ui::DrawCmd::Text; t.x = x; t.y = y; t.text = s; t.scale = Sz(sc); t.font = Face(f); t.color = A(c); t.align = al; g_b->Draw(t);
}
float TxtH(float sc) { return Sz(sc) * 0.072f; }  // a line's height in screen heights
// The phone's text style for measuring: ui::TextWidth wants aspect = screen width / height, and kX is height / width.
ui::Style PStyle() { ui::Style st = g_style; st.aspect = 1.0f / kXv(); return st; }
std::string Fit(const std::string& s, float w, float sc, int f) { return ui::FitText(s, w, Sz(sc), Face(f), PStyle()); }
float TxtW(const std::string& s, float sc, int f) { return ui::TextWidth(s, Sz(sc), Face(f), PStyle()); }
// Txt that never runs past maxW (screen widths): shrinks to at most 85% of its size, then cuts with "...".
void TxtFit(const std::string& s, float x, float y, float maxW, float sc, int f, ui::Color c, ui::Align al = ui::Align::Left) {
    if (s.empty() || maxW <= 0) return;
    const ui::Style st = PStyle();
    float fs = Sz(sc);
    std::string t = s;
    const float w = ui::TextWidth(t, fs, Face(f), st);
    if (w > maxW) {
        fs *= std::max(0.85f, maxW / w);
        if (ui::TextWidth(t, fs, Face(f), st) > maxW) t = ui::FitText(t, maxW, fs, Face(f), st);
    }
    ui::DrawCmd d; d.kind = ui::DrawCmd::Text; d.x = x; d.y = y; d.text = t; d.scale = fs; d.font = Face(f); d.color = A(c); d.align = al; g_b->Draw(d);
}

const ui::Color kWhite{255, 255, 255, 255}, kGreyT{142, 142, 147, 255}, kBlue{10, 132, 255, 255}, kGreen{48, 209, 88, 255},
                kRedC{255, 69, 58, 255}, kOrange{255, 159, 10, 255}, kRow{28, 28, 30, 255}, kSep{58, 58, 60, 255};
float Ease(float t) { t = std::clamp(t, 0.0f, 1.0f); const float u = 1 - t; return 1 - u * u * u; }
float EaseIO(float t) { t = std::clamp(t, 0.0f, 1.0f); return t < 0.5f ? 4 * t * t * t : 1 - std::pow(-2 * t + 2, 3.0f) / 2; }
float Spring(float t) { t = std::clamp(t, 0.0f, 1.0f); return 1 - std::exp(-6 * t) * std::cos(9 * t); }  // overshoots a touch

// ---- sounds (made in memory: 16-bit mono 22 kHz) ---------------------------------------------------------
using PlaySoundFn = BOOL(WINAPI*)(LPCWSTR, HMODULE, DWORD);
PlaySoundFn g_play = nullptr;
struct Note { float hz, start, len; };
struct Tone { const char* name; std::vector<Note> notes; int wave; float total; };  // wave 0 sine bell, 1 square-ish, 2 808
std::vector<Tone> g_ring, g_textTone;
std::vector<std::string> g_userWav;  // phone\sounds\*.wav: extra ringtones
std::vector<std::vector<char>> g_wavBuf(2);  // the clip playing (PlaySound reads it while it plays)
void InitTones() {
    auto n = [](std::initializer_list<Note> l) { return std::vector<Note>(l); };
    g_ring = {
        {"Trap Bell", n({{784, 0, .35f}, {988, .18f, .35f}, {1175, .36f, .5f}, {988, .9f, .3f}, {1175, 1.08f, .35f}, {1568, 1.26f, .7f}}), 0, 2.1f},
        {"Opening", n({{523, 0, .25f}, {659, .15f, .25f}, {784, .3f, .25f}, {1047, .45f, .6f}, {784, 1.0f, .25f}, {1047, 1.15f, .7f}}), 0, 2.0f},
        {"Radar", n({{1318, 0, .09f}, {1318, .14f, .09f}, {1318, .28f, .09f}, {1318, .6f, .09f}, {1318, .74f, .09f}, {1318, .88f, .09f}}), 1, 1.3f},
        {"Classic", n({{880, 0, .9f}, {1100, 0, .9f}, {880, 1.2f, .9f}, {1100, 1.2f, .9f}}), 1, 2.3f},
        {"808 Bounce", n({{55, 0, .45f}, {55, .5f, .25f}, {73, .75f, .45f}, {1760, .0f, .05f}, {1760, .25f, .05f}, {1760, .5f, .05f}, {1760, .75f, .05f}, {49, 1.25f, .6f}}), 2, 2.0f},
        {"Night Drive", n({{440, 0, .5f}, {554, .25f, .5f}, {659, .5f, .5f}, {831, .75f, .9f}, {659, 1.3f, .7f}}), 0, 2.2f},
    };
    g_textTone = {
        {"Tri-tone", n({{1568, 0, .12f}, {1319, .12f, .12f}, {2093, .24f, .3f}}), 0, .6f},
        {"Ding", n({{1760, 0, .5f}}), 0, .6f},
        {"Pop", n({{600, 0, .06f}, {900, .05f, .08f}}), 1, .2f},
        {"Note", n({{1047, 0, .2f}, {1568, .12f, .35f}}), 0, .55f},
        {"Cash", n({{2637, 0, .08f}, {3136, .07f, .3f}}), 0, .45f},
    };
}
std::vector<char> MakeWav(const Tone& t, float vol) {
    const int rate = 22050, n = static_cast<int>(t.total * rate);
    std::vector<float> mix(static_cast<std::size_t>(n), 0.0f);
    for (const Note& no : t.notes) {
        const int a = static_cast<int>(no.start * rate), len = static_cast<int>(no.len * rate);
        for (int i = 0; i < len && a + i < n; ++i) {
            const float tt = static_cast<float>(i) / rate;
            float hz = no.hz, env;
            float v;
            if (t.wave == 2 && no.hz < 200) {  // 808: falling sine
                hz = no.hz * (1.0f + 1.5f * std::exp(-tt * 30.0f));
                env = std::exp(-tt * 3.0f);
                v = std::sin(6.2831853f * hz * tt);
            } else if (t.wave == 1 || (t.wave == 2 && no.hz >= 1000)) {
                env = std::min(1.0f, tt * 200.0f) * (t.wave == 2 ? std::exp(-tt * 60.0f) : std::exp(-tt * 4.0f));
                v = std::sin(6.2831853f * hz * tt) > 0 ? 0.5f : -0.5f;
                if (t.wave == 2) v = (static_cast<float>(std::rand() % 2000) / 1000.0f - 1.0f) * 0.6f;  // hat: noise
            } else {  // bell: sine + a little octave, fast attack, long decay
                env = std::min(1.0f, tt * 300.0f) * std::exp(-tt * 5.0f);
                v = std::sin(6.2831853f * hz * tt) + 0.3f * std::sin(6.2831853f * hz * 2 * tt) * std::exp(-tt * 9.0f);
            }
            mix[static_cast<std::size_t>(a + i)] += v * env * 0.35f;
        }
    }
    std::vector<char> w(44 + static_cast<std::size_t>(n) * 2);
    auto put32 = [&](std::size_t at, std::uint32_t v) { std::memcpy(&w[at], &v, 4); };
    auto put16 = [&](std::size_t at, std::uint16_t v) { std::memcpy(&w[at], &v, 2); };
    std::memcpy(&w[0], "RIFF", 4); put32(4, static_cast<std::uint32_t>(36 + n * 2)); std::memcpy(&w[8], "WAVEfmt ", 8);
    put32(16, 16); put16(20, 1); put16(22, 1); put32(24, rate); put32(28, rate * 2); put16(32, 2); put16(34, 16);
    std::memcpy(&w[36], "data", 4); put32(40, static_cast<std::uint32_t>(n * 2));
    for (int i = 0; i < n; ++i) {
        const float s = std::clamp(mix[static_cast<std::size_t>(i)] * vol, -1.0f, 1.0f);
        put16(44 + static_cast<std::size_t>(i) * 2, static_cast<std::uint16_t>(static_cast<std::int16_t>(s * 32000)));
    }
    return w;
}

// ---- state ---------------------------------------------------------------------------------------------
enum App { Messages, Contacts, PlugBook, TrapPay, Maps, Settings, Store, Stash, SoundStream, Clout, GigBook, Scout, Chirp, AppCount };
struct AppDef { const char* name; bool builtIn; int price; int level; bool soon; };
const AppDef kApps[AppCount] = {
    {"Messages", true, 0, 0, false},  {"Contacts", true, 0, 0, false}, {"PlugBook", true, 0, 0, false},
    {"TrapPay", true, 0, 0, false},   {"Maps", true, 0, 0, false},     {"Settings", true, 0, 0, false},
    {"Trap Store", true, 0, 0, false}, {"Stash", false, 500, 1, false}, {"SoundStream", false, 0, 3, true},
    {"Clout", true, 0, 0, false},     {"GigBook", false, 0, 5, true},  // Clout: free, built in (the rap hub)
    {"Scout", true, 0, 0, false},
    {"Chirp", true, 0, 0, false},  // the city's feed (corner_chirp.inc)
};
struct Client { std::string name; int product = 0; int deals = 0; };
// Referrals (#24): names a regular sent your way this session. Some are undercover. Not saved: after a restart
// they're ordinary clients.
std::vector<std::string> g_referrals;
bool IsReferral(const std::string& n) { return std::find(g_referrals.begin(), g_referrals.end(), n) != g_referrals.end(); }
struct Order { std::string who; int product = 0; int units = 0; long long pay = 0; Vec3 at{}; std::string place; ULONGLONG until = 0; bool cop = false; bool shoes = false; int shoe = 0; bool setup = false;
               bool answered = false;   // answered: you took it (Accept / a counter that landed): no more haggling
               long long fee = 0; float miles = 0;
               Ref meet{}; ULONGLONG meetSince = 0; };  // the client walking out to you  // delivery fee (in pay) when the drop is over a mile out, and how far
struct Pending { std::string who; ULONGLONG at; int blast; };
struct PayTx { std::string what; long long amt; };
struct Banner { int kind; std::string from, body; };  // kind 0 text, 1 order, 2 TrapPay, 3 Chirp mention
struct Post { std::string text; int likes; };
// The closest person on foot near you who isn't you or your crew: the drop-off client steps out as them.
Ref NearestLocal(float maxD) {
    static std::vector<Ref> all(512);
    const int n = shvi::world_get_all(SHVI_ENTITY_PED, all.data(), static_cast<int>(all.size()));
    Ref best{}; float bd = maxD;
    for (int k = 0; k < n && k < static_cast<int>(all.size()); ++k) {
        const Ref& r = all[k];
        if (!Valid(r) || (r.lo == g_me.lo && r.hi == g_me.hi) || ::IsCrew(r)) continue;
        if (Has("IS_ENTITY_A_MISSION_ENTITY") && A::IS_ENTITY_A_MISSION_ENTITY(r)) continue;  // someone else's (buyers, meets, story)
        if (A::IS_PED_DEAD_OR_DYING(r, true) || A::IS_PED_IN_ANY_VEHICLE(r, false, false, false)) continue;
        const float d = Dist(A::GET_ENTITY_COORDS(r, false), g_pos);
        if (d < bd && d > 1.0f) { bd = d; best = r; }
    }
    return best;
}

struct Runner { int crew; Order o; ULONGLONG until; };  // a crew member out on a drop-off
struct Later { std::string who, body; ULONGLONG at; };  // a contact's answer, landing a few seconds after you text
struct Phone {
    bool open = false, want = false;
    float p = 0;            // slide up 0..1
    int screen = 0;         // 0 lock, 1 home, 2 app
    float unlock = 0;       // lock -> home
    bool unlocking = false;
    int sel = 0;            // home: icon index in the visible list (dock after the grid)
    int app = -1;
    float appP = 0;         // 0 icon .. 1 full screen
    bool appClosing = false;
    float iconRect[4] = {}; // where the app zooms from
    int page = 0, row = 0, arg = -1, tab = 0;  // app pages
    std::string thread;     // the open Messages thread, by name (indexes move when a text lands)
    std::vector<std::pair<int, int>> back;    // page, row to return to
    ULONGLONG callUntil = 0; std::string calling; int callAction = 0;
    ULONGLONG bannerAt = 0; std::string bannerFrom, bannerBody;
    ULONGLONG islandAt = 0;
    ULONGLONG installUntil = 0; int installing = -1;
    // settings (saved)
    int ring = 0, textTone = 0, volume = 7, wallpaper = 0, size = 100;  // size: percent, 60..160
    bool vibrate = true, dnd = false;
    bool installed[AppCount] = {};
    // money and clients (saved)
    long long pay = 0;      // TrapPay balance: dirty, but no one can rob it
    std::vector<PayTx> tx;
    bool frozen = false; int frozenMin = 0;
    std::vector<Client> clients;
    int blastHeat = 0;      // goes up with every mass text, cools over time
    std::vector<Order> orders;
    std::vector<Pending> pending;
    bool dirty = false;
    ULONGLONG saveAt = 0;
    // notifications (queued, ~3 s each)
    std::vector<Banner> banners;
    int nextKind = 0;       // the kind the next PhoneText banner gets (NewOrder sets 1)
    // motion
    ULONGLONG popAt = 0, slideAt = 0; int slideDir = 0;
    // haggling, burner, wanted (cached on the script fiber)
    int hag = 0;
    ULONGLONG burnArm = 0;
    int burnDay = -1;       // real-day number of the last burn (saved)
    int wanted = 0;
    bool scoutPins = true;  // Settings: pin scouted spots on the game map (saved)
    // TrapPay 7-day chart: real (local) days, slot = day % 7 (saved)
    int dayKey[7] = {-1, -1, -1, -1, -1, -1, -1};
    long long dayIn[7] = {}, dayOut[7] = {};
    // Clout (saved)
    long long followers = 0, likes = 0; int clout = 0; int blocksSeen = -1;
    std::vector<Post> posts;
    // crew runners (saved, with the seconds left)
    std::vector<Runner> runners;
    // texting Boobie for a re-up: what he's holding for you, picked up when you reach him (saved, with the seconds left)
    int reupProd = -1, reupUnits = 0; ULONGLONG reupUntil = 0;
    int qty = 1;               // Messages reply sheet: the re-up amount (index into kReupQty)
    std::vector<Later> later;  // answers on the way
} g;
std::atomic<unsigned> g_keys{0};
std::atomic<bool> g_toggle{false};
std::atomic<bool> g_openAtomic{false};
enum Key : unsigned { KUp = 1, KDown = 2, KLeft = 4, KRight = 8, KA = 16, KB = 32, KY = 64, KX = 128, KLB = 256, KRB = 512 };

const char* const kStreetNames[] = {"Dre", "Peanut", "Lil Ray", "Tasha", "Boogie", "Meech", "Kiki", "Smoke", "Jay Bird", "Nook",
                                    "Ty", "Pooh", "Bri", "Man Man", "Scooter", "Nae", "Low Key", "Tank", "Jojo", "Red",
                                    "Quan", "Bebe", "Fats", "Lo", "Ced", "Mookie", "Tiny", "Ray Ray", "Shawty Lo", "Chino"};
const char* const kBlasts[] = {"Got that gas in. Hit my line.", "Lean back in stock. Purple only.", "We got shoes. Fresh pairs, hit me.",
                               "Weekend special: 2 for the price of 1.5.", "I deliver now. Text me where."};
const char* const kReplies[] = {"On my way", "Pull up", "Bet", "Not today", "Send the addy"};
const ui::Color kWalls[][2] = {{{40, 20, 90, 255}, {200, 60, 120, 255}}, {{8, 30, 60, 255}, {20, 140, 170, 255}},
                               {{20, 20, 24, 255}, {60, 60, 70, 255}},    {{90, 20, 10, 255}, {240, 140, 40, 255}},
                               {{10, 50, 20, 255}, {120, 200, 90, 255}},  {{30, 0, 40, 255}, {0, 120, 255, 255}}};
const char* const kWallNames[] = {"Sunset", "Bay", "Graphite", "Ember", "Money Green", "Neon"};

void Logf(const std::string& s) { Log(("phone: " + s).c_str()); }
std::string Path() { return PluginDir() + "corner_phone.ini"; }
std::string Clean(const std::string& v) { std::string o = corner::SafeName(v); for (char& ch : o) if (ch == '|') ch = '/'; return o; }
// Real (local) day number: days since 1601. The 7-day chart and the burner count these.
int DayNum() {
    SYSTEMTIME st; GetLocalTime(&st);
    FILETIME ft{}; SystemTimeToFileTime(&st, &ft);
    const ULONGLONG t = (static_cast<ULONGLONG>(ft.dwHighDateTime) << 32) | ft.dwLowDateTime;
    return static_cast<int>(t / 864000000000ULL);
}
void Save() {
    const std::string p = Path(), tmp = p + ".tmp";
    FILE* f = std::fopen(tmp.c_str(), "w");
    if (!f) { Logf("save failed"); return; }
    std::fprintf(f, "; the trap phone\nring=%d\ntext_tone=%d\nvolume=%d\nwallpaper=%d\nsize_pct=%d\nvibrate=%d\ndnd=%d\n", g.ring, g.textTone,
                 g.volume, g.wallpaper, g.size, g.vibrate ? 1 : 0, g.dnd ? 1 : 0);
    for (int a = 0; a < AppCount; ++a) if (g.installed[a] && !kApps[a].builtIn) std::fprintf(f, "app=%d\n", a);
    std::fprintf(f, "pay=%lld\nfrozen=%d,%d\nblast_heat=%d\n", g.pay, g.frozen ? 1 : 0, g.frozenMin, g.blastHeat);
    for (const auto& t : g.tx) std::fprintf(f, "tx=%lld|%s\n", t.amt, corner::SafeName(t.what).c_str());
    for (const auto& c : g.clients) std::fprintf(f, "client=%s|%d|%d\n", corner::SafeName(c.name).c_str(), c.product, c.deals);
    std::fprintf(f, "burn_day=%d\nscout_pins=%d\nfollowers=%lld\nlikes=%lld\nclout=%d\n", g.burnDay, g.scoutPins ? 1 : 0, g.followers, g.likes, g.clout);
    for (int i = 0; i < 7; ++i) if (g.dayKey[i] >= 0) std::fprintf(f, "day=%d,%lld,%lld\n", g.dayKey[i], g.dayIn[i], g.dayOut[i]);
    for (const auto& po : g.posts) std::fprintf(f, "post=%d|%s\n", po.likes, corner::SafeName(po.text).c_str());
    const ULONGLONG now = GetTickCount64();
    for (const auto& r : g.runners)
        std::fprintf(f, "runner=%d|%d|%d|%d|%d|%lld|%d|%d|%d|%.1f|%.1f|%s|%s\n", r.crew, r.o.product, r.o.units, r.o.shoes ? 1 : 0, r.o.shoe, r.o.pay,
                     r.o.cop ? 1 : 0, r.o.setup ? 1 : 0, static_cast<int>((r.until > now ? r.until - now : 0) / 1000), r.o.at.x, r.o.at.y,
                     Clean(r.o.who).c_str(), Clean(r.o.place).c_str());
    if (g.reupProd >= 0 && g.reupUntil > now)
        std::fprintf(f, "reup=%d|%d|%d\n", g.reupProd, g.reupUnits, static_cast<int>((g.reupUntil - now) / 1000));
    std::fclose(f);
    MoveFileExA(tmp.c_str(), p.c_str(), MOVEFILE_REPLACE_EXISTING);
}
void Load() {
    FILE* f = std::fopen(Path().c_str(), "r");
    if (!f) { Logf("no corner_phone.ini yet: fresh phone"); return; }
    char line[512];
    while (std::fgets(line, sizeof(line), f)) {
        std::string t = line;
        while (!t.empty() && (t.back() == '\n' || t.back() == '\r')) t.pop_back();
        const auto eq = t.find('=');
        if (eq == std::string::npos || t[0] == ';') continue;
        const std::string k = t.substr(0, eq), v = t.substr(eq + 1);
        const int n = std::atoi(v.c_str());
        if (k == "ring") g.ring = n; else if (k == "text_tone") g.textTone = n; else if (k == "volume") g.volume = n;
        else if (k == "wallpaper") g.wallpaper = n; else if (k == "size_pct") g.size = n; else if (k == "vibrate") g.vibrate = n != 0;
        else if (k == "dnd") g.dnd = n != 0; else if (k == "app" && n >= 0 && n < AppCount) g.installed[n] = true;
        else if (k == "pay") g.pay = std::max(0LL, std::atoll(v.c_str()));
        else if (k == "frozen") { g.frozen = n != 0; const auto c = v.find(','); if (c != std::string::npos) g.frozenMin = std::atoi(v.c_str() + c + 1); }
        else if (k == "blast_heat") g.blastHeat = n;
        else if (k == "tx") { const auto b = v.find('|'); if (b != std::string::npos) g.tx.push_back({v.substr(b + 1), std::atoll(v.c_str())}); }
        else if (k == "client") {
            Client c; const auto b1 = v.find('|'), b2 = v.find('|', b1 == std::string::npos ? 0 : b1 + 1);
            c.name = v.substr(0, b1);
            if (b1 != std::string::npos) c.product = std::clamp(std::atoi(v.c_str() + b1 + 1), 0, corner::ProductCount - 1);
            if (b2 != std::string::npos) c.deals = std::atoi(v.c_str() + b2 + 1);
            if (!c.name.empty()) g.clients.push_back(c);
        }
        else if (k == "burn_day") g.burnDay = n;
        else if (k == "scout_pins") g.scoutPins = n != 0;
        else if (k == "followers") g.followers = std::clamp(std::atoll(v.c_str()), 0LL, 100000000LL);
        else if (k == "likes") g.likes = std::clamp(std::atoll(v.c_str()), 0LL, 1000000000LL);
        else if (k == "clout") g.clout = std::clamp(n, 0, 1000000);
        else if (k == "day") {
            int d = -1; long long in = 0, out = 0;
            if (std::sscanf(v.c_str(), "%d,%lld,%lld", &d, &in, &out) == 3 && d >= 0) {
                const int slot = d % 7;
                g.dayKey[slot] = d; g.dayIn[slot] = std::max(0LL, in); g.dayOut[slot] = std::max(0LL, out);
            }
        }
        else if (k == "post") {
            const auto b = v.find('|');
            if (b != std::string::npos && g.posts.size() < 12) g.posts.push_back({v.substr(b + 1), std::clamp(n, 0, 10000000)});
        }
        else if (k == "runner") {
            std::vector<std::string> c; std::size_t a = 0;
            for (;;) { const auto e = v.find('|', a); c.push_back(v.substr(a, e == std::string::npos ? std::string::npos : e - a)); if (e == std::string::npos) break; a = e + 1; }
            if (c.size() >= 13 && g.runners.size() < static_cast<std::size_t>(corner::kMaxCrew)) {
                Runner r{};
                r.crew = std::clamp(std::atoi(c[0].c_str()), 0, corner::kMaxCrew - 1);
                r.o.product = std::clamp(std::atoi(c[1].c_str()), 0, corner::ProductCount - 1);
                r.o.units = std::clamp(std::atoi(c[2].c_str()), 1, 100);
                r.o.shoes = std::atoi(c[3].c_str()) != 0;
                r.o.shoe = std::clamp(std::atoi(c[4].c_str()), 0, kSneakerCount - 1);
                r.o.pay = std::clamp(std::atoll(c[5].c_str()), 0LL, 10000000LL);
                r.o.cop = std::atoi(c[6].c_str()) != 0; r.o.setup = std::atoi(c[7].c_str()) != 0;
                r.until = GetTickCount64() + static_cast<ULONGLONG>(std::clamp(std::atoi(c[8].c_str()), 5, 300)) * 1000;
                r.o.at = V(std::strtof(c[9].c_str(), nullptr), std::strtof(c[10].c_str(), nullptr), 0);
                r.o.who = c[11]; r.o.place = c[12];
                g.runners.push_back(r);
            }
        }
        else if (k == "reup") {
            int p = -1, u = 0, secs = 0;
            if (std::sscanf(v.c_str(), "%d|%d|%d", &p, &u, &secs) == 3 && p >= 0 && p < corner::ProductCount && u > 0) {
                g.reupProd = p; g.reupUnits = std::clamp(u, 1, 1000);
                g.reupUntil = GetTickCount64() + static_cast<ULONGLONG>(std::clamp(secs, 30, 1800)) * 1000;
            }
        }
    }
    std::fclose(f);
    if (g.burnDay < 0 || g.burnDay > DayNum()) g.burnDay = DayNum();  // the phone's "new" from today
    const int nRing = static_cast<int>(g_ring.size() + g_userWav.size());
    g.ring = std::clamp(g.ring, 0, std::max(0, nRing - 1));
    g.textTone = std::clamp(g.textTone, 0, static_cast<int>(g_textTone.size()) - 1);
    g.volume = std::clamp(g.volume, 0, 10); g.wallpaper = std::clamp(g.wallpaper, 0, 5); g.size = std::clamp(g.size, 60, 160);
    Logf(Fmt("loaded: %d clients, TrapPay %s, ringtone %d, volume %d", static_cast<int>(g.clients.size()), Money(g.pay).c_str(), g.ring, g.volume));
}
void Dirty() { g.dirty = true; }

// ---- sound and rumble ------------------------------------------------------------------------------------
using XSetFn = DWORD(WINAPI*)(DWORD, void*);
XSetFn g_xset = nullptr;
ULONGLONG g_rumbleOff = 0;
void Rumble(int ms) {
    if (!g.vibrate || !g_xset) return;
    WORD v[2] = {30000, 22000};
    for (DWORD i = 0; i < 4; ++i) if (g_xset(i, v) == 0) { g_rumbleOff = GetTickCount64() + static_cast<ULONGLONG>(ms); break; }
}
void RumbleStep() {
    if (g_rumbleOff && GetTickCount64() >= g_rumbleOff) {
        g_rumbleOff = 0;
        WORD v[2] = {0, 0};
        for (DWORD i = 0; i < 4; ++i) if (g_xset) g_xset(i, v);
    }
}
void PlayTone(const Tone& t, int slot) {
    if (!g_play || g.volume <= 0) return;
    g_play(nullptr, nullptr, 0);  // stop the last one before its buffer is replaced
    g_wavBuf[static_cast<std::size_t>(slot)] = MakeWav(t, static_cast<float>(g.volume) / 10.0f);
    const BOOL ok = g_play(reinterpret_cast<LPCWSTR>(g_wavBuf[static_cast<std::size_t>(slot)].data()), nullptr, 0x0004 /*SND_MEMORY*/ | 0x0001 /*SND_ASYNC*/ | 0x0002 /*SND_NODEFAULT*/);
    Logf(Fmt("sound \"%s\" %s", t.name, ok ? "playing" : "FAILED"));
}
void PlayRing(int i) {
    if (i < static_cast<int>(g_ring.size())) { PlayTone(g_ring[static_cast<std::size_t>(i)], 0); return; }
    const std::size_t u = static_cast<std::size_t>(i) - g_ring.size();
    if (u < g_userWav.size() && g_play) {
        const std::wstring w(g_userWav[u].begin(), g_userWav[u].end());
        const BOOL ok = g_play(w.c_str(), nullptr, 0x00020000 /*SND_FILENAME*/ | 0x0001 | 0x0002);
        Logf(Fmt("sound file %s %s", g_userWav[u].c_str(), ok ? "playing" : "FAILED"));
    }
}
std::string RingName(int i) {
    if (i < static_cast<int>(g_ring.size())) return g_ring[static_cast<std::size_t>(i)].name;
    const std::size_t u = static_cast<std::size_t>(i) - g_ring.size();
    if (u >= g_userWav.size()) return "?";
    std::string n = g_userWav[u];
    const auto s = n.find_last_of("\\/"); if (s != std::string::npos) n = n.substr(s + 1);
    if (n.size() > 4) n.resize(n.size() - 4);
    return n;
}
void InitAudio() {
    InitTones();
    if (HMODULE w = LoadLibraryW(L"winmm.dll")) g_play = reinterpret_cast<PlaySoundFn>(GetProcAddress(w, "PlaySoundW"));
    wchar_t sys[MAX_PATH] = {};
    GetSystemDirectoryW(sys, MAX_PATH);
    if (HMODULE x = LoadLibraryW((std::wstring(sys) + L"/xinput1_4.dll").c_str())) g_xset = reinterpret_cast<XSetFn>(GetProcAddress(x, "XInputSetState"));
    WIN32_FIND_DATAA fd;
    const std::string dir = PluginDir() + "phone\\sounds\\";
    HANDLE h = FindFirstFileA((dir + "*.wav").c_str(), &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do g_userWav.push_back(dir + fd.cFileName); while (FindNextFileA(h, &fd) && g_userWav.size() < 30);
        FindClose(h);
    }
    Logf(Fmt("audio %s, rumble %s, %d ringtones of your own (phone\\sounds\\*.wav)", g_play ? "on" : "OFF (no winmm)",
             g_xset ? "on (Xbox pads)" : "off", static_cast<int>(g_userWav.size())));
}

// ---- notifications: a queue of glass banners, ~3 s each, drawn on the phone or (closed) top-right ----------
constexpr ULONGLONG kBannerMs = 5000;
void Notify(int kind, const std::string& from, const std::string& body) {
    if (g.banners.size() >= 6) g.banners.erase(g.banners.begin() + 1);  // keep the one showing, drop the oldest waiting
    g.banners.push_back({std::clamp(kind, 0, 3), from, body});
    if (g.banners.size() == 1) g.bannerAt = GetTickCount64();
    Logf(Fmt("banner (%s) %s: %s", kind == 1 ? "order" : kind == 2 ? "TrapPay" : kind == 3 ? "Chirp" : "text", from.c_str(), body.c_str()));
}
void BannerStep(ULONGLONG now) {
    if (g.banners.empty()) return;
    if (!g.bannerAt) g.bannerAt = now;
    if (now - g.bannerAt >= kBannerMs) { g.banners.erase(g.banners.begin()); g.bannerAt = g.banners.empty() ? 0 : now; }
}
// ---- Clout: posts from what you do; followers tick up ------------------------------------------------------
void CloutPost(const std::string& text, int boost) {
    g.posts.insert(g.posts.begin(), {text, 0});
    if (g.posts.size() > 12) g.posts.resize(12);
    g.followers = std::min(100000000LL, g.followers + std::max(0, boost));
    Logf(Fmt("clout post \"%s\" (+%d followers, %lld now)", text.c_str(), boost, g.followers));
    g.dirty = true;
}
int CloutPayPct() { return static_cast<int>(std::min<long long>(15, g.followers / 1000)); }  // +1% per 1,000 followers, cap 15

// ---- money ----------------------------------------------------------------------------------------------
// The 7-day chart: real local days (DayNum), one slot per weekday, reset when a new day lands in it.
void DayAdd(long long amt) {
    const int d = DayNum(), slot = d % 7;
    if (g.dayKey[slot] != d) { g.dayKey[slot] = d; g.dayIn[slot] = 0; g.dayOut[slot] = 0; }
    if (amt >= 0) g.dayIn[slot] += amt; else g.dayOut[slot] += -amt;
}
void PayAdd(const std::string& what, long long amt) {
    if (amt < 0) amt = -std::min(-amt, g.pay);  // can't take more than is there (keeps the chart honest)
    g.pay = std::max(0LL, g.pay + amt);
    DayAdd(amt);
    if (amt > 0) {
        Notify(2, "TrapPay", Fmt("+%s  %s", Money(amt).c_str(), what.c_str()));
        if (!g.dnd && g_textTone.size() > 4) PlayTone(g_textTone[4], 1);
    }
    g.tx.insert(g.tx.begin(), {what, amt});
    if (g.tx.size() > 12) g.tx.resize(12);
    Logf(Fmt("TrapPay %+lld (%s), balance %s", amt, what.c_str(), Money(g.pay).c_str()));
    Dirty();
}
void CashOut() {
    if (g.frozen) { Help("TrapPay: account under review. Try later.", 3000); return; }
    if (g.pay < 100) { Help("TrapPay: nothing to cash out.", 2500); return; }
    const long long fee = g.pay * 3 / 100, net = g.pay - fee;
    PayAdd("Cash out", -g.pay);
    g_set.earnings += net;
    PlayTone(g_textTone[4], 1);
    Help(Fmt("TrapPay: cashed out %s (fee %s). It's in your drug money.", Money(net).c_str(), Money(fee).c_str()), 4000);
    Changed();
}
void SendYaz() {
    if (g.frozen) { Help("TrapPay: account under review. Try later.", 3000); return; }
    if (!g_life.yazSet) { Help("Yaz isn't set up yet (F9 > Money > Yaz > Meet Yaz Here).", 3000); return; }
    if (g.pay < 100) { Help("TrapPay: nothing to send.", 2500); return; }
    const long long amt = g.pay;
    PayAdd("To Yaz", -amt);
    g_life.yazWash += amt;
    PlayTone(g_textTone[4], 1);
    YazText(Fmt("Got the %s on TrapPay. Washing it now.", Money(amt).c_str()).c_str());
    Changed();
}

// ---- clients and orders -----------------------------------------------------------------------------------
Client* FindClient(const std::string& n) { for (auto& c : g.clients) if (c.name == n) return &c; return nullptr; }
const char* ProductName(int p) { return p >= 0 && p < corner::ProductCount ? g_set.rules[p].name : "?"; }
long long UnitPrice(int p) { const auto& r = g_set.rules[p]; return (r.priceMin + r.priceMax) / 2; }
// Days since the last burner swap; past a week the cops have had time to get on the number.
int DaysSinceBurn() { if (g.burnDay < 0) g.burnDay = DayNum(); return std::max(0, DayNum() - g.burnDay); }
int BurnCopPct() { return std::clamp(DaysSinceBurn() - 7, 0, 10); }
// Delivery fee: a drop over a mile (1609 m) out pays $25, +$10 per extra half mile, capped at $150 (~7 mi).
constexpr float kMileM = 1609.34f;
long long DeliveryFee(float meters) {
    if (meters <= 1609.0f) return 0;
    const int halves = static_cast<int>((meters - 1609.0f) / (kMileM / 2));
    return std::min<long long>(150, 25 + 10LL * halves);
}
// Puts the fee on (or raises it, when you're further away now than when they texted). True if it went up.
bool ApplyDeliveryFee(Order& o) {
    const float d = Dist(V(g_pos.x, g_pos.y, 0), V(o.at.x, o.at.y, 0));
    const long long fee = DeliveryFee(d);
    if (fee <= o.fee) return false;
    o.pay += fee - o.fee; o.fee = fee; o.miles = d / kMileM;
    return true;
}
std::string FeeTag(const Order& o) { return o.fee > 0 ? Fmt(" +%s delivery (%.1f mi)", Money(o.fee).c_str(), o.miles) : std::string(); }
void NewOrder(const std::string& who, int product, bool fromBlast, bool shoes) {
    Order o; o.who = who; o.product = product; o.shoes = shoes;
    if (shoes) {
        int best = -1;
        for (int s = 0; s < kSneakerCount; ++s) if (g_life.shoes[s] > 0 && (best < 0 || g_life.shoePrice[s] > g_life.shoePrice[best])) best = s;
        if (best < 0) best = g_rng.Range(0, kSneakerCount - 1);
        o.shoe = best; o.units = 1;
        o.pay = std::max<long long>(kSneakers[best].base, g_life.shoePrice[best]) * 115 / 100;
    } else {
        o.units = product == corner::Weed ? g_rng.Range(2, 8) : g_rng.Range(1, 4);
        if (g_set.stash[product] > 0) o.units = std::min(o.units, g_set.stash[product]);  // never more than you carry
        o.pay = UnitPrice(product) * o.units * 135 / 100;  // drop-offs pay more
    }
    // somewhere real: a turf center (streets), or near you
    if (!g_set.turf.empty()) {
        const auto& t = g_set.turf[static_cast<std::size_t>(g_rng.Range(0, static_cast<int>(g_set.turf.size()) - 1))];
        o.at = V(t.x + static_cast<float>(g_rng.Range(-30, 30)), t.y + static_cast<float>(g_rng.Range(-30, 30)), g_pos.z);
        o.place = t.name;
    } else {
        const float a = static_cast<float>(g_rng.Range(0, 359)) * 0.01745f, d = static_cast<float>(g_rng.Range(250, 700));
        o.at = V(g_pos.x + std::sin(a) * d, g_pos.y + std::cos(a) * d, g_pos.z);
        o.place = "the pin";
    }
    o.pay = o.pay * (100 + CloutPayPct()) / 100;  // clout: people pay more to buy from somebody known
    ApplyDeliveryFee(o);                           // over a mile out: they pay for the drive
    o.until = GetTickCount64() + 8 * 60000ULL;
    o.cop = g_rng.Chance(3 + g.blastHeat / 4 + (fromBlast ? 2 : 0) + BurnCopPct() + (IsReferral(who) ? 15 : 0));  // referrals: could be a narc
    o.setup = !o.cop && g_rng.Chance(fromBlast ? 4 : 7);  // once in a while it's a lick
    g.orders.push_back(o);
    Logf(Fmt("order from %s: %s x%d for %s at %s (%.0f,%.0f)%s%s", who.c_str(), shoes ? kSneakers[o.shoe].name : ProductName(product), o.units,
             Money(o.pay).c_str(), o.place.c_str(), o.at.x, o.at.y, FeeTag(o).c_str(), o.cop ? " [undercover]" : o.setup ? " [setup]" : ""));
    g.nextKind = 1;  // the text below shows as an order banner
    PhoneText(who, shoes ? Fmt("Need the %s. Drop it at %s, %s cash.%s", kSneakers[o.shoe].name, o.place.c_str(), Money(o.pay).c_str(), FeeTag(o).c_str())
                         : Fmt("Need %d %s. Bring it to %s. %s.%s", o.units, ProductName(product), o.place.c_str(), Money(o.pay).c_str(), FeeTag(o).c_str()), 8000);
    g.nextKind = 0;
}
void Blast(int which) {
    if (g.clients.empty()) { Help("PlugBook: no clients yet. Sell on the corner first, buyers save to your phone.", 3500); return; }
    const ULONGLONG now = GetTickCount64();
    int queued = 0;
    g_inbox.push_back({"now", "You>Blast", kBlasts[which]});  // one line: one per client would push every real text out
    for (const auto& c : g.clients) {
        int chance = 22 + std::min(30, c.deals * 4) - g.blastHeat / 5;
        if (which == 3) chance += 10;
        if (g_rng.Chance(std::max(5, chance)) && queued < 4) { g.pending.push_back({c.name, now + static_cast<ULONGLONG>(g_rng.Range(20, 90)) * 1000, which}); ++queued; }
    }
    while (g_inbox.size() > kInboxMax) g_inbox.erase(g_inbox.begin());
    g.blastHeat = std::min(100, g.blastHeat + 12);
    PlayTone(g_textTone[2], 1);
    Help(Fmt("Blast sent to %d clients. Watch your texts.", static_cast<int>(g.clients.size())), 3000);
    Logf(Fmt("blast \"%s\" to %d clients, %d will answer, heat %d", kBlasts[which], static_cast<int>(g.clients.size()), queued, g.blastHeat));
    Dirty();
}
// ---- crew runners: one crew member takes an order for you ------------------------------------------------------
bool CrewBusy(int i) { for (const auto& r : g.runners) if (r.crew == i) return true; return false; }
void RunnersStep(ULONGLONG now) {
    for (std::size_t i = 0; i < g.runners.size();) {
        if (now < g.runners[i].until) { ++i; continue; }
        const Runner r = g.runners[i];
        g.runners.erase(g.runners.begin() + static_cast<std::ptrdiff_t>(i));
        const char* name = corner::CrewName(g_set, r.crew);
        if (r.o.cop || r.o.setup || g_rng.Chance(10)) {  // popped (or robbed): the product's gone
            const int t = corner::TurfAt(g_set, r.o.at.x, r.o.at.y);
            if (!r.o.setup) {
                if (t >= 0 && t < static_cast<int>(g_life.areaHeat.size())) g_life.areaHeat[static_cast<std::size_t>(t)] = std::min(100, g_life.areaHeat[static_cast<std::size_t>(t)] + 6);
                g_life.heat = std::min(100.0f, g_life.heat + 3.0f);
            }
            PhoneText("Crew", r.o.setup ? Fmt("%s: It was a setup. They took the pack. I'm good.", name)
                                        : Fmt("%s: Got popped at %s. Product's gone. Ain't say nothing.", name, r.o.place.c_str()), 7000);
            if (Client* c = FindClient(r.o.who); c && r.o.setup) c->deals = -99;
            Logf(Fmt("runner %s %s on %s's order", name, r.o.setup ? "robbed" : "popped", r.o.who.c_str()));
        } else {
            const long long cut = r.o.pay * 80 / 100;  // the runner keeps 20%; yours lands on TrapPay
            PhoneText("Crew", Fmt("%s: Dropped it to %s. Sent you %s on TrapPay.", name, r.o.who.c_str(), Money(cut).c_str()), 6000);
            PayAdd("Runner: " + r.o.who, cut);
            if (Client* c = FindClient(r.o.who)) ++c->deals;
            g_set.rep += 1;
            Logf(Fmt("runner %s delivered to %s: %s to TrapPay", name, r.o.who.c_str(), Money(cut).c_str()));
            Changed();
        }
        g.dirty = true;
    }
}
void OrdersStep() {
    const ULONGLONG now = GetTickCount64();
    RunnersStep(now);
    for (std::size_t i = 0; i < g.later.size();) {  // contacts answering your texts
        if (now < g.later[i].at) { ++i; continue; }
        const Later l = g.later[i];
        g.later.erase(g.later.begin() + static_cast<std::ptrdiff_t>(i));
        PhoneText(l.who, l.body, 6000);
    }
    if (g.reupProd >= 0) {  // a re-up you set up by text: Boobie hands it over when you reach him
        if (now >= g.reupUntil) {
            PhoneText("Boobie", "Too slow. I moved that to somebody else.", 6000);
            Logf(Fmt("boobie: re-up hold (%d %s) ran out", g.reupUnits, ProductName(g.reupProd)));
            g.reupProd = -1; Dirty();
        } else if (WithPlug()) {
            const int p = g.reupProd, u = g.reupUnits;
            g.reupProd = -1;
            Logf(Fmt("boobie: picking up the texted re-up, %d %s", u, ProductName(p)));
            BuyProduct(static_cast<corner::Product>(p), u);  // same checks, price, stock and rep as buying in person
            Dirty();
        }
    }
    for (std::size_t i = 0; i < g.pending.size();) {
        if (now < g.pending[i].at) { ++i; continue; }
        const Pending p = g.pending[i];
        g.pending.erase(g.pending.begin() + static_cast<std::ptrdiff_t>(i));
        const Client* c = FindClient(p.who);
        int prod = c ? c->product : 0;
        if (p.blast == 0) prod = corner::Weed;
        else if (p.blast == 1) prod = corner::Lean;
        if (corner::Level(g_set) < g_set.rules[prod].unlockLevel) prod = corner::Weed;
        NewOrder(p.who, prod, true, p.blast == 2);
    }
    for (std::size_t i = 0; i < g.orders.size();) {
        Order& o = g.orders[i];
        if (now >= o.until) {
            PhoneText(o.who, "Forget it. Found somebody else.", 5000);
            Logf(Fmt("order from %s ran out of time", o.who.c_str()));
            g.orders.erase(g.orders.begin() + static_cast<std::ptrdiff_t>(i));
            continue;
        }
        if (Dist(V(g_pos.x, g_pos.y, 0), V(o.at.x, o.at.y, 0)) < 10.0f && Valid(g_me) && !A::IS_PED_IN_ANY_VEHICLE(g_me, false, false, false)) {
            const bool have = o.shoes ? g_life.shoes[o.shoe] > 0 : g_set.stash[o.product] >= o.units;
            if (o.setup) {  // nobody's buying: they came to rob you
                constexpr std::uint64_t kRobber = 0x724ABB11BF7F968Full;  // g_m_m_cashcity_00
                QueueSpawn(kRobber, AroundMe(18.0f), 0, 2, -1);
                QueueSpawn(kRobber, AroundMe(20.0f), 0, 2, -1);
                Help(Fmt("~r~It's a setup.~s~ %s sent people to rob you. Handle it or run.", o.who.c_str()), 6000);
                Logf(Fmt("drop-off for %s was a setup: 2 robbers spawned", o.who.c_str()));
                if (Client* c = FindClient(o.who)) c->deals = -99;  // never again
                StopGps();
                g.orders.erase(g.orders.begin() + static_cast<std::ptrdiff_t>(i));
                Dirty();
                continue;
            }
            if (!have) {
                static ULONGLONG nag = 0;
                if (now >= nag) { nag = now + 5000; Help(Fmt("You don't have it on you: %s.", o.shoes ? kSneakers[o.shoe].name : Fmt("%d %s", o.units, ProductName(o.product)).c_str()), 3000); }
                ++i; continue;
            }
            // The client comes out: the nearest local walks up, you face each other, then the hand-off.
            if (!o.meetSince) {
                o.meetSince = now;
                o.meet = NearestLocal(35.0f);
                if (Valid(o.meet)) {
                    A::CLEAR_PED_TASKS(o.meet, true, false);
                    A::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(o.meet, true);
                    A::TASK_GO_TO_ENTITY(o.meet, g_me, -1, 1.2f, 1.0f);
                    Help(Fmt("%s is coming out.", o.who.c_str()), 2500);
                    Logf(Fmt("drop-off: %s walking out", o.who.c_str()));
                }
                ++i; continue;
            }
            if (Valid(o.meet) && A::DOES_ENTITY_EXIST(o.meet)) {
                const float d = Dist(A::GET_ENTITY_COORDS(o.meet, false), g_pos);
                if (d > 1.8f && now - o.meetSince < 15000) { ++i; continue; }  // still walking up
                FaceEachOther(o.meet, g_me);
                A::TASK_STAND_STILL(o.meet, 2500);
                A::TASK_TURN_PED_TO_FACE_ENTITY(g_me, o.meet, 1500, 0.0f, 0.0f, 0.0f);
                A::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(o.meet, false);
            }
            if (o.shoes) --g_life.shoes[o.shoe]; else g_set.stash[o.product] -= o.units;
            const bool digital = g_rng.Chance(40);
            if (digital) PayAdd("Drop-off: " + o.who, o.pay); else g_set.earnings += o.pay;
            g_set.rep += o.shoes ? 1 : o.units;
            g_life.heat = std::max(0.0f, g_life.heat - 2.0f);  // quieter than a corner
            if (Client* c = FindClient(o.who)) ++c->deals;
            Help(Fmt("~g~Dropped off~s~ to %s: %s%s.", o.who.c_str(), Money(o.pay).c_str(), digital ? " on TrapPay" : " cash"), 5000);
            Logf(Fmt("drop-off done: %s paid %s %s", o.who.c_str(), Money(o.pay).c_str(), digital ? "TrapPay" : "cash"));
            if (g_rng.Chance(40)) CloutPost(Fmt("Pulled up on %s. Handled. %s", o.place.c_str(), o.shoes ? "Fresh pairs only." : "Delivery service."), g_rng.Range(15, 60));
            if (o.cop) {
                A::VI_RAISE_PLAYER_WANTED_LEVEL(g_me, 2);
                Help("~r~That was a cop.~s~ Too many blasts, somebody talked.", 5000);
                Logf("drop-off was undercover: wanted level raised");
            }
            StopGps();
            g.orders.erase(g.orders.begin() + static_cast<std::ptrdiff_t>(i));
            Changed(); Dirty();
            continue;
        }
        ++i;
    }
}
// Texts come in on their own while you play, corner or not: clients asking to buy, people their friends sent.
void WalkIns() {
    static int wait = g_rng.Range(3, 6);
    if (--wait > 0) return;
    wait = g_rng.Range(3, 7);
    if (g.orders.size() >= 3 || g.dnd) return;
    // Tester (Build 9): orders came in before the intro was done, from strangers, for product you didn't have.
    // Now: nothing until Boobie's intro and the Getting Started guide are finished, only people who bought from
    // you at least twice text you, and only for something you're carrying.
    if (g_set.introStage < 3 || (g_life.guideOn && !g_life.guideDone)) return;
    std::vector<const Client*> ok;
    for (const auto& c : g.clients) if (c.deals >= 2 && g_set.stash[c.product] > 0) ok.push_back(&c);
    if (ok.empty()) return;
    const Client* c = ok[static_cast<std::size_t>(g_rng.Range(0, static_cast<int>(ok.size()) - 1))];
    const std::string who = c->name;
    const int prod = c->product;
    if (corner::Level(g_set) < g_set.rules[prod].unlockLevel) return;
    int pairs = 0; for (int i = 0; i < kSneakerCount; ++i) pairs += g_life.shoes[i];
    Logf("walk-in text from " + who);
    NewOrder(who, prod, false, pairs > 0 && g_rng.Chance(20));
    Dirty();
}
// Chirp (corner_chirp.inc, included further down)
int ChirpRows(); void ChirpSelect(int row); void ChirpMinute(); void ChirpOnSale(int units); void ChirpOpened(); int ChirpUnread();
void Minute() {
    WalkIns();
    ChirpMinute();
    {   // Clout: a new block is a post; followers and likes tick up on their own
        int blocks = 0;
        for (const auto& t : g_set.turf) blocks += corner::TurfHeld(t) ? 1 : 0;
        if (g.blocksSeen >= 0 && blocks > g.blocksSeen) CloutPost(Fmt("Another block is ours. %d and counting.", blocks), g_rng.Range(100, 250));
        g.blocksSeen = blocks;
        const int base = static_cast<int>(std::min<long long>(2000, g.followers / 400));
        g.followers = std::min(100000000LL, g.followers + g_rng.Range(0, 2 + static_cast<int>(g.posts.size())) + base);
        for (std::size_t i = 0; i < g.posts.size() && i < 3; ++i) {
            const int add = g_rng.Range(0, 2 + static_cast<int>(std::min<long long>(5000, g.followers / 150)) / static_cast<int>(i + 1));
            g.posts[i].likes = std::min(10000000, g.posts[i].likes + add);
            g.likes = std::min(1000000000LL, g.likes + add);
        }
        g.clout = static_cast<int>(std::min<long long>(1000000, g.followers / 100 + g.likes / 50));
        Dirty();
    }
    g.blastHeat = std::max(0, g.blastHeat - 1);
    if (g.frozen && --g.frozenMin <= 0) { g.frozen = false; PhoneText("TrapPay", "Your account review is done. You're good.", 5000); Logf("TrapPay unfrozen"); Dirty(); }
    if (!g.frozen && g.pay > 10000 && g_rng.Chance(2)) {
        const long long take = g.pay / 4;
        PayAdd("Seized in review", -take);
        g.frozen = true; g.frozenMin = 10;
        PhoneText("TrapPay", Fmt("Unusual activity. %s held for review, account locked 10 min.", Money(take).c_str()), 8000);
        Logf("TrapPay frozen: balance over $10,000");
    }
}

// ---- input ----------------------------------------------------------------------------------------------
std::vector<int> HomeApps() {
    std::vector<int> v;
    for (int a = 0; a < AppCount; ++a) if (kApps[a].builtIn || g.installed[a]) v.push_back(a);
    return v;
}
void Open() {
    if (g.open) return;
    g.open = true; g.screen = 0; g.unlock = 0; g.unlocking = false; g.app = -1; g.appP = 0;
    g_openAtomic = true;
    g_phoneHideAt = 0;  // the little text pop-up steps aside
    Rumble(60);
    Logf("opened");
}
void Close() {
    if (!g.open) return;
    g.open = false; g_openAtomic = false;
    g.callUntil = 0;  // putting it away hangs up (else the call connects the next time it opens)
    Logf("closed");
}
void Toggle() { if (g.open) Close(); else Open(); }
// Push/Pop slide the new page in (from the right going in, from the left coming back).
void Push(int page, int arg = -1) { g.back.push_back({g.page, g.row}); g.page = page; g.row = 0; g.hag = 0; if (arg >= 0) g.arg = arg; g.slideAt = GetTickCount64(); g.slideDir = 1; }
bool Pop() {
    if (g.back.empty()) return false;
    g.page = g.back.back().first; g.row = g.back.back().second; g.back.pop_back();
    g.slideAt = GetTickCount64(); g.slideDir = -1;
    return true;
}
void OpenApp(int a) {
    if (kApps[a].soon) { Help(Fmt("%s is coming soon.", kApps[a].name), 2500); return; }
    g.app = a; g.screen = 2; g.appP = 0; g.appClosing = false; g.page = 0; g.row = 0; g.arg = -1; g.tab = 0; g.back.clear(); g.slideAt = 0; g.hag = 0; g.burnArm = 0;
    Logf(Fmt("app %s", kApps[a].name));
    if (a == Chirp) ChirpOpened();
}
void CloseApp() { g.appClosing = true; Logf("app closed"); }

// Message threads, newest first.
struct Thread { std::string who; std::string last; int count; };
std::vector<Thread> Threads() {
    std::vector<Thread> t;
    for (auto it = g_inbox.rbegin(); it != g_inbox.rend(); ++it) {
        std::string who = it->sender.rfind("You>", 0) == 0 ? it->sender.substr(4) : it->sender;
        bool found = false;
        for (auto& x : t) if (x.who == who) { ++x.count; found = true; }
        if (!found) t.push_back({who, (it->sender.rfind("You>", 0) == 0 ? "You: " : "") + it->body, 1});
    }
    return t;
}
struct ContactRow { std::string name, sub; int kind; Vec3 at; bool hasAt; };  // kind 0 Boobie, 1 Yaz, 2 Loc, 3 client, 4 crew, 5 sneaker connect
std::vector<ContactRow> ContactList() {
    std::vector<ContactRow> v;
    v.push_back({"Boobie", g.reupProd >= 0 ? Fmt("The plug - holding %d %s for you", g.reupUnits, ProductName(g.reupProd)) : std::string("The plug - call or text to re-up"), 0, PlugPos(), true});
    if (g_life.yazSet) v.push_back({"Yaz", "Washes money", 1, YazPos(), true});
    if (g_life.locStage >= 1) v.push_back({"Big Loc", g_life.locStage >= 3 ? "Works with you" : "Heard of him", 2, V(g_life.locX, g_life.locY, g_life.locZ), true});
    if (g_set.crewCount > 0) v.push_back({"Crew", Fmt("%d deep - %d out on drops", g_set.crewCount, static_cast<int>(g.runners.size())), 4, {}, false});
    if (g_life.meet) v.push_back({"Sneaker Connect", "Waiting on you out back", 5, DropAt(), true});
    else v.push_back({"Sneaker Connect", g_life.dropShoe >= 0 && g_life.dropPairs > 0 ? std::string("Has a drop - text him") : std::string("Shoe drops"), 5, {}, false});
    for (const auto& c : g.clients) v.push_back({c.name, Fmt("Client - %s - %d deals", ProductName(c.product), c.deals), 3, {}, false});
    return v;
}
// ---- Scout: F3 marks where you stand, you say what it is. corner_scout.csv keeps them (one line each, for the dev).
const char* const kScoutCat[] = {"Client spot", "Drug buy / trap", "Plug meetup", "Stash house", "Corner to work", "Drop-off point",
                                 "Studio", "Club / venue", "Car meet", "Shoe store", "Gas station", "Home / safe house",
                                 "Rival set", "Cops / danger", "Video shoot", "Other"};
constexpr int kScoutCats = static_cast<int>(sizeof(kScoutCat) / sizeof(kScoutCat[0]));
const ui::Color kScoutCol[kScoutCats] = {{10, 132, 255, 255}, {52, 199, 89, 255}, {191, 90, 242, 255}, {255, 159, 10, 255},
    {255, 214, 10, 255}, {100, 210, 255, 255}, {255, 55, 95, 255}, {94, 92, 230, 255}, {255, 69, 58, 255}, {255, 149, 0, 255},
    {142, 142, 147, 255}, {48, 209, 88, 255}, {255, 59, 48, 255}, {0, 122, 255, 255}, {175, 82, 222, 255}, {174, 174, 178, 255}};
struct ScoutSpot { int cat; float x, y, z, h; std::string area, when; unsigned interior; };
std::vector<ScoutSpot> g_scout;
ScoutSpot g_scoutNew{};  // the spot F3 caught, waiting for its category
std::string ScoutPath() { return PluginDir() + "corner_scout.csv"; }
void ScoutSave() {
    const std::string p = ScoutPath(), tmp = p + ".tmp";
    FILE* f = std::fopen(tmp.c_str(), "w");
    if (!f) { Logf("scout: save failed"); return; }
    std::fprintf(f, "when,category,x,y,z,heading,area,interior\n");
    for (const auto& sp : g_scout) {
        std::string area = corner::SafeName(sp.area);
        for (char& ch : area) if (ch == ',') ch = ' ';  // a comma would shift the columns on load
        std::fprintf(f, "%s,%s,%.2f,%.2f,%.2f,%.1f,%s,%08X\n", sp.when.c_str(), kScoutCat[std::clamp(sp.cat, 0, kScoutCats - 1)], sp.x, sp.y, sp.z, sp.h,
                     area.c_str(), sp.interior);
    }
    std::fclose(f);
    MoveFileExA(tmp.c_str(), p.c_str(), MOVEFILE_REPLACE_EXISTING);
}
void ScoutLoad() {
    FILE* f = std::fopen(ScoutPath().c_str(), "r");
    if (!f) return;
    char line[512];
    while (std::fgets(line, sizeof(line), f)) {
        std::string t = line;
        while (!t.empty() && (t.back() == '\n' || t.back() == '\r')) t.pop_back();
        std::vector<std::string> c;
        std::size_t a = 0;
        for (;;) { const auto e = t.find(',', a); c.push_back(t.substr(a, e == std::string::npos ? std::string::npos : e - a)); if (e == std::string::npos) break; a = e + 1; }
        if (c.size() < 8 || c[0] == "when") continue;
        ScoutSpot sp{};
        sp.cat = kScoutCats - 1;
        for (int i = 0; i < kScoutCats; ++i) if (c[1] == kScoutCat[i]) sp.cat = i;
        sp.when = c[0]; sp.x = std::strtof(c[2].c_str(), nullptr); sp.y = std::strtof(c[3].c_str(), nullptr);
        sp.z = std::strtof(c[4].c_str(), nullptr); sp.h = std::strtof(c[5].c_str(), nullptr); sp.area = c[6];
        sp.interior = static_cast<unsigned>(std::strtoul(c[7].c_str(), nullptr, 16));
        g_scout.push_back(sp);
    }
    std::fclose(f);
    Logf(Fmt("scout: %d spots loaded", static_cast<int>(g_scout.size())));
}
struct Place { std::string name; Vec3 at; };
std::vector<Place> Places() {
    std::vector<Place> v;
    // Any game blip: put your marker on it in the pause map, then pick this. (The game won't list its own blips
    // reliably on this build, but its waypoint is readable.) Skipped when the marker is the one our GPS set.
    if (Has("IS_WAYPOINT_ACTIVE") && Has("_GET_WAYPOINT_COORDS") && A::IS_WAYPOINT_ACTIVE()) {
        const Vec3 w = A::_GET_WAYPOINT_COORDS();
        const bool ours = g_lr.track >= 0 && std::fabs(w.x - g_gpsWaypointAt.x) < 30.0f && std::fabs(w.y - g_gpsWaypointAt.y) < 30.0f;
        if (!ours && (w.x != 0.0f || w.y != 0.0f)) v.push_back({"My map marker (" + Where(w) + ")", w});
    }
    if (g_life.homeSet) v.push_back({"Home (stash house)", V(g_life.homeX, g_life.homeY, g_life.homeZ)});
    v.push_back({"Boobie (plug)", PlugPos()});
    if (g_life.yazSet) v.push_back({"Yaz (" + g_life.yazSpot + ")", YazPos()});
    for (int i = 0; i < corner::kPropertyCount; ++i)
        if (g_set.props[i].owned) v.push_back({std::string(corner::kProperties[i].name) + " (yours)", V(corner::kProperties[i].x, corner::kProperties[i].y, corner::kProperties[i].z)});
    for (const auto& o : g.orders) v.push_back({"Drop-off: " + o.who + " @ " + o.place, o.at});
    v.push_back({"Jack of Hearts (studio)", V(-677, 1232, 0)});
    v.push_back({"NINE1NINE (club)", V(-670, 473, 0)});
    v.push_back({"The Vault (club)", V(-785, 489, 0)});
    v.push_back({"Shore Club", V(-386, 1045, 0)});
    for (const auto& t : g_set.turf) if (corner::TurfHeld(t)) v.push_back({t.name + " (your block)", V(t.x, t.y, 0)});
    for (const auto& sp : g_scout) v.push_back({std::string(kScoutCat[sp.cat]) + " - " + sp.area, V(sp.x, sp.y, sp.z)});
    return v;
}

// Map view pins: your drop-offs, your blocks, scouted spots.
struct Pin { std::string name; Vec3 at; ui::Color col; };
std::vector<Pin> Pins() {
    std::vector<Pin> v;
    for (const auto& o : g.orders) v.push_back({"Drop-off: " + o.who, o.at, kOrange});
    for (const auto& t : g_set.turf) if (corner::TurfHeld(t)) v.push_back({t.name + " (your block)", V(t.x, t.y, 0), kGreen});
    for (const auto& sp : g_scout) v.push_back({std::string(kScoutCat[sp.cat]) + " - " + sp.area, V(sp.x, sp.y, sp.z), kScoutCol[sp.cat]});
    return v;
}
// The order a client's thread can still haggle over (first one you haven't answered), or -1.
int HaggleOrder(const std::string& who) {
    for (std::size_t i = 0; i < g.orders.size(); ++i) if (g.orders[i].who == who && !g.orders[i].answered) return static_cast<int>(i);
    return -1;
}

int RowCount();  // per page
int ReplyCount(const std::string& who);  // Messages reply sheet rows (conversations, below)
void DoSelect(int row);
void DoSecond(int row);
void DoSide(int row, int dir);
void DoThird(int row);

// ---- quick-action wheel (phone closed): hold Q 0.4 s (release picks), or hold D-pad Left 0.4 s on a pad (the
// wheel stays up: D-pad picks a spoke, A does it, B closes). L1 is left to the game while the phone is closed.
const char* const kWheel[4] = {"Blast", "Call Boobie", "Cash Out", "Scout spot"};  // up, right, down, left
struct Wheel { bool up = false; int sel = -1; int src = 0; ULONGLONG at = 0; } g_wheel;
std::atomic<bool> g_wheelAtomic{false}, g_qHeld{false}, g_wheelPad{false};
void WheelClose() { g_wheel.up = false; g_wheelAtomic = false; g_wheel.sel = -1; }
void WheelOpen(int src) {
    g_wheel.up = true; g_wheel.src = src; g_wheel.sel = -1; g_wheel.at = GetTickCount64(); g_wheelAtomic = true;
    Rumble(40);
    Logf(Fmt("wheel up (%s)", src == 1 ? "Q" : "pad"));
}
void WheelPick() {
    const int s = g_wheel.sel;
    WheelClose();
    if (s < 0 || s > 3) { Logf("wheel: nothing picked"); return; }
    Logf(Fmt("wheel: %s", kWheel[s]));
    switch (s) {
        case 0: Blast(0); break;
        case 1: PlayRing(g.ring); Help("Calling Boobie...", 2000); g_keyResupply = true; break;  // same as Contacts > Boobie > call
        case 2: CashOut(); break;
        case 3: g_keyWhere = true; break;  // F3's scout flow
        default: break;
    }
}
void WheelInput(unsigned k) {
    if (k & KUp) g_wheel.sel = 0;
    if (k & KRight) g_wheel.sel = 1;
    if (k & KDown) g_wheel.sel = 2;
    if (k & KLeft) g_wheel.sel = 3;
    if (k & KA) WheelPick();
    else if (k & KB) { WheelClose(); Logf("wheel closed"); }
}

void Input() {
    const unsigned k = g_keys.exchange(0);
    if (g_wheel.up && !g.open) { if (k) WheelInput(k); return; }
    if (!g.open || !k) return;
    if (g.screen == 0) {  // lock
        if (k & (KA | KUp)) { g.unlocking = true; Rumble(40); Logf("unlock"); }
        else if (k & KB) Close();
        return;
    }
    if (g.screen == 1) {  // home: 4 columns
        const auto apps = HomeApps();
        const int n = static_cast<int>(apps.size());
        if (k & KLeft) g.sel = std::max(0, g.sel - 1);
        if (k & KRight) g.sel = std::min(n - 1, g.sel + 1);
        if (k & KUp) g.sel = std::max(0, g.sel - 4);
        if (k & KDown) g.sel = std::min(n - 1, g.sel + 4);
        if (k & KA && g.sel >= 0 && g.sel < n) {
            g.popAt = GetTickCount64();  // press-scale pop on the icon
            OpenApp(apps[static_cast<std::size_t>(g.sel)]);
        }
        if (k & KB) Close();
        return;
    }
    if (g.callUntil) { if (k & KB) { g.callUntil = 0; Logf("call ended"); } return; }  // on a call: B hangs up
    const int rows = RowCount();
    g.row = std::clamp(g.row, 0, std::max(0, rows - 1));  // the list shrank (orders expired, a thread went)
    if (k & KUp) g.row = std::max(0, g.row - 1);
    if (k & KDown) g.row = std::min(std::max(0, rows - 1), g.row + 1);
    if (k & KLeft) DoSide(g.row, -1);
    if (k & KRight) DoSide(g.row, 1);
    const int maxTab = g.app == PlugBook ? 2 : g.app == Maps ? 1 : g.app == Chirp && g.page == 0 ? 2 : 0;
    if (k & KLB) { g.tab = std::max(0, g.tab - 1); g.row = 0; }
    if (k & KRB) { g.tab = std::min(maxTab, g.tab + 1); g.row = 0; }
    if (k & KA) DoSelect(g.row);
    if (k & KY) DoSecond(g.row);
    if (k & KX) DoThird(g.row);
    if (k & KB) { if (!Pop()) CloseApp(); }
}

// pages: Messages 0 list, 1 thread (arg = thread index), 2 reply picker
//        Contacts 0 list, 1 card (arg)
//        PlugBook tab 0 orders, tab 1 blast, tab 2 clients
//        TrapPay 0 ; Maps 0 ; Settings 0 ; Store 0 ; Stash 0
constexpr int kStashRows = corner::ProductCount + 5;  // products, 4 money rows, sneakers
int RowCount() {
    switch (g.app) {
        case Messages: return g.page == 0 ? static_cast<int>(Threads().size()) : g.page == 2 ? ReplyCount(g.thread) : 1;
        case Contacts: return g.page == 0 ? static_cast<int>(ContactList().size()) : 3;
        case PlugBook: return g.tab == 0 ? static_cast<int>(g.orders.size()) : g.tab == 1 ? 5 : static_cast<int>(g.clients.size());
        case TrapPay: return 2;
        case Maps: return g.tab == 1 ? static_cast<int>(Pins().size()) : static_cast<int>(Places().size());
        case Settings: return 10;
        case Clout: return static_cast<int>(g.posts.size()) + 8;  // 2 pinned + your posts + 6 city posts
        case Stash: return kStashRows;
        case Store: return GigBook - 6;
        case Scout: return g.page == 1 ? kScoutCats : static_cast<int>(g_scout.size());
        case Chirp: return ChirpRows();
        default: return 0;
    }
}
void SendReply(const std::string& who, const std::string& body) {
    g_inbox.push_back({"now", "You>" + who, body});
    while (g_inbox.size() > kInboxMax) g_inbox.erase(g_inbox.begin());
    PlayTone(g_textTone[2], 1);
    Logf(Fmt("you texted %s: %s", who.c_str(), body.c_str()));
    if (FindClient(who) && (body == "Pull up" || body == "Send the addy") && g_rng.Chance(45)) {
        const Client* c = FindClient(who);
        g.pending.push_back({who, GetTickCount64() + static_cast<ULONGLONG>(g_rng.Range(10, 40)) * 1000, c->product == corner::Lean ? 1 : 0});
    }
}
void Call(const ContactRow& c) {
    g.callUntil = GetTickCount64() + 2600; g.calling = c.name; g.callAction = c.kind;
    PlayRing(g.ring);
    Logf("calling " + c.name);
}
void CallConnected() {
    switch (g.callAction) {
        case 0: g_keyResupply = true; Close(); break;  // Boobie: the re-up
        case 1: YazText("Bring it through, I'm where I always am."); SetGps("Yaz", YazPos()); break;
        case 2: PhoneText("Big Loc", "Not on the phone. Come see me.", 5000); break;
        case 3: {
            if (const Client* c = FindClient(g.calling); c && g_rng.Chance(55)) NewOrder(c->name, c->product, false, false);
            else PhoneText(g.calling, "Can't talk. I'll hit you.", 5000);
            break;
        }
        case 4: PhoneText("Crew", g.runners.empty() ? "We posted. Text if you need a drop run." : Fmt("%d out on drops. Rest of us posted.", static_cast<int>(g.runners.size())), 5000); break;
        case 5: PhoneText("Sneaker Connect", g_life.meet ? "I'm out back already. Hurry up." : g_life.dropShoe >= 0 && g_life.dropPairs > 0 ? "Got a drop. Text me, I don't talk on the phone." : "Nothing yet. I'll text you when something drops.", 5000); break;
        default: break;
    }
}
// Haggling, from a client's thread: 0 Accept, 1 Counter +15%, 2 Ghost.
void Haggle(int idx, int choice) {
    if (idx < 0 || idx >= static_cast<int>(g.orders.size())) return;
    const std::string who = g.orders[static_cast<std::size_t>(idx)].who;
    if (choice == 0) {
        Order& o = g.orders[static_cast<std::size_t>(idx)];
        o.answered = true;
        SetGps("Drop-off: " + o.who, o.at);
        SendReply(who, "Bet. On my way.");
        if (ApplyDeliveryFee(o)) {  // you're further out now than when they texted
            SendReply(who, Fmt("You %.1f mi out tho. +%s for the drive.", o.miles, Money(o.fee).c_str()));
            PhoneText(who, Fmt("Aight. %s total. Just hurry.", Money(o.pay).c_str()), 5000);
        }
        Logf(Fmt("haggle: accepted %s, %s%s", who.c_str(), Money(o.pay).c_str(), FeeTag(o).c_str()));
        Close();  // deal's on: phone away, eyes on the road
    } else if (choice == 1) {
        const int chance = std::clamp(55 - g.blastHeat / 3, 15, 55);
        const Order& oc = g.orders[static_cast<std::size_t>(idx)];
        const long long ask = (oc.pay - oc.fee) * 115 / 100 + oc.fee;  // the drive fee isn't marked up
        SendReply(who, Fmt("Gotta be %s for that.", Money(ask).c_str()));
        if (g_rng.Chance(chance)) {
            Order& o = g.orders[static_cast<std::size_t>(idx)];
            o.pay = ask; o.answered = true;
            SetGps("Drop-off: " + o.who, o.at);
            PhoneText(who, Fmt("Aight, %s. Hurry up.", Money(ask).c_str()), 5000);
            Logf(Fmt("haggle: %s took the counter (%d%%): %s", who.c_str(), chance, Money(ask).c_str()));
        } else {
            g.orders.erase(g.orders.begin() + idx);
            PhoneText(who, "Nah. I'll find somebody else.", 5000);
            Logf(Fmt("haggle: %s walked on the counter (%d%%)", who.c_str(), chance));
        }
    } else {
        g.orders.erase(g.orders.begin() + idx);
        if (Client* c = FindClient(who)) c->deals = std::max(0, c->deals - 1);
        Logf("haggle: ghosted " + who);
    }
    g.hag = 0;
    Dirty();
}
// ---- conversations: every thread gets reply options that fit who it is and what's going on ------------------
// Contacts answer a few seconds later (g.later), in their own voice, off debt, heat, the hour and the order.
const char* const kConnectName = "Sneaker Connect";
const int kReupQty[4] = {10, 25, 50, 100};
const char* Say(std::initializer_list<const char*> l) { return *(l.begin() + g_rng.Range(0, static_cast<int>(l.size()) - 1)); }
void LaterText(const std::string& who, const std::string& body, int minS = 3, int maxS = 8) {
    g.later.push_back({who, body, GetTickCount64() + static_cast<ULONGLONG>(g_rng.Range(minS, maxS)) * 1000});
}
int OrderFor(const std::string& who) {
    for (std::size_t i = 0; i < g.orders.size(); ++i) if (g.orders[i].who == who) return static_cast<int>(i);
    return -1;
}
bool Hot() { return g_life.heat >= 60.0f || g.wanted > 0; }
std::string MilesTo(const Vec3& at) { return Fmt("%.1f mi", Dist(V(g_pos.x, g_pos.y, 0), V(at.x, at.y, 0)) / kMileM); }
bool ConnectHasSpot() { return g_lr.hasPickup || !g_life.shoeSpots.empty(); }
bool DropLive() { return g_life.dropShoe >= 0 && g_life.dropShoe < kSneakerCount && g_life.dropPairs > 0; }

enum ReplyId { RGeneric, RReup, RBoobieWhere, RBoobieOwe, RBoobieMoney, RBoobieFront, RBoobieWork, RBoobieCancel,
               RYazWhere, RYazHolding, RYazSend, RYazHot, RLocWhere, RLocTab, RLocNeed, RCrewGood, RCrewLow, RCrewFree,
               RShoeWhat, RShoeMeet, RShoeWhere, RShoeCancel,
               RCliOmw, RCliHowFar, RCliCant, RCliPulling, RCliWhere, RCliLate, RCliCancel, RCliNeed, RCliGotIt, RCliGood, RCliNot };
struct ReplyOpt { std::string text, sub; int id; int arg; };
std::vector<ReplyOpt> ReplyOpts(const std::string& who) {
    std::vector<ReplyOpt> v;
    if (who == "Boobie") {
        const int q = kReupQty[std::clamp(g.qty, 0, 3)];
        for (int p = 0; p < corner::ProductCount; ++p)
            if (corner::Unlocked(g_set, static_cast<corner::Product>(p)))
                v.push_back({Fmt("Need %d %s", q, ProductName(p)), Money(corner::PlugCost(g_set, static_cast<corner::Product>(p), q)), RReup, p});
        v.push_back({"Where you at?", "GPS", RBoobieWhere, 0});
        if (g_set.debt > 0) { v.push_back({"What I owe you?", Money(g_set.debt), RBoobieOwe, 0}); v.push_back({"Got your money", "", RBoobieMoney, 0}); }
        else if (RepLevel(0) >= 1) v.push_back({"Can you front me?", "", RBoobieFront, 0});
        if (RepLevel(0) >= 1 && !g_life.run) v.push_back({"Got any work?", "", RBoobieWork, 0});
        if (g.reupProd >= 0) v.push_back({"Cancel the re-up", Fmt("%d %s", g.reupUnits, ProductName(g.reupProd)), RBoobieCancel, 0});
        return v;
    }
    if (who == "Yaz") {
        v.push_back({"Where you at?", "GPS", RYazWhere, 0});
        v.push_back({"How much you holding?", "", RYazHolding, 0});
        if (g.pay >= 100 && !g.frozen) v.push_back({"Sending it on TrapPay", Money(g.pay), RYazSend, 0});
        v.push_back({"It's hot out here", "", RYazHot, 0});
        return v;
    }
    if (who == "Big Loc") {
        v.push_back({"Where you at?", "GPS", RLocWhere, 0});
        if (g_life.locDebt > 0) v.push_back({"What's my tab?", Money(g_life.locDebt), RLocTab, 0});
        v.push_back({"I need product", "", RLocNeed, 0});
        return v;
    }
    if (who == "Crew") {
        v.push_back({"Everybody good?", "", RCrewGood, 0});
        v.push_back({"Lay low for a minute", "", RCrewLow, 0});
        v.push_back({"Who's free?", "", RCrewFree, 0});
        return v;
    }
    if (who == kConnectName) {
        v.push_back({"What you got?", "", RShoeWhat, 0});
        if (g_life.meet) { v.push_back({"Where you at?", "GPS", RShoeWhere, 0}); v.push_back({"Can't make it", "", RShoeCancel, 0}); }
        else if (DropLive()) v.push_back({"Set up a meet", Money(DropPrice()), RShoeMeet, 0});
        return v;
    }
    if (const Client* c = FindClient(who)) {
        const int oi = OrderFor(who);
        if (oi >= 0 && !g.orders[static_cast<std::size_t>(oi)].answered) {
            v.push_back({"On my way", "accept", RCliOmw, oi});
            v.push_back({"How far is that?", g.orders[static_cast<std::size_t>(oi)].place, RCliHowFar, oi});
            v.push_back({"Can't do it", "", RCliCant, oi});
        } else if (oi >= 0) {
            v.push_back({"Pulling up", "", RCliPulling, oi});
            v.push_back({"Where exactly?", "GPS", RCliWhere, oi});
            v.push_back({"Running late", "+3 min", RCliLate, oi});
            v.push_back({"Something came up", "cancel", RCliCancel, oi});
        } else {
            v.push_back({"You need anything?", "", RCliNeed, 0});
            v.push_back({Fmt("Got that %s in", ProductName(c->product)), "", RCliGotIt, 0});
            v.push_back({Night() ? "You up?" : "You good?", "", RCliGood, 0});
            v.push_back({"Not today", "", RCliNot, 0});
        }
        return v;
    }
    for (int i = 0; i < 5; ++i) v.push_back({kReplies[i], "", RGeneric, i});
    return v;
}
int ReplyCount(const std::string& who) { return static_cast<int>(ReplyOpts(who).size()); }
// Boobie, by text: he holds the re-up at his spot (stock, unlocks, his price); you pay when you get there.
void BoobieReup(int p, int units) {
    const auto pr = static_cast<corner::Product>(p);
    const long long cost = corner::PlugCost(g_set, pr, units);
    const int have = static_cast<int>(g_life.stock[0][p]);
    const std::string name = ProductName(p);
    SendReply("Boobie", Fmt("Need %d %s.", units, name.c_str()));
    if (corner::Late(g_set)) {
        LaterText("Boobie", std::string(Say({"You late on ", "Nah. You owe me ", "Pay me first. "})) + Money(g_set.debt) + ". Ain't nothing moving till I get mine.");
        Logf(Fmt("boobie: re-up text refused (late, owes %s)", Money(g_set.debt).c_str()));
        return;
    }
    if (!corner::Unlocked(g_set, pr)) { LaterText("Boobie", "I don't know you like that for " + name + " yet."); return; }
    if (have < units) {
        LaterText("Boobie", have > 0 ? Fmt("Only got %d %s right now. Ask for less or wait on me.", have, name.c_str())
                                     : std::string(Say({"Dry on ", "Ain't got no ", "Out of "})) + name + ". Give me a minute to restock.");
        Logf(Fmt("boobie: re-up text, dry on %s (%d of %d)", name.c_str(), have, units));
        return;
    }
    g.reupProd = p; g.reupUnits = units; g.reupUntil = GetTickCount64() + 20 * 60000ULL;
    SetGps("Boobie", PlugPos());
    std::string body = Night() ? Say({"Late night huh. ", "You up early or late? ", ""}) : "";
    body += Fmt("%d %s, %s. ", units, name.c_str(), Money(cost).c_str());
    body += Say({"Pull up to ", "Come see me at ", "I'll be at "}) + g_set.plugSpot + ".";
    if (Hot()) body += Say({" Come solo, it's hot.", " Don't bring no heat to my spot.", " Shake them people first."});
    if (g_set.debt > 0) body += " And bring something on what you owe.";
    if (cost > g_set.earnings) body += " Don't come short.";
    LaterText("Boobie", body, 4, 9);
    Logf(Fmt("boobie: re-up held by text: %d %s for %s, 20 min, GPS set (%s away)", units, name.c_str(), Money(cost).c_str(), MilesTo(PlugPos()).c_str()));
    Dirty();
}
void DoReply(const std::string& who, const ReplyOpt& r) {
    switch (r.id) {
        case RReup: BoobieReup(r.arg, kReupQty[std::clamp(g.qty, 0, 3)]); break;
        case RBoobieWhere:
            SendReply(who, "Where you at?");
            SetGps("Boobie", PlugPos());
            LaterText(who, std::string(Hot() ? Say({"Not on the phone. ", "Phones hot. "}) : "") + Say({"Same spot. ", "Where I always be. ", "You know where. "}) + g_set.plugSpot + ". You " + MilesTo(PlugPos()) + " out.");
            break;
        case RBoobieOwe: {
            SendReply(who, "What I owe you?");
            const int left = g_set.frontDueMinutes - g_set.debtMinutes;
            LaterText(who, corner::Late(g_set) ? Fmt("%s and it's growing. You %s late.", Money(g_set.debt).c_str(), DueText(-left).c_str())
                                              : Fmt("%s. You got %s. %s", Money(g_set.debt).c_str(), DueText(left).c_str(), left < corner::kGameDayMinutes ? "Clock ticking." : "Don't make me ask."));
            break;
        }
        case RBoobieMoney:
            SendReply(who, Say({"Got your money", "I got you. All of it.", "Got that for you"}));
            SetGps("Boobie", PlugPos());
            LaterText(who, std::string(Say({"Then bring it. ", "Talk is cheap. ", "Bet. "})) + "In person, " + g_set.plugSpot + ".");
            Logf("boobie: told him the money's coming, GPS set");
            break;
        case RBoobieFront:
            SendReply(who, "Can you front me?");
            SetGps("Boobie", PlugPos());
            LaterText(who, Say({"Not over the phone. Come see me.", "Pull up. We'll talk numbers.", "Maybe. Come holla at me."}));
            break;
        case RBoobieWork:
            SendReply(who, "Got any work?");
            SetGps("Boobie", PlugPos());
            LaterText(who, Hot() ? "Not while you hot. Cool off, then pull up." : Say({"Pull up. Got something needs moving.", "Might. Come see me.", "Always. Come through."}));
            break;
        case RBoobieCancel:
            SendReply(who, "Hold off on that re-up.");
            Logf(Fmt("boobie: cancelled the texted re-up (%d %s)", g.reupUnits, ProductName(g.reupProd)));
            g.reupProd = -1; Dirty();
            LaterText(who, Say({"Aight. Don't waste my time again.", "Bet. Somebody else want it anyway.", "Say less."}));
            break;
        case RYazWhere:
            SendReply(who, "Where you at?");
            SetGps("Yaz", YazPos());
            LaterText(who, "At " + g_life.yazSpot + ". " + Say({"Bring it through.", "Come quiet.", "I'm here till late."}));
            break;
        case RYazHolding:
            SendReply(who, "How much you holding for me?");
            LaterText(who, g_life.yazWash > 0 ? Fmt("%s in the wash. It comes out clean, be patient.", Money(g_life.yazWash).c_str())
                                              : std::string(Say({"Nothing right now. Send me something.", "I'm empty. You slacking?"})));
            break;
        case RYazSend: SendReply(who, "Sending it on TrapPay"); SendYaz(); break;
        case RYazHot:
            SendReply(who, "It's hot out here");
            LaterText(who, Hot() ? Say({"Then get off the street. I'm not washing bail money.", "Put the phone down and go home."})
                                 : Say({"Hot? It's quiet. You paranoid.", "Relax. Nobody's on you."}));
            break;
        case RLocWhere:
            SendReply(who, "Where you at?");
            SetGps("Big Loc", LocPos());
            LaterText(who, "Come see me. " + g_life.locSpot + ".");
            break;
        case RLocTab:
            SendReply(who, "What's my tab?");
            LaterText(who, Fmt("%s. %s", Money(g_life.locDebt).c_str(), g_life.locDebt > 2500 ? "Getting heavy." : "Don't sit on it."));
            break;
        case RLocNeed:
            SendReply(who, "I need product");
            SetGps("Big Loc", LocPos());
            LaterText(who, g_life.locStage < 3 ? "I don't know you yet. Come see me." : "Not on the phone. Come see me.");
            break;
        case RCrewGood: {
            SendReply(who, "Everybody good?");
            const int out = static_cast<int>(g.runners.size());
            LaterText(who, out > 0 ? Fmt("%d out on drops. Rest of us posted.", out) : Hot() ? "We good but it's hot. Cops riding around." : Say({"All good boss.", "Quiet. Money moving.", "Yeah we straight."}));
            break;
        }
        case RCrewLow:
            SendReply(who, "Lay low for a minute");
            LaterText(who, Say({"Say less.", "Bet. Going dark.", "Copy. Nobody moving."}));
            break;
        case RCrewFree: {
            SendReply(who, "Who's free?");
            int free = 0;
            for (int i = 0; i < g_set.crewCount && i < corner::kMaxCrew; ++i) if (!Posted(i) && !Jailed(i) && !CrewBusy(i)) ++free;
            LaterText(who, g_set.crewCount <= 0 ? "Ain't no crew yet." : free > 0 ? Fmt("%d of us free. Send a drop (PlugBook, Y).", free) : "Everybody busy right now.");
            break;
        }
        case RShoeWhat: {
            SendReply(who, "What you got?");
            if (DropLive())
                LaterText(who, Fmt("%s. %s, resale's %s. %d min, %d pair%s left.", kSneakers[g_life.dropShoe].name, Money(DropPrice()).c_str(),
                                   Money(g_life.shoePrice[g_life.dropShoe]).c_str(), g_life.dropMinLeft, g_life.dropPairs, g_life.dropPairs == 1 ? "" : "s"));
            else {
                int best = 0;
                for (int s = 1; s < kSneakerCount; ++s) if (g_life.shoePrice[s] > g_life.shoePrice[best]) best = s;
                LaterText(who, Fmt("No drops right now. %s going for %s resale tho. I'll hit you.", kSneakers[best].name, Money(g_life.shoePrice[best]).c_str()));
            }
            break;
        }
        case RShoeMeet:
            SendReply(who, "Set up a meet");
            if (!ConnectHasSpot()) { LaterText(who, "Mark a shoe store first. I meet out back."); break; }
            StartShoeMeet();  // money check, GPS and blip, same as Flips
            LaterText(who, g_life.meet ? Say({"Out back. Cash only.", "Bet. Don't keep me waiting.", "Pull up. Come alone."}) : "Come back when you got the money.");
            Logf(Fmt("connect: meet by text %s", g_life.meet ? "set" : "refused (money)"));
            break;
        case RShoeWhere:
            SendReply(who, "Where you at?");
            SetGps("Sneaker meet: " + DropSpot().name, DropAt());
            LaterText(who, "Behind " + DropSpot().name + ". " + Say({"Hurry up.", "Clock's running.", "Don't make me sell 'em."}));
            break;
        case RShoeCancel:
            SendReply(who, "Can't make it");
            EndMeet(); StopGps();
            LaterText(who, Say({"Your loss. Somebody else want 'em.", "Aight. Don't flake next time."}));
            Logf("connect: meet called off by text");
            break;
        case RCliOmw: if (r.arg < static_cast<int>(g.orders.size())) Haggle(r.arg, 0); break;
        case RCliHowFar:
            if (r.arg < static_cast<int>(g.orders.size())) {
                const Order& o = g.orders[static_cast<std::size_t>(r.arg)];
                SendReply(who, "How far is that?");
                LaterText(who, Fmt("%s, like %s from you. %s", o.place.c_str(), MilesTo(o.at).c_str(),
                                   o.fee > 0 ? Fmt("I put %s on it for the drive.", Money(o.fee).c_str()).c_str() : "Not far. Come on."), 2, 5);
            }
            break;
        case RCliCant:
            if (r.arg < static_cast<int>(g.orders.size())) {
                SendReply(who, Say({"Can't do it today", "Not right now", "Can't make that"}));
                Haggle(r.arg, 2);
                LaterText(who, Say({"Damn. Aight.", "Bet. Next time then.", "You always busy lol"}));
            }
            break;
        case RCliPulling:
            SendReply(who, "Pulling up");
            LaterText(who, Hot() ? Say({"Hurry, it's hot out here.", "Cops just rode by. Be quick."}) : Night() ? Say({"I'm outside.", "Door's unlocked, text when you here."}) : Say({"Bet.", "I'm outside.", "Ok."}), 2, 5);
            break;
        case RCliWhere:
            if (r.arg < static_cast<int>(g.orders.size())) {
                const Order& o = g.orders[static_cast<std::size_t>(r.arg)];
                SendReply(who, "Where exactly?");
                SetGps("Drop-off: " + o.who, o.at);
                LaterText(who, o.place + ". " + Say({"Dropped a pin.", "By the corner store.", "You'll see me."}), 2, 5);
            }
            break;
        case RCliLate:
            if (r.arg < static_cast<int>(g.orders.size())) {
                Order& o = g.orders[static_cast<std::size_t>(r.arg)];
                SendReply(who, "Running late");
                const Client* c = FindClient(who);
                if ((c && c->deals >= 3) || g_rng.Chance(60)) { o.until += 3 * 60000ULL; LaterText(who, Say({"Ok. Don't be all day.", "Aight, I'll wait.", "Hurry tho."}), 2, 5); }
                else LaterText(who, Say({"Bro I been waiting.", "Last time I wait on you."}), 2, 5);
                Logf(Fmt("client %s: running late", who.c_str()));
            }
            break;
        case RCliCancel:
            if (r.arg < static_cast<int>(g.orders.size())) {
                SendReply(who, "Something came up. Can't make it.");
                {   const Vec3 at = g.orders[static_cast<std::size_t>(r.arg)].at;
                    g.orders.erase(g.orders.begin() + r.arg);
                    if (g_lr.track >= 0 && Dist(g_lr.trackAt, at) < 30.0f) StopGps();  // only the route to this drop
                }
                if (Client* c = FindClient(who)) c->deals = std::max(0, c->deals - 1);
                LaterText(who, Say({"Wow. After I waited?", "Don't hit my line then.", "Aight. Whatever."}));
                Logf(Fmt("client %s: cancelled the drop-off", who.c_str()));
                Dirty();
            }
            break;
        case RCliNeed: case RCliGotIt: {
            const Client* c = FindClient(who);
            SendReply(who, r.id == RCliNeed ? "You need anything?" : Fmt("Got that %s in", ProductName(c ? c->product : 0)));
            const int chance = 35 + std::min(30, (c ? c->deals : 0) * 3) - g.blastHeat / 4 + (r.id == RCliGotIt ? 10 : 0);
            if (c && c->deals >= 0 && g.orders.size() < 3 && g_rng.Chance(std::max(10, chance))) {
                g.pending.push_back({who, GetTickCount64() + static_cast<ULONGLONG>(g_rng.Range(8, 30)) * 1000, 3});  // 3: their own product
                LaterText(who, Say({"Matter fact yeah. Gimme a sec.", "Bet, lemme see what I need.", "Perfect timing."}), 2, 5);
            } else LaterText(who, Say({"I'm good for now.", "Broke till Friday lol", "Nah I'm straight. I'll hit you."}), 2, 6);
            break;
        }
        case RCliGood: {
            const Client* c = FindClient(who);
            SendReply(who, Night() ? "You up?" : "You good?");
            if (c && c->deals >= 5) LaterText(who, Night() ? Say({"Always up. You know me.", "Can't sleep. Might need something."}) : Say({"Yeah fam. Good looking out.", "All good. You the only one I trust."}));
            else LaterText(who, Night() ? Say({"Who is this?", "It's late bro."}) : Say({"I'm good.", "Yeah. Why?"}));
            break;
        }
        case RCliNot: SendReply(who, "Not today"); break;
        default: if (r.arg >= 0 && r.arg < 5) SendReply(who, kReplies[r.arg]); break;
    }
    Logf(Fmt("reply to %s: \"%s\"", who.c_str(), r.text.c_str()));
}
// Settings > Burn Phone: $1,500 for a fresh number.
void BurnPhone() {
    constexpr long long kCost = 1500;
    if (g_set.earnings < kCost) { Help(Fmt("A burner costs %s in drug money.", Money(kCost).c_str()), 3000); g.burnArm = 0; return; }
    g_set.earnings -= kCost;
    const int wasClients = static_cast<int>(g.clients.size());
    for (int drop = wasClients / 2; drop > 0 && !g.clients.empty(); --drop)
        g.clients.erase(g.clients.begin() + g_rng.Range(0, static_cast<int>(g.clients.size()) - 1));
    g_inbox.clear(); g_inboxUnread = 0;
    g.thread.clear(); g.pending.clear();
    g.blastHeat = 0;
    for (auto& h : g_life.areaHeat) h = std::max(0, h - 25);
    g_life.heat = std::max(0.0f, g_life.heat - 25.0f);
    g.burnDay = DayNum(); g.burnArm = 0;
    PlayTone(g_textTone[3], 1);
    Help(Fmt("~g~New number.~s~ Threads wiped, %d of %d clients kept. Heat down everywhere.", static_cast<int>(g.clients.size()), wasClients), 4500);
    Logf(Fmt("burned the phone: %d -> %d clients, heat -25 everywhere", wasClients, static_cast<int>(g.clients.size())));
    CloutPost("New number. Old one's in the river.", 20);
    LifeSave(); Changed(); Dirty();
}
// PlugBook Orders > Y: a free crew member runs it. Takes the product now; resolves in 2-4 min.
void SendRunner(int row) {
    if (row < 0 || row >= static_cast<int>(g.orders.size())) return;
    if (g_set.crewCount <= 0) { Help("No crew to send. Put a crew together first (F9 > Gang & Crew).", 3000); return; }
    int who = -1;
    for (int i = 0; i < g_set.crewCount && i < corner::kMaxCrew; ++i) if (!Posted(i) && !Jailed(i) && !CrewBusy(i)) { who = i; break; }
    if (who < 0) { Help("Everybody's busy. Wait for a runner to get back.", 3000); return; }
    Order o = g.orders[static_cast<std::size_t>(row)];
    const bool have = o.shoes ? g_life.shoes[o.shoe] > 0 : g_set.stash[o.product] >= o.units;
    if (!have) { Help(Fmt("You don't have it to give them: %s.", o.shoes ? kSneakers[o.shoe].name : Fmt("%d %s", o.units, ProductName(o.product)).c_str()), 3000); return; }
    if (o.shoes) --g_life.shoes[o.shoe]; else g_set.stash[o.product] -= o.units;
    g.orders.erase(g.orders.begin() + row);
    g.row = std::clamp(g.row, 0, std::max(0, static_cast<int>(g.orders.size()) - 1));
    const int secs = g_rng.Range(120, 240);
    g.runners.push_back({who, o, GetTickCount64() + static_cast<ULONGLONG>(secs) * 1000});
    g_inbox.push_back({"now", "You>Crew", Fmt("%s, run %s to %s at %s.", corner::CrewName(g_set, who), o.shoes ? kSneakers[o.shoe].name : Fmt("%d %s", o.units, ProductName(o.product)).c_str(), o.who.c_str(), o.place.c_str())});
    while (g_inbox.size() > kInboxMax) g_inbox.erase(g_inbox.begin());
    PhoneText("Crew", Fmt("%s: On it.", corner::CrewName(g_set, who)), 4000);
    Logf(Fmt("runner %s sent to %s (%d s)", corner::CrewName(g_set, who), o.who.c_str(), secs));
    Changed(); Dirty();
}
void DoSelect(int row) {
    switch (g.app) {
        case Messages:
            if (g.page == 0) { const auto t = Threads(); if (row < static_cast<int>(t.size())) { g.arg = row; g.thread = t[static_cast<std::size_t>(row)].who; Push(1); } }
            else if (g.page == 1) { const int h = HaggleOrder(g.thread); if (h >= 0) Haggle(h, std::clamp(g.hag, 0, 2)); else Push(2); }
            else if (g.page == 2) {
                const auto ro = ReplyOpts(g.thread);
                if (!g.thread.empty() && row >= 0 && row < static_cast<int>(ro.size())) { const std::string who = g.thread; Pop(); DoReply(who, ro[static_cast<std::size_t>(row)]); }
                else Pop();
            }
            break;
        case Contacts: {
            const auto cl = ContactList();
            if (g.page == 0) { if (row < static_cast<int>(cl.size())) { g.arg = row; Push(1); } break; }
            if (g.arg < 0 || g.arg >= static_cast<int>(cl.size())) break;
            const auto& c = cl[static_cast<std::size_t>(g.arg)];
            if (row == 0) Call(c);
            else if (row == 1) {  // message: jump to Messages, that thread
                g.app = Messages; g.page = 2; g.back.clear(); g.back.push_back({0, 0}); g.back.push_back({1, 0});  // B: the thread, then the list
                const auto t = Threads(); g.arg = -1;
                for (std::size_t i = 0; i < t.size(); ++i) if (t[i].who == c.name) g.arg = static_cast<int>(i);
                if (g.arg < 0) { g_inbox.push_back({"now", "You>" + c.name, "Yo"}); g.arg = 0; }
                g.thread = c.name;
                g.row = 0;
            } else if (row == 2 && c.hasAt) SetGps(c.name, c.at);
            break;
        }
        case PlugBook:
            if (g.tab == 0 && row < static_cast<int>(g.orders.size())) { const auto& o = g.orders[static_cast<std::size_t>(row)]; SetGps("Drop-off: " + o.who, o.at); }
            else if (g.tab == 1) Blast(row);
            break;
        case TrapPay: if (row == 0) CashOut(); else SendYaz(); break;
        case Maps:
            if (g.tab == 1) { const auto p = Pins(); if (row >= 0 && row < static_cast<int>(p.size())) { SetGps(p[static_cast<std::size_t>(row)].name, p[static_cast<std::size_t>(row)].at); Logf("GPS (map) " + p[static_cast<std::size_t>(row)].name); } break; }
            { const auto p = Places(); if (row < static_cast<int>(p.size())) { SetGps(p[static_cast<std::size_t>(row)].name, p[static_cast<std::size_t>(row)].at); Logf("GPS " + p[static_cast<std::size_t>(row)].name); } break; }
        case Settings:
            if (row == 0) PlayRing(g.ring);
            else if (row == 1) PlayTone(g_textTone[static_cast<std::size_t>(g.textTone)], 1);
            else if (row == 8) {  // second A within 4 s burns it
                const ULONGLONG now = GetTickCount64();
                if (g.burnArm && now < g.burnArm) BurnPhone();
                else if (g_set.earnings < 1500) Help("A burner costs $1,500 in drug money.", 2500);
                else { g.burnArm = now + 4000; Help("~r~Burn the phone?~s~ Press A again. $1,500, wipes your threads and half your clients.", 4000); }
            }
            else DoSide(row, 1);
            break;
        case Scout:
            if (g.page == 1) {  // the category for the spot F3 caught
                ScoutSpot sp = g_scoutNew; sp.cat = std::clamp(row, 0, kScoutCats - 1);
                g_scout.push_back(sp);
                ScoutSave();
                PlayTone(g_textTone[3], 1);
                Help(Fmt("~g~Scouted:~s~ %s, %s.~n~Saved in the Scout app and corner_scout.csv.", kScoutCat[sp.cat], sp.area.c_str()), 4000);
                Logf(Fmt("scout: saved %s at %.2f, %.2f, %.2f heading %.1f (%s) interior %08X", kScoutCat[sp.cat], sp.x, sp.y, sp.z, sp.h, sp.area.c_str(), sp.interior));
                g.page = 0; g.back.clear(); g.row = static_cast<int>(g_scout.size()) - 1;
            } else if (row >= 0 && row < static_cast<int>(g_scout.size())) {
                const auto& sp = g_scout[static_cast<std::size_t>(row)];
                SetGps(std::string(kScoutCat[sp.cat]) + " - " + sp.area, V(sp.x, sp.y, sp.z));
            }
            break;
        case Chirp: ChirpSelect(row); break;
        case Store: {
            const int a = 7 + row;
            if (a > GigBook) break;
            if (g.installed[a] || kApps[a].builtIn) { OpenApp(a); break; }
            if (g.installing >= 0) { Help("Wait for the install to finish.", 2000); break; }  // one at a time: don't charge twice
            if (kApps[a].soon) { Help(Fmt("%s: coming soon.", kApps[a].name), 2500); break; }
            if (corner::Level(g_set) < kApps[a].level) { Help(Fmt("Needs level %d.", kApps[a].level), 2500); break; }
            if (g_set.earnings < kApps[a].price) { Help(Fmt("%s costs %s.", kApps[a].name, Money(kApps[a].price).c_str()), 2500); break; }
            g_set.earnings -= kApps[a].price;
            g.installing = a; g.installUntil = GetTickCount64() + 2200;
            Logf(Fmt("installing %s for %s", kApps[a].name, Money(kApps[a].price).c_str()));
            Changed();
            break;
        }
        default: break;
    }
}
void DoSecond(int row) {
    if (g.app == Scout && g.page == 0 && row >= 0 && row < static_cast<int>(g_scout.size())) {  // Y: delete
        Logf(Fmt("scout: deleted %s - %s", kScoutCat[g_scout[static_cast<std::size_t>(row)].cat], g_scout[static_cast<std::size_t>(row)].area.c_str()));
        g_scout.erase(g_scout.begin() + row);
        g.row = std::max(0, std::min(g.row, static_cast<int>(g_scout.size()) - 1));
        ScoutSave();
        return;
    }
    if (g.app == PlugBook && g.tab == 0) SendRunner(row);  // Y: send a runner
}
void DoThird(int row) {
    if (g.app == PlugBook && g.tab == 0 && row >= 0 && row < static_cast<int>(g.orders.size())) {  // X / Delete: turn an order down
        PhoneText(g.orders[static_cast<std::size_t>(row)].who, "Aight. Next time.", 4000);
        g.orders.erase(g.orders.begin() + row);
        g.row = std::clamp(g.row, 0, std::max(0, static_cast<int>(g.orders.size()) - 1));
    }
}
void DoSide(int row, int dir) {
    if (g.app == Messages && g.page == 1) { if (HaggleOrder(g.thread) >= 0) g.hag = std::clamp(g.hag + dir, 0, 2); return; }
    if (g.app == Messages && g.page == 2) {  // the re-up amount, on Boobie's re-up rows
        const auto ro = ReplyOpts(g.thread);
        if (row >= 0 && row < static_cast<int>(ro.size()) && ro[static_cast<std::size_t>(row)].id == RReup) g.qty = std::clamp(g.qty + dir, 0, 3);
        return;
    }
    if (g.app != Settings) return;
    const int nRing = static_cast<int>(g_ring.size() + g_userWav.size());
    switch (row) {
        case 0: g.ring = (g.ring + dir + nRing) % nRing; PlayRing(g.ring); break;
        case 1: g.textTone = (g.textTone + dir + static_cast<int>(g_textTone.size())) % static_cast<int>(g_textTone.size()); PlayTone(g_textTone[static_cast<std::size_t>(g.textTone)], 1); break;
        case 2: g.volume = std::clamp(g.volume + dir, 0, 10); PlayTone(g_textTone[1], 1); break;
        case 3: g.vibrate = !g.vibrate; Rumble(150); break;
        case 4: g.dnd = !g.dnd; break;
        case 5: g.wallpaper = (g.wallpaper + dir + 6) % 6; break;
        case 6: g.size = std::clamp(g.size + dir * 10, 60, 160); break;
        case 8: return;  // Burn Phone: A only
        case 9: g.scoutPins = !g.scoutPins; break;
        default: break;
    }
    Logf(Fmt("settings row %d -> ring %d tone %d vol %d vib %d dnd %d wall %d size %d", row, g.ring, g.textTone, g.volume, g.vibrate, g.dnd, g.wallpaper, g.size));
    Dirty();
}

// ---- icons (3D: drop shadow, gradient body, glossy top, rim light, glyph) -----------------------------------
void Icon(int a, float x, float y, float s, float alpha) {
    const float w = s * kX, r = s * 0.225f;
    ui::Color top{}, bot{};
    switch (a) {
        case Messages: top = {100, 230, 110, 255}; bot = {30, 180, 60, 255}; break;
        case Contacts: top = {200, 200, 205, 255}; bot = {140, 140, 148, 255}; break;
        case PlugBook: top = {120, 60, 200, 255}; bot = {60, 20, 120, 255}; break;
        case TrapPay: top = {40, 230, 90, 255}; bot = {0, 170, 60, 255}; break;
        case Maps: top = {240, 240, 235, 255}; bot = {200, 220, 200, 255}; break;
        case Settings: top = {170, 170, 178, 255}; bot = {100, 100, 108, 255}; break;
        case Store: top = {40, 170, 255, 255}; bot = {10, 90, 230, 255}; break;
        case Stash: top = {210, 150, 80, 255}; bot = {140, 85, 30, 255}; break;
        case SoundStream: top = {255, 140, 40, 255}; bot = {240, 70, 10, 255}; break;
        case Clout: top = {130, 60, 220, 255}; bot = {250, 120, 50, 255}; break;
        case GigBook: top = {255, 255, 255, 255}; bot = {235, 235, 240, 255}; break;
        case Scout: top = {60, 70, 60, 255}; bot = {20, 28, 22, 255}; break;
        case Chirp: top = {70, 180, 250, 255}; bot = {12, 90, 190, 255}; break;
        default: top = bot = {90, 90, 90, 255};
    }
    const float al = alpha;
    Shadow(x, y + s * 0.04f, w, s, r, A({0, 0, 0, 120}, al), s * 0.10f);
    Grad(x, y, w, s, r, A(top, al), A(bot, al));
    Grad(x + w * 0.04f, y + s * 0.02f, w * 0.92f, s * 0.45f, r * 0.9f, A({255, 255, 255, 70}, al), A({255, 255, 255, 0}, al));  // gloss
    Line(x, y, w, s, r, A({255, 255, 255, 45}, al), 0.0012f);  // rim
    const float cx = x + w / 2, cy = y + s / 2;
    const ui::Color W = A(kWhite, al);
    switch (a) {
        case Messages: {
            Fill(cx - w * 0.33f, cy - s * 0.25f, w * 0.66f, s * 0.46f, s * 0.22f, W);
            Dot(cx - w * 0.22f, cy + s * 0.19f, s * 0.07f, W);
            Dot(cx - w * 0.29f, cy + s * 0.26f, s * 0.035f, W);
            break;
        }
        case Contacts:
            Dot(cx, cy - s * 0.09f, s * 0.15f, A({90, 90, 96, 255}, al));
            Clip(x, y, w, s * 0.94f);
            Dot(cx, cy + s * 0.42f, s * 0.30f, A({90, 90, 96, 255}, al));
            Unclip();
            break;
        case PlugBook:
            Fill(cx - w * 0.26f, cy - s * 0.30f, w * 0.52f, s * 0.60f, s * 0.05f, W);
            Fill(cx - w * 0.26f, cy - s * 0.30f, w * 0.08f, s * 0.60f, 0, A({200, 180, 240, 255}, al));
            for (int i = 0; i < 3; ++i) Fill(cx - w * 0.10f, cy - s * 0.16f + i * s * 0.13f, w * 0.28f, s * 0.035f, 0, A({120, 60, 200, 255}, al));
            break;
        case TrapPay: Txt("$", cx, cy - TxtH(s * 9.5f) * 0.55f, s * 9.5f, ui::font::Display, W, ui::Align::Center); break;
        case Maps:
            Clip(x, y, w, s);
            GradH(x, cy - s * 0.06f, w, s * 0.12f, A({255, 210, 60, 255}, al), A({255, 180, 40, 255}, al));
            Fill(cx + w * 0.05f, y, w * 0.10f, s, 0, A({120, 170, 255, 255}, al));
            Unclip();
            Dot(cx - w * 0.12f, cy - s * 0.12f, s * 0.14f, A({255, 59, 48, 255}, al));
            Dot(cx - w * 0.12f, cy - s * 0.12f, s * 0.055f, W);
            break;
        case Settings:
            for (int i = 0; i < 8; ++i) {
                const float an = i * 0.785f;
                Dot(cx + std::cos(an) * s * 0.27f * kX, cy + std::sin(an) * s * 0.27f, s * 0.075f, A({60, 60, 66, 255}, al));
            }
            Dot(cx, cy, s * 0.27f, A({60, 60, 66, 255}, al));
            Dot(cx, cy, s * 0.17f, A(top, al));
            Dot(cx, cy, s * 0.10f, A({60, 60, 66, 255}, al));
            break;
        case Store: Txt("T", cx, cy - TxtH(s * 9.0f) * 0.55f, s * 9.0f, ui::font::Display, W, ui::Align::Center); Ring(cx, cy, s * 0.33f, W, s * 0.045f); break;
        case Stash:
            Fill(cx - w * 0.30f, cy - s * 0.10f, w * 0.60f, s * 0.36f, s * 0.04f, A({245, 225, 190, 255}, al));
            Fill(cx - w * 0.34f, cy - s * 0.24f, w * 0.68f, s * 0.14f, s * 0.04f, A({255, 240, 210, 255}, al));
            Fill(cx - w * 0.06f, cy - s * 0.24f, w * 0.12f, s * 0.50f, 0, A({140, 85, 30, 200}, al));
            break;
        case SoundStream:
            for (int i = 0; i < 7; ++i) {
                const float hh = s * (0.12f + 0.32f * std::fabs(std::sin(i * 1.3f + 0.4f)));
                Fill(x + w * (0.18f + i * 0.095f), cy + s * 0.22f - hh, w * 0.055f, hh, 0.002f, W);
            }
            break;
        case Clout:
            Line(cx - w * 0.30f, cy - s * 0.30f, w * 0.60f, s * 0.60f, s * 0.17f, W, s * 0.06f);
            Ring(cx, cy, s * 0.14f, W, s * 0.06f);
            Dot(cx + w * 0.19f, cy - s * 0.19f, s * 0.04f, W);
            break;
        case Scout:
            Ring(cx, cy, s * 0.30f, A({120, 255, 140, 255}, al), s * 0.04f);
            Ring(cx, cy, s * 0.16f, A({120, 255, 140, 200}, al), s * 0.03f);
            Fill(cx - s * 0.012f * kX, y + s * 0.12f, s * 0.024f * kX, s * 0.76f, 0, A({120, 255, 140, 160}, al));
            Fill(x + w * 0.12f, cy - s * 0.012f, w * 0.76f, s * 0.024f, 0, A({120, 255, 140, 160}, al));
            Dot(cx, cy, s * 0.05f, A({255, 59, 48, 255}, al));
            break;
        case GigBook: {
            Clip(x, y, w, s);
            Fill(x, y, w, s * 0.28f, 0, A({255, 59, 48, 255}, al));
            Unclip();
            SYSTEMTIME st; GetLocalTime(&st);
            static const char* kDays[] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
            Txt(kDays[st.wDayOfWeek % 7], cx, y + s * 0.03f, s * 2.6f, ui::font::Bold, W, ui::Align::Center);
            Txt(Fmt("%d", st.wDay), cx, y + s * 0.30f, s * 7.0f, ui::font::Regular, A({20, 20, 20, 255}, al), ui::Align::Center);
            break;
        }
        default: break;
    }
    if (a == Chirp) {  // an @ in a speech bubble
        Fill(cx - w * 0.30f, cy - s * 0.27f, w * 0.60f, s * 0.48f, s * 0.20f, W);
        Dot(cx + w * 0.20f, cy + s * 0.22f, s * 0.06f, W);
        Txt("@", cx, cy - s * 0.27f + s * 0.02f, s * 3.4f, ui::font::Bold, A({12, 90, 190, 255}, al), ui::Align::Center);
    }
    if (a == Messages && g_inboxUnread > 0) {  // badge
        Dot(x + w - s * 0.05f * kX, y + s * 0.04f, s * 0.15f, A({255, 59, 48, 255}, al));
        Txt(Fmt("%d", std::min(99, g_inboxUnread)), x + w - s * 0.05f * kX, y + s * 0.04f - TxtH(s * 2.6f) * 0.55f, s * 2.6f, ui::font::Bold, W, ui::Align::Center);
    }
    if (a == Chirp && ChirpUnread() > 0) {  // mentions you haven't seen
        Dot(x + w - s * 0.05f * kX, y + s * 0.04f, s * 0.15f, A({255, 59, 48, 255}, al));
        Txt(Fmt("%d", std::min(99, ChirpUnread())), x + w - s * 0.05f * kX, y + s * 0.04f - TxtH(s * 2.6f) * 0.55f, s * 2.6f, ui::font::Bold, W, ui::Align::Center);
    }
    if (a == PlugBook && !g.orders.empty()) {
        Dot(x + w - s * 0.05f * kX, y + s * 0.04f, s * 0.15f, A({255, 59, 48, 255}, al));
        Txt(Fmt("%d", static_cast<int>(g.orders.size())), x + w - s * 0.05f * kX, y + s * 0.04f - TxtH(s * 2.6f) * 0.55f, s * 2.6f, ui::font::Bold, W, ui::Align::Center);
    }
}

// ---- screens -------------------------------------------------------------------------------------------
struct Scr { float x, y, w, h; };
float g_sr = 0.02f;  // the screen's corner radius this frame (set in Draw): app headers round with it
// A colour band across the top of an app: rounded like the screen at the top, square at the bottom, so its corners
// never poke out past the phone's rounded glass. Opaque colours only (the two pieces overlap).
void TopGrad(const Scr& s, float h, ui::Color a, ui::Color b) {
    const float r = std::min(g_sr, h * 0.5f);
    const float t = h > 0 ? r / h : 0.0f;
    auto mix = [&](std::uint8_t x, std::uint8_t y) { return static_cast<std::uint8_t>(x + (y - x) * t); };
    const ui::Color m{mix(a.r, b.r), mix(a.g, b.g), mix(a.b, b.b), mix(a.a, b.a)};
    Grad(s.x, s.y, s.w, h, r, a, b);
    Grad(s.x, s.y + r, s.w, h - r, 0, m, b);
}
// The app content area: under the large title, above the hint line.
Scr Body(const Scr& s) { return {s.x + s.w * 0.04f, s.y + s.h * 0.17f, s.w * 0.92f, s.h * (0.92f - 0.17f)}; }
// How many rows of height rh fit between y and the bottom of the body.
int RowsFit(const Scr& s, float y, float rh) { const Scr b = Body(s); return std::max(1, static_cast<int>((b.y + b.h - y) / rh + 0.001f)); }
void ClipBody(const Scr& s) { const Scr b = Body(s); Clip(s.x, b.y - s.h * 0.02f, s.w, b.h + s.h * 0.02f); }
// Heat where you stand: the block's area heat, or your own heat, whichever is higher (0..100).
int LocalHeat() {
    const int t = corner::TurfAt(g_set, g_pos.x, g_pos.y);
    const int area = t >= 0 && t < static_cast<int>(g_life.areaHeat.size()) ? g_life.areaHeat[static_cast<std::size_t>(t)] : 0;
    return std::clamp(std::max(area, static_cast<int>(g_life.heat)), 0, 100);
}
bool CopsNear() { return g.wanted > 0 || LocalHeat() >= 60; }
void StatusBar(const Scr& s, ui::Color c) {
    SYSTEMTIME st; GetLocalTime(&st);
    if (CopsNear()) Grad(s.x, s.y, s.w, s.h * 0.07f, g_sr, {255, 40, 40, 90}, {255, 40, 40, 0});  // red tint up top
    Txt(Fmt("%d:%02d", st.wHour % 12 == 0 ? 12 : st.wHour % 12, st.wMinute), s.x + s.w * 0.17f, s.y + s.h * 0.018f, s.h * 0.30f, ui::font::Bold, c, ui::Align::Center);
    const float bx = s.x + s.w * 0.70f, by = s.y + s.h * 0.042f;
    const int bars = std::clamp(4 - LocalHeat() / 22, 0, 4);  // signal drops as the heat rises
    for (int i = 0; i < 4; ++i) {
        const float hh = s.h * (0.007f + i * 0.0035f);
        Fill(bx + i * s.h * 0.0045f, by - hh, s.h * 0.003f, hh, 0, i < bars ? c : ui::Color{c.r, c.g, c.b, 70});
    }
    Txt(bars == 0 ? "SOS" : "5G", bx + s.h * 0.022f, s.y + s.h * 0.021f, s.h * 0.24f, ui::font::Bold, c);
    const float tx = s.x + s.w * 0.86f;
    Line(tx, s.y + s.h * 0.024f, s.h * 0.024f, s.h * 0.018f, s.h * 0.005f, {c.r, c.g, c.b, 120}, 0.001f);
    Fill(tx + s.h * 0.002f, s.y + s.h * 0.026f, s.h * 0.017f, s.h * 0.014f, s.h * 0.003f, c);
}
void Wallpaper(const Scr& s, float r) {
    const auto& w = kWalls[g.wallpaper];
    Grad(s.x, s.y, s.w, s.h, r, w[0], w[1]);
    // soft light blobs for depth
    Dot(s.x + s.w * 0.2f, s.y + s.h * 0.25f, s.h * 0.22f, {255, 255, 255, 18});
    Dot(s.x + s.w * 0.85f, s.y + s.h * 0.7f, s.h * 0.28f, {0, 0, 0, 40});
    // ZoeLife logo, fit (never cropped): 88% of the screen width, true aspect via kX, a bit above middle, ~85% alpha.
    if (g_logo && g_logoRatio > 0.0f) {
        const float lw = s.w * 0.72f, lh = lw * g_logoRatio / kX;
        const float a = std::clamp(0.85f * g_fade, 0.0f, 1.0f);
        shvi::vi::DrawImage(g_logo, s.x + (s.w - lw) * 0.5f, s.y + s.h * 0.66f - lh * 0.5f, lw, lh,  // below the icon rows, above the page dot
                            0xFFFFFF00u | static_cast<std::uint32_t>(a * 255.0f));
    }
}
// Frosted glass: tint + top sheen + hairline rim + soft shadow.
void Glass(float x, float y, float w, float h, float r, float a = 1.0f, ui::Color tint = {255, 255, 255, 38}) {
    Shadow(x, y + h * 0.02f, w, h, r, {0, 0, 0, static_cast<std::uint8_t>(90 * a)}, h * 0.08f);
    Fill(x, y, w, h, r, {tint.r, tint.g, tint.b, static_cast<std::uint8_t>(tint.a * a)});
    Grad(x, y, w, h * 0.5f, r, {255, 255, 255, static_cast<std::uint8_t>(28 * a)}, {255, 255, 255, 0});
    Line(x, y, w, h, r, {255, 255, 255, static_cast<std::uint8_t>(55 * a)}, 0.0010f);
}
void LockScreen(const Scr& s, float r, float k) {
    const float off = -Ease(k) * s.h * 0.35f, al = 1.0f - Ease(k);
    if (al <= 0.01f) return;
    const float sv = g_fade; g_fade *= al;
    SYSTEMTIME st; GetLocalTime(&st);
    static const char* kDays[] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
    static const char* kMon[] = {"January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December"};
    TxtFit(Fmt("%s, %s %d", kDays[st.wDayOfWeek % 7], kMon[(st.wMonth + 11) % 12], st.wDay), s.x + s.w / 2, s.y + s.h * 0.11f + off, s.w * 0.9f, s.h * 0.34f, ui::font::Bold, {255, 255, 255, 220}, ui::Align::Center);
    TxtFit(Fmt("%d:%02d", st.wHour % 12 == 0 ? 12 : st.wHour % 12, st.wMinute), s.x + s.w / 2, s.y + s.h * 0.14f + off, s.w * 0.9f, s.h * 1.55f, ui::font::Display, {255, 255, 255, 235}, ui::Align::Center);
    if (CopsNear()) {  // red wash and a warning line under the clock
        const float pulse = 0.6f + 0.4f * std::sin(static_cast<float>(GetTickCount64() % 1400) / 1400.0f * 6.283f);
        Grad(s.x, s.y, s.w, s.h * 0.5f, r, {200, 20, 20, static_cast<std::uint8_t>(90 * pulse)}, {200, 20, 20, 0});
        TxtFit(g.wanted > 0 ? Fmt("Cops nearby - wanted %d", g.wanted) : Fmt("Cops nearby - heat %d", LocalHeat()), s.x + s.w / 2, s.y + s.h * 0.355f + off, s.w * 0.9f,
            s.h * 0.22f, ui::font::Bold, {255, 90, 80, 255}, ui::Align::Center);
    }
    // notifications
    float ny = s.y + s.h * 0.42f + off;
    int shown = 0;
    for (auto it = g_inbox.rbegin(); it != g_inbox.rend() && shown < 3; ++it) {
        if (it->sender.rfind("You>", 0) == 0) continue;
        const float nh = s.h * 0.095f;
        Glass(s.x + s.w * 0.05f, ny, s.w * 0.90f, nh, s.h * 0.028f, 1.0f, {18, 18, 24, 225});  // dark card: readable on any wallpaper
        Icon(Messages, s.x + s.w * 0.08f, ny + nh * 0.22f, nh * 0.52f, 1.0f);
        const float tx = s.x + s.w * 0.08f + nh * 0.52f * kX + s.w * 0.04f, tw = s.w * 0.62f;
        Txt(Fit(it->sender, tw * 0.7f, s.h * 0.24f, ui::font::Bold), tx, ny + nh * 0.14f, s.h * 0.24f, ui::font::Bold, kWhite);
        TxtFit(it->when, s.x + s.w * 0.92f, ny + nh * 0.14f, s.w * 0.25f, s.h * 0.20f, ui::font::Regular, {225, 225, 232, 235}, ui::Align::Right);
        Txt(Fit(it->body, tw, s.h * 0.22f, ui::font::Regular), tx, ny + nh * 0.50f, s.h * 0.22f, ui::font::Regular, kWhite);
        ny += nh + s.h * 0.012f;
        ++shown;
    }
    // flashlight / camera glass buttons and the hint
    const float bs = s.h * 0.055f;
    Glass(s.x + s.w * 0.12f, s.y + s.h * 0.86f, bs * kX * 1.0f, bs, bs / 2, 1.0f, {0, 0, 0, 70});
    Glass(s.x + s.w * 0.88f - bs * kX, s.y + s.h * 0.86f, bs * kX, bs, bs / 2, 1.0f, {0, 0, 0, 70});
    const float pulse = 0.55f + 0.45f * std::sin(static_cast<float>(GetTickCount64() % 2000) / 2000.0f * 6.283f);
    TxtFit("A / ENTER TO UNLOCK", s.x + s.w / 2, s.y + s.h * 0.925f + off * 0.2f, s.w * 0.9f, s.h * 0.21f, ui::font::Regular, {255, 255, 255, static_cast<std::uint8_t>(200 * pulse)}, ui::Align::Center);
    (void)r;
    g_fade = sv;
}
void HomeScreen(const Scr& s, float k) {
    const auto apps = HomeApps();
    const float sv = g_fade; g_fade *= Ease(k);
    const int cols = 4;
    const float is = s.h * 0.085f, iw = is * kX;
    const float gapX = (s.w - cols * iw) / (cols + 1);
    const float top = s.y + s.h * 0.09f;
    const ULONGLONG now = GetTickCount64();
    for (std::size_t i = 0; i < apps.size(); ++i) {
        const int c = static_cast<int>(i) % cols, rr = static_cast<int>(i) / cols;
        float x = s.x + gapX + c * (iw + gapX), y = top + rr * (is + s.h * 0.055f);
        const float in = Spring(k * 1.3f - static_cast<float>(i) * 0.03f);  // icons settle in one after another
        const float sc = 0.6f + 0.4f * in;
        const bool sel = static_cast<int>(i) == g.sel;
        float lift = sel ? 1.10f + 0.02f * std::sin(static_cast<float>(now % 1200) / 1200.0f * 6.283f) : 1.0f;
        if (sel && g.popAt && now - g.popAt < 180) lift *= 1.0f - 0.15f * std::sin(static_cast<float>(now - g.popAt) / 180.0f * 3.1416f);  // press pop
        const float ss = is * sc * lift;
        const float xx = x + (iw - ss * kX) / 2, yy = y + (is - ss) / 2;
        if (sel) Shadow(xx, yy, ss * kX, ss, ss * 0.225f, {255, 255, 255, 90}, ss * 0.10f);
        const int a = apps[i];
        const bool installing = g.installing == a && now < g.installUntil;
        Icon(a, xx, yy, ss, kApps[a].soon ? 0.5f : 1.0f);
        if (installing) {
            Fill(xx, yy, ss * kX, ss, ss * 0.225f, {0, 0, 0, 140});
            const float pr = 1.0f - static_cast<float>(g.installUntil - now) / 2200.0f;
            Ring(xx + ss * kX / 2, yy + ss / 2, ss * 0.22f, {255, 255, 255, 80}, ss * 0.05f);
            Dot(xx + ss * kX / 2, yy + ss / 2, ss * 0.18f * pr, {255, 255, 255, 220});
        }
        if (g_textSize > 0) Txt(Fit(kApps[a].name, iw + gapX * 0.8f, s.h * 0.19f, ui::font::Regular), x + iw / 2, y + is + s.h * 0.006f, s.h * 0.19f, ui::font::Regular,
                                {255, 255, 255, 235}, ui::Align::Center);
        if (sel) { g.iconRect[0] = xx; g.iconRect[1] = yy; g.iconRect[2] = ss * kX; g.iconRect[3] = ss; }
    }
    // dock (glass) with a page dot above it
    const float dh = s.h * 0.115f, dy = s.y + s.h - dh - s.h * 0.025f;
    Glass(s.x + s.w * 0.035f, dy, s.w * 0.93f, dh, s.h * 0.045f, 1.0f, {255, 255, 255, 45});
    const int dockApps[4] = {Messages, Contacts, TrapPay, PlugBook};
    for (int i = 0; i < 4; ++i) Icon(dockApps[i], s.x + gapX + i * (iw + gapX), dy + (dh - is) / 2, is, 1.0f);
    Dot(s.x + s.w / 2, dy - s.h * 0.02f, s.h * 0.0045f, {255, 255, 255, 230});
    g_fade = sv;
}
// The selected-row highlight glides to its row (one highlight per frame; snaps after a page change).
struct Glider { float y = 0; ULONGLONG at = 0; } g_glide;
float Glide(float target) {
    const ULONGLONG now = GetTickCount64();
    const float dt = static_cast<float>(std::min<ULONGLONG>(now - g_glide.at, 100)) / 1000.0f;
    if (now - g_glide.at > 150 || std::fabs(target - g_glide.y) > 0.25f) g_glide.y = target;
    else g_glide.y += (target - g_glide.y) * std::min(1.0f, dt * 16.0f);
    g_glide.at = now;
    return g_glide.y;
}
// Grouped list row (iOS settings style). Returns the y below it.
float Row(const Scr& s, float y, int i, int sel, const std::string& title, const std::string& value, ui::Color dot, int nRows, bool chevron = true) {
    const float rh = s.h * 0.062f, x = s.x + s.w * 0.04f, w = s.w * 0.92f;
    const float r = s.h * 0.022f;
    const bool first = i == 0, last = i == nRows - 1;
    // rounded only at the group's ends: draw the full rounded group piece by piece
    if (first && last) Fill(x, y, w, rh, r, kRow);
    else if (first) { Fill(x, y, w, rh, r, kRow); Fill(x, y + rh / 2, w, rh / 2, 0, kRow); }
    else if (last) { Fill(x, y, w, rh, r, kRow); Fill(x, y, w, rh / 2, 0, kRow); }
    else Fill(x, y, w, rh, 0, kRow);
    if (i == sel) Fill(x, Glide(y), w, rh, r * 0.6f, {255, 255, 255, 30});
    float tx = x + w * 0.05f;
    if (dot.a) { Fill(tx, y + rh * 0.2f, rh * 0.6f * kX, rh * 0.6f, rh * 0.14f, dot); tx += rh * 0.6f * kX + w * 0.04f; }
    const float sc = s.h * 0.225f;
    Txt(Fit(title, w * 0.62f, sc, ui::font::Regular), tx, y + (rh - TxtH(sc)) / 2 - rh * 0.05f, sc, ui::font::Regular, kWhite);
    if (!value.empty()) Txt(Fit(value, w * 0.40f, sc * 0.92f, ui::font::Regular), x + w * (chevron ? 0.90f : 0.95f), y + (rh - TxtH(sc)) / 2 - rh * 0.05f, sc * 0.92f, ui::font::Regular, kGreyT, ui::Align::Right);
    if (chevron) Txt(">", x + w * 0.96f, y + (rh - TxtH(sc)) / 2 - rh * 0.07f, sc, ui::font::Bold, {90, 90, 96, 255}, ui::Align::Center);
    if (!last) Fill(tx, y + rh - 0.0007f, x + w - tx, 0.0007f, 0, kSep);
    return y + rh;
}
float Title(const Scr& s, const std::string& t, bool backArrow, const std::string& backName = "") {
    if (backArrow) TxtFit("< " + backName, s.x + s.w * 0.04f, s.y + s.h * 0.065f, s.w * 0.92f, s.h * 0.23f, ui::font::Regular, kBlue);
    TxtFit(t, s.x + s.w * 0.05f, s.y + s.h * 0.095f, s.w * 0.90f, s.h * 0.55f, ui::font::Display, kWhite);
    return s.y + s.h * 0.17f;
}
// Word-wraps s into at most two lines of width w (the second cut with "..." if it still runs over).
std::pair<std::string, std::string> TwoLines(const std::string& s, float w, float sc, int f) {
    if (TxtW(s, sc, f) <= w) return {s, std::string()};
    std::size_t cut = 0;
    for (std::size_t i = s.find(' '); i != std::string::npos; i = s.find(' ', i + 1)) {
        if (TxtW(s.substr(0, i), sc, f) > w) break;
        cut = i;
    }
    if (cut == 0) return {Fit(s, w, sc, f), std::string()};
    return {s.substr(0, cut), Fit(s.substr(cut + 1), w, sc, f)};
}
// Scrolls rows so the selected one stays on screen.
int FirstRow(int sel, int n, int fits) { return std::clamp(sel - fits / 2, 0, std::max(0, n - fits)); }
void Hint(const Scr& s, const std::string& h) {
    const float sc = s.h * 0.21f * HS();  // Settings > Hint Text Size; bold and bright so it reads
    TxtFit(Caps(h), s.x + s.w / 2, s.y + s.h * 0.952f - TxtH(sc), s.w * 0.94f, sc, ui::font::Bold, {235, 235, 240, 235}, ui::Align::Center);
}

void AppMessages(const Scr& s) {
    const auto th = Threads();
    if (g.page == 0) {
        float y = Title(s, "Messages", false);
        if (th.empty()) { TxtFit("No messages yet.", s.x + s.w / 2, y + s.h * 0.2f, s.w * 0.9f, s.h * 0.24f, ui::font::Regular, kGreyT, ui::Align::Center); return; }
        const int fits = RowsFit(s, y, s.h * 0.08f), f0 = FirstRow(g.row, static_cast<int>(th.size()), fits);
        for (int i = f0; i < std::min<int>(static_cast<int>(th.size()), f0 + fits); ++i) {
            const float rh = s.h * 0.08f, x = s.x + s.w * 0.04f;
            if (i == g.row) Fill(x, Glide(y), s.w * 0.92f, rh, s.h * 0.02f, {255, 255, 255, 26});
            const ui::Color c = SenderColor(th[static_cast<std::size_t>(i)].who);
            Grad(x + s.w * 0.02f, y + rh * 0.12f, rh * 0.76f * kX, rh * 0.76f, rh * 0.38f, c, {static_cast<std::uint8_t>(c.r / 2), static_cast<std::uint8_t>(c.g / 2), static_cast<std::uint8_t>(c.b / 2), 255});
            Txt(th[static_cast<std::size_t>(i)].who.substr(0, 1), x + s.w * 0.02f + rh * 0.38f * kX, y + rh * 0.2f, s.h * 0.30f, ui::font::Bold, kWhite, ui::Align::Center);
            const float tx = x + s.w * 0.06f + rh * 0.76f * kX;
            Txt(Fit(th[static_cast<std::size_t>(i)].who, s.w * 0.6f, s.h * 0.24f, ui::font::Bold), tx, y + rh * 0.1f, s.h * 0.24f, ui::font::Bold, kWhite);
            Txt(Fit(th[static_cast<std::size_t>(i)].last, s.w * 0.66f, s.h * 0.20f, ui::font::Regular), tx, y + rh * 0.5f, s.h * 0.20f, ui::font::Regular, kGreyT);
            Fill(tx, y + rh - 0.0007f, s.x + s.w * 0.96f - tx, 0.0007f, 0, kSep);
            y += rh;
        }
        Hint(s, "A open   B home");
        return;
    }
    for (std::size_t i = 0; i < th.size(); ++i) if (th[i].who == g.thread) g.arg = static_cast<int>(i);  // follow the thread as texts land
    if (g.arg < 0 || g.arg >= static_cast<int>(th.size())) { g.page = 0; return; }
    const std::string who = th[static_cast<std::size_t>(g.arg)].who;
    // header: glass bar with avatar
    const float hh = s.h * 0.13f;
    Txt("<", s.x + s.w * 0.05f, s.y + s.h * 0.06f, s.h * 0.4f, ui::font::Regular, kBlue);
    const ui::Color c = SenderColor(who);
    const float av = s.h * 0.05f;
    Dot(s.x + s.w / 2, s.y + s.h * 0.075f, av / 2, c);
    Txt(who.substr(0, 1), s.x + s.w / 2, s.y + s.h * 0.075f - TxtH(s.h * 0.26f) * 0.55f, s.h * 0.26f, ui::font::Bold, kWhite, ui::Align::Center);
    Txt(Fit(who, s.w * 0.8f, s.h * 0.19f, ui::font::Regular), s.x + s.w / 2, s.y + s.h * 0.105f, s.h * 0.19f, ui::font::Regular, kWhite, ui::Align::Center);
    Fill(s.x, s.y + hh, s.w, 0.0007f, 0, kSep);
    // bubbles from the bottom up
    std::vector<const InboxMsg*> msgs;
    for (const auto& m : g_inbox) if (m.sender == who || m.sender == "You>" + who) msgs.push_back(&m);
    const float inputY = s.y + s.h * 0.88f;
    float y = inputY - s.h * 0.015f;
    const float sc = s.h * 0.25f, lh = TxtH(sc) * 1.08f, pad = s.h * 0.012f, maxW = s.w * 0.78f;  // big enough to read at a glance
    Clip(s.x, s.y + hh, s.w, inputY - s.y - hh);
    for (auto it = msgs.rbegin(); it != msgs.rend() && y > s.y + hh; ++it) {
        const bool mine = (*it)->sender.rfind("You>", 0) == 0;
        ui::Color dummy{};
        auto lines = ToastLines((*it)->body, maxW - 2 * pad * kX * 1.6f, sc, &dummy);
        if (lines.size() > 6) lines.resize(6);
        float tw = 0;
        for (auto& l : lines) { l = Fit(l, maxW - 2 * pad * kX * 1.6f, sc, ui::font::Regular); tw = std::max(tw, TxtW(l, sc, ui::font::Regular)); }
        const float bw = tw + 2 * pad * kX * 1.6f, bh = lines.size() * lh + 2 * pad;
        y -= bh;
        const float bx = mine ? s.x + s.w * 0.96f - bw : s.x + s.w * 0.04f;
        if (mine) Grad(bx, y, bw, bh, s.h * 0.022f, {40, 150, 255, 255}, {10, 110, 240, 255});
        else Fill(bx, y, bw, bh, s.h * 0.022f, {44, 44, 46, 255});
        for (std::size_t i = 0; i < lines.size(); ++i) Txt(lines[i], bx + pad * kX * 1.6f, y + pad * 0.8f + i * lh, sc, ui::font::Regular, kWhite);
        y -= s.h * 0.01f;
    }
    Unclip();
    // haggling: a client's open order gets Accept / Counter / Ghost above the input
    const int hagIdx = g.page == 1 ? HaggleOrder(who) : -1;
    if (hagIdx >= 0) {
        const char* kH[3] = {"Accept", "Counter +15%", "Ghost"};
        const ui::Color kHc[3] = {kGreen, kOrange, kRedC};
        const float pw = s.w * 0.29f, ph = s.h * 0.045f, py = inputY - ph - s.h * 0.012f;
        Fill(s.x, py - s.h * 0.008f, s.w, ph + s.h * 0.016f, 0, {0, 0, 0, 200});
        for (int i = 0; i < 3; ++i) {
            const float px = s.x + s.w * 0.035f + i * (pw + s.w * 0.02f);
            const bool on = i == std::clamp(g.hag, 0, 2);
            Fill(px, py, pw, ph, ph / 2, on ? kHc[i] : ui::Color{44, 44, 46, 255});
            TxtFit(kH[i], px + pw / 2, py + ph * 0.18f, pw * 0.9f, s.h * 0.18f, ui::font::Bold, kWhite, ui::Align::Center);
        }
    }
    // input pill
    Line(s.x + s.w * 0.04f, inputY, s.w * 0.92f, s.h * 0.05f, s.h * 0.025f, {80, 80, 86, 255}, 0.0009f);
    Txt("Text Message", s.x + s.w * 0.08f, inputY + s.h * 0.012f, s.h * 0.2f, ui::font::Regular, {110, 110, 116, 255});
    Dot(s.x + s.w * 0.90f, inputY + s.h * 0.025f, s.h * 0.018f, kBlue);
    Txt("^", s.x + s.w * 0.90f, inputY + s.h * 0.012f, s.h * 0.2f, ui::font::Bold, kWhite, ui::Align::Center);
    if (g.page == 2) {  // quick replies: a glass sheet sliding up
        const float sh = s.h * 0.40f, sy = s.y + s.h - sh;
        Glass(s.x + s.w * 0.02f, sy, s.w * 0.96f, sh - s.h * 0.01f, s.h * 0.04f, 1.0f, {30, 30, 34, 230});
        TxtFit("Quick reply", s.x + s.w / 2, sy + s.h * 0.015f, s.w * 0.9f, s.h * 0.22f, ui::font::Bold, kWhite, ui::Align::Center);
        float ry = sy + s.h * 0.055f;
        const auto ro = ReplyOpts(who);
        const int n = static_cast<int>(ro.size()), fits = 5, f0 = FirstRow(g.row, n, fits);
        bool reup = false;
        for (int i = f0; i < std::min(n, f0 + fits); ++i) {
            const auto& r = ro[static_cast<std::size_t>(i)];
            reup = reup || (i == g.row && r.id == RReup);
            ry = Row(s, ry, i - f0, g.row - f0, r.id == RReup ? "< " + r.text + " >" : r.text, r.sub, {}, std::min(fits, n - f0), false);
        }
        if (reup) Hint(s, "Left/Right amount   A send   B back");
    } else Hint(s, hagIdx >= 0 ? "Left/Right pick   A answer   B back" : "A reply   B back");
}
void AppContacts(const Scr& s) {
    const auto cl = ContactList();
    if (g.page == 0) {
        float y = Title(s, "Contacts", false);
        const int fits = RowsFit(s, y, s.h * 0.062f), f0 = FirstRow(g.row, static_cast<int>(cl.size()), fits);
        for (int i = f0; i < std::min<int>(static_cast<int>(cl.size()), f0 + fits); ++i)
            y = Row(s, y, i - f0, g.row - f0, cl[static_cast<std::size_t>(i)].name, cl[static_cast<std::size_t>(i)].kind == 3 ? "client" : "", SenderColor(cl[static_cast<std::size_t>(i)].name), std::min<int>(fits, static_cast<int>(cl.size()) - f0));
        Hint(s, "A open   B home");
        return;
    }
    if (g.arg < 0 || g.arg >= static_cast<int>(cl.size())) { g.page = 0; return; }
    const auto& c = cl[static_cast<std::size_t>(g.arg)];
    Txt("< Contacts", s.x + s.w * 0.04f, s.y + s.h * 0.065f, s.h * 0.23f, ui::font::Regular, kBlue);
    const ui::Color col = SenderColor(c.name);
    const float av = s.h * 0.15f;
    Shadow(s.x + s.w / 2 - av * kX / 2, s.y + s.h * 0.12f, av * kX, av, av / 2, {0, 0, 0, 120}, av * 0.12f);
    Dot(s.x + s.w / 2, s.y + s.h * 0.12f + av / 2, av / 2, col);
    Grad(s.x + s.w / 2 - av * kX / 2, s.y + s.h * 0.12f, av * kX, av * 0.5f, av / 2, {255, 255, 255, 60}, {255, 255, 255, 0});
    Txt(c.name.substr(0, 1), s.x + s.w / 2, s.y + s.h * 0.12f + av / 2 - TxtH(s.h * 0.8f) * 0.55f, s.h * 0.8f, ui::font::Display, kWhite, ui::Align::Center);
    TxtFit(c.name, s.x + s.w / 2, s.y + s.h * 0.29f, s.w * 0.9f, s.h * 0.42f, ui::font::Bold, kWhite, ui::Align::Center);
    Txt(Fit(c.sub, s.w * 0.9f, s.h * 0.2f, ui::font::Regular), s.x + s.w / 2, s.y + s.h * 0.35f, s.h * 0.2f, ui::font::Regular, kGreyT, ui::Align::Center);
    // three glass action buttons
    const char* kAct[3] = {"call", "message", "GPS"};
    const ui::Color kCol[3] = {kGreen, kBlue, kOrange};
    const float bw = s.w * 0.26f, bh = s.h * 0.085f, by = s.y + s.h * 0.41f;
    for (int i = 0; i < 3; ++i) {
        const float bx = s.x + s.w * 0.06f + i * (bw + s.w * 0.04f);
        const bool dim = i == 2 && !c.hasAt;
        Glass(bx, by, bw, bh, s.h * 0.022f, dim ? 0.4f : 1.0f, i == g.row ? ui::Color{kCol[i].r, kCol[i].g, kCol[i].b, 110} : ui::Color{255, 255, 255, 30});
        Dot(bx + bw / 2, by + bh * 0.36f, bh * 0.16f, dim ? ui::Color{90, 90, 90, 255} : kCol[i]);
        TxtFit(kAct[i], bx + bw / 2, by + bh * 0.58f, bw * 0.9f, s.h * 0.18f, ui::font::Regular, dim ? kGreyT : kWhite, ui::Align::Center);
    }
    if (g.row > 2) g.row = 2;
    Hint(s, "Up/Down pick   A go   B back");
}
void AppPlugBook(const Scr& s) {
    float y = Title(s, "PlugBook", false);
    // segmented control (glass), L1/R1 or Q/E
    const char* kTabs[3] = {"Orders", "Blast", "Clients"};
    const float tw = s.w * 0.92f, tx = s.x + s.w * 0.04f, th = s.h * 0.045f;
    Fill(tx, y - s.h * 0.01f, tw, th, th / 2, {44, 44, 48, 255});
    static float knob = 0;
    knob += (static_cast<float>(g.tab) - knob) * 0.25f;
    Shadow(tx + tw / 3 * knob + s.w * 0.005f, y - s.h * 0.007f, tw / 3 - s.w * 0.01f, th - s.h * 0.006f, th / 2, {0, 0, 0, 80}, s.h * 0.008f);
    Fill(tx + tw / 3 * knob + s.w * 0.005f, y - s.h * 0.007f, tw / 3 - s.w * 0.01f, th - s.h * 0.006f, th / 2, {99, 99, 102, 255});
    for (int i = 0; i < 3; ++i) TxtFit(kTabs[i], tx + tw / 6 + i * tw / 3, y - s.h * 0.001f, tw / 3 * 0.88f, s.h * 0.2f, g.tab == i ? ui::font::Bold : ui::font::Regular, kWhite, ui::Align::Center);
    y += th + s.h * 0.015f;
    if (g.tab == 0) {
        if (g.orders.empty()) TxtFit("No orders. Blast your clients.", s.x + s.w / 2, y + s.h * 0.15f, s.w * 0.9f, s.h * 0.22f, ui::font::Regular, kGreyT, ui::Align::Center);
        const ULONGLONG now = GetTickCount64();
        const int n = static_cast<int>(g.orders.size()), fits = RowsFit(s, y, s.h * 0.062f), f0 = FirstRow(g.row, n, fits);
        for (int i = f0; i < std::min(n, f0 + fits); ++i) {
            const auto& o = g.orders[static_cast<std::size_t>(i)];
            const int left = static_cast<int>((o.until > now ? o.until - now : 0) / 1000);
            y = Row(s, y, i - f0, g.row - f0, Fit(o.who + ": " + (o.shoes ? std::string(kSneakers[o.shoe].name) : Fmt("%d %s", o.units, ProductName(o.product))), s.w * 0.55f, s.h * 0.225f, ui::font::Regular),
                    o.fee > 0 ? Fmt("%s %.1fmi %d:%02d", Money(o.pay).c_str(), o.miles, left / 60, left % 60) : Fmt("%s %d:%02d", Money(o.pay).c_str(), left / 60, left % 60),
                    kGreen, std::min(fits, n - f0));
        }
        if (!g.runners.empty()) TxtFit(Fmt("%d runner%s out", static_cast<int>(g.runners.size()), g.runners.size() == 1 ? "" : "s"), s.x + s.w / 2, s.y + s.h * 0.905f, s.w * 0.9f, s.h * 0.18f, ui::font::Regular, kGreen, ui::Align::Center);
        Hint(s, "A GPS   Y runner   X/Del turn down   L1/R1");
    } else if (g.tab == 1) {
        TxtFit(Fmt("%d clients. Heat from blasts: %d%%", static_cast<int>(g.clients.size()), g.blastHeat), s.x + s.w * 0.06f, y, s.w * 0.88f, s.h * 0.2f, ui::font::Regular, g.blastHeat > 50 ? kRedC : kGreyT);
        y += s.h * 0.04f;
        for (int i = 0; i < 5; ++i) y = Row(s, y, i, g.row, kBlasts[i], "", {191, 90, 242, 255}, 5);
        Hint(s, "A send to everyone   L1/R1 tabs");
    } else {
        if (g.clients.empty()) TxtFit("Sell on the corner: buyers save here.", s.x + s.w / 2, y + s.h * 0.15f, s.w * 0.9f, s.h * 0.22f, ui::font::Regular, kGreyT, ui::Align::Center);
        const int n = static_cast<int>(g.clients.size()), fits = RowsFit(s, y, s.h * 0.062f), f0 = FirstRow(g.row, n, fits);
        for (int i = f0; i < std::min(n, f0 + fits); ++i) {
            const auto& c = g.clients[static_cast<std::size_t>(i)];
            y = Row(s, y, i - f0, g.row - f0, c.name, Fmt("%s - %d", ProductName(c.product), c.deals), SenderColor(c.name), std::min(fits, n - f0), false);
        }
        Hint(s, "L1/R1 tabs");
    }
}
void AppTrapPay(const Scr& s) {
    // Cash App parody: green, huge balance
    TopGrad(s, s.h * 0.44f, {0, 214, 79, 255}, {0, 170, 60, 255});  // ends under the buttons (0.41): the chart sits on black
    Txt("TrapPay", s.x + s.w * 0.06f, s.y + s.h * 0.07f, s.h * 0.30f, ui::font::Bold, kWhite);
    TxtFit(Money(g.pay), s.x + s.w / 2, s.y + s.h * 0.16f, s.w * 0.88f, s.h * 1.1f, ui::font::Display, kWhite, ui::Align::Center);
    TxtFit(g.frozen ? Fmt("Locked for review: %d min", g.frozenMin) : g.pay > 10000 ? "Big balance: reviews happen" : "Dirty money, can't be robbed",
        s.x + s.w / 2, s.y + s.h * 0.27f, s.w * 0.9f, s.h * 0.2f, ui::font::Regular, {255, 255, 255, 220}, ui::Align::Center);
    const char* kB[2] = {"Cash Out (3%)", "Send to Yaz"};
    for (int i = 0; i < 2; ++i) {
        const float bx = s.x + s.w * 0.06f + i * s.w * 0.46f, bw = s.w * 0.42f, by = s.y + s.h * 0.34f, bh = s.h * 0.07f;
        Shadow(bx, by, bw, bh, bh / 2, {0, 0, 0, 70}, s.h * 0.01f);
        Fill(bx, by, bw, bh, bh / 2, i == g.row ? kWhite : ui::Color{255, 255, 255, 60});
        TxtFit(kB[i], bx + bw / 2, by + bh * 0.25f, bw * 0.9f, s.h * 0.21f, ui::font::Bold, i == g.row ? ui::Color{0, 170, 60, 255} : kWhite, ui::Align::Center);
    }
    {   // 7-day chart: in (green) and out (grey) per real day, today on the right
        const float cx = s.x + s.w * 0.06f, cw = s.w * 0.88f, cy = s.y + s.h * 0.505f, ch = s.h * 0.075f;  // label and bars below the green header (0.44)
        const int today = DayNum();
        long long mx = 1, wkIn = 0, wkOut = 0;
        for (int k = 0; k < 7; ++k) {
            const int d = today - 6 + k, sl = d % 7;
            if (g.dayKey[sl] != d) continue;
            mx = std::max({mx, g.dayIn[sl], g.dayOut[sl]}); wkIn += g.dayIn[sl]; wkOut += g.dayOut[sl];
        }
        TxtFit(Fmt("7 days: in %s  out %s", Money(wkIn).c_str(), Money(wkOut).c_str()), cx, cy - s.h * 0.035f, cw, s.h * 0.19f, ui::font::Bold, {255, 255, 255, 235});
        static const char* kD[7] = {"S", "M", "T", "W", "T", "F", "S"};
        const float slotW = cw / 7.0f, bw = slotW * 0.30f;
        for (int k = 0; k < 7; ++k) {
            const int d = today - 6 + k, sl = d % 7;
            const bool has = g.dayKey[sl] == d;
            const float hi = has ? ch * static_cast<float>(g.dayIn[sl]) / static_cast<float>(mx) : 0.0f;
            const float ho = has ? ch * static_cast<float>(g.dayOut[sl]) / static_cast<float>(mx) : 0.0f;
            const float bx = cx + k * slotW + slotW * 0.18f;
            Fill(bx, cy, bw * 2.1f, ch, s.h * 0.004f, {255, 255, 255, 10});
            if (hi > 0.001f) Grad(bx, cy + ch - hi, bw, hi, s.h * 0.004f, {90, 255, 140, 255}, {0, 170, 60, 255});
            if (ho > 0.001f) Grad(bx + bw * 1.1f, cy + ch - ho, bw, ho, s.h * 0.004f, {200, 200, 205, 255}, {120, 120, 126, 255});
            Txt(kD[(d + 1) % 7], bx + bw * 1.05f, cy + ch + s.h * 0.004f, s.h * 0.16f, k == 6 ? ui::font::Bold : ui::font::Regular, k == 6 ? kWhite : kGreyT, ui::Align::Center);
        }
    }
    float y = s.y + s.h * 0.625f;
    Txt("Activity", s.x + s.w * 0.06f, y, s.h * 0.26f, ui::font::Bold, kWhite);
    y += s.h * 0.05f;
    const std::size_t txRows = static_cast<std::size_t>(std::min(5, RowsFit(s, y, s.h * 0.042f)));
    for (std::size_t i = 0; i < g.tx.size() && i < txRows; ++i) {
        const std::string amt = (g.tx[i].amt >= 0 ? "+" : "-") + Money(g.tx[i].amt < 0 ? -g.tx[i].amt : g.tx[i].amt);
        const float aw = std::min(TxtW(amt, s.h * 0.21f, ui::font::Bold), s.w * 0.40f);
        TxtFit(g.tx[i].what, s.x + s.w * 0.06f, y, s.w * 0.84f - aw, s.h * 0.21f, ui::font::Regular, kWhite);
        TxtFit(amt, s.x + s.w * 0.94f, y, s.w * 0.40f, s.h * 0.21f, ui::font::Bold,
            g.tx[i].amt >= 0 ? kGreen : kGreyT, ui::Align::Right);
        y += s.h * 0.042f;
    }
    if (g.row > 1) g.row = 1;
    Hint(s, "Left/Right pick   A go   B home");
}
// Map view: world x,y fitted into a box, pulsing pins, you in blue. Up/Down picks a pin, A sets GPS.
void MapView(const Scr& s, float y) {
    const auto pins = Pins();
    const float bx = s.x + s.w * 0.04f, bw = s.w * 0.92f, by = y, bh = s.h * 0.56f;
    Fill(bx, by, bw, bh, s.h * 0.02f, {22, 30, 26, 255});
    for (int i = 1; i < 6; ++i) {  // a faint street grid
        Fill(bx + bw * i / 6.0f, by, 0.0007f, bh, 0, {255, 255, 255, 14});
        Fill(bx, by + bh * i / 6.0f, bw, 0.0007f, 0, {255, 255, 255, 14});
    }
    float x0 = g_pos.x, x1 = g_pos.x, y0 = g_pos.y, y1 = g_pos.y;
    for (const auto& p : pins) { x0 = std::min(x0, p.at.x); x1 = std::max(x1, p.at.x); y0 = std::min(y0, p.at.y); y1 = std::max(y1, p.at.y); }
    const float dx = std::max(200.0f, (x1 - x0) * 1.2f), dy = std::max(200.0f, (y1 - y0) * 1.2f);
    const float mx = (x0 + x1) / 2, my = (y0 + y1) / 2;
    const float sc = std::min((bw / kX) / dx, bh / dy);  // screen heights per world unit, same both ways
    auto px = [&](float wx) { return std::clamp(bx + bw / 2 + (wx - mx) * sc * kX, bx + 0.004f, bx + bw - 0.004f); };
    auto py = [&](float wy) { return std::clamp(by + bh / 2 - (wy - my) * sc, by + 0.006f, by + bh - 0.006f); };
    Clip(bx, by, bw, bh);
    const float t = static_cast<float>(GetTickCount64() % 1500) / 1500.0f;
    for (int i = 0; i < static_cast<int>(pins.size()); ++i) {
        const auto& p = pins[static_cast<std::size_t>(i)];
        const float cx = px(p.at.x), cy = py(p.at.y), rr = s.h * 0.008f;
        const bool sel = i == g.row;
        Ring(cx, cy, rr * (1.4f + 1.6f * t), {p.col.r, p.col.g, p.col.b, static_cast<std::uint8_t>(160 * (1 - t))}, 0.0012f);  // pulse
        Dot(cx, cy, sel ? rr * 1.5f : rr, p.col);
        if (sel) Ring(cx, cy, rr * 2.2f, kWhite, 0.0016f);
    }
    Dot(px(g_pos.x), py(g_pos.y), s.h * 0.009f, kWhite);
    Dot(px(g_pos.x), py(g_pos.y), s.h * 0.0065f, kBlue);
    Unclip();
    const float ly = by + bh + s.h * 0.015f;
    if (pins.empty()) TxtFit("No pins: take orders, hold blocks, scout spots (F3).", s.x + s.w / 2, ly, s.w * 0.9f, s.h * 0.19f, ui::font::Regular, kGreyT, ui::Align::Center);
    else if (g.row >= 0 && g.row < static_cast<int>(pins.size())) {
        const auto& p = pins[static_cast<std::size_t>(g.row)];
        Dot(s.x + s.w * 0.07f, ly + s.h * 0.012f, s.h * 0.008f, p.col);
        Txt(Fit(p.name, s.w * 0.52f, s.h * 0.21f, ui::font::Bold), s.x + s.w * 0.10f, ly, s.h * 0.21f, ui::font::Bold, kWhite);
        TxtFit(Where(p.at), s.x + s.w * 0.94f, ly, s.w * 0.30f, s.h * 0.19f, ui::font::Regular, kGreyT, ui::Align::Right);
        Txt(Fmt("%d of %d", g.row + 1, static_cast<int>(pins.size())), s.x + s.w / 2, ly + s.h * 0.04f, s.h * 0.17f, ui::font::Regular, kGreyT, ui::Align::Center);
    }
    Hint(s, "Up/Down pin   A GPS   L1/R1 list");
}
void AppMaps(const Scr& s) {
    float y = Title(s, "Maps", false);
    {   // List | Map
        const float tw = s.w * 0.5f, tx = s.x + s.w * 0.46f, th = s.h * 0.04f, ty = s.y + s.h * 0.105f;
        Fill(tx, ty, tw, th, th / 2, {44, 44, 48, 255});
        Fill(tx + (g.tab == 1 ? tw / 2 : 0) + s.w * 0.005f, ty + s.h * 0.003f, tw / 2 - s.w * 0.01f, th - s.h * 0.006f, th / 2, {99, 99, 102, 255});
        Txt("List", tx + tw / 4, ty + s.h * 0.004f, s.h * 0.18f, g.tab == 0 ? ui::font::Bold : ui::font::Regular, kWhite, ui::Align::Center);
        Txt("Map", tx + tw * 3 / 4, ty + s.h * 0.004f, s.h * 0.18f, g.tab == 1 ? ui::font::Bold : ui::font::Regular, kWhite, ui::Align::Center);
    }
    if (g.tab == 1) { MapView(s, y); return; }
    const auto p = Places();
    const int n = static_cast<int>(p.size()), fits = RowsFit(s, y, s.h * 0.062f), f0 = FirstRow(g.row, n, fits);
    for (int i = f0; i < std::min(n, f0 + fits); ++i)
        y = Row(s, y, i - f0, g.row - f0, p[static_cast<std::size_t>(i)].name, Where(p[static_cast<std::size_t>(i)].at), {255, 59, 48, 255}, std::min(fits, n - f0));
    Hint(s, "A set GPS   L1/R1 map   B home");
}
void AppSettings(const Scr& s) {
    float y = Title(s, "Settings", false);
    struct R { std::string t, v; ui::Color c; };
    const bool armed = g.burnArm && GetTickCount64() < g.burnArm;
    const R rows[10] = {{"Ringtone", RingName(g.ring), {255, 59, 48, 255}},
                       {"Text Tone", g_textTone[static_cast<std::size_t>(g.textTone)].name, {255, 59, 48, 255}},
                       {"Volume", Fmt("%d / 10", g.volume), {255, 59, 48, 255}},
                       {"Vibrate", g.vibrate ? "On" : "Off", {255, 59, 48, 255}},
                       {"Do Not Disturb", g.dnd ? "On" : "Off", {94, 92, 230, 255}},
                       {"Wallpaper", kWallNames[g.wallpaper], {50, 173, 230, 255}},
                       {"Phone & Text Size", Fmt("%d%%", g.size), {142, 142, 147, 255}},
                       {"Own ringtones", Fmt("%d in phone\\sounds", static_cast<int>(g_userWav.size())), {142, 142, 147, 255}},
                       {"Burn Phone", armed ? "Press A again" : Fmt("$1,500 - %dd old", DaysSinceBurn()), {255, 69, 58, 255}},
                       {"Scout pins on map", g.scoutPins ? "On" : "Off", {48, 209, 88, 255}}};
    Txt("SOUNDS & HAPTICS", s.x + s.w * 0.07f, y, s.h * 0.17f, ui::font::Regular, kGreyT);
    y += s.h * 0.03f;
    for (int i = 0; i < 5; ++i) y = Row(s, y, i, g.row, rows[i].t, rows[i].v, rows[i].c, 5);
    y += s.h * 0.02f;
    Txt("DISPLAY", s.x + s.w * 0.07f, y, s.h * 0.17f, ui::font::Regular, kGreyT);
    y += s.h * 0.03f;
    for (int i = 5; i < 8; ++i) y = Row(s, y, i - 5, g.row - 5, rows[i].t, rows[i].v, rows[i].c, 3);
    y += s.h * 0.02f;
    Txt("PRIVACY", s.x + s.w * 0.07f, y, s.h * 0.17f, ui::font::Regular, kGreyT);
    y += s.h * 0.03f;
    for (int i = 8; i < 10; ++i) y = Row(s, y, i - 8, g.row - 8, rows[i].t, rows[i].v, armed && i == 8 ? kRedC : rows[i].c, 2);
    // volume slider at the bottom (instead of the hint) when it's picked
    if (g.row == 2) {
        const float sx = s.x + s.w * 0.1f, sw = s.w * 0.8f, sy = s.y + s.h * 0.95f;
        Fill(sx, sy, sw, s.h * 0.008f, s.h * 0.004f, {80, 80, 86, 255});
        Fill(sx, sy, sw * g.volume / 10.0f, s.h * 0.008f, s.h * 0.004f, kWhite);
        Shadow(sx + sw * g.volume / 10.0f - s.h * 0.012f * kX, sy - s.h * 0.008f, s.h * 0.024f * kX, s.h * 0.024f, s.h * 0.012f, {0, 0, 0, 90}, s.h * 0.006f);
        Dot(sx + sw * g.volume / 10.0f, sy + s.h * 0.004f, s.h * 0.012f, kWhite);
    } else Hint(s, g.row == 8 ? "A twice to burn" : "Left/Right change   A preview");
}
void AppStore(const Scr& s) {
    float y = Title(s, "Trap Store", false);
    TxtFit("Apps for the life.", s.x + s.w * 0.05f, y - s.h * 0.01f, s.w * 0.9f, s.h * 0.2f, ui::font::Regular, kGreyT);
    y += s.h * 0.035f;
    for (int a = 7; a <= GigBook; ++a) {
        const int i = a - 7;
        const float rh = s.h * 0.095f, x = s.x + s.w * 0.04f;
        if (i == g.row) Fill(x, Glide(y), s.w * 0.92f, rh, s.h * 0.02f, {255, 255, 255, 26});
        Icon(a, x + s.w * 0.02f, y + rh * 0.12f, rh * 0.76f, 1.0f);
        const float tx = x + s.w * 0.06f + rh * 0.76f * kX;
        TxtFit(kApps[a].name, tx, y + rh * 0.14f, x + s.w * 0.68f - tx, s.h * 0.24f, ui::font::Bold, kWhite);
        static const char* kWhat[AppCount] = {"", "", "", "", "", "", "", "Your product, cash and shoes at a glance", "Drop tracks, count streams", "Clout, fans and beef", "Book club shows", "", ""};
        Txt(Fit(kWhat[a], std::min(s.w * 0.48f, x + s.w * 0.68f - tx), s.h * 0.18f, ui::font::Regular), tx, y + rh * 0.52f, s.h * 0.18f, ui::font::Regular, kGreyT);
        const bool have = g.installed[a] || kApps[a].builtIn;
        std::string btn = have ? "OPEN" : kApps[a].soon ? "SOON" : corner::Level(g_set) < kApps[a].level ? Fmt("LV %d", kApps[a].level) : kApps[a].price ? Money(kApps[a].price) : "GET";
        const float bw = s.w * 0.2f, bh = rh * 0.42f, bx = x + s.w * 0.9f - bw, by = y + (rh - bh) / 2;
        Fill(bx, by, bw, bh, bh / 2, have || kApps[a].soon ? ui::Color{58, 58, 60, 255} : kBlue);
        TxtFit(btn, bx + bw / 2, by + bh * 0.15f, bw * 0.88f, s.h * 0.19f, ui::font::Bold, kWhite, ui::Align::Center);
        y += rh;
    }
    Hint(s, "A get / open   B home");
}
void AppScout(const Scr& s) {
    if (g.page == 1) {
        float y = Title(s, "What is this?", false);
        Txt(Fit(g_scoutNew.area, s.w * 0.9f, s.h * 0.2f, ui::font::Regular), s.x + s.w * 0.05f, y - s.h * 0.012f, s.h * 0.2f, ui::font::Regular, kGreyT);
        y += s.h * 0.03f;
        const int fits = RowsFit(s, y, s.h * 0.062f), f0 = FirstRow(g.row, kScoutCats, fits);
        for (int i = f0; i < std::min(kScoutCats, f0 + fits); ++i) y = Row(s, y, i - f0, g.row - f0, kScoutCat[i], "", kScoutCol[i], std::min(fits, kScoutCats - f0), false);
        Hint(s, "A save   B cancel");
        return;
    }
    float y = Title(s, "Scout", false);
    if (g_scout.empty()) { TxtFit("Press F3 anywhere to mark a spot.", s.x + s.w / 2, y + s.h * 0.2f, s.w * 0.9f, s.h * 0.22f, ui::font::Regular, kGreyT, ui::Align::Center); return; }
    const int n = static_cast<int>(g_scout.size()), fits = RowsFit(s, y, s.h * 0.062f), f0 = FirstRow(g.row, n, fits);
    for (int i = f0; i < std::min(n, f0 + fits); ++i) {
        const auto& sp = g_scout[static_cast<std::size_t>(i)];
        y = Row(s, y, i - f0, g.row - f0, Fit(std::string(kScoutCat[sp.cat]) + " - " + sp.area, s.w * 0.55f, s.h * 0.225f, ui::font::Regular),
                Where(V(sp.x, sp.y, sp.z)), kScoutCol[sp.cat], std::min(fits, n - f0));
    }
    Hint(s, "A GPS   Y delete   F3 new spot");
}
// Clout: the rap hub. Your numbers, then a feed made from what you do.
void AppClout(const Scr& s) {
    TopGrad(s, s.h * 0.30f, {130, 60, 220, 255}, {250, 120, 50, 255});
    Txt("Clout", s.x + s.w * 0.06f, s.y + s.h * 0.07f, s.h * 0.45f, ui::font::Display, kWhite);
    auto big = [](long long v) { return v >= 1000000 ? Fmt("%.1fM", static_cast<double>(v) / 1e6) : v >= 1000 ? Fmt("%.1fK", static_cast<double>(v) / 1e3) : Fmt("%lld", v); };
    const char* kL[3] = {"followers", "likes", "clout"};
    const std::string kV[3] = {big(g.followers), big(g.likes), Fmt("%d", g.clout)};
    for (int i = 0; i < 3; ++i) {
        const float cx = s.x + s.w * (0.18f + static_cast<float>(i) * 0.32f);
        TxtFit(kV[i], cx, s.y + s.h * 0.15f, s.w * 0.30f, s.h * 0.40f, ui::font::Bold, kWhite, ui::Align::Center);
        TxtFit(kL[i], cx, s.y + s.h * 0.215f, s.w * 0.30f, s.h * 0.18f, ui::font::Regular, {255, 255, 255, 210}, ui::Align::Center);
    }
    TxtFit(Fmt("Orders pay +%d%% (1%% per 1K followers, max 15%%)", CloutPayPct()), s.x + s.w / 2, s.y + s.h * 0.26f, s.w * 0.92f, s.h * 0.17f, ui::font::Regular, kWhite, ui::Align::Center);
    float y = s.y + s.h * 0.32f;
    // The feed: two pinned posts that explain the app, your posts, then the city (NPCs) posting about the life.
    struct FeedPost { std::string who, text; int likes; ui::Color c; };
    std::vector<FeedPost> feed;
    feed.push_back({"Clout (pinned)", "Your street rep online. Sales, drop-offs and blocks post here by themselves.", 0, {255, 204, 0, 255}});
    feed.push_back({"Clout (pinned)", "Followers pay: +1% on every order per 1K, up to +15%.", 0, {255, 204, 0, 255}});
    for (const auto& p : g.posts) feed.push_back({"you", p.text, p.likes, {191, 90, 242, 255}});
    static const struct { const char* who; const char* text; int likes; } kNpc[] = {
        {"lil.dre305", "Southside block jumpin tonight. Pull up.", 412}, {"bebe.kicks", "Copped the Pandas. Who got size 9 Concords?", 238},
        {"tank_mob", "New plug in Little Cuba. Prices crazy right now.", 1290}, {"rayray", "Cops all over Ocean Dr, stay off the strip.", 566},
        {"yaz.money", "Wash day. DM me, don't text.", 93}, {"kayla.vice", "Club line around the block. Who performing?", 2041},
        {"smoke.bigloc", "If you ain't moving weight you ain't moving.", 877}, {"dre_quan", "Late night run. Back with the bag.", 3310},
        {"unknown_305", "San4San block don't play about turf.", 705}, {"marisol.g", "Who selling Yeezy Slides? Need glow green.", 154},
    };
    const int nNpc = static_cast<int>(sizeof(kNpc) / sizeof(kNpc[0])), start = DayNum() % nNpc;
    for (int k = 0; k < 6; ++k) { const auto& q = kNpc[(start + k) % nNpc]; feed.push_back({q.who, q.text, q.likes + (DayNum() * 37 + k * 11) % 200, {90, 200, 250, 255}}); }
    const int n = static_cast<int>(feed.size());
    g.row = std::clamp(g.row, 0, n - 1);
    const int fits = RowsFit(s, y, s.h * 0.095f), f0 = FirstRow(g.row, n, fits);
    for (int i = f0; i < std::min(n, f0 + fits); ++i) {
        const auto& p = feed[static_cast<std::size_t>(i)];
        const float rh = s.h * 0.095f, x = s.x + s.w * 0.04f;
        Fill(x, y + s.h * 0.004f, s.w * 0.92f, rh - s.h * 0.008f, s.h * 0.02f, i == g.row ? ui::Color{58, 58, 62, 255} : kRow);
        Dot(x + s.w * 0.07f, y + rh * 0.32f, s.h * 0.016f, p.c);
        Txt(Fit(p.who, s.w * 0.5f, s.h * 0.19f, ui::font::Bold), x + s.w * 0.12f, y + rh * 0.12f, s.h * 0.19f, ui::font::Bold, kWhite);
        Txt(Fit(p.text, s.w * 0.78f, s.h * 0.19f, ui::font::Regular), x + s.w * 0.12f, y + rh * 0.45f, s.h * 0.19f, ui::font::Regular, {230, 230, 235, 255});
        if (p.likes > 0) TxtFit(Fmt("%d likes", p.likes), x + s.w * 0.89f, y + rh * 0.12f, s.w * 0.35f, s.h * 0.17f, ui::font::Regular, kRedC, ui::Align::Right);
        y += rh;
    }
    Hint(s, "Up/Down scroll   B home");
}
void AppStash(const Scr& s) {
    float y = Title(s, "Stash", false);
    {   // scroll so the picked row (Up/Down) stays inside the body
        const float rh = s.h * 0.062f, gap = s.h * 0.02f;
        const int r = std::clamp(g.row, 0, kStashRows - 1);
        const float top = r * rh + (r >= corner::ProductCount ? gap : 0) + (r >= corner::ProductCount + 4 ? gap : 0);
        const float total = kStashRows * rh + 2 * gap, view = Body(s).y + Body(s).h - y;
        if (total > view) y -= std::clamp(top + rh - view, 0.0f, total - view);
    }
    ClipBody(s);
    const int nRows = corner::ProductCount;
    for (int p = 0; p < corner::ProductCount; ++p) y = Row(s, y, p, -1, g_set.rules[p].name, Fmt("%d", g_set.stash[p]), {52, 199, 89, 255}, nRows, false);
    y += s.h * 0.02f;
    y = Row(s, y, 0, -1, "Drug money", Money(g_set.earnings), {255, 214, 10, 255}, 4, false);
    y = Row(s, y, 1, -1, "Clean money", Money(g_life.clean), {48, 209, 88, 255}, 4, false);
    y = Row(s, y, 2, -1, "TrapPay", Money(g.pay), {0, 214, 79, 255}, 4, false);
    y = Row(s, y, 3, -1, "Yaz washing", Money(g_life.yazWash), {10, 132, 255, 255}, 4, false);
    int pairs = 0; for (int i = 0; i < kSneakerCount; ++i) pairs += g_life.shoes[i];
    y += s.h * 0.02f;
    Row(s, y, 0, -1, "Sneakers", Fmt("%d pairs", pairs), {255, 159, 10, 255}, 1, false);
    Unclip();
    Hint(s, "Up/Down scroll   B home");
}

// Phone height in screen heights. Everything inside is sized from it, so text and shapes scale together and
// stay sharp (vector shapes and real font sizes, nothing is a scaled picture).
float Height() { return std::min(0.95f, 0.62f * static_cast<float>(g.size) / 100.0f); }
float PhoneH() { return Height() * 0.968f; }
int BannerIcon(int kind) { return kind == 1 ? PlugBook : kind == 2 ? TrapPay : kind == 3 ? Chirp : Messages; }
std::string BannerTitle(const Banner& b) { return b.kind == 1 ? "New order: " + b.from : b.from; }
// Phone away: a small banner at the top right, and the quick-action wheel in the middle.
#include "corner_chirp.inc"
void ClosedOverlays(float right, ULONGLONG now) {
    const float sv = g_fade; g_fade = 1.0f;
    const float ph = PhoneH();
    if (!g.banners.empty() && g.bannerAt) {
        const Banner& bn = g.banners.front();
        const float t = static_cast<float>(now - g.bannerAt), T = static_cast<float>(kBannerMs);
        const float in = t < 350 ? Ease(t / 350.0f) : t > T - 300 ? 1.0f - Ease((t - (T - 300)) / 300.0f) : 1.0f;
        const float bh = ph * 0.095f, bw = bh * 6.0f * kX, bx = std::min(right, 0.99f) - bw, by = -bh + (0.02f + bh) * in;
        Glass(bx, by, bw, bh, bh * 0.35f, 1.0f, {30, 30, 34, 215});
        Icon(BannerIcon(bn.kind), bx + bw * 0.035f, by + bh * 0.18f, bh * 0.64f, 1.0f);
        const float tx = bx + bw * 0.05f + bh * 0.64f * kX;
        TxtFit(BannerTitle(bn), tx, by + bh * 0.10f, bx + bw * 0.96f - tx, ph * 0.20f, ui::font::Bold, kWhite);
        TxtFit(bn.body, tx, by + bh * 0.52f, bx + bw * 0.96f - tx, ph * 0.18f, ui::font::Regular, {230, 230, 235, 255});
    }
    if (g_wheel.up) {
        const float k = Ease(static_cast<float>(now - g_wheel.at) / 180.0f);
        const float cx = 0.5f, cy = 0.5f, R = ph * 0.217f * (0.7f + 0.3f * k);
        Dot(cx, cy, R * 1.25f, {0, 0, 0, static_cast<std::uint8_t>(110 * k)});
        Ring(cx, cy, R * 1.25f, {255, 255, 255, 50}, 0.0015f);
        const float ox[4] = {0, 1, 0, -1}, oy[4] = {-1, 0, 1, 0};
        const int icon[4] = {PlugBook, Contacts, TrapPay, Scout};
        for (int i = 0; i < 4; ++i) {
            const bool on = i == g_wheel.sel;
            const float h = ph * 0.125f, w = h * 1.47f * kX, Rx = std::min(R * kX, 0.48f - w / 2), px = cx + ox[i] * Rx, py = cy + oy[i] * R;
            Glass(px - w / 2, py - h / 2, w, h, h * 0.3f, k, on ? ui::Color{10, 132, 255, 170} : ui::Color{40, 40, 44, 200});
            Icon(icon[i], px - h * 0.32f * kX, py - h * 0.44f, h * 0.5f, k);
            TxtFit(kWheel[i], px, py + h * 0.10f, w * 0.9f, ph * 0.19f, on ? ui::font::Bold : ui::font::Regular, kWhite, ui::Align::Center);
        }
        TxtFit(Caps(g_wheel.src == 1 ? "Arrows pick, let go of Q" : "D-pad pick   A do it   B close"), cx, cy + R * 1.45f, 0.9f, ph * 0.21f * HS(), ui::font::Bold, {255, 255, 255, 240}, ui::Align::Center);
    }
    g_fade = sv;
}
// The screen's shape (kX = height / width) from the overlay back buffer, so the phone is never stretched
// (16:10, ultrawide, windowed, resized). An older core has no UI_SCREEN_SIZE: then the game window's client
// rect, a few times a second.
void UpdateAspect() {
    float k = 0;
    const std::uint32_t ss = shvi::vi::ScreenSize();
    const std::uint32_t sw = ss >> 16, sh = ss & 0xFFFFu;
    if (sw && sh) k = static_cast<float>(sh) / static_cast<float>(sw);
    else {
        static ULONGLONG at = 0;
        const ULONGLONG now = GetTickCount64();
        if (now < at) return;
        at = now + 250;
        HWND w = GetForegroundWindow();
        DWORD pid = 0;
        if (w) GetWindowThreadProcessId(w, &pid);
        RECT r{};
        if (pid == GetCurrentProcessId() && GetClientRect(w, &r) && r.right > 0 && r.bottom > 0)
            k = static_cast<float>(r.bottom) / static_cast<float>(r.right);
    }
    if (k > 0 && std::fabs(k - g_kX) > 0.0005f) { g_kX = k; Logf(Fmt("screen aspect %.4f (h/w), phone follows it", k)); }
}
// ---- the phone body and the frame -------------------------------------------------------------------------
void Draw(ui::Backend& b, float right) {
    g_b = &b;
    const ULONGLONG now = GetTickCount64();
    static ULONGLONG last = now;
    const float dt = static_cast<float>(std::min<ULONGLONG>(now - last, 100)) / 1000.0f;
    last = now;
    g.p += g.open ? dt / 0.40f : -dt / 0.30f;
    g.p = std::clamp(g.p, 0.0f, 1.0f);
    if (g.unlocking) { g.unlock += dt / 0.45f; if (g.unlock >= 1) { g.unlock = 1; g.unlocking = false; g.screen = 1; } }
    if (g.screen == 2) {
        if (g.appClosing) { g.appP -= dt / 0.32f; if (g.appP <= 0) { g.appP = 0; g.screen = 1; g.app = -1; g.appClosing = false; } }
        else g.appP = std::min(1.0f, g.appP + dt / 0.38f);
    }
    if (g.installing >= 0 && now >= g.installUntil) {
        g.installed[g.installing] = true;
        PlayTone(g_textTone[3], 1);
        Help(Fmt("%s installed.", kApps[g.installing].name), 2500);
        Logf(Fmt("installed %s", kApps[g.installing].name));
        g.installing = -1;
        Dirty();
    }
    if (g.callUntil && now >= g.callUntil) { g.callUntil = 0; Logf("call connected: " + g.calling); CallConnected(); }
    BannerStep(now);
    UpdateAspect();  // every frame, before anything is laid out
    if (g.p <= 0.5f) ClosedOverlays(right, now);  // banner top-right and the quick wheel, phone away
    if (g.p <= 0.0f) return;
    const float e = g.open ? Spring(g.p) : Ease(g.p);
    g_fade = std::clamp(g.p * 1.6f, 0.0f, 1.0f);
    const float ph = Height(), pw = ph * 0.4615f * kX;  // iPhone 19.5:9 at any size
    const float yUp = 0.975f - ph, yDown = 1.05f;
    const float x = right - pw, y = yDown + (yUp - yDown) * e;
    const float R = ph * 0.085f;
    // body: soft shadow, titanium band, buttons, bezel
    Shadow(x, y, pw, ph, R, {0, 0, 0, 160}, ph * 0.04f);
    Fill(x - pw * 0.012f, y + ph * 0.18f, pw * 0.024f, ph * 0.05f, 0.002f, {150, 150, 158, 255});
    Fill(x - pw * 0.012f, y + ph * 0.26f, pw * 0.024f, ph * 0.09f, 0.002f, {150, 150, 158, 255});
    Fill(x - pw * 0.012f, y + ph * 0.37f, pw * 0.024f, ph * 0.09f, 0.002f, {150, 150, 158, 255});
    Fill(x + pw - pw * 0.012f, y + ph * 0.28f, pw * 0.024f, ph * 0.13f, 0.002f, {150, 150, 158, 255});
    Grad(x, y, pw, ph, R, {200, 200, 208, 255}, {110, 110, 118, 255});
    Fill(x + pw * 0.012f, y + ph * 0.006f, pw * 0.976f, ph * 0.988f, R * 0.95f, {6, 6, 8, 255});
    const Scr s{x + pw * 0.035f, y + ph * 0.016f, pw * 0.93f, ph * 0.968f};
    const float sr = R * 0.82f;
    g_sr = sr;
    Clip(s.x, s.y, s.w, s.h);
    // screen contents
    if (g.screen == 2 || g.appP > 0) {
        if (g.appP < 0.999f) { Wallpaper(s, sr); HomeScreen(s, 1.0f - 0.5f * g.appP); }
        // the app grows out of its icon
        const float k = EaseIO(g.appP);
        const float ax = g.iconRect[0] + (s.x - g.iconRect[0]) * k, ay = g.iconRect[1] + (s.y - g.iconRect[1]) * k;
        const float aw = g.iconRect[2] + (s.w - g.iconRect[2]) * k, ah = g.iconRect[3] + (s.h - g.iconRect[3]) * k;
        Fill(ax, ay, aw, ah, sr * k + g.iconRect[3] * 0.225f * (1 - k), {0, 0, 0, 255});  // rounded like the screen, never square corners over the bezel
        if (k > 0.35f) {
            const float sv = g_fade; g_fade *= std::clamp((k - 0.35f) / 0.45f, 0.0f, 1.0f);
            Clip(ax, ay, aw, ah);
            Scr as = s;  // pages slide in on push / pop
            if (g.slideAt && now - g.slideAt < 280 && g.slideDir) as.x += static_cast<float>(g.slideDir) * s.w * (1.0f - Ease(static_cast<float>(now - g.slideAt) / 280.0f));
            switch (g.app) {
                case Messages: AppMessages(as); break;
                case Contacts: AppContacts(as); break;
                case PlugBook: AppPlugBook(as); break;
                case TrapPay: AppTrapPay(as); break;
                case Maps: AppMaps(as); break;
                case Settings: AppSettings(as); break;
                case Store: AppStore(as); break;
                case Stash: AppStash(as); break;
                case Scout: AppScout(as); break;
                case Clout: AppClout(as); break;
                case Chirp: AppChirp(as); break;
                default: break;
            }
            Unclip();
            g_fade = sv;
        } else if (g.app >= 0) Icon(g.app, ax, ay, ah, 1.0f - k / 0.35f);
        StatusBar(s, kWhite);
    } else {
        Wallpaper(s, sr);
        if (g.screen == 1 || g.unlocking) HomeScreen(s, g.screen == 1 ? 1.0f : g.unlock);
        if (g.screen == 0) LockScreen(s, sr, g.unlock);
        StatusBar(s, kWhite);
    }
    // a call: full-screen frosted sheet
    if (g.callUntil) {
        Fill(s.x, s.y, s.w, s.h, sr, {20, 20, 24, 235});
        const float pulse = static_cast<float>((now % 1000)) / 1000.0f;
        Ring(s.x + s.w / 2, s.y + s.h * 0.30f, s.h * (0.07f + 0.05f * pulse), {255, 255, 255, static_cast<std::uint8_t>(120 * (1 - pulse))}, 0.002f);
        Dot(s.x + s.w / 2, s.y + s.h * 0.30f, s.h * 0.07f, SenderColor(g.calling));
        Txt(g.calling.substr(0, 1), s.x + s.w / 2, s.y + s.h * 0.30f - TxtH(s.h * 0.6f) * 0.55f, s.h * 0.6f, ui::font::Display, kWhite, ui::Align::Center);
        Txt(g.calling, s.x + s.w / 2, s.y + s.h * 0.42f, s.h * 0.42f, ui::font::Bold, kWhite, ui::Align::Center);
        TxtFit("calling...", s.x + s.w / 2, s.y + s.h * 0.48f, s.w * 0.9f, s.h * 0.22f, ui::font::Regular, kGreyT, ui::Align::Center);
        Dot(s.x + s.w / 2, s.y + s.h * 0.82f, s.h * 0.045f, kRedC);
        TxtFit("B END", s.x + s.w / 2, s.y + s.h * 0.88f, s.w * 0.9f, s.h * 0.19f, ui::font::Regular, kWhite, ui::Align::Center);
    }
    // notifications: the queued glass banner drops from the island
    if (!g.banners.empty() && g.bannerAt) {
        const Banner& bn = g.banners.front();
        const float t = static_cast<float>(now - g.bannerAt), T = static_cast<float>(kBannerMs);
        const float in = t < 400 ? Spring(t / 400.0f) : t > T - 350 ? 1.0f - Ease((t - (T - 350)) / 350.0f) : 1.0f;
        const float bh = s.h * 0.12f, by = s.y - bh + (s.h * 0.055f + bh) * in;
        Glass(s.x + s.w * 0.03f, by, s.w * 0.94f, bh, s.h * 0.03f, 1.0f, {22, 22, 28, 240});
        Icon(BannerIcon(bn.kind), s.x + s.w * 0.06f, by + bh * 0.2f, bh * 0.45f, 1.0f);
        const float tx = s.x + s.w * 0.08f + bh * 0.45f * kX, tw = s.x + s.w * 0.94f - tx;
        Txt(Fit(BannerTitle(bn), tw * 0.85f, s.h * 0.22f, ui::font::Bold), tx, by + bh * 0.10f, s.h * 0.22f, ui::font::Bold, kWhite);
        {   // the text on two lines (word wrap), so it can be read without opening the app
            const auto two = TwoLines(bn.body, tw, s.h * 0.21f, ui::font::Regular);
            Txt(two.first, tx, by + bh * 0.40f, s.h * 0.21f, ui::font::Regular, kWhite);
            Txt(two.second, tx, by + bh * 0.40f + TxtH(s.h * 0.21f) * 1.05f, s.h * 0.21f, ui::font::Regular, kWhite);
        }
        if (g.banners.size() > 1) Txt(Fmt("+%d", static_cast<int>(g.banners.size()) - 1), s.x + s.w * 0.93f, by + bh * 0.14f, s.h * 0.18f, ui::font::Regular, kGreyT, ui::Align::Right);
    }
    // Dynamic Island: widens for a moment when something lands
    {
        const float t = g.islandAt ? static_cast<float>(now - g.islandAt) : 99999.0f;
        const float grow = t < 1800 ? (t < 300 ? Spring(t / 300.0f) : t > 1500 ? 1.0f - Ease((t - 1500) / 300.0f) : 1.0f) : 0.0f;
        const float iw = s.w * (0.32f + 0.30f * grow), ih = s.h * (0.040f + 0.012f * grow);
        Fill(s.x + (s.w - iw) / 2, s.y + s.h * 0.012f, iw, ih, ih / 2, {0, 0, 0, 255});
        if (grow > 0.5f) Dot(s.x + (s.w + iw) / 2 - ih * 0.5f * kX, s.y + s.h * 0.012f + ih / 2, ih * 0.22f, kGreen);
    }
    // home indicator
    Fill(s.x + s.w * 0.33f, s.y + s.h - s.h * 0.012f, s.w * 0.34f, s.h * 0.005f, s.h * 0.0025f, {255, 255, 255, 220});
    Unclip();
    // (the old top "sheen" was a short rounded rect: its curved bottom edge showed as a grey blob over apps; gone)
}

// ---- game-map pins for the phone's places: client drop-offs and scouted spots (Boobie, Yaz and the sneaker meet
// already have pins of their own; blocks are turf circles). Script-owner tick only, at most kPinMax, logged "blip:".
struct PhoneBlip { int h; std::string key; };
std::vector<PhoneBlip> g_pins;
constexpr std::size_t kPinMax = 30;  // the rest of the mod uses ~25: stays under ~60 in all
void PinsDrop() {
    for (auto& b : g_pins) { Log(("blip: remove " + b.key).c_str()); DropBlip(b.h); }
    g_pins.clear();
}
void PinsStep() {
    static ULONGLONG next = 0;
    const ULONGLONG now = GetTickCount64();
    if (now < next) return;
    next = now + 1000;
    if (!g_showBlips || !Has("BLIP_ADD_FOR_COORDS")) { if (!g_pins.empty() && shvi::script_owner_tick() == SHVI_OK) PinsDrop(); return; }
    struct Want { std::string key; int cat; Vec3 at; };
    std::vector<Want> want;
    // every client text pins its drop-off (Deal Focus used to hide them until you said yes)
    for (const auto& o : g.orders) if (want.size() < kPinMax) want.push_back({Fmt("order %s @ %.0f,%.0f", o.who.c_str(), o.at.x, o.at.y), kBcOrder, V(o.at.x, o.at.y, g_pos.z)});
    if (g.scoutPins && !g_blipFocus)
        for (const auto& sp : g_scout) if (want.size() < kPinMax) want.push_back({Fmt("scout %s @ %.1f,%.1f", kScoutCat[sp.cat], sp.x, sp.y), kBcScout, V(sp.x, sp.y, sp.z)});
    bool same = want.size() == g_pins.size();
    for (std::size_t i = 0; same && i < want.size(); ++i) same = want[i].key == g_pins[i].key;
    if (same) return;
    if (shvi::script_owner_tick() != SHVI_OK) { next = now; return; }  // try again next tick
    std::vector<PhoneBlip> keep;
    for (auto& b : g_pins) {  // keep the ones still wanted, drop the rest
        bool still = false;
        for (const auto& w : want) still = still || w.key == b.key;
        if (still) keep.push_back(b); else { Log(("blip: remove " + b.key).c_str()); DropBlip(b.h); }
    }
    std::vector<PhoneBlip> out;
    for (const auto& w : want) {
        auto it = std::find_if(keep.begin(), keep.end(), [&](const PhoneBlip& b) { return b.key == w.key; });
        if (it != keep.end()) { out.push_back(*it); keep.erase(it); continue; }
        const int h = BlipAddAt(w.cat, w.at);
        Log(Fmt("blip: add %s -> %d", w.key.c_str(), h).c_str());
        out.push_back({h, w.key});
    }
    for (auto& b : keep) { Log(("blip: remove dup " + b.key).c_str()); DropBlip(b.h); }  // two orders at the same spot
    g_pins = out;
}

}  // namespace ip

// ---- hooks the rest of the mod calls ---------------------------------------------------------------------------
void IPhoneInit() {
    ip::InitAudio(); ip::Load(); ip::ScoutLoad();
    // Map Icons > Apply redraws every pin: ours come back on the next step.
    auto prev = g_blipApplyHook;
    g_blipApplyHook = [prev] { if (prev) prev(); ip::PinsDrop(); };
}
// F3: catch the spot, open the phone on "What is this?".
void IPhoneScout(const Vec3& at, float heading, const std::string& area, unsigned interior) {
    SYSTEMTIME st; GetLocalTime(&st);
    ip::g_scoutNew = {0, at.x, at.y, at.z, heading, area, Fmt("%04d-%02d-%02d %02d:%02d:%02d", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond), interior};
    if ((g_menu && g_menu->IsOpen()) || g_inv.open) { ip::Logf("scout: F3 with the menu up; close it and press F3 again"); return; }
    ip::Open();
    ip::g.screen = 2; ip::g.unlock = 1; ip::g.app = ip::Scout; ip::g.appClosing = false; ip::g.appP = 0;
    ip::g.iconRect[0] = 0.9f; ip::g.iconRect[1] = 0.7f; ip::g.iconRect[2] = 0.02f; ip::g.iconRect[3] = 0.04f;  // grows from the middle of the phone
    ip::g.back.clear(); ip::g.back.push_back({0, 0}); ip::g.page = 1; ip::g.row = 0;
    ip::Logf(Fmt("scout: F3 at %.2f, %.2f, %.2f (%s)", at.x, at.y, at.z, area.c_str()));
}
bool IPhoneOpen() { return ip::g_openAtomic.load(); }
bool IPhoneWheelUp() { return ip::g_wheelAtomic.load(); }
void IPhoneQ(bool down) { ip::g_qHeld = down; }   // window thread: Q held / let go
void IPhoneWheelPad() { ip::g_wheelPad = true; }  // pad: D-pad Left held 0.4 s
void IPhoneToggle() { ip::g_toggle = true; }
void IPhoneKey(unsigned k) { ip::g_keys |= k; }
// Every frame on the script fiber.
void IPhoneStep() {
    {   // frame stalls: a long gap between script frames (the game hitched). Logged to match against audio crackle.
        static ULONGLONG lastFrame = 0, lastLog = 0;
        static int stalls = 0, worst = 0;
        const ULONGLONG t = GetTickCount64();
        if (lastFrame && t - lastFrame > 120) { ++stalls; worst = std::max(worst, static_cast<int>(t - lastFrame)); }
        lastFrame = t;
        if (stalls && t - lastLog > 10000) {
            lastLog = t;
            Log(Fmt("perf: %d frame stall(s) over 120 ms in the last 10 s, worst %d ms", stalls, worst).c_str());
            stalls = 0; worst = 0;
        }
    }
    {   // the pause menu / map (Start): the SDK has no IS_PAUSE_MENU_ACTIVE, but GET_GAME_TIMER stops while it's up.
        // Game clock frozen for 250 ms of real time = paused: put the phone and wheel away, drop every phone key.
        static int lastGt = 0; static ULONGLONG gtSince = 0; static bool paused = false;
        const ULONGLONG t = GetTickCount64();
        bool nowPaused = false;
        if (Has("GET_GAME_TIMER")) {
            const int gt = A::GET_GAME_TIMER();
            if (gt != lastGt || !gtSince) { lastGt = gt; gtSince = t; }
            nowPaused = t - gtSince >= 250;
        }
        // Wardrobe, clothing shops, cutscenes and other game menus take the player's control away: the D-pad is theirs
        // then too (the hotbar's "You're not hungry" / "Gun 1 of 2" popped up while browsing the wardrobe).
        static bool noControl = false; static ULONGLONG ctlOffSince = 0; static bool ctlTrusted = true; static int movingOff = 0;
        bool ctlOff = false;
        if (ctlTrusted && Has("IS_PLAYER_CONTROL_ON")) {
            const shvi_api* a = shvi::api();
            a->native_init(shvi::sdk::EngineHash("IS_PLAYER_CONTROL_ON"));
            a->native_push64(static_cast<std::uint32_t>(A::GET_PLAYER_INDEX()));
            const std::uint64_t* r = a->native_call();
            ctlOff = r && (*r & 0xFF) == 0;
            // The address is from VISE's table ("guide"), not proven here. "No control" while you walk or drive means
            // it reads wrong: never let it lock the mod's keys for good.
            if (ctlOff && Valid(g_me) && Has("GET_ENTITY_SPEED") && A::GET_ENTITY_SPEED(g_me) > 2.5f) {
                if (++movingOff > 90) { ctlTrusted = false; ctlOff = false; ip::Logf("IS_PLAYER_CONTROL_ON reads off while you move: ignored for this session"); }
            } else if (!ctlOff) movingOff = 0;
        }
        if (!ctlOff) ctlOffSince = 0;
        else if (!ctlOffSince) ctlOffSince = t;
        // Our own deal can take control (hand-off animation, skill check on D-pad Right): never block it then.
        const bool ourScene = ::g.buyer.state != BuyerState::None || (g_sc.active && g_sc.result == 0) || g_pitchUp;
        const bool nowNoControl = ctlOff && !ourScene && t - ctlOffSince >= 150;  // not a one-frame blip
        if (nowNoControl != noControl) { noControl = nowNoControl; ip::Logf(noControl ? "player control off (game menu, wardrobe or scene): phone away, input ignored" : "player control back"); }
        nowPaused = nowPaused || nowNoControl;
        g_gamePaused = nowPaused;
        if (nowPaused && g_menu && g_menu->IsOpen()) { g_menu->SetOpen(false); g_dirty = true; }  // F9 menu away too
        if (nowPaused != paused) { paused = nowPaused; ip::Logf(paused ? "pause menu up: phone away, input ignored" : "pause menu closed"); }
        if (paused) {
            ip::g_keys = 0; ip::g_toggle = false; ip::g_wheelPad = false;
            if (ip::g.open) ip::Close();
            if (ip::g_wheel.up) ip::WheelClose();
            return;
        }
    }
    if (ip::g_toggle.exchange(false)) {
        if ((g_menu && g_menu->IsOpen()) || g_inv.open) ip::Logf("not opened: the menu or inventory is up");
        else ip::Toggle();
    }
    if (ip::g.open && ((g_menu && g_menu->IsOpen()) || g_inv.open)) ip::Close();  // one at a time
    {   // wake up at home: once, a few seconds after the player first exists
        static ULONGLONG seen = 0; static bool done = false;
        if (!done && Valid(g_me)) {
            if (!seen) seen = GetTickCount64();
            else if (GetTickCount64() - seen > 4000) {
                done = true;
                if (g_life.homeSet && g_life.spawnHome && !A::IS_PED_IN_ANY_VEHICLE(g_me, false, false, false)) {
                    A::SET_ENTITY_COORDS(g_me, V(g_life.homeX, g_life.homeY, g_life.homeZ), false, false, false, false, 0.0f);
                    A::SET_ENTITY_HEADING(g_me, g_life.homeH);
                    Log(Fmt("corner: spawned at home %.1f, %.1f, %.1f", g_life.homeX, g_life.homeY, g_life.homeZ).c_str());
                    Help("Home. The stash house.", 2500);
                } else Log(Fmt("corner: home spawn skipped (set %d, on %d)", g_life.homeSet, g_life.spawnHome).c_str());
            }
        }
    }
    const ULONGLONG now = GetTickCount64();
    if (Valid(g_me) && Has("GET_PLAYER_WANTED_LEVEL")) ip::g.wanted = std::clamp(A::GET_PLAYER_WANTED_LEVEL(g_me), 0, 5);
    {   // quick-action wheel: only with the phone, menu and inventory all away
        const bool busy = ip::g.open || (g_menu && g_menu->IsOpen()) || g_inv.open;
        static ULONGLONG qSince = 0;
        const bool q = ip::g_qHeld.load();
        if (q && !qSince) qSince = now;
        if (!q) {
            if (qSince && ip::g_wheel.up && ip::g_wheel.src == 1) ip::WheelPick();  // let go of Q: do the pick
            qSince = 0;
        }
        if (q && qSince && !busy && !ip::g_wheel.up && now - qSince >= 400) ip::WheelOpen(1);
        if (ip::g_wheelPad.exchange(false) && !busy && !ip::g_wheel.up) ip::WheelOpen(2);
        if (ip::g_wheel.up && busy) { ip::WheelClose(); ip::Logf("wheel closed: something else opened"); }
    }
    ip::Input();
    ip::OrdersStep();
    ip::RumbleStep();
    ip::PinsStep();
    if (ip::g.dirty && now >= ip::g.saveAt) { ip::g.dirty = false; ip::g.saveAt = now + 2000; ip::Save(); }
    static ULONGLONG minute = now + 60000;
    if (now >= minute) { minute = now + 60000; ip::Minute(); }
    static ULONGLONG tail = 0;
    if (ip::g.open || ip::g_wheel.up) tail = now + 700;
    if ((ip::g.open || now < tail) && Has("DISABLE_CONTROL_ACTION")) {
        // Only the buttons the phone uses: walking, the camera, steering and throttle stay with you.
        static const std::uint32_t kBlock[] = {
            Joaat("INPUT_PHONE"), Joaat("INPUT_JUMP"), Joaat("INPUT_SPRINT"), Joaat("INPUT_ENTER"), Joaat("INPUT_ATTACK"), Joaat("INPUT_AIM"),
            Joaat("INPUT_MELEE_ATTACK"), Joaat("INPUT_MELEE_GRAPPLE"), Joaat("INPUT_LOOK_BEHIND"), Joaat("INPUT_DETONATE"), Joaat("INPUT_PICKUP"),
            Joaat("INPUT_INTERACT_LOCKON"), Joaat("INPUT_CONTEXT_A"), Joaat("INPUT_CONTEXT_B"), Joaat("INPUT_CONTEXT_RT"), Joaat("INPUT_OPEN_WHEEL_MENU"),
            Joaat("INPUT_REVEAL_HUD"), Joaat("INPUT_GAME_MENU_UP"), Joaat("INPUT_GAME_MENU_DOWN"), Joaat("INPUT_GAME_MENU_LEFT"),
            Joaat("INPUT_GAME_MENU_RIGHT"), Joaat("INPUT_GAME_MENU_ACCEPT"), Joaat("INPUT_GAME_MENU_CANCEL"), Joaat("INPUT_GAME_MENU_TAB_RIGHT"),
            Joaat("INPUT_VEH_HORN"), Joaat("INPUT_VEH_HANDBRAKE"), Joaat("INPUT_VEH_EXIT"), Joaat("INPUT_VEH_CAR_ATTACK"), Joaat("INPUT_VEH_PASSENGER_AIM"),
            // GTA V names (may do nothing here, cheap to block)
            Joaat("INPUT_FRONTEND_UP"), Joaat("INPUT_FRONTEND_DOWN"), Joaat("INPUT_FRONTEND_LEFT"), Joaat("INPUT_FRONTEND_RIGHT"),
            Joaat("INPUT_FRONTEND_ACCEPT"), Joaat("INPUT_FRONTEND_CANCEL"), Joaat("INPUT_CONTEXT"), Joaat("INPUT_SELECT_WEAPON"),
            Joaat("INPUT_CHARACTER_WHEEL"), Joaat("INPUT_RELOAD"), Joaat("INPUT_COVER"), Joaat("INPUT_VEH_HEADLIGHT"), Joaat("INPUT_VEH_RADIO_WHEEL"),
            Joaat("INPUT_VEH_NEXT_RADIO"), Joaat("INPUT_VEH_PREV_RADIO"), Joaat("INPUT_VEH_CIN_CAM"), Joaat("INPUT_DUCK"),
            Joaat("INPUT_CONTEXT_X"), Joaat("INPUT_CONTEXT_Y"), Joaat("INPUT_CONTEXT_SECONDARY"), Joaat("INPUT_CONTEXT_LT"),
            Joaat("INPUT_MELEE_ATTACK_LIGHT"), Joaat("INPUT_MELEE_ATTACK_HEAVY"), Joaat("INPUT_MELEE_ATTACK_ALTERNATE"), Joaat("INPUT_MELEE_BLOCK"),
            Joaat("INPUT_GAME_MENU_TAB_LEFT"), Joaat("INPUT_GAME_MENU_OPTION"), Joaat("INPUT_GAME_MENU_EXTRA_OPTION"), Joaat("INPUT_VEH_DUCK"),
            Joaat("INPUT_VEH_JUMP"), Joaat("INPUT_PARACHUTE_DEPLOY"), Joaat("INPUT_DIVE"), Joaat("INPUT_CLIMB")};
        for (std::uint32_t c : kBlock) A::DISABLE_CONTROL_ACTION(0, c, false);
    }
}
void IPhoneDraw(ui::Backend& b, float right) { ip::Draw(b, right); }
void IPhoneMinute() {}
// A text landed (PhoneText): tone, buzz, banner when the phone's up.
void IPhoneOnText(const std::string& from, const std::string& body) {
    if (from.rfind("You>", 0) == 0) return;
    ip::g.islandAt = GetTickCount64();
    ip::Notify(ip::g.nextKind, from, body);  // queued banner, phone up or away
    if (ip::g.dnd) return;
    if (!ip::g_textTone.empty()) ip::PlayTone(ip::g_textTone[static_cast<std::size_t>(ip::g.textTone)], 1);
    ip::Rumble(180);
}
// A corner sale: the buyer saves to PlugBook; some pay on TrapPay. Returns a line for the sale message.
std::string IPhoneSale(int product, int units, long long paid, int regular) {
    std::string name = regular >= 0 ? corner::kRegularNames[regular] : ip::kStreetNames[g_rng.Range(0, 29)];
    ip::Client* c = ip::FindClient(name);
    const bool fresh = !c;
    if (!c) {
        if (ip::g.clients.size() >= 40) ip::g.clients.erase(ip::g.clients.begin());
        ip::g.clients.push_back({name, product, 0});
        c = &ip::g.clients.back();
    }
    ++c->deals; c->product = product;
    (void)fresh;  // first buy: they're a face. Second buy: they ask for your number (tester: not every buyer)
    std::string line = c->deals == 2 ? Fmt("~n~%s came back and saved your number (PlugBook).", name.c_str()) : std::string();
    if (g_rng.Chance(20) && g_set.earnings >= paid) {
        g_set.earnings -= paid;
        ip::PayAdd("Corner sale: " + name, paid);
        line += Fmt("~n~%s paid on ~g~TrapPay~s~.", name.c_str());
    }
    // #24: a regular (5+ buys) sometimes vouches for somebody. They can text you right away, but one in six
    // or so is undercover (see NewOrder).
    if (c->deals >= 5 && g_rng.Chance(15) && ip::g.clients.size() < 40) {
        std::string ref = ip::kStreetNames[g_rng.Range(0, 29)];
        if (ip::FindClient(ref)) ref += Fmt(" %d", g_rng.Range(2, 9));
        if (!ip::FindClient(ref)) {
            ip::g.clients.push_back({ref, product, 2});
            ip::g_referrals.push_back(ref);
            line += Fmt("~n~%s gave your number to %s. ~y~Vouched, not verified.~s~", name.c_str(), ref.c_str());
        }
    }
    ip::Logf(Fmt("sale: %s bought %d %s for %s%s", name.c_str(), units, ip::ProductName(product), Money(paid).c_str(), fresh ? " (new client)" : ""));
    if (g_rng.Chance(12)) ip::CloutPost(Fmt("Corner's moving. %d %s gone already.", units, ip::ProductName(product)), g_rng.Range(5, 30));
    ip::ChirpOnSale(units);
    ip::Dirty();
    return line;
}
