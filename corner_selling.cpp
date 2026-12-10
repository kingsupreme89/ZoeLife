// ZoeLife for GTA VI (story mode), a ScriptHook VI plugin (modpapi/scripthook-vi, ABI 1.9+).
// Build 1794606036 (Xbox Series 1.0.2.1) only: the natives come from that build's NativeDB.
//
// Hood RP: work corners on your turf, re-up from Boobie at Jack of Hearts, take control of blocks,
// buy trap houses, upgrade them and start a gang.
//   End       open / close your corner (only on turf: see zoelife_turf.ini)
//   Page Up   next product (weed; lean at level 10, meth at 20, coke at 30)
//   Page Down re-up the current product from Boobie when you're with him
//   F9        the menu: Street, Plugs & Supply, Money, Gang & Crew, Real Estate, Flips & Side Hustles, Map & GPS, Player, Settings
//   F1        play as Tal KB / switch back
//   F3        save where you stand (zoelife_spots.txt)
//
// Money: the mod keeps its own drug-money balance (zoelife_save.ini). With
// experimental_real_cash = 1 the menu can also try paying some of it into the game's wallet by giving the
// player the cash item (currency_cash). That route is untested; the game has no native to take cash away.
//
// Build: shvi_add_mod(zoelife SOURCES corner_selling.cpp) -> zoelife.asi in shvi\plugins.
#include <shvi/natives_full.hpp>
#include <shvi/natives_zoe.hpp>  // ported VISE hooks: game hint box, text labels, prompt text
#include <shvi/shvi.hpp>
#include <shvi/ui.hpp>
#include <shvi/vi_ui.hpp>

#include "corner_logic.hpp"

#include <windows.h>
#include <psapi.h>
#include <MinHook.h>
#include <io.h>

// Swap tmp over path in one step; the old file stays as path.bak. Flushed to disk first.
bool corner::CommitFile(const char* tmp, const char* path) {
    if (FILE* t = std::fopen(tmp, "r+")) { _commit(_fileno(t)); std::fclose(t); }
    const std::string bak = std::string(path) + ".bak";
    CopyFileA(path, bak.c_str(), FALSE);  // fine if there's no file yet
    if (MoveFileExA(tmp, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) return true;
    std::remove(tmp);
    return false;
}

#include <array>
#include <atomic>
#include <cstdint>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <functional>
#include <memory>
#include <string>
#include <vector>
#include <algorithm>
#include <set>

extern "C" IMAGE_DOS_HEADER __ImageBase;

namespace {

namespace A = shvi::nativedb::all;
namespace ui = shvi::ui;
using shvi::nativedb::Vec3;
using Ref = shvi_entity_ref;

// ---- game constants (build 1794606036) --------------------------------------------------------------
// Inventory item hashes, from the M0 trainer's catalogue and offset map.
constexpr std::uint32_t kItemCash = 0x7C407083u;     // currency_cash
constexpr std::uint32_t kItemWeed = 0xBEFB879Fu;     // Weed
constexpr std::uint32_t kItemCocaine = 0xE60D02F5u;  // Cocaine
// VI_GIVE_ITEM_TO_PED_ASYNC's Task type and fixed cells, exactly as the ScriptHook VI trainer passes them.
constexpr std::uint64_t kGiveItemTask = 0x8DD851918FCDCCA4ull;
constexpr std::uint64_t kGiveReasonCell = 0xE4DF46D5ull << 32;
// 64-bit model keys (what SET_PLAYER_MODEL and the spawn wrapper take on this build), from M0's name table.
constexpr std::uint64_t kModelDreQuan = 0x4B5B3483DC519808ull;  // tal_kb (was cs_drequan 0x7BECE0542858499B)
constexpr std::uint64_t kModelJason = 0xFBF1DAE41545B75Dull;    // player_story000_01
constexpr std::uint64_t kModelBoobie = 0x1AC332332A7E7C3Full;   // cs_boobie_ike
// The game's ped creation wrapper in script program "native" (see the trainer's SpawnPed).
constexpr std::uint32_t kNativeModule = 0x48391B87u, kCreatePedWrapper = 0x18247u;
// Blip styles and sprite (research notes; untested from a plugin).
constexpr std::uint32_t kBlipArea = 0x4A60B7C0u, kBlipEntityKey = 0xEA2BE367u;
constexpr std::uint32_t kBlipObjective = 0x1857A152u, kBlipFriendly = 0xFAAB68A9u, kBlipCash = 0x84B5D2CCu;

// GTA's joaat string hash (control names like INPUT_FRONTEND_UP).
constexpr std::uint32_t Joaat(const char* t) {
    std::uint32_t h = 0;
    for (; *t; ++t) {
        char c = *t >= 'A' && *t <= 'Z' ? static_cast<char>(*t - 'A' + 'a') : *t;
        h += static_cast<std::uint8_t>(c);
        h += h << 10;
        h ^= h >> 6;
    }
    h += h << 3;
    h ^= h >> 11;
    h += h << 15;
    return h;
}
static_assert(Joaat("INPUT_MOVE_LR") == 0x4D8FB4C1u, "joaat");

// ---- small helpers ------------------------------------------------------------------------------------
bool Valid(const Ref& r) { return r.lo != 0 || r.hi != 0; }
bool Same(const Ref& a, const Ref& b) { return a.lo == b.lo && a.hi == b.hi; }
float Dist(const Vec3& a, const Vec3& b) {
    const float dx = a.x - b.x, dy = a.y - b.y, dz = a.z - b.z;
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}
Vec3 V(float x, float y, float z) {
    Vec3 v{};
    v.x = x;
    v.y = y;
    v.z = z;
    return v;
}
void Log(const char* text) { shvi::api()->log(text); }
// Notices are the mod's own toasts at the bottom right (the game's help box only sits at the top left).
// They're drawn every frame by DrawHud; the same text again just restarts its timer.
struct Toast { std::string text; int ms; ULONGLONG start; float y = -1.0f; };
std::vector<Toast> g_toasts;
// Texts ("~b~TEXT - Name~s~~n~body") go to the phone instead: it slides up at the bottom right with the thread.
struct PhoneMsg { std::string sender, body; ULONGLONG at; std::vector<std::string> lines; float tw = -1.0f; };  // lines/tw: wrapped once
std::vector<PhoneMsg> g_phoneMsgs;
ULONGLONG g_phoneHideAt = 0, g_phoneBuzzAt = 0;
float g_phoneP = 0.0f;  // 0 put away .. 1 up (eased when drawn)
// Phone inbox (corner_extras.inc saves it) and other shared extras state.
struct InboxMsg { std::string when, sender, body; };
constexpr std::size_t kInboxMax = 30;
std::vector<InboxMsg> g_inbox;
std::size_t g_inboxAdded = 0;
int g_inboxUnread = 0;
int g_crewLoyal[corner::kMaxCrew] = {};
int g_meetRep = 0;
extern bool g_dirty;
bool g_meetForce = false;
void IPhoneOnText(const std::string& from, const std::string& body);
std::string IPhoneSale(int product, int units, long long paid, int regular);
bool IPhoneOpen();
bool IPhoneWheelUp();
void IPhoneQ(bool down);
void IPhoneWheelPad();
std::atomic<bool> g_gamePaused{false};  // pause menu / map up: every mod key and D-pad press is ignored
void IPhoneToggle();
void IPhoneScout(const Vec3& at, float heading, const std::string& area, unsigned interior);
void IPhoneKey(unsigned k);
void PhoneText(const std::string& sender, const std::string& body, int ms) {
    {
        SYSTEMTIME st;
        GetLocalTime(&st);
        char when[16];
        std::snprintf(when, sizeof(when), "%d:%02d", st.wHour % 12 == 0 ? 12 : st.wHour % 12, st.wMinute);
        g_inbox.push_back({when, sender, body});
        if (g_inbox.size() > kInboxMax) g_inbox.erase(g_inbox.begin());
        ++g_inboxAdded;
        ++g_inboxUnread;
        g_dirty = true;  // the menu's message count
    }
    const ULONGLONG now = GetTickCount64();
    if (g_phoneP <= 0.0f) g_phoneMsgs.clear();  // phone was away: a fresh screen
    for (std::size_t i = 0; i < g_phoneMsgs.size(); ++i)
        if (g_phoneMsgs[i].sender == sender && g_phoneMsgs[i].body == body) { g_phoneMsgs.erase(g_phoneMsgs.begin() + static_cast<std::ptrdiff_t>(i)); break; }
    g_phoneMsgs.push_back(PhoneMsg{sender, body, now});
    if (g_phoneMsgs.size() > 4) g_phoneMsgs.erase(g_phoneMsgs.begin());
    const ULONGLONG until = now + static_cast<ULONGLONG>(ms < 4000 ? 4000 : ms);
    (void)until;  // texts show as a banner at the top right now; the phone no longer slides up by itself
    g_phoneBuzzAt = now;
    IPhoneOnText(sender, body);
    if (IPhoneOpen()) g_phoneHideAt = 0;  // the big phone shows it
}
// D-pad Left: pull the trap phone out with your latest texts, or put it away.
std::atomic<bool> g_phoneKey{false};
void PhoneToggle() {
    const ULONGLONG now = GetTickCount64();
    if (g_phoneP > 0.0f && now < g_phoneHideAt) { g_phoneHideAt = now; return; }  // put it away
    g_phoneMsgs.clear();
    const std::size_t from = g_inbox.size() > 4 ? g_inbox.size() - 4 : 0;
    for (std::size_t i = from; i < g_inbox.size(); ++i) g_phoneMsgs.push_back(PhoneMsg{g_inbox[i].sender, g_inbox[i].body, now});
    if (g_phoneMsgs.empty()) g_phoneMsgs.push_back(PhoneMsg{"Trap Phone", "No messages yet.", now});
    g_inboxUnread = 0;
    g_phoneHideAt = now + 10000;
    g_dirty = true;
}
bool g_gameHelpBox = true;  // set from zoelife.ini game_help_box
void Help(const char* text, int ms = 5000) {
    const ULONGLONG now = GetTickCount64();
    {
        const std::string t = text;
        static const std::string kTag = "~b~TEXT - ";
        const std::size_t e = t.find("~s~");
        if (t.rfind(kTag, 0) == 0 && e != std::string::npos) {
            std::string body = t.substr(e + 3);
            if (body.rfind("~n~", 0) == 0) body = body.substr(3);
            PhoneText(t.substr(kTag.size(), e - kTag.size()), body, ms);
            return;
        }
    }
    // #16 (tester 7a): short one-line prompts go to the game's own help box (ScriptHook VI hud_help_show,
    // build 1794606036 only). Long or multi-line notices stay as the mod's toasts. game_help_box = 0 turns it off.
    if (g_gameHelpBox && !std::strstr(text, "~n~") && std::strlen(text) <= 110 &&
        shvi::hud_help_show(text, ms < 1500 ? 1500 : ms) == SHVI_OK)
        return;
    // Multi-line notices: the game's hint box (ported from VISE, ZOE::_SHOW_HINT), first line as its title.
    // Returns 0 off the script thread or when the hook was refused: then the mod's toast below shows it.
    if (g_gameHelpBox) {
        static std::string lastHint;
        static ULONGLONG lastHintUntil = 0;
        if (lastHint == text && now < lastHintUntil) return;  // same notice still up: don't stack another box
        const char* nl = std::strstr(text, "~n~");
        const std::string title = nl ? std::string(text, nl) : std::string();
        const char* body = nl ? nl + 3 : text;
        if (nl && *body && std::strlen(body) <= 250 &&
            (shvi::natives::ZOE::_GET_FEATURES() & shvi::natives::ZOE::FEATURE_HINT) &&
            shvi::natives::ZOE::_SHOW_HINT(title.c_str(), body, static_cast<float>(ms < 1500 ? 1500 : ms) / 1000.0f) != 0) {
            lastHint = text;
            lastHintUntil = now + static_cast<ULONGLONG>(ms < 1500 ? 1500 : ms);
            return;
        }
    }
    for (std::size_t i = 0; i < g_toasts.size(); ++i)
        if (g_toasts[i].text == text) { g_toasts.erase(g_toasts.begin() + static_cast<std::ptrdiff_t>(i)); break; }
    g_toasts.push_back(Toast{text, ms < 1500 ? 1500 : ms, now});
    if (g_toasts.size() > 3) g_toasts.erase(g_toasts.begin());
}
void Help(const std::string& text, int ms = 5000) { Help(text.c_str(), ms); }
bool Has(const char* native) {
    const shvi_api* a = shvi::api();
    return !SHVI_API_HAS(a, native_exists) || a->native_exists(shvi::sdk::EngineHash(native));
}
std::string Money(long long v) {
    char raw[32];
    std::snprintf(raw, sizeof(raw), "%lld", v < 0 ? -v : v);
    std::string digits = raw, out;
    for (std::size_t i = 0; i < digits.size(); ++i) {
        if (i && (digits.size() - i) % 3 == 0) out += ',';
        out += digits[i];
    }
    return (v < 0 ? "-$" : "$") + out;
}
std::string Fmt(const char* f, ...) {
    char b[320];
    va_list ap;
    va_start(ap, f);
    std::vsnprintf(b, sizeof(b), f, ap);
    va_end(ap);
    return b;
}

std::string PluginDir() {
    char path[MAX_PATH] = {};
    GetModuleFileNameA(reinterpret_cast<HMODULE>(&__ImageBase), path, MAX_PATH);
    std::string p = path;
    return p.substr(0, p.find_last_of("\\/") + 1);
}

// ZoeLife logo (<plugins>\zoelife\zoelife_logo.png) for the F9 menu header and the phone wallpaper.
// 0 = not loaded (missing file or a core without UI_LOAD_IMAGE): both fall back to the old look.
std::uint32_t g_logo = 0;
float g_logoRatio = 0.0f;  // height / width in pixels
void LoadLogo() {
    g_logo = shvi::vi::LoadImageFile((PluginDir() + "zoelife\\zoelife_logo.png").c_str());
    const std::uint32_t sz = g_logo ? shvi::vi::ImageSize(g_logo) : 0;
    if (!sz) { g_logo = 0; return; }
    g_logoRatio = static_cast<float>(sz & 0xFFFF) / static_cast<float>(sz >> 16);
}

// ---- state ------------------------------------------------------------------------------------------
corner::Settings g_set;
corner::Rng g_rng;
std::string g_settingsPath, g_savePath, g_turfPath;
bool g_realCash = false;
bool g_autoDreQuan = false;  // play_as_drequan: (old) tried SET_PLAYER_MODEL, which the game ignores
bool g_swapIni = true;       // auto_drequan: turn on Larp's built-in protagonist swap as Tal KB
bool g_keepTal = false;      // keep_tal: without M0, the mod itself keeps you Tal KB (re-applied after deaths, loads, missions)
bool g_showBlips = true;

// Key presses from the window thread, handled on the script fiber.
std::atomic<bool> g_meetPrompt{false}, g_keyAct{false};  // a prompt waits on G / D-pad Right
std::atomic<bool> g_keyToggle{false}, g_keyProduct{false}, g_keyResupply{false}, g_keyDiag{false}, g_keyModel{false}, g_keyWhere{false};
bool g_keyBackup = false, g_keyClearGps = false;  // pad combos (script thread)
// LT pitch: lock on to someone the game's way (LT), a Sell prompt shows, D-pad Right (or G) sells to them.
std::atomic<bool> g_keyPitch{false}, g_pitchUp{false};
// LT target menu (qb-target style): what you can do to the person you're aiming at, and which row is picked.
std::atomic<bool> g_keyTgtUp{false}, g_keyTgtDown{false};
std::vector<std::string> g_tgtLabels;
std::vector<bool> g_tgtOk;
std::string g_tgtTitle;
int g_tgtSel = 0;
// Hotbar: -1 / +1 cycle, 1..5 jump to that slot (set from OnKey / PollPad, taken on the script thread).
std::atomic<int> g_hotKey{0};
std::atomic<bool> g_menuOpenAtomic{false};  // F9 menu open, for the window thread
std::atomic<bool> g_cashOut{false};
std::unique_ptr<ui::InputQueue> g_input;
enum InSrc { SrcKeys = 1, SrcPad = 2 };
bool DirOk(int slot, int src);  // one press, one step across keyboard and pad (see PollPad)

enum class BuyerState { None, Walking, Dealing };
struct Buyer {
    Ref ped{};
    BuyerState state = BuyerState::None;
    int sinceMs = 0;
    float bestDist = 1e9f;   // closest it has come to you
    int lastProgressMs = 0;  // when it last got closer
    bool fallback = false;   // switched to the go-to-coordinate task
    int promptId = 0;        // #15: the game's "Sell" prompt on him (0 = none)
    int promptAt = 0;
    bool promptDone = false; // pressed, timed out or not available: go on with the deal
};

struct Corner {
    bool open = false;
    Vec3 spot{};
    int turf = -1;  // the turf the corner is on (-1: none, only with sell_anywhere)
    corner::Product product = corner::Weed;
    Buyer buyer;
    corner::Deal deal;      // settled when the buyer arrives, so the props can match the size
    bool dealt = false;
    int controlBefore = 0;
    int nextBuyerMs = 0;
    std::vector<Ref> served;  // people who already came by this session (they don't come twice)
    int emptySearches = 0;    // searches in a row that found nobody
} g;

// The player, read once a frame on the script fiber. Never kept across a wait.
Ref g_me{};
Vec3 g_pos{};
int g_now = 0;
extern bool g_dirty;
bool g_dirty = true;  // state changed: rebuild the menu
bool g_saveDue = false;
// From corner_life.inc (included further down).
bool Posted(int i);
bool Jailed(int i);
void LifeCrewRemoved(int i);
void LifeOpenedCorner();
bool LifeStockOk(int plug, corner::Product p, int units);
void LifeBought(int plug, corner::Product p, int units, long long cost);
void LifeDebtPaid(long long paid);

void Debug(const char* text) {
    if (g_set.debugLog) Log(text);
}
void Changed() {
    g_dirty = true;
    g_saveDue = true;
}
void SettleClean();
bool LifeSave();
void ExtrasAdjustDeal(corner::Deal& d, int turf);
void HaggleApply(corner::Deal& d, int result);
long long ExtrasSkim(long long bank);
void LoyaltyPromoted(int i);
void LoyaltyRemoved(int i);
void ExtrasMinute();
void MeetRepAdd(int n, const char* why);
int MeetRepNeeded(int bet);
const char* LoyaltyWord(int v);
void SaveNow() {
    SettleClean();  // never save clean money while it's lent to the pocket
    const bool a = corner::Save(g_set, g_savePath.c_str());
    const bool b = LifeSave();
    g_saveDue = !(a && b);  // a failed write is tried again on the next autosave
    if (!a || !b) Log("corner: save failed, will retry");
}

// ---- money ----------------------------------------------------------------------------------------
// Give the player `dollars` of the game's cash item. How (hash, count mode, slot) comes from the money
// probe (Settings > Money Probe), saved in the life file; the defaults are the first build's guess.
std::uint32_t g_cashHash = kItemCash;   // 0x7C407083 or 0xCD1039BD ("Cash (#1)")
int g_cashMode = 1;                     // block +0x18: 0 = x standard amount, 1 = as given, 2 = engine's own
std::uint32_t g_cashSlot = 0;           // block +0x00: 0, or the wallet slot 0x545AA73A
int g_cashRead = 0;                     // which read works: bit0 = other hash, bit1 = p2 true
bool g_blindDeposit = false;            // the wallet can't be read: trust the give (you check the HUD)
constexpr std::uint32_t kItemCash1 = 0xCD1039BDu, kCashWalletSlot = 0x545AA73Au;
// ---- real cash the way M0 did it: the game's own inventory add-request (ctor -> submit -> dtor) ----------
// Recipe reversed from M0 and money_spy_0209.log (M0 adding $10,000 / $100,000). Only for game image
// larp-image-b99f876b74d4a77f.dll: the module name and the first bytes of every function are checked before
// anything is called, and the calls sit in an SEH block so a bad read fails the give instead of the game.
// Script callback (game thread) only. Adds only; taking money still uses the native path.
namespace direct_cash {
struct Guid16 { std::uint8_t b[16]; };
struct SlotElem { Guid16 guid; std::uint8_t _10[0x10]; std::int64_t qty; std::uint8_t _28[8]; std::uint32_t extra; std::uint8_t _34[4]; };
static_assert(sizeof(SlotElem) == 0x38, "slot elem");
struct SlotVec { std::uint32_t cap; std::uint32_t count; SlotElem* data; SlotElem inl[4]; };
using FnPedInv = void*(__fastcall*)(std::uint32_t);
using FnSlotDef = void*(__fastcall*)(std::uint32_t);
using FnFind = bool(__fastcall*)(void*, std::uint32_t, std::int64_t, SlotVec*, void*, void*);
using FnCtor = void*(__fastcall*)(void*, std::uint32_t, std::int64_t, const Guid16*, std::uint32_t, std::uint8_t, std::uint32_t,
                                  const Guid16*, void*, std::uint8_t);
using FnSubmit = void(__fastcall*)(void*, std::uint32_t*, void*, std::uint8_t);
using FnDtor = void(__fastcall*)(void*);
using FnBalance = std::int64_t(__fastcall*)(void*, std::uint32_t, std::uint32_t);
constexpr std::uint32_t kCash = 0x7C407083u, kWallet = 0x545AA73Au;

// 0 = not looked yet, 1 = usable, -1 = wrong game build / missing
int g_state = 0;
std::uintptr_t g_b = 0;
bool Same(std::uintptr_t rva, const char* exp, std::size_t n) { return std::memcmp(reinterpret_cast<const void*>(g_b + rva), exp, n) == 0; }
bool Ready() {
    if (g_state) return g_state > 0;
    g_state = -1;
    HMODULE mods[1024];
    DWORD bytes = 0;
    if (!K32EnumProcessModules(GetCurrentProcess(), mods, sizeof(mods), &bytes)) return false;
    for (DWORD i = 0; i < bytes / sizeof(HMODULE); ++i) {
        char path[MAX_PATH];
        if (!GetModuleFileNameA(mods[i], path, MAX_PATH)) continue;
        const char* file = std::strrchr(path, '\\');
        file = file ? file + 1 : path;
        if (_stricmp(file, "larp-image-b99f876b74d4a77f.dll") == 0) g_b = reinterpret_cast<std::uintptr_t>(mods[i]);
    }
    if (!g_b) { Log("corner: direct cash: game image isn't larp-image-b99f876b74d4a77f (new game build?); off"); return false; }
    const bool ok = Same(0x2eba520, "\x41\x57\x41\x56\x56\x57\x55\x53\x48\x81\xec\x48\x01\x00\x00", 15) &&
                    Same(0x1b111b0, "\x41\x56\x56\x57\x53\x48\x81\xec\x18\x02\x00\x00", 12) &&
                    Same(0x0bfe920, "\x41\x57\x41\x56\x56\x57\x53\x48\x83\xec\x20\x48\x8d\x05", 14) &&
                    Same(0x04dd470, "\x48\x83\xec\x28\xe8\x17\x00\x00\x00\x48\x85\xc0", 12) &&
                    Same(0x08f8c70, "\x41\x57\x41\x56\x41\x54\x56\x57\x55\x53\x48\x81\xec\x10\x01", 15) &&
                    Same(0x3338d40, "\x56\x48\x8b\x05\x58\xe8\x87\x07\x48\x85\xc0\x74\x5d", 13) &&
                    Same(0x0b1ef00, "\x56\x57\x53\x48\x81\xec\xa0\x00\x00\x00", 10);
    if (!ok) { Log("corner: direct cash: function bytes don't match; off"); return false; }
    g_state = 1;
    Log("corner: direct cash: game build matches, real cash on");
    return true;
}
// Plain C body (no C++ objects) so it can live in __try. Returns the tx id, 0 if nothing was added; *why says where it stopped.
std::uint32_t AddRaw(std::int64_t dollars, int* why, std::int64_t* before) {
    const std::uintptr_t b = g_b;
    const std::uintptr_t ped = *reinterpret_cast<std::uintptr_t*>(b + 0xab56e38);
    if (ped < 0x10000) { *why = 1; return 0; }
    const std::uint32_t id = *reinterpret_cast<std::uint32_t*>(ped + 0x9c);
    void* inv = reinterpret_cast<FnPedInv>(b + 0x04dd470)(id);
    if (reinterpret_cast<std::uintptr_t>(inv) < 0x10000) { *why = 2; return 0; }
    const std::int64_t cur = reinterpret_cast<FnBalance>(b + 0x0b1ef00)(inv, kCash, kWallet);
    *before = cur;
    std::int64_t amt = dollars;
    if (amt > 2000000000LL - cur) amt = 2000000000LL - cur;
    if (amt <= 0) { *why = 3; return 0; }
    void* slotDef = reinterpret_cast<FnSlotDef>(b + 0x3338d40)(kWallet);
    if (reinterpret_cast<std::uintptr_t>(slotDef) < 0x10000) { *why = 4; return 0; }
    SlotVec v;
    std::memset(&v, 0, sizeof(v));
    v.cap = 4;
    v.data = v.inl;
    if (!reinterpret_cast<FnFind>(b + 0x08f8c70)(inv, kCash, amt, &v, slotDef, nullptr)) { *why = 5; return 0; }
    const SlotElem* pick = nullptr;
    Guid16 zero;
    std::memset(&zero, 0, sizeof(zero));
    for (std::uint32_t i = 0; i < v.count && i < 4 && !pick; ++i)
        if (std::memcmp(&v.data[i].guid, &zero, 16) != 0 && v.data[i].qty > 0 && v.data[i].extra) pick = &v.data[i];
    if (!pick) { *why = 6; return 0; }
    Guid16 empty;
    std::memcpy(&empty, reinterpret_cast<const void*>(b + 0xabb6900), 16);
    const std::uint32_t invalid = *reinterpret_cast<std::uint32_t*>(b + 0xab3cd80);
    const std::uint32_t reasons[3] = {0xBC9403C8u, 0x066532DDu, 0xE5191663u};
    for (int r = 0; r < 3; ++r) {
        alignas(16) std::uint8_t req[0x200];
        std::memset(req, 0, sizeof(req));
        std::uint32_t tx = 0;
        reinterpret_cast<FnCtor>(b + 0x2eba520)(req, kCash, amt, &pick->guid, pick->extra, 0, reasons[r], &empty, nullptr, 1);
        reinterpret_cast<FnSubmit>(b + 0x1b111b0)(inv, &tx, req, 0);
        reinterpret_cast<FnDtor>(b + 0x0bfe920)(req);
        if (tx != 0 && tx != invalid) return tx;
        // refused: try the next reason only if nothing landed (never add twice)
        if (reinterpret_cast<FnBalance>(b + 0x0b1ef00)(inv, kCash, kWallet) != cur) return 1;
    }
    *why = 7;
    return 0;
}
std::uint32_t AddSafe(std::int64_t dollars, int* why, std::int64_t* before) {
    __try {
        return AddRaw(dollars, why, before);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        *why = 99;
        g_state = -1;  // something in the recipe is wrong for this game: stop using it this session
        return 0;
    }
}
std::int64_t BalanceRaw() {
    const std::uintptr_t ped = *reinterpret_cast<std::uintptr_t*>(g_b + 0xab56e38);
    if (ped < 0x10000) return -1;
    void* inv = reinterpret_cast<FnPedInv>(g_b + 0x04dd470)(*reinterpret_cast<std::uint32_t*>(ped + 0x9c));
    if (reinterpret_cast<std::uintptr_t>(inv) < 0x10000) return -1;
    return reinterpret_cast<FnBalance>(g_b + 0x0b1ef00)(inv, kCash, kWallet);
}
std::int64_t BalanceSafe() {
    __try {
        return BalanceRaw();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_state = -1;
        return -1;
    }
}
}  // namespace direct_cash
// The wallet as the game's HUD sees it (the function M0 read), or -1.
int DirectBalance() {
    if (!direct_cash::Ready()) return -1;
    const std::int64_t v = direct_cash::BalanceSafe();
    return v < 0 ? -1 : v > 2000000000LL ? 2000000000 : static_cast<int>(v);
}

// Adds `dollars` of real wallet cash. SHVI_OK when the game accepted the add.
int GiveCashDirect(int dollars) {
    if (dollars <= 0 || !direct_cash::Ready()) return SHVI_E_UNSUPPORTED;
    for (int i = 0; i < 100 && shvi::script_owner_tick() != SHVI_OK; ++i) shvi::wait(0);
    int why = 0;
    std::int64_t before = -1;
    const std::uint32_t tx = direct_cash::AddSafe(dollars, &why, &before);
    static const char* const kWhy[] = {"ok", "no player ped", "no inventory", "wallet full", "no wallet slot", "no cash slot found",
                                       "no usable cash slot", "game refused all 3 reasons"};
    Log(Fmt("corner: direct cash +$%d (wallet was %lld) -> tx 0x%X%s%s", dollars, static_cast<long long>(before), tx,
            why ? ", stopped: " : "", why == 99 ? "CRASH CAUGHT, direct cash off" : why ? kWhy[std::clamp(why, 0, 7)] : "").c_str());
    return tx ? SHVI_OK : SHVI_E_NOT_READY;
}

int GiveRealCash(const Ref& me, int dollars) {
    if (dollars > 0) {  // adds: the game's own add-request, the way M0 did it
        const int d = GiveCashDirect(dollars);
        if (d == SHVI_OK || d == SHVI_E_NOT_READY) return d;
    }
    if (!Has("VI_GIVE_ITEM_TO_PED_ASYNC")) return SHVI_E_UNSUPPORTED;
    std::uint64_t a[9] = {};
    a[0] = me.lo;
    a[1] = me.hi;
    a[2] = g_cashSlot;
    a[4] = g_cashHash;
    a[5] = static_cast<std::uint32_t>(g_cashMode) | (static_cast<std::uint64_t>(static_cast<std::uint32_t>(dollars)) << 32);
    a[6] = kGiveReasonCell;
    a[7] = 1;
    shvi::NativeTask give(shvi::sdk::EngineHash("VI_GIVE_ITEM_TO_PED_ASYNC"), kGiveItemTask, a, 9);
    const bool done = give.Started() && give.Wait(3000);
    char m[200];
    std::snprintf(m, sizeof(m), "corner: real cash +$%d (item %08X mode %d slot %08X) -> start %d, done %d", dollars,
                  g_cashHash, g_cashMode, g_cashSlot, give.Result(), done);
    Log(m);
    return done ? SHVI_OK : give.Result() != SHVI_OK ? give.Result() : SHVI_E_NOT_READY;
}

// Any inventory item (drugs, bags) by hash, `count` as given.
int GiveGameItem(const Ref& me, std::uint32_t item, int count) {
    if (!Has("VI_GIVE_ITEM_TO_PED_ASYNC")) return SHVI_E_UNSUPPORTED;
    std::uint64_t a[9] = {};
    a[0] = me.lo;
    a[1] = me.hi;
    a[4] = item;
    a[5] = 1u | (static_cast<std::uint64_t>(static_cast<std::uint32_t>(count)) << 32);
    a[6] = kGiveReasonCell;
    a[7] = 1;
    shvi::NativeTask give(shvi::sdk::EngineHash("VI_GIVE_ITEM_TO_PED_ASYNC"), kGiveItemTask, a, 9);
    const bool done = give.Started() && give.Wait(3000);
    Log(Fmt("corner: give item %08X x%d -> start %d, done %d", item, count, give.Result(), done).c_str());
    return done ? SHVI_OK : SHVI_E_NOT_READY;
}

int CashRead(const Ref& me, int how) {
    if (!Has("_INVENTORY_GET_INVENTORY_ID_FROM_PED") || !Has("_INVENTORY_GET_INVENTORY_ITEM_COUNT_WITH_ITEMID")) return -1;
    const int inv = A::_INVENTORY_GET_INVENTORY_ID_FROM_PED(me);
    return A::_INVENTORY_GET_INVENTORY_ITEM_COUNT_WITH_ITEMID(inv, (how & 1) ? kItemCash1 : kItemCash, (how & 2) != 0);
}
int RealCashBalance(const Ref& me) {
    const int d = DirectBalance();
    return d >= 0 ? d : CashRead(me, g_cashRead);
}

void LogInventory(const Ref& me) {
    if (!Has("_INVENTORY_GET_INVENTORY_ID_FROM_PED") || !Has("_INVENTORY_GET_INVENTORY_ITEM_COUNT_WITH_ITEMID")) {
        Log("corner: inventory natives are not bound in this native table");
        return;
    }
    const int inv = A::_INVENTORY_GET_INVENTORY_ID_FROM_PED(me);
    Log(Fmt("corner: inventory id %d; cash %d, weed %d, cocaine %d; at %.1f %.1f %.1f", inv,
            A::_INVENTORY_GET_INVENTORY_ITEM_COUNT_WITH_ITEMID(inv, kItemCash, false),
            A::_INVENTORY_GET_INVENTORY_ITEM_COUNT_WITH_ITEMID(inv, kItemWeed, false),
            A::_INVENTORY_GET_INVENTORY_ITEM_COUNT_WITH_ITEMID(inv, kItemCocaine, false), g_pos.x, g_pos.y, g_pos.z)
            .c_str());
}

// ---- player model ---------------------------------------------------------------------------------
// Same steps as the ScriptHook VI trainer's "player model": the model key is 64-bit, so call by name.
bool ModelQuery(const char* native, std::uint64_t m) {
    return (shvi::invoke<std::uint64_t>(shvi::sdk::EngineHash(native), m) & 0xFF) != 0;
}
// An entity's model key, read as 64 bits (the typed wrapper would cut it to 32).
std::uint64_t ModelOf(const Ref& e) {
    return shvi::invoke<std::uint64_t>(shvi::sdk::EngineHash("GET_ENTITY_MODEL"), e.lo, e.hi);
}
bool SameModel(std::uint64_t a, std::uint64_t b) { return a == b || (a & 0xFFFFFFFFull) == (b & 0xFFFFFFFFull); }

#include "ped_names.inc"
const char* PedNameOf(std::uint64_t m) {
    for (const PedName& p : kPedNames)
        if (SameModel(p.model, m)) return p.name;
    return nullptr;
}
// The gang a model belongs to, from its name ("FAP Gang (M) #2" -> "FAP"), or null.
const char* GangOf(std::uint64_t m) {
    const char* n = PedNameOf(m);
    if (!n) return nullptr;
    struct K { const char* key; const char* gang; };
    static const K kKeys[] = {{"San4San", "San4San"}, {"San 4 San", "San4San"}, {"FAP", "FAP"}, {"Cash City", "Cash City"},
                              {"Guardia", "Guardia"}, {"Kingfishers", "Kingfishers"}, {"M7 Mara", "M7 Mara"},
                              {"Polilla", "La Polilla Negra"}, {"PTT", "PTT"}, {"Chop Shop", "Chop Shop"},
                              {"Billys", "Billy's Gang"}, {"Billy's", "Billy's Gang"}, {"Grassrivers", "Grassrivers Lab"},
                              {"Final Chapter", "Final Chapter Gang"}};
    for (const K& k : kKeys)
        if (std::strstr(n, k.key)) return k.gang;
    return std::strstr(n, "Gang") ? "Street gang" : nullptr;
}
// "Junkie (Low) (M)" -> "Junkie".
std::string CrowdName(std::uint64_t m) {
    const char* n = PedNameOf(m);
    if (!n) return std::string();
    std::string v = n;
    const auto p = v.find(" (");
    if (p != std::string::npos) v = v.substr(0, p);
    while (!v.empty() && (v[0] == ' ' || v[0] == ')' || v[0] == 'M' && v.size() > 1 && v[1] == ')')) v.erase(0, 1);
    return v;
}

// Safe moment to swap the player: alive, on foot, not mid character switch.
bool CanSwapNow(const Ref& me) {
    if (!Valid(me) || A::IS_PED_DEAD_OR_DYING(me, true) || A::IS_PED_IN_ANY_VEHICLE(me, false, false, false)) return false;
    if (Has("IS_PLAYER_SWITCH_IN_PROGRESS") && A::IS_PLAYER_SWITCH_IN_PROGRESS()) return false;
    return true;
}

std::uint64_t g_modelBefore = 0;  // what you were before becoming Tal KB, to switch back to

bool SetPlayerModel(std::uint64_t model, const char* label) {
    using shvi::invoke;
    using shvi::sdk::EngineHash;
    if (!Has("SET_PLAYER_MODEL") || !Has("REQUEST_MODEL") || !Has("HAS_MODEL_LOADED")) {
        Log("corner: player model natives are not bound");
        return false;
    }
    if (Has("IS_MODEL_VALID") && !ModelQuery("IS_MODEL_VALID", model)) {
        Log(Fmt("corner: model %s is not valid", label).c_str());
        return false;
    }
    invoke<void>(EngineHash("REQUEST_MODEL"), model, false);
    for (int i = 0; i < 200 && !ModelQuery("HAS_MODEL_LOADED", model); ++i) shvi::wait(0);
    // Swapping recreates the ped: wait for a tick that may own entities, then check again that the
    // player is still in a state where the swap is safe (they may have got in a car meanwhile).
    for (int i = 0; i < 100 && shvi::script_owner_tick() != SHVI_OK; ++i) shvi::wait(0);
    const bool loaded = ModelQuery("HAS_MODEL_LOADED", model);
    const bool safe = CanSwapNow(A::PLAYER_PED_ID());
    if (loaded && safe) invoke<void>(EngineHash("SET_PLAYER_MODEL"), A::GET_PLAYER_INDEX(), model, false);
    if (Has("SET_MODEL_AS_NO_LONGER_NEEDED")) invoke<void>(EngineHash("SET_MODEL_AS_NO_LONGER_NEEDED"), model);
    bool took = false;
    if (loaded && safe)
        for (int i = 0; i < 60 && !took; ++i) {  // the ped is recreated: give it a couple of frames
            shvi::wait(0);
            took = SameModel(ModelOf(A::PLAYER_PED_ID()), model);
        }
    Log(Fmt("corner: player model -> %s: %s", label,
            !loaded ? "did not load" : !safe ? "skipped (not safe right now)" : took ? "changed" : "the game ignored it").c_str());
    return took;
}
// ---- Tal KB without M0: spawn him where you stand, then take control of him --------------------------------
// SET_PLAYER_MODEL is ignored for story characters on this build, and outfit-only swaps leave Jason headless
// (the head is part of the look). So: create a real cs_tal_kb ped with the game's create-ped wrapper (the call
// that spawns Boobie), hand the player to it with _CHANGE_PLAYER_TO_PED, and park Jason hidden and frozen so
// F1 can hand you back. _CHANGE_PLAYER_TO_PED's flags are unknown: each attempt tries the next set and logs it.
bool M0SwapPresent();
bool g_m0Loaded = false;
struct TalSwap {
    bool spawning = false;
    std::uint64_t pin = 0;
    int startMs = 0;
    Vec3 at{};
    Ref tal{};     // the Tal KB ped we made
    Ref jason{};   // your old ped, hidden while you're Tal KB
    int variant = 0;
    int fails = 0;
    bool gaveUp = false;
} g_tal;
const bool kTalFlags[][3] = {{false, false, false}, {true, false, false}, {true, true, false}, {false, true, true}};
constexpr int kTalVariants = 4;

void TalEndSpawn() {
    if (g_tal.pin) shvi::script_object_unpin(g_tal.pin);
    g_tal.pin = 0;
    g_tal.spawning = false;
}
void TalDeletePed(Ref& r) {
    if (!Valid(r)) return;
    if (A::DOES_ENTITY_EXIST(r) && Has("DELETE_PED")) {
        if (Has("SET_ENTITY_AS_MISSION_ENTITY")) A::SET_ENTITY_AS_MISSION_ENTITY(r, true, true);
        Ref h = r;
        A::DELETE_PED(reinterpret_cast<std::uint64_t>(&h));
    }
    r = Ref{};
}
void TalHide(const Ref& r, bool hide) {
    if (!Valid(r) || !A::DOES_ENTITY_EXIST(r)) return;
    if (Has("SET_ENTITY_VISIBLE")) A::SET_ENTITY_VISIBLE(r, !hide);
    if (Has("SET_ENTITY_COLLISION")) A::SET_ENTITY_COLLISION(r, !hide, true, false);
    A::FREEZE_ENTITY_POSITION(r, hide);
    A::SET_ENTITY_INVINCIBLE(r, hide);
}
void TalGiveUp(const char* why) {
    g_tal.gaveUp = true;
    g_keepTal = false;
    TalEndSpawn();
    TalDeletePed(g_tal.tal);
    Log(Fmt("corner: Tal KB swap: giving up (%s)", why).c_str());
    Help("~r~Couldn't make you Tal KB~s~ on this game version without M0. Staying Jason. F1 tries again.", 6000);
}
bool TalCanCall() {
    return Has("_CHANGE_PLAYER_TO_PED") && SHVI_API_HAS(shvi::api(), script_function_call) && SHVI_API_HAS(shvi::api(), script_object_pin);
}
void TalStartSpawn(const Ref& me) {
    if (!TalCanCall()) { TalGiveUp("this ScriptHook VI can't spawn peds or lacks _CHANGE_PLAYER_TO_PED"); return; }
    const Vec3 p = A::GET_ENTITY_COORDS(me, false);
    const float hd = A::GET_ENTITY_HEADING(me);
    std::uint64_t a[13] = {};
    a[0] = kModelDreQuan;
    a[1] = shvi_f2u(p.x) | (static_cast<std::uint64_t>(shvi_f2u(p.y)) << 32);
    a[2] = shvi_f2u(p.z);
    a[3] = shvi_f2u(hd);
    a[6] = 1;
    a[10] = 1;
    std::uint64_t task = 0;
    const int rc = shvi::script_function_call(kNativeModule, kCreatePedWrapper, a, 13, &task, 1);
    if (rc == SHVI_E_NOT_READY) return;  // no owning script this tick: the next step tries again
    Log(Fmt("corner: Tal KB swap: spawn -> status %d, task 0x%llX", rc, static_cast<unsigned long long>(task)).c_str());
    if (rc != SHVI_OK || !task) { if (++g_tal.fails >= 3) TalGiveUp("the game refused to spawn Tal KB 3 times"); return; }
    std::uint64_t pin = 0;
    if (shvi::script_object_pin(task, &pin) == SHVI_OK) g_tal.pin = pin;
    g_tal.spawning = true;
    g_tal.startMs = g_now;
    g_tal.at = p;
}
Ref TalFindSpawned(const Ref& me) {
    static std::vector<Ref> all(512);
    const int n = shvi::world_get_all(SHVI_ENTITY_PED, all.data(), static_cast<int>(all.size()));
    for (int i = 0; i < n && i < static_cast<int>(all.size()); ++i) {
        const Ref r = all[i];
        if (!Valid(r) || (r.lo == me.lo && r.hi == me.hi) || A::IS_PED_DEAD_OR_DYING(r, true)) continue;
        if (Dist(A::GET_ENTITY_COORDS(r, false), g_tal.at) > 6.0f) continue;
        if (SameModel(ModelOf(r), kModelDreQuan)) return r;
    }
    return Ref{};
}
// Hand the player to `ped`. True when the game now says the player ped is it.
bool TalTakeControl(const Ref& ped, int variant) {
    for (int i = 0; i < 100 && shvi::script_owner_tick() != SHVI_OK; ++i) shvi::wait(0);
    const bool* f = kTalFlags[std::clamp(variant, 0, kTalVariants - 1)];
    const bool rc = A::_CHANGE_PLAYER_TO_PED(A::GET_PLAYER_INDEX(), ped, f[0], f[1], f[2]);
    bool took = false;
    for (int i = 0; i < 60 && !took; ++i) {
        shvi::wait(0);
        const Ref now = A::PLAYER_PED_ID();
        took = now.lo == ped.lo && now.hi == ped.hi;
    }
    Log(Fmt("corner: Tal KB swap: _CHANGE_PLAYER_TO_PED(flags %d%d%d) -> %d, player is the new ped: %d",
            f[0], f[1], f[2], rc, took).c_str());
    return took;
}
// Every tick while you want to be Tal KB.
void TalStep() {
    const Ref me = A::PLAYER_PED_ID();
    if (!Valid(me) || g_tal.gaveUp) return;
    if (SameModel(ModelOf(me), kModelDreQuan)) { g_tal.fails = 0; return; }
    if (g_tal.spawning) {
        const Ref r = TalFindSpawned(me);
        if (Valid(r)) {
            TalEndSpawn();
            g_tal.tal = r;
            if (!CanSwapNow(me)) { TalDeletePed(g_tal.tal); return; }
            const Ref old = me;
            if (TalTakeControl(r, g_tal.variant)) {
                if (Valid(g_tal.jason) && !(g_tal.jason.lo == old.lo && g_tal.jason.hi == old.hi)) TalDeletePed(g_tal.jason);
                g_tal.jason = old;
                TalHide(old, true);
                g_tal.fails = 0;
                Help("Playing as Tal KB. F1 to switch back.", 3000);
                Log(Fmt("corner: Tal KB swap: done with flag set %d", g_tal.variant).c_str());
            } else {
                TalDeletePed(g_tal.tal);
                if (++g_tal.variant >= kTalVariants) TalGiveUp("_CHANGE_PLAYER_TO_PED didn't hand control over with any flag set");
            }
        } else if (g_now - g_tal.startMs > 6000) {
            TalEndSpawn();
            if (++g_tal.fails >= 3) TalGiveUp("Tal KB never appeared after 3 spawns");
        }
        return;
    }
    if (!CanSwapNow(me)) return;
    if (Has("IS_CUTSCENE_ACTIVE") && shvi::invoke<bool>(shvi::sdk::EngineHash("IS_CUTSCENE_ACTIVE"))) return;
    if (Has("IS_SCREEN_FADED_OUT") && shvi::invoke<bool>(shvi::sdk::EngineHash("IS_SCREEN_FADED_OUT"))) return;
    TalStartSpawn(me);
}
// F1 back: give you your old ped again, drop Tal KB.
void TalSwitchBack() {
    const Ref me = A::PLAYER_PED_ID();
    TalEndSpawn();
    if (Valid(g_tal.jason) && A::DOES_ENTITY_EXIST(g_tal.jason)) {
        const Vec3 p = A::GET_ENTITY_COORDS(me, false);
        TalHide(g_tal.jason, false);
        A::SET_ENTITY_COORDS(g_tal.jason, p, false, false, false, false, 0.0f);
        if (TalTakeControl(g_tal.jason, g_tal.variant)) {
            Ref old = me;
            if (SameModel(ModelOf(old), kModelDreQuan)) TalDeletePed(old);
            g_tal.jason = Ref{};
            g_tal.tal = Ref{};
            Help("Switched back. F1 to be Tal KB again.", 3000);
            return;
        }
        TalHide(g_tal.jason, true);
    }
    Help("Couldn't switch back right now. Dying or reloading gives you your character back.", 5000);
}
bool PswapLoaded();
bool PswapIsOn();
bool PswapSetOn(bool on);
void ToggleDreQuan() {
    if (PswapLoaded()) {  // the Protagonist Swap Mod does Tal KB; F1 only turns it on or off
        const bool on = !PswapIsOn();
        if (!PswapSetOn(on)) { Help("~r~Couldn't change protagonist-swap.ini.~s~ Use its F5 menu instead.", 5000); return; }
        Log(on ? "corner: F1 -> Protagonist Swap Mod on" : "corner: F1 -> Protagonist Swap Mod off");
        Help(on ? "Tal KB on (Protagonist Swap Mod). F1 to go back." : "Back to Jason's own look. F1 for Tal KB.", 3000);
        return;
    }
    if (!M0SwapPresent() && !g_m0Loaded) {  // our own look loader froze the game (crash 12-10 02:28): off without a swap mod
        Help("Tal KB needs the Protagonist Swap Mod: put protagonist-swap.dll in Larp\\mods and restart.", 6000);
        Log("corner: F1 without a swap mod: the mod's own Tal KB look is off (it froze the game)");
        return;
    }
    const Ref me = A::PLAYER_PED_ID();
    if (!CanSwapNow(me)) {
        Help("Can't switch character right now (get on foot first).", 3000);
        return;
    }
    if (M0SwapPresent() && g_swapIni) {  // M0 does it; the old model call is what it expects
        const bool toDre = !SameModel(ModelOf(me), kModelDreQuan);
        g_keepTal = toDre;
        SetPlayerModel(toDre ? kModelDreQuan : kModelJason, toDre ? "Tal KB" : "your character");
        return;
    }
    // You stay Jason's ped (save, wardrobe, story); only the look changes. TalLookStep does the work.
    g_keepTal = !g_keepTal;
    Help(g_keepTal ? "Putting on Tal KB's look..." : "Back to Jason's own look.", 2500);
    Changed();
}
// ---- Tal KB's look on Jason (M0's "pswap dress", rebuilt) --------------------------------------------------
// You stay Jason's own ped: save, wardrobe, story and stats stay his. The game dresses every ped through one
// function (RVA 0x2778520: ped, outfit key, ...). One MinHook detour on it hands the game Tal KB's outfit key
// whenever it dresses a ped with Jason's model, so the game streams and applies Tal KB's full look (head
// included) itself, and does it again after every death, load or wardrobe change. Only for game image
// larp-image-b99f876b74d4a77f.dll; every function's first bytes are checked, every raw call sits in SEH.
namespace tal_look {
#pragma pack(push, 1)
struct OutfitKey { std::uint32_t a, b; std::uint8_t k8, k9, lod, kb; };
#pragma pack(pop)
static_assert(sizeof(OutfitKey) == 12, "outfit key");
using DressFn = bool(__fastcall*)(void* ped, OutfitKey* key, std::uint8_t a3, std::uint32_t a4, std::uint64_t a5, std::uint64_t a6, void* cbA, void* cbB);
using ModelFn = void*(__fastcall*)(std::uint64_t model, std::uint32_t* outId, std::uint64_t zero);       // 0xbf810
using TableFn = std::uint8_t*(__fastcall*)(std::uint64_t model);                                        // 0xfb4c70
using LookupFn = OutfitKey*(__fastcall*)(OutfitKey* out, std::uint32_t modelId, std::uint32_t outfit);  // 0x75e940
using RecFn = std::uint8_t*(__fastcall*)(const OutfitKey* key);                                         // 0x2778940
using ApplyFn = bool(__fastcall*)(void* ped, OutfitKey* key, std::uint8_t a3, std::uint64_t token, void* cbA, void* cbB);  // 0x19e4e60
using StreamLookFn = void*(__fastcall*)(void* req, std::uint32_t modelId, OutfitKey* key, std::uint8_t flag);  // 0x5bafa20
using ReqLoadedFn = bool(__fastcall*)(void* req);                                                          // 0x51e7ff0
using ResolveFn = void(__fastcall*)(void* req, OutfitKey* out);                                            // 0x5bafb50
using ReqDtorFn = void(__fastcall*)(void* req);                                                            // 0x5da07d0
constexpr std::uint64_t kTal = 0x4B5B3483DC519808ull;
// M0's "StreamReq24": the game's own load request for a model's look. Kept alive while the look is worn.
alignas(16) std::uint8_t g_req[0x40] = {};
bool g_reqLive = false;
int g_reqLook = -1;

int g_state = 0;            // 0 not checked, 1 hook live, -1 off for this session
std::uintptr_t g_b = 0;
DressFn g_orig = nullptr;
volatile bool g_on = false;     // F1: wear Tal KB's look
volatile bool g_ready = false;  // g_key built and streamed
OutfitKey g_key{};              // Tal KB's look (persistent: the game may hold the pointer)
OutfitKey g_jasonKey{};         // the last look the game gave Jason, to switch back
volatile bool g_haveJason = false;
void* volatile g_jasonMI = nullptr;
int g_look = 0;                 // which of Tal KB's looks (0-3)
std::uint32_t g_modelId = 0;    // Tal KB's model id (M0 logged 3970)
volatile long g_swaps = 0;

bool Same(std::uintptr_t rva, const char* exp, std::size_t n) { return std::memcmp(reinterpret_cast<const void*>(g_b + rva), exp, n) == 0; }

bool __fastcall Dress(void* ped, OutfitKey* key, std::uint8_t a3, std::uint32_t a4, std::uint64_t a5, std::uint64_t a6, void* cbA, void* cbB) {
    bool swap = false;
    __try {
        if (ped && key && g_jasonMI && *reinterpret_cast<void**>(static_cast<std::uint8_t*>(ped) + 0x20) == g_jasonMI && (key->k8 & 0xF) == 3) {
            if (key->a != g_key.a || key->b != g_key.b) { g_jasonKey = *key; g_haveJason = true; }
            swap = g_on && g_ready && reinterpret_cast<RecFn>(g_b + 0x2778940)(&g_key) != nullptr;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        swap = false;
    }
    if (swap) { InterlockedIncrement(&g_swaps); return g_orig(ped, &g_key, a3, a4, a5, a6, cbA, cbB); }
    return g_orig(ped, key, a3, a4, a5, a6, cbA, cbB);
}

bool Install() {
    if (g_state) return g_state > 0;
    g_state = -1;
    HMODULE mods[1024];
    DWORD bytes = 0;
    if (!K32EnumProcessModules(GetCurrentProcess(), mods, sizeof(mods), &bytes)) return false;
    for (DWORD i = 0; i < bytes / sizeof(HMODULE); ++i) {
        char path[MAX_PATH];
        if (!GetModuleFileNameA(mods[i], path, MAX_PATH)) continue;
        const char* file = std::strrchr(path, '\\');
        if (_stricmp(file ? file + 1 : path, "larp-image-b99f876b74d4a77f.dll") == 0) g_b = reinterpret_cast<std::uintptr_t>(mods[i]);
    }
    if (!g_b) { Log("corner: Tal KB look: game image isn't larp-image-b99f876b74d4a77f (new game build?); off"); return false; }
    const bool ok = Same(0x2778520, "\x41\x57\x41\x56\x41\x55\x41\x54\x56\x57\x55\x53\x48\x81\xEC\x08\x01\x00\x00", 19) &&
                    Same(0x2778940, "\x56\x57\x53\x48\x83\xec\x30\x48\x8d\x74\x24\x28", 12) &&
                    Same(0x075e940, "\x56\x48\x83\xec\x20\x48\xb8\x00\x00\x00\x00\x00\x00\x03\xff", 15) &&
                    Same(0x0fb4c70, "\x56\x57\x53\x48\x83\xec\x20\x48\x8b\x3d", 10) &&
                    Same(0x19e4ec8, "\xE8\x53\x36\xD9\x00", 5) &&
                    Same(0x00bf810, "\x56\x57\x55\x53\x48\x85\xc9\x74\x4b", 9) &&
                    Same(0x19e4e60, "\x56\x57\x53\x48\x81\xec\x90\x00\x00\x00", 10) &&
                    Same(0x5bafa20, "\x41\x56\x56\x57\x55\x53\x48\x83\xec\x70\x89\x54\x24\x48\x66\xc7", 16) &&
                    Same(0x51e7ff0, "\x56\x48\x83\xec\x20\x48\x89\xce\xe8\xe3\x00\x12\x00\x84\xc0\x74", 16) &&
                    Same(0x5bafb50, "\x48\x89\xc8\x0f\xb7\x09\xf7\xc1\xff\x3f\x00\x00\x74\x0b\x48\x89", 16) &&
                    Same(0x5da07d0, "\x56\x48\x83\xec\x20\x48\x89\xce\xe8\x13\x4f\x53\xff\x48\x89\xf1", 16);
    if (!ok) { Log("corner: Tal KB look: game code doesn't match; off"); return false; }
    {   const std::uint8_t b0 = *reinterpret_cast<const std::uint8_t*>(g_b + 0x2778520);
        if (b0 == 0xE9 || b0 == 0xFF) { Log("corner: Tal KB look: dress function already hooked by another tool; off"); return false; } }
    MH_STATUS st = MH_Initialize();
    if (st != MH_OK && st != MH_ERROR_ALREADY_INITIALIZED) { Log(Fmt("corner: Tal KB look: MinHook init %d; off", st).c_str()); return false; }
    void* target = reinterpret_cast<void*>(g_b + 0x2778520);
    st = MH_CreateHook(target, reinterpret_cast<void*>(&Dress), reinterpret_cast<void**>(&g_orig));
    if (st == MH_OK) st = MH_EnableHook(target);
    if (st != MH_OK) { Log(Fmt("corner: Tal KB look: hook failed (%d); off", st).c_str()); return false; }
    g_state = 1;
    Log("corner: Tal KB look: dress hook on");
    return true;
}

void DropReq() {
    if (!g_reqLive) return;
    g_reqLive = false;
    g_reqLook = -1;
    __try { reinterpret_cast<ReqDtorFn>(g_b + 0x5da07d0)(g_req); } __except (EXCEPTION_EXECUTE_HANDLER) {}
}
// Script thread. Ask the game to load Tal KB's look g_look (once), then wait for it. 1 ready, 0 not yet, -1 failed.
int BuildRaw(int look) {
    if (!g_reqLive || g_reqLook != look) {
        DropReq();
        std::uint32_t id = 0x3fffff;
        if (!reinterpret_cast<ModelFn>(g_b + 0x00bf810)(kTal, &id, 0) || (id & 0x3fffff) == 0x3fffff) return -1;
        std::uint8_t* t = reinterpret_cast<TableFn>(g_b + 0x0fb4c70)(kTal);
        if (!t) return -1;
        const std::uint32_t n = *reinterpret_cast<std::uint32_t*>(t + 4);
        std::uint8_t* e = *reinterpret_cast<std::uint8_t**>(t + 8);
        if (!n || !e) return -1;
        std::uint32_t outfit = 0;
        int seen = 0;
        for (std::uint32_t i = 0; i < n && !outfit; ++i)
            if (e[i * 0x20 + 0x18] && seen++ == look) outfit = *reinterpret_cast<std::uint32_t*>(e + i * 0x20);
        if (!outfit) outfit = *reinterpret_cast<std::uint32_t*>(e);  // fewer looks than asked: the first
        OutfitKey k{};
        reinterpret_cast<LookupFn>(g_b + 0x075e940)(&k, id, outfit);
        if (!k.a) return -1;
        std::memset(g_req, 0, sizeof(g_req));
        OutfitKey sk = k;
        reinterpret_cast<StreamLookFn>(g_b + 0x5bafa20)(g_req, id, &sk, 1);  // loads model + look (~1 frame)
        g_reqLive = true;
        g_reqLook = look;
        g_modelId = id & 0x3fffff;
    }
    if (!reinterpret_cast<ReqLoadedFn>(g_b + 0x51e7ff0)(g_req)) return 0;
    OutfitKey r{};
    reinterpret_cast<ResolveFn>(g_b + 0x5bafb50)(g_req, &r);
    if (!r.a) r = *reinterpret_cast<OutfitKey*>(g_req + 8);
    const std::uint8_t* rec = reinterpret_cast<RecFn>(g_b + 0x2778940)(&r);
    if (!rec) return 0;
    const std::uint8_t rl = rec[0x39];
    if (rl && (r.lod & rl)) r.lod &= rl;
    g_key = r;
    return 1;
}
int BuildSafe(int look) {
    __try { return BuildRaw(look); } __except (EXCEPTION_EXECUTE_HANDLER) { return -2; }
}
// Script thread: dress the player now with `key` (the call M0 made, two zeroed callbacks).
bool ApplyRaw(OutfitKey* key) {
    void* ped = *reinterpret_cast<void**>(g_b + 0xab56e38);
    if (reinterpret_cast<std::uintptr_t>(ped) < 0x10000) return false;
    const std::uint8_t* rec = reinterpret_cast<RecFn>(g_b + 0x2778940)(key);
    if (!rec) return false;
    alignas(16) std::uint8_t cbA[32] = {}, cbB[32] = {};
    return reinterpret_cast<ApplyFn>(g_b + 0x19e4e60)(ped, key, 2, *reinterpret_cast<const std::uint64_t*>(rec + 0x3d8), cbA, cbB);
}
bool ApplySafe(OutfitKey* key) {
    __try { return ApplyRaw(key); } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
void* PlayerMI() {
    __try {
        const std::uint8_t* ped = *reinterpret_cast<std::uint8_t**>(g_b + 0xab56e38);
        return reinterpret_cast<std::uintptr_t>(ped) < 0x10000 ? nullptr : *reinterpret_cast<void* const*>(ped + 0x20);
    } __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; }
}
}  // namespace tal_look

// Every few hundred ms on the script thread: keep the hook fed (Jason's model info, Tal KB's key) and put the
// look on once it's streamed.
void TalLookStep(const Ref& me) {
    using namespace tal_look;
    static int nextMs = 0, waitMs = 0, built = -1, applied = -1, fails = 0;
    static long lastSwaps = 0;
    if (g_now - nextMs < 0) return;
    nextMs = g_now + 300;
    if (!g_keepTal && !g_on) return;
    if (PswapLoaded()) return;  // the Protagonist Swap Mod hooks the same dress function: never stack ours on it
    M0SwapPresent();
    if (g_m0Loaded) return;  // M0 hooks the same dress function: leave the look to it, never stack hooks
    if (!Install()) return;
    if (!Valid(me)) return;
    if (SameModel(ModelOf(me), kModelJason)) g_jasonMI = PlayerMI();  // you're Jason underneath, always
    g_on = g_keepTal;
    if (!g_on) {
        if (applied != -1 && g_haveJason && g_ready) {  // F1 off: give Jason his own look back
            OutfitKey j = g_jasonKey;
            g_ready = false;  // the hook stops swapping first
            ApplySafe(&j);
            Log("corner: Tal KB look: off, Jason's look back");
        }
        applied = -1;
        g_ready = false;
        DropReq();
        return;
    }
    if (!g_jasonMI) return;  // not Jason right now (a mission character?): wait
    static int firstSeenMs = 0;  // play.log 12-10: loading the look 0.3 s after the save hit a game assert; let the world settle
    if (!firstSeenMs) firstSeenMs = g_now ? g_now : 1;
    if (g_now - firstSeenMs < 15000) return;
    if (!g_ready || built != g_look) {
        if (built != g_look) { waitMs = g_now; built = g_look; g_ready = false; }
        const int r = BuildSafe(g_look);
        if (r == 1) { g_ready = true; Log(Fmt("corner: Tal KB look %d ready (model id %u, outfit %08X:%08X, thread %lu)", g_look, g_modelId, g_key.a, g_key.b, GetCurrentThreadId()).c_str()); }
        else if (r == -2) {  // the game faulted inside the look load: retrying left the screen black (play.log 12-10)
            g_keepTal = false; g_on = false; fails = 0; DropReq();
            Log("corner: Tal KB look: the game faulted loading it; off for this session");
            Help("~r~Tal KB's look broke on this game version~s~ and is off. Restart the game if the screen goes black.", 8000);
        } else if (r < 0 || g_now - waitMs > 20000) {
            Log(Fmt("corner: Tal KB look: couldn't load Tal KB's look (%d); trying again in a minute", r).c_str());
            if (++fails >= 3) { g_keepTal = false; g_on = false; Help("~r~Couldn't load Tal KB's look~s~ on this game version. Staying Jason's look. F1 tries again.", 6000); fails = 0; }
            DropReq();
            nextMs = g_now + 60000; built = -1;
            return;
        } else return;  // still streaming
    }
    if (applied != g_look && CanSwapNow(me)) {
        OutfitKey k = g_key;
        if (ApplySafe(&k)) { applied = g_look; fails = 0; Help("Looking like Tal KB. You're still Jason underneath. F1 to switch back.", 3000); }
        Log(Fmt("corner: Tal KB look %d applied: %d (hook swaps so far %ld)", g_look, applied == g_look, g_swaps).c_str());
    }
    if (g_swaps != lastSwaps) { Debug(Fmt("corner: Tal KB look: game re-dressed Jason, swapped (%ld)", g_swaps).c_str()); lastSwaps = g_swaps; }
}
// True if the file contains `text` (read in 1 MB pieces; false if it can't be read).
bool FileHasText(const std::string& path, const char* text) {
    FILE* f = std::fopen(path.c_str(), "rb");
    if (!f) return false;
    const std::size_t n = std::strlen(text);
    std::vector<char> buf(1 << 20);
    std::size_t keep = 0;
    bool found = false;
    for (;;) {
        const std::size_t got = std::fread(buf.data() + keep, 1, buf.size() - keep, f);
        if (got == 0) break;
        const std::size_t len = keep + got;
        if (std::search(buf.begin(), buf.begin() + static_cast<std::ptrdiff_t>(len), text, text + n) != buf.begin() + static_cast<std::ptrdiff_t>(len)) { found = true; break; }
        keep = std::min(n - 1, len);  // a match may straddle two pieces
        std::memmove(buf.data(), buf.data() + len - keep, keep);
    }
    std::fclose(f);
    return found;
}
// M0 is optional. With its protagonist swap installed it dresses Tal KB itself; without it the mod does:
// every few seconds, if you're Jason again (death, load, mission), swap back when it's safe, backing off on failures.
bool M0SwapPresent() {
    static int known = -1;
    if (known < 0) {
        const std::string ini = PluginDir() + "..\\..\\..\\M0ModMenu\\trainer\\protagonist-swap.ini";
        const std::string dll = PluginDir() + "..\\..\\dxgi.dll";
        // Larp\bin\dxgi.dll is only M0 if it says so: OptiScaler (frame generation) also installs as dxgi.dll, and
        // taking it for M0 left nobody swapping you, so you stayed Jason in Tal KB's clothes with no head.
        bool m0 = FileHasText(dll, "M0 Mod Menu");
        // M0 may load under another proxy name (version.dll, winmm.dll...) when OptiScaler has dxgi.dll: check
        // every DLL loaded from Larp\bin.
        std::string m0Name = m0 ? "dxgi.dll" : "";
        if (!m0) {
            HMODULE mods[1024];
            DWORD bytes = 0;
            char exe[MAX_PATH] = {};
            GetModuleFileNameA(nullptr, exe, MAX_PATH);
            std::string bin = exe;
            bin = bin.substr(0, bin.find_last_of('\\') + 1);
            if (K32EnumProcessModules(GetCurrentProcess(), mods, sizeof(mods), &bytes))
                for (DWORD i = 0; i < bytes / sizeof(HMODULE) && !m0; ++i) {
                    char path[MAX_PATH];
                    if (!GetModuleFileNameA(mods[i], path, MAX_PATH)) continue;
                    const std::string p = path;
                    if (_strnicmp(p.c_str(), bin.c_str(), bin.size()) != 0 || p.find('\\', bin.size()) != std::string::npos) continue;
                    if (_strnicmp(p.c_str() + bin.size(), "larp", 4) == 0) continue;  // the game itself (GBs): never M0
                    if (FileHasText(p, "M0 Mod Menu")) { m0 = true; m0Name = p.substr(bin.size()); }
                }
        }
        g_m0Loaded = m0;  // M0 hooks the dress function: never stack ours on it, ini or not
        known = GetFileAttributesA(ini.c_str()) != INVALID_FILE_ATTRIBUTES && m0;
        Log(known ? Fmt("corner: M0 found (%s); M0 handles Tal KB's look, the mod's own look hook stays off", m0Name.c_str()).c_str()
                  : GetModuleHandleA("protagonist-swap.dll") ? "corner: no M0; the Protagonist Swap Mod handles Tal KB (F1 toggles it)"
                  : "corner: no M0 and no Protagonist Swap Mod; the mod's own Tal KB look (F1) is experimental");
    }
    return known == 1;
}
// The Protagonist Swap Mod (GPL-3, github.com/Sweet-Victory; Larp loads it from Larp\mods\protagonist-swap.dll).
// It dresses Jason as Tal KB on the game's own thread; our own look code would hook the same dress function, so
// with it loaded ours stays off and F1 only flips its "mod = on/off" (it re-reads its ini every second).
std::string PswapIni() {
    static std::string ini;
    static bool looked = false;
    if (!looked) {
        looked = true;
        if (HMODULE m = GetModuleHandleA("protagonist-swap.dll")) {
            char p[MAX_PATH] = {};
            if (GetModuleFileNameA(m, p, MAX_PATH)) {
                ini = p;
                ini = ini.substr(0, ini.find_last_of('\\') + 1) + "protagonist-swap.ini";
            }
            Log(Fmt("corner: Protagonist Swap Mod loaded (%s); it handles Tal KB, F1 turns it on/off", ini.c_str()).c_str());
        }
    }
    return ini;
}
bool PswapLoaded() { return !PswapIni().empty(); }
// Sets "mod = on|off" in its ini. Returns false if the file can't be read or written.
bool PswapSetOn(bool on) {
    const std::string path = PswapIni();
    std::FILE* f = std::fopen(path.c_str(), "rb");
    if (!f) return false;
    std::string text, line;
    char buf[4096];
    std::size_t n;
    while ((n = std::fread(buf, 1, sizeof(buf), f)) > 0) text.append(buf, n);
    std::fclose(f);
    std::string out;
    bool done = false;
    std::size_t at = 0;
    while (at < text.size()) {
        std::size_t e = text.find('\n', at);
        if (e == std::string::npos) e = text.size(); else ++e;
        line = text.substr(at, e - at);
        if (!done && line.rfind("mod", 0) == 0 && line.find('=') != std::string::npos && line.find_first_not_of(" \t", 3) == line.find('=')) {
            line = std::string("mod = ") + (on ? "on" : "off") + "\r\n";
            done = true;
        }
        out += line;
        at = e;
    }
    if (!done) out = std::string("mod = ") + (on ? "on" : "off") + "\r\n" + out;
    const std::string tmp = path + ".zoelife.tmp";  // not ".new": the swap mod saves through protagonist-swap.ini.new
    f = std::fopen(tmp.c_str(), "wb");
    if (!f) return false;
    const bool ok = std::fwrite(out.data(), 1, out.size(), f) == out.size();
    std::fclose(f);
    if (ok && MoveFileExA(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING)) return true;
    DeleteFileA(tmp.c_str());
    return false;
}
bool PswapIsOn() {
    std::FILE* f = std::fopen(PswapIni().c_str(), "rb");
    if (!f) return false;
    char line[512];
    bool on = true;
    while (std::fgets(line, sizeof(line), f))
        if (std::strncmp(line, "mod", 3) == 0 && std::strchr(line, '=')) { on = std::strstr(line, "off") == nullptr; break; }
    std::fclose(f);
    return on;
}

void TalLookStep(const Ref& me);
void KeepTalStep() {
    if (PswapLoaded()) return;  // the Protagonist Swap Mod keeps you Tal KB
    if (M0SwapPresent() && g_swapIni) return;  // M0 keeps you Tal KB
    TalLookStep(A::PLAYER_PED_ID());
}

// ---- the plug: Boobie Ike, always at Jack of Hearts ------------------------------------------------------
struct Plug {
    Ref ped{};
    bool spawning = false;
    int spawnStartMs = 0, nextTryMs = 0, tries = 0;
    std::uint64_t pin = 0;
    bool ours = false;  // we spawned him (so we may move him); the game's own Boobie is never touched
} g_plug;

// Properties can be moved (some of the map list's points sit behind gates). x,y,z of 0 = the built-in point.
float g_propMove[corner::kPropertyCount][3] = {};
Vec3 PropPos(int i) {
    if (g_propMove[i][0] != 0.0f || g_propMove[i][1] != 0.0f) return V(g_propMove[i][0], g_propMove[i][1], g_propMove[i][2]);
    const corner::PropertyDef& p = corner::kProperties[i];
    return V(p.x, p.y, p.z);
}
Vec3 PlugPos() { return V(g_set.plugX, g_set.plugY, g_set.plugZ); }
float PlugDist() {
    if (Valid(g_plug.ped) && A::DOES_ENTITY_EXIST(g_plug.ped)) return Dist(g_pos, A::GET_ENTITY_COORDS(g_plug.ped, false));
    return Dist(g_pos, PlugPos());
}
bool WithPlug() { return PlugDist() <= g_set.plugRadius; }

void EndPlugSpawn() {
    if (g_plug.pin) shvi::script_object_unpin(g_plug.pin);
    g_plug.pin = 0;
    g_plug.spawning = false;
}

// A Boobie already at the club (the game's own, or one we spawned earlier).
Ref FindBoobie() {
    static std::vector<Ref> all(512);
    const int n = shvi::world_get_all(SHVI_ENTITY_PED, all.data(), static_cast<int>(all.size()));
    for (int i = 0; i < n && i < static_cast<int>(all.size()); ++i) {
        const Ref r = all[i];
        if (!Valid(r) || A::IS_PED_DEAD_OR_DYING(r, true)) continue;
        if (Dist(A::GET_ENTITY_COORDS(r, false), PlugPos()) > 40.0f) continue;
        if (SameModel(ModelOf(r), kModelBoobie)) return r;
    }
    return Ref{};
}

// Mark him as the plug. A Boobie the game placed is left where the game put him and is never re-tasked
// (re-tasking script-driven peds crashes the game); one we spawned is pinned to his spot.
void SetUpBoobie(const Ref& r, bool ours) {
    g_plug.ped = r;
    g_plug.ours = ours;
    if (ours) {
        A::SET_ENTITY_HEADING(r, g_set.plugHeading);
        A::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(r, true);
        A::SET_ENTITY_INVINCIBLE(r, true);
        A::FREEZE_ENTITY_POSITION(r, false);
    }
    Log(Fmt("corner: %s at %s", ours ? "Boobie spawned" : "found the game's Boobie; using him", g_set.plugSpot.c_str()).c_str());
    g_dirty = true;
}

// Ask the game's own script wrapper to create Boobie (same call as the trainer's ped spawn).
void SpawnBoobie() {
    if (!SHVI_API_HAS(shvi::api(), script_function_call) || !SHVI_API_HAS(shvi::api(), script_object_pin)) {
        g_set.spawnPlug = false;
        Log("corner: this ScriptHook VI can't spawn peds; Boobie's spot works without him");
        return;
    }
    const Vec3 p = PlugPos();
    std::uint64_t a[13] = {};
    a[0] = kModelBoobie;
    a[1] = shvi_f2u(p.x) | (shvi_f2u(p.y) << 32);
    a[2] = shvi_f2u(p.z);
    a[3] = shvi_f2u(g_set.plugHeading);
    a[6] = 1;
    a[10] = 1;
    std::uint64_t task = 0;
    const int rc = shvi::script_function_call(kNativeModule, kCreatePedWrapper, a, 13, &task, 1);
    if (rc == SHVI_E_NOT_READY) {  // no script that may own a ped on this tick: try again shortly
        g_plug.nextTryMs = g_now + 200;
        return;
    }
    ++g_plug.tries;
    Log(Fmt("corner: spawning Boobie (try %d) -> status %d, task 0x%llX", g_plug.tries, rc, static_cast<unsigned long long>(task)).c_str());
    if (rc != SHVI_OK || !task) {
        g_plug.nextTryMs = g_now + 5000;
        return;
    }
    std::uint64_t pin = 0;
    if (shvi::script_object_pin(task, &pin) == SHVI_OK) g_plug.pin = pin;
    g_plug.spawning = true;
    g_plug.spawnStartMs = g_now;
}

void StepPlug() {
    if (Valid(g_plug.ped)) {
        if (!A::DOES_ENTITY_EXIST(g_plug.ped) || A::IS_PED_DEAD_OR_DYING(g_plug.ped, true)) {
            g_plug.ped = Ref{};
            g_plug.nextTryMs = g_now + 60000;  // he'll be back
            Log("corner: Boobie is gone");
            g_dirty = true;
        }
        return;
    }
    if (g_plug.spawning) {
        const Ref r = FindBoobie();
        if (Valid(r)) {
            EndPlugSpawn();
            SetUpBoobie(r, true);
            g_plug.tries = 0;
        } else if (g_now - g_plug.spawnStartMs > 5000) {
            EndPlugSpawn();
            g_plug.nextTryMs = g_now + (g_plug.tries >= 10 ? 120000 : 1000);
            if (g_plug.tries >= 10) {
                g_plug.tries = 0;
                Log("corner: Boobie didn't show after 10 tries; trying again in 2 minutes");
            }
        }
        return;
    }
    if (Dist(g_pos, PlugPos()) > 150.0f || g_now < g_plug.nextTryMs) return;
    const Ref there = FindBoobie();
    if (Valid(there)) return SetUpBoobie(there, false);
    if (g_set.spawnPlug) SpawnBoobie();
    else g_plug.nextTryMs = g_now + 5000;
}

// ---- blips (best effort: creating blips from a plugin is untested) -------------------------------------
struct Blips {
    bool made = false;
    int plug = 0;
    int props[corner::kPropertyCount] = {};
} g_blips;

// Map icon categories (corner_blips.inc has the picker; these let the blip code below use it).
enum BlipCat {
    kBcPlug,        // Boobie's meet
    kBcLoc,         // Big Loc
    kBcProperty,    // your properties
    kBcTurfYours,   // turf circles: held by you
    kBcTurfRival,   // turf circles: owned by someone else
    kBcTurfOpen,    // turf circles: nobody's
    kBcCrew,        // crew / backup on the map
    kBcGas,         // gas stations (baggies) -- only drawn when g_blipGasPins is on
    kBcMeet,        // meets / pickups (sneaker connect)
    kBcRun,         // runs
    kBcGps,         // GPS pin
    kBcYaz,         // Yaz, who washes money
    kBcOrder,       // phone: client drop-offs
    kBcScout,       // phone: scouted spots (F3)
    kBlipCatCount
};
bool g_blipFocus = true;  // Map Icons > Deal Focus: only Boobie and Yaz until a deal is taken
int BlipAddAt(int cat, const Vec3& at);
void BuyerSonar(const Ref& r);
int BlipAddRadius(int cat, const Vec3& at, float radius);
int BlipAddEntity(int cat, const Ref& r);

void MakeBlips() {
    if (g_blips.made || !g_showBlips || !Has("BLIP_ADD_FOR_COORDS")) return;
    if (shvi::script_owner_tick() != SHVI_OK) return;  // blips belong to the running script
    g_blips.made = true;
    g_blips.plug = BlipAddAt(kBcPlug, PlugPos());
    for (int i = 0; i < corner::kPropertyCount; ++i) {
        g_blips.props[i] = BlipAddAt(kBcProperty, PropPos(i));
    }
    // Turf: a circle on the map over every hood and hot spot (area style, seen in the game's scripts).
    int turfOk = 0;
    turfOk = -1;  // drawn per owner by the street-life layer
    Log(Fmt("corner: blips -> plug %d (exists %d), first property %d, turf circles: see the \"turf circles made\" line (%d/%d)",
            g_blips.plug, g_blips.plug && Has("DOES_BLIP_EXIST") ? A::DOES_BLIP_EXIST(g_blips.plug) : -1, g_blips.props[0], turfOk,
            static_cast<int>(g_set.turf.size())).c_str());
}

// Boobie's pin follows the meet spot.
// Only on an owner tick: called when Boobie despawns (any tick), it removed his pin and both re-adds faulted
// (shvi.log 12-10 04:33:26), leaving no pin. Off an owner tick it waits; LifeBlips finishes it.
bool g_plugBlipMove = false;
void DropBlip(int& h);
void MovePlugBlip() {
    if (!g_blips.made || !Has("BLIP_ADD_FOR_COORDS")) return;
    if (shvi::script_owner_tick() != SHVI_OK) { g_plugBlipMove = true; return; }
    g_plugBlipMove = false;
    DropBlip(g_blips.plug);
    g_blips.plug = BlipAddAt(kBcPlug, PlugPos());
}

// ---- turf ---------------------------------------------------------------------------------------------
int TurfHere() { return corner::TurfAt(g_set, g_pos.x, g_pos.y); }
std::string TurfLabel(int t) {
    if (t < 0) return "No man's land";
    const corner::Turf& u = g_set.turf[t];
    return u.kind == corner::TurfKind::Hot ? u.name + " (hot)" : u.name;
}

void MarkTurf(corner::TurfKind kind) {
    corner::Turf t;
    int n = 1;
    for (const corner::Turf& u : g_set.turf) n += u.name.rfind("Block ", 0) == 0 || u.name.rfind("Hot spot ", 0) == 0 ? 1 : 0;
    t.name = Fmt(kind == corner::TurfKind::Hood ? "Block %d" : "Hot spot %d", n);
    t.key = corner::TurfKey(t.name);
    t.x = g_pos.x;
    t.y = g_pos.y;
    t.radius = kind == corner::TurfKind::Hood ? 150.0f : 120.0f;
    t.kind = kind;
    if (!corner::AppendTurf(g_turfPath.c_str(), t)) {
        Help("Couldn't write zoelife_turf.ini.", 3000);
        return;
    }
    g_set.turf.push_back(t);
    Log(Fmt("corner: marked turf %s at %.1f %.1f r %.0f (%s)", t.name.c_str(), t.x, t.y, t.radius, kind == corner::TurfKind::Hood ? "hood" : "hot").c_str());
    Help(Fmt("Marked %s here (%.0fm around you).~n~Rename it in zoelife_turf.ini.", t.name.c_str(), t.radius));
    g_dirty = true;
}

// ---- props: bags and cash in hands during a deal ---------------------------------------------------------
// Objects come from the game's own script wrapper (module "native", the trainer's SpawnObject): the call
// returns a Task; once its status reaches 5 the new object is at task + 0x28. The task is pinned meanwhile.
constexpr std::uint32_t kCreateObjectWrapper = 0x1BE38u;
constexpr std::uint64_t kPropProduct[corner::ProductCount] = {
    0x6617D8869E9FB710ull,  // prop_am_com_drugs_weed_bagged_01a
    0xED10C468D1A76962ull,  // prop_am_drinkable_plastic_cup_01a (the lean cup; no purple-cup model exists)
    0x4622341466E1FC28ull,  // prop_am_com_drugs_meth_bagged_01a
    0x700A7B9C80F38305ull,  // prop_am_com_drugs_coke_bagged_01a
};
constexpr std::uint64_t kPropCash = 0xC8EBED70ABE6C7A3ull;  // prop_am_com_cash_roll_pocket_01a
constexpr std::uint64_t kPropCashStack = 0x96CBFC2474941578ull;  // prop_am_com_cash_strap_bagged_01a (big deals)
constexpr std::uint64_t kPropBackpack = 0xCC8B2EC5037E818Dull;   // prop_am_con_bag_player_duffle_01a (ounces and up)
// Checked against nativedb names/models.tsv (2026-12-08). The old lean cup, cash stack and backpack names
// don't exist in the game, so those never spawned.
constexpr std::uint64_t kPropTest[] = {0x6617D8869E9FB710ull, 0xED10C468D1A76962ull, 0x4622341466E1FC28ull,
    0x700A7B9C80F38305ull, 0xC8EBED70ABE6C7A3ull, 0x96CBFC2474941578ull, 0xCC8B2EC5037E818Dull,
    0x57147A01FDD70491ull /* rucksack */, 0xB1DBBDCB99195042ull /* pills bottle */, 0xFD9524DB2F9E8205ull /* pharma bag */};
// Model keys are the low half of MurmurHash3_x64_128 of the name (checked against the weed bag's key).

// What changes hands: a bag (or the lean cup) for small sales, a backpack for an ounce and up; a roll of
// cash, or a stack when it's real money.
// A prop you captured in the world (Debug / Test > Capture Nearest Prop) replaces the default for that product.
std::uint64_t g_propOverride[corner::ProductCount] = {};
constexpr std::uint64_t kPropRucksack = 0x57147A01FDD70491ull;   // prop_am_con_bag_player_rucksack_01a
constexpr std::uint64_t kPropCashPile = 0xEFFFD54F1D2716A5ull;   // prop_am_com_cash_pile_pocket_01a
constexpr std::uint64_t kPropPharmaBag = 0xFD9524DB2F9E8205ull;  // prop_am_com_drugs_pharma_bagged_01a
std::uint64_t ProductProp(corner::Product p, int units) {
    const int big = p == corner::Weed ? 8 : 10;
    if (units >= big * 4) return kPropRucksack;  // weight: the book bag too (the duffel looked wrong in hand)
    if (units >= big) return kPropRucksack;      // an ounce and up: a rucksack
    if (g_propOverride[p]) return g_propOverride[p];
    if (p == corner::Lean && units >= 4) return kPropPharmaBag;  // a few bottles bagged up
    return kPropProduct[p];
}
std::uint64_t CashProp(int paid) { return paid >= 600 ? kPropCashStack : paid >= 250 ? kPropCashPile : kPropCash; }
int g_handBone = 57005;  // SKEL_R_Hand (RAGE id; unverified for VI). ini hand_bone= overrides (Debug > Test Hand Position)

bool ReadMem(std::uint64_t at, void* out, std::size_t n) {
    __try {
        std::memcpy(out, reinterpret_cast<const void*>(at), n);
        return true;
    } __except (1) {
        return false;
    }
}

struct PropJob {
    int id = 0;
    std::uint64_t model = 0;
    Ref holder{};
    std::uint64_t task = 0, pin = 0;
    int startMs = 0, tries = 0;
    bool waiting = false;  // waiting for a tick that may create objects
    bool placed = false;   // #26: set on the ground at `at` (stall furniture), not held
    Vec3 at{};
    float heading = 0.0f;
};
struct LiveProp {
    int id = 0;
    Ref obj{};
    int deleteAtMs = 0;  // 0: until asked
};
std::vector<PropJob> g_propJobs;
std::vector<LiveProp> g_props;
int g_nextPropId = 1;
bool g_propsOff = false;  // spawning failed hard: deals run without props
// Bags and cash rolls in hands during a hand-off. Off by default: on this build they don't stay in the hand (the
// hand bone isn't known), so a bag floats in the air and lands as a pickup you'd carry around. The sale, the money
// (dirty cash, TrapPay) and the rest work the same without them. ini: handoff_props=1 turns them back on.
bool g_handoffProps = false;

void StartPropCall(PropJob& j) {
    const Vec3 p = j.placed ? j.at : Valid(j.holder) && A::DOES_ENTITY_EXIST(j.holder) ? A::GET_ENTITY_COORDS(j.holder, false) : g_pos;
    std::uint64_t a[10] = {};
    a[0] = j.model;
    a[1] = shvi_f2u(p.x) | (shvi_f2u(p.y) << 32);
    a[2] = shvi_f2u(p.z + 1.0f);
    std::uint64_t task = 0;
    const int rc = shvi::script_function_call(kNativeModule, kCreateObjectWrapper, a, 10, &task, 1);
    j.waiting = rc == SHVI_E_NOT_READY;
    if (rc != SHVI_OK || !task) {
        if (!j.waiting) ++j.tries;
        return;
    }
    j.task = task;
    std::uint64_t pin = 0;
    if (shvi::script_object_pin(task, &pin) == SHVI_OK) j.pin = pin;
    j.startMs = g_now;
}

// Spawn `model` and put it in `holder`'s right hand. Returns an id for DropProp.
int HoldProp(std::uint64_t model, const Ref& holder) {
    if (g_propsOff || !SHVI_API_HAS(shvi::api(), script_function_call) || !SHVI_API_HAS(shvi::api(), script_object_pin)) return 0;
    PropJob j;
    j.id = g_nextPropId++;
    j.model = model;
    j.holder = holder;
    StartPropCall(j);
    g_propJobs.push_back(j);
    return j.id;
}

void DeleteObj(Ref obj) {
    if (!Valid(obj) || !A::DOES_ENTITY_EXIST(obj)) return;
    // No detach first: if the delete is refused, a detached bag would fall and become a pickup.
    A::SET_ENTITY_AS_MISSION_ENTITY(obj, true, true);
    Ref o = obj;
    A::DELETE_OBJECT(reinterpret_cast<std::uint64_t>(&o));
    if (A::DOES_ENTITY_EXIST(obj)) {  // still here: hide it so it can't be picked up
        if (Has("SET_ENTITY_VISIBLE")) A::SET_ENTITY_VISIBLE(obj, false);
        Log("corner: a prop wasn't deleted; hidden instead");
    }
}

// Remove a prop now (delayMs 0) or later. A prop still spawning is cancelled.
void DropProp(int id, int delayMs = 0) {
    if (!id) return;
    for (std::size_t i = 0; i < g_propJobs.size(); ++i)
        if (g_propJobs[i].id == id) {
            if (g_propJobs[i].pin) shvi::script_object_unpin(g_propJobs[i].pin);
            g_propJobs.erase(g_propJobs.begin() + static_cast<std::ptrdiff_t>(i));
            return;
        }
    for (LiveProp& p : g_props)
        if (p.id == id) p.deleteAtMs = g_now + (delayMs > 0 ? delayMs : 1);
}

// #26: put a prop on the ground (not a pickup model!). Returns an id for DropProp.
int PlaceProp(std::uint64_t model, const Vec3& at, float heading) {
    if (g_propsOff || !SHVI_API_HAS(shvi::api(), script_function_call) || !SHVI_API_HAS(shvi::api(), script_object_pin)) return 0;
    PropJob j;
    j.id = g_nextPropId++;
    j.model = model;
    j.placed = true; j.at = at; j.heading = heading;
    StartPropCall(j);
    g_propJobs.push_back(j);
    return j.id;
}
// #26/#28: a corner stall: a stool and a cooler (no table model known yet) next to you when the corner opens; gone when it
// closes. Models are from the game's model list (prop_am_*); none are pickups. ini corner_stall=0 turns it off.
constexpr std::uint64_t kStallStool = 0x89E53EDD3F149EABull;   // prop_am_chair_stool_06a
constexpr std::uint64_t kStallCooler = 0x284DF2EE84C33BB3ull;  // prop_am_champagne_bleuterd_cooler_01a
std::vector<int> g_stallProps;
void StallDown() { for (int id : g_stallProps) DropProp(id, 0); g_stallProps.clear(); }
void StallUp(const Vec3& at, float heading) {
    StallDown();
    const float h = heading * 0.0174533f;
    auto off = [&](float side, float fwd) { return V(at.x + std::cos(h) * side - std::sin(h) * fwd, at.y + std::sin(h) * side + std::cos(h) * fwd, at.z); };
    if (int id = PlaceProp(kStallStool, off(1.2f, 0.0f), heading)) g_stallProps.push_back(id);
    if (int id = PlaceProp(kStallCooler, off(-1.1f, 0.3f), heading)) g_stallProps.push_back(id);
}
// #29: remove every prop the mod made (stall, hand-off bags, cash), e.g. after something got stuck.
void CleanupProps() {
    for (PropJob& j : g_propJobs) if (j.pin) shvi::script_object_unpin(j.pin);
    g_propJobs.clear();
    for (LiveProp& p : g_props) p.deleteAtMs = g_now + 1;
    g_stallProps.clear();
}

void Attach(const Ref& obj, const Ref& ped) {
    int bone = A::GET_PED_BONE_INDEX(ped, g_handBone);
    if (bone < 0) bone = 0;  // unknown bone id on VI: at least keep it on the ped
    A::ATTACH_ENTITY_TO_ENTITY(obj, ped, bone, V(0.10f, 0.02f, -0.02f), V(0.0f, 0.0f, 0.0f), false, false, false, false, 0);
}

std::atomic<bool> g_cleanupProps{false};  // set from the menu, done on the game tick
void StepProps() {
    if (g_cleanupProps.exchange(false)) CleanupProps();
    for (std::size_t i = 0; i < g_propJobs.size();) {
        PropJob& j = g_propJobs[i];
        bool remove = false;
        if (!j.task) {
            if (j.tries >= 20) {
                remove = true;
                g_propsOff = true;
                Log("corner: props refused 20 times; deals go on without props");
            } else {
                StartPropCall(j);
            }
        } else {
            std::uint64_t q[4] = {};
            Ref made{};
            const bool read = ReadMem(j.task, q, sizeof(q)) && ReadMem(j.task + 0x28, &made, sizeof(made));
            const int status = read ? static_cast<int>((q[2] >> 16) & 0xFF) : -1;
            if (status == 5 || !read || g_now - j.startMs > 3000) {
                if (j.pin) shvi::script_object_unpin(j.pin);
                j.pin = 0;
                if (status == 5 && Valid(made) && j.placed) {  // stall furniture: stand it up where it belongs
                    A::SET_ENTITY_COORDS(made, j.at, false, false, false, false, 0.0f);
                    A::SET_ENTITY_HEADING(made, j.heading);
                    if (Has("PLACE_OBJECT_ON_GROUND_PROPERLY")) A::PLACE_OBJECT_ON_GROUND_PROPERLY(made, false, false);
                    A::FREEZE_ENTITY_POSITION(made, true);
                    g_props.push_back(LiveProp{j.id, made, 0});
                    Log(Fmt("corner: stall prop %d (model %016llX) placed", j.id, static_cast<unsigned long long>(j.model)).c_str());
                    remove = true;
                } else if (status == 5 && Valid(made)) {
                    const bool held = Valid(j.holder) && A::DOES_ENTITY_EXIST(j.holder);
                    if (held) Attach(made, j.holder);
                    // Never leave a prop loose: drug bags and cash rolls are pickups in this game, so one on the
                    // ground becomes loot. No hand to put it in: gone at once.
                    g_props.push_back(LiveProp{j.id, made, held ? 0 : g_now + 1});
                    Log(Fmt("corner: prop %d (model %016llX) made, attached to %s", j.id, static_cast<unsigned long long>(j.model),
                            Valid(j.holder) ? "a hand" : "nothing").c_str());
                    remove = true;
                } else {
                    Log(Fmt("corner: prop %d (model %016llX) not made: status %d, try %d", j.id,
                            static_cast<unsigned long long>(j.model), status, j.tries + 1).c_str());
                    j.task = 0;  // refused at once or timed out: try again
                    ++j.tries;
                }
            }
        }
        if (remove) g_propJobs.erase(g_propJobs.begin() + static_cast<std::ptrdiff_t>(i));
        else ++i;
    }
    if (shvi::script_owner_tick() != SHVI_OK) return;  // deletes belong to the running script
    for (std::size_t i = 0; i < g_props.size();) {
        if (g_props[i].deleteAtMs && g_now >= g_props[i].deleteAtMs) {
            DeleteObj(g_props[i].obj);
            g_props.erase(g_props.begin() + static_cast<std::ptrdiff_t>(i));
        } else {
            ++i;
        }
    }
}

// The props of the deal in progress.
struct DealProps {
    int product = 0, cash = 0;
    std::uint64_t productModel = 0, cashModel = 0;
    bool swapped = false;
} g_dealProps;

void FaceEachOther(const Ref& a, const Ref& b) {
    const Vec3 pa = A::GET_ENTITY_COORDS(a, false), pb = A::GET_ENTITY_COORDS(b, false);
    const float h = std::atan2(-(pb.x - pa.x), pb.y - pa.y) * 57.29578f;
    A::SET_ENTITY_HEADING(a, h);
}

// ---- buyers -----------------------------------------------------------------------------------------
// ---- #15: the game's own press prompt on a buyer (standalone interaction + ported VISE prompt text) ----------
// Natives from VISE's 1.0.2.1 table (prompt_helpers.luau): register(definition 0x86466347, coords, entity, offset,
// offset_flag, false, 0, false) -> id; grant; completed?; unregister. Any failure: no prompt, the deal goes on.
namespace prompt {
constexpr std::uint32_t kDefinition = 0x86466347u;
int g_fails = 0;  // it faulted inside the game on every buyer (shvi.log 12-10, 7 times): two misses and it's off
int Add(const Ref& on, const char* words) {
    if (g_fails >= 2 || !Has("_REGISTER_STANDALONE_INTERACTION") || !Has("_GRANT_INTERACTION") || !Valid(on)) return 0;
    const shvi_api* a = shvi::api();
    a->native_init(shvi::sdk::EngineHash("_REGISTER_STANDALONE_INTERACTION"));
    a->native_push64(kDefinition);
    a->native_push64(0); a->native_push64(0);           // coords (ignored with an entity)
    a->native_push64(on.lo); a->native_push64(on.hi);   // the buyer
    a->native_push64(0); a->native_push64(0);           // offset vector: on the entity
    a->native_push64(0); a->native_push64(0); a->native_push64(0); a->native_push64(0);
    const std::uint64_t* rr = a->native_call();
    const int id = rr ? static_cast<int>(*rr & 0xFFFFFFFFu) : 0;
    if (!id) { if (++g_fails >= 2) Log("corner: the game's Sell prompt failed twice: off for this session (deals go on without it)"); return 0; }
    shvi::natives::ZOE::_SET_INTERACTION_PROMPT_TEXT(id, words);
    a->native_init(shvi::sdk::EngineHash("_GRANT_INTERACTION"));
    a->native_push64(static_cast<std::uint32_t>(id));
    a->native_call();
    Log(Fmt("corner: sell prompt %d up", id).c_str());
    return id;
}
bool Pressed(int id) {
    if (!id || !Has("_GET_HAS_INTERACTION_BEEN_COMPLETED")) return false;
    const shvi_api* a = shvi::api();
    a->native_init(shvi::sdk::EngineHash("_GET_HAS_INTERACTION_BEEN_COMPLETED"));
    a->native_push64(static_cast<std::uint32_t>(id));
    const std::uint64_t* rr = a->native_call();
    return rr && (*rr & 0xFF) != 0;
}
void Remove(int& id) {
    if (!id) return;
    if (Has("_UNREGISTER_STANDALONE_INTERACTION")) {
        const shvi_api* a = shvi::api();
        a->native_init(shvi::sdk::EngineHash("_UNREGISTER_STANDALONE_INTERACTION"));
        a->native_push64(static_cast<std::uint32_t>(id));
        a->native_call();
    }
    id = 0;
}
}  // namespace prompt

void DropProp(int id, int delayMs);
bool SafeToTask(const Ref& r);
void ReleaseBuyer() {
    prompt::Remove(g.buyer.promptId);
    if (g.buyer.state == BuyerState::Dealing) {
        DropProp(g_dealProps.product, 0);
        DropProp(g_dealProps.cash, 0);
    }
    Ref p = g.buyer.ped;
    g.buyer = Buyer{};
    g.dealt = false;
    if (!SafeToTask(p)) return;  // something else owns him now: hands off
    A::SET_PED_KEEP_TASK(p, false);
    A::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(p, false);
    A::CLEAR_PED_TASKS(p, false, false);
    A::TASK_WANDER_STANDARD(p, 0.0f, 0);
}

// Safe to give orders to: an ambient person, not a player, not Boobie or anyone a game script drives, not
// fighting, running or driving. Re-tasking anything else is what crashes the game.
bool SafeToTask(const Ref& r) {
    if (!Valid(r) || !A::DOES_ENTITY_EXIST(r) || A::IS_PED_DEAD_OR_DYING(r, true) || A::IS_PED_A_PLAYER(r)) return false;
    const Ref other = Has("VI_GET_SECONDARY_PLAYER_PED") ? A::VI_GET_SECONDARY_PLAYER_PED() : Ref{};
    if (Same(r, other) || Same(r, g_plug.ped) || SameModel(ModelOf(r), kModelBoobie)) return false;
    return !A::IS_ENTITY_A_MISSION_ENTITY(r) && !A::IS_PED_IN_COMBAT(r, Ref{}) && !A::IS_PED_FLEEING(r) &&
           !A::IS_PED_IN_ANY_VEHICLE(r, false, false, false);
}

// Who already came by. A handle's two halves can't be trusted on their own (one half is shared by every
// ped, the other may change between scans), so a person is also remembered by model and where they were
// called from: the same model within 6 m of that spot in the last 3 minutes counts as the same person.
struct ServedAt { std::uint64_t model; Vec3 at; int ms; };
std::vector<ServedAt> g_servedAt;
bool Served(const Ref& r) {
    for (const Ref& s : g.served)
        if (Same(s, r)) return true;
    if (g_servedAt.empty()) return false;
    const std::uint64_t m = ModelOf(r);
    const Vec3 p = A::GET_ENTITY_COORDS(r, false);
    for (const ServedAt& x : g_servedAt)
        if (g_now - x.ms < 180000 && SameModel(x.model, m) && Dist(x.at, p) < 6.0f) return true;
    return false;
}

// A person on foot near the corner who isn't you, isn't scripted, isn't dead and hasn't been by yet.
Ref PickBuyer(const Ref& me, const Vec3& at) {
    static std::vector<Ref> all(512);
    const int n = shvi::world_get_all(SHVI_ENTITY_PED, all.data(), static_cast<int>(all.size()));
    std::vector<Ref> ok;
    int invalid = 0, self = 0, served = 0, tooClose = 0, tooFar = 0, player = 0, notHuman = 0, dead = 0, inCar = 0, busy = 0;
    const Ref other = Has("VI_GET_SECONDARY_PLAYER_PED") ? A::VI_GET_SECONDARY_PLAYER_PED() : Ref{};
    float nearest = 1e9f;
    for (int i = 0; i < n && i < static_cast<int>(all.size()); ++i) {
        const Ref r = all[i];
        if (!Valid(r)) { ++invalid; continue; }
        if (Same(r, me)) { ++self; continue; }
        if (Served(r)) { ++served; continue; }
        const float d = Dist(A::GET_ENTITY_COORDS(r, false), at);
        if (d < 4.0f) { ++tooClose; continue; }
        if (d > g_set.buyerSearchRadius) { ++tooFar; if (d < nearest) nearest = d; continue; }
        if (A::IS_PED_A_PLAYER(r)) { ++player; continue; }
        if (!A::IS_PED_HUMAN(r)) { ++notHuman; continue; }
        if (A::IS_PED_DEAD_OR_DYING(r, true)) { ++dead; continue; }
        if (A::IS_PED_IN_ANY_VEHICLE(r, false, false, false)) { ++inCar; continue; }
        // Peds a game script drives (mission cast, the other protagonist, Boobie) or that are busy fighting or
        // running: re-tasking those is what crashes the game (write at image+0x2215C35, see TRAINER notes).
        if (Same(r, other) || Same(r, g_plug.ped) || SameModel(ModelOf(r), kModelBoobie) || A::IS_ENTITY_A_MISSION_ENTITY(r) || A::IS_PED_IN_COMBAT(r, Ref{}) ||
            A::IS_PED_FLEEING(r)) {
            ++busy;
            continue;
        }
        ok.push_back(r);
    }
    Debug(Fmt("corner: search %d peds -> %d ok | invalid %d, me %d, served %d, <4m %d, >%.0fm %d (nearest %.0fm), "
              "player %d, not human %d, dead %d, in car %d, busy/scripted %d",
              n, static_cast<int>(ok.size()), invalid, self, served, tooClose, g_set.buyerSearchRadius, tooFar,
              nearest < 1e8f ? nearest : -1.0f, player, notHuman, dead, inCar, busy).c_str());
    if (ok.empty()) return Ref{};
    return ok[static_cast<std::size_t>(g_rng.Range(0, static_cast<int>(ok.size()) - 1))];
}

void CallBuyer(const Ref& me, const Ref& r, int now) {
    g.buyer = Buyer{r, BuyerState::Walking, now};
    g.buyer.lastProgressMs = now;
    g.served.push_back(r);
    if (g.served.size() > 64) g.served.erase(g.served.begin());
    g_servedAt.push_back(ServedAt{ModelOf(r), A::GET_ENTITY_COORDS(r, false), now});
    if (g_servedAt.size() > 32) g_servedAt.erase(g_servedAt.begin());
    A::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(r, true);
    A::CLEAR_PED_TASKS(r, true, false);
    A::TASK_GO_TO_ENTITY(r, me, -1, 1.0f, g_set.dealDistance * 0.6f);
    A::SET_PED_KEEP_TASK(r, true);
    BuyerSonar(r);
    Debug(Fmt("corner: buyer %08llx called from %.1fm", static_cast<unsigned long long>(r.lo),
              Dist(A::GET_ENTITY_COORDS(r, false), A::GET_ENTITY_COORDS(me, false))).c_str());
}

void FinishDeal(const Ref& me) {
    const int controlBefore = g.dealt ? g.controlBefore : g.turf >= 0 ? g_set.turf[g.turf].control : 0;
    const corner::Deal d = g.dealt ? g.deal : corner::MakeDeal(g_set, g.product, g_rng, g.turf);
    g.dealt = false;
    const char* name = g_set.rules[g.product].name;
    std::string m;
    switch (d.outcome) {
        case corner::Outcome::OutOfStock:
            m = Fmt("Out of %s. Re-up with Boobie (F9 > Plugs & Supply > Boobie).", name);
            break;
        case corner::Outcome::Refused:
            m = "Buyer backed out.";
            break;
        case corner::Outcome::Sold: {
            if (g.product == corner::Weed) {
                const char* size = corner::WeedSizeName(d.units);
                const std::string what = size ? std::string(size) : Fmt("%d ounces", d.units / 8);
                const std::string who = d.regular >= 0 && !d.newRegular ? Fmt("%s (regular) ", corner::kRegularNames[d.regular]) : std::string();
                m = Fmt("%sbought %s for %s.~n~Weed left: %d eighths. Drug money: %s", who.empty() ? "Sold: buyer " : who.c_str(),
                        what.c_str(), Money(d.paid).c_str(), g_set.stash[g.product], Money(g_set.earnings).c_str());
                if (d.newRegular) m += Fmt("~n~~g~%s~s~ wants to keep copping from you. New regular.", corner::kRegularNames[d.regular]);
            } else
            m = Fmt("Sold %d %s for %s.~n~%s left: %d. Drug money: %s", d.units, name, Money(d.paid).c_str(), name,
                    g_set.stash[g.product], Money(g_set.earnings).c_str());
            if (g.turf >= 0 && g_set.turf[g.turf].kind == corner::TurfKind::Hood) {
                const corner::Turf& t = g_set.turf[g.turf];
                m += Fmt("~n~%s: %d%% yours", t.name.c_str(), t.control);
                if (controlBefore < 50 && t.control >= 50) m += Fmt("~n~%s is your block now.", t.name.c_str());
            }
            {
                const int lvNow = corner::Level(g_set), lvBefore = 1 + (g_set.rep - d.units) / corner::kRepPerLevel;
                if (lvNow > lvBefore) m += Fmt("~n~Level up: %d", lvNow);
                for (int p = 0; p < corner::ProductCount; ++p)
                    if (g_set.rules[p].unlockLevel > lvBefore && g_set.rules[p].unlockLevel <= lvNow)
                        m += Fmt("~n~Boobie will sell you %s now.", g_set.rules[p].name);
            }
            m += IPhoneSale(g.product, d.units, d.paid, d.regular);
            break;
        }
    }
    const bool hot = g.turf < 0 || g_set.turf[g.turf].kind == corner::TurfKind::Hot;
    const int stars = hot ? g_set.hotWantedLevel : g_set.wantedLevelOnSnitch;
    if (d.outcome == corner::Outcome::Sold && d.snitched && stars > 0) {
        m += "~n~That buyer was a snitch. Cops are coming.";
        A::VI_RAISE_PLAYER_WANTED_LEVEL(me, stars);
    }
    Help(m);
    Changed();
    ReleaseBuyer();
}

namespace gpsn {
inline bool SetWaypoint(const Vec3& at) {
    if (!Has("_SET_NEW_WAYPOINT_AT_COORD")) return false;
    const shvi_api* a = shvi::api();
    a->native_init(shvi::sdk::EngineHash("_SET_NEW_WAYPOINT_AT_COORD"));
    a->native_push64(shvi::to_slot(at.x));
    a->native_push64(shvi::to_slot(at.y));
    a->native_push64(shvi::to_slot(at.z));
    a->native_push64(0);
    a->native_call();
    if (!Has("IS_WAYPOINT_ACTIVE") || !A::IS_WAYPOINT_ACTIVE()) return false;
    if (!Has("_GET_WAYPOINT_COORDS")) return true;
    const Vec3 w = A::_GET_WAYPOINT_COORDS();  // a waypoint the player already had doesn't count as ours
    return std::fabs(w.x - at.x) < 30.0f && std::fabs(w.y - at.y) < 30.0f;
}
// Is the game's waypoint still the one we set? (Don't clear one the player put down since.)
inline bool WaypointIsOurs(const Vec3& at) {
    if (!Has("IS_WAYPOINT_ACTIVE") || !A::IS_WAYPOINT_ACTIVE()) return false;
    if (!Has("_GET_WAYPOINT_COORDS")) return true;
    const Vec3 w = A::_GET_WAYPOINT_COORDS();
    return std::fabs(w.x - at.x) < 30.0f && std::fabs(w.y - at.y) < 30.0f;
}
inline void ClearWaypoint() {
    const shvi_api* a = shvi::api();
    if (Has("CLEAR_GPS_PLAYER_WAYPOINT")) { a->native_init(shvi::sdk::EngineHash("CLEAR_GPS_PLAYER_WAYPOINT")); a->native_call(); }
    else if (Has("SET_WAYPOINT_OFF")) A::SET_WAYPOINT_OFF();
}
inline void RadarZoom(int z) {
    if (!Has("SET_RADAR_ZOOM")) return;
    const shvi_api* a = shvi::api();
    a->native_init(shvi::sdk::EngineHash("SET_RADAR_ZOOM"));
    a->native_push64(static_cast<std::uint32_t>(z));
    a->native_call();
}
}  // namespace gpsn
// Buyer walking up: a sonar ping on him (minimap). The sonar type hash isn't known for this build; the
// default is a guess and buyer_sonar_hash in zoelife.ini overrides it (0 = off).
void BuyerSonar(const Ref& r) {
    if (!g_set.sonarHash || !Has("_TRIGGER_SONAR_BLIP_ON_ENTITY") || !Valid(r)) return;
    A::_TRIGGER_SONAR_BLIP_ON_ENTITY(g_set.sonarHash, r, 1.0f);
}
void CloseCorner(const char* why) {
    ReleaseBuyer();
    g.open = false;
    if (g_set.radarZoomDeal) gpsn::RadarZoom(0);
    StallDown();
    Changed();
    Help(why);
}

void OpenCorner() {
    const int turf = TurfHere();
    if (A::IS_PED_IN_ANY_VEHICLE(g_me, false, false, false)) {
        Help("Get out of the car to work a corner.", 3000);
    } else if (A::GET_PLAYER_WANTED_LEVEL(g_me) > 0) {
        Help("Too hot. Lose the cops first.", 3000);
    } else if (Has("IS_PLAYER_SWITCH_IN_PROGRESS") && A::IS_PLAYER_SWITCH_IN_PROGRESS()) {
        Help("Wait for the character switch to finish.", 3000);
    } else if (WithPlug()) {
        Help("Not in front of Boobie. Find your own corner.", 3000);
    } else if (turf < 0 && !g_set.sellAnywhere) {
        Help("Nobody's buying out here. Get to the hood.~n~F9 > Street > Territory shows your turf.", 4000);
    } else {
        g.open = true;
        if (g_set.radarZoomDeal) gpsn::RadarZoom(g_set.radarZoomDeal);  // see buyers coming
        if (g_set.cornerStall) StallUp(g_pos, A::GET_ENTITY_HEADING(g_me));
        LifeOpenedCorner();
        g.spot = g_pos;
        g.turf = turf;
        g.nextBuyerMs = g_now + 3000;
        g.emptySearches = 0;
        g_rng.Seed(static_cast<std::uint64_t>(g_now) ^ (g_me.lo << 1));
        const char* name = g_set.rules[g.product].name;
        std::string m = Fmt("Corner open in %s: selling %s (%d on you).~n~Drug money: %s", TurfLabel(turf).c_str(), name,
                            g_set.stash[g.product], Money(g_set.earnings).c_str());
        if (turf < 0 || g_set.turf[turf].kind == corner::TurfKind::Hot)
            m += "~n~Hot spot: buyers pay more, but people talk.";
        m += "~n~End close, PgUp product, F9 menu";
        Help(m, 7000);
        g_dirty = true;
    }
}

void NextProduct() {
    ReleaseBuyer();
    for (int i = 1; i <= corner::ProductCount; ++i) {
        const auto p = static_cast<corner::Product>((g.product + i) % corner::ProductCount);
        if (corner::Unlocked(g_set, p)) {
            g.product = p;
            break;
        }
    }
    Help(Fmt("Now selling %s (%d on you).", g_set.rules[g.product].name, g_set.stash[g.product]), 3000);
    g_dirty = true;
}

// ---- plug and estate actions (menu buttons and keys) ---------------------------------------------------
int g_plugQty = 10;
int g_menuProduct = 0;

// ---- real money: the bridge to your actual wallet --------------------------------------------------------
// Your in-game money is an inventory item (currency_cash). Adding it works through VI_GIVE_ITEM_TO_PED_ASYNC.
// Taking it is tried with the same call and a negative count; the wallet is read before and after, so the
// mod only believes what the balance shows. With Real money on, the mod's own balance is just a pocket:
// sales go into the wallet every second, and before anything costs money the wallet is pulled into the
// pocket, then whatever is left goes back on the next tick.
bool g_takeWorks = false;   // a removal has been seen to lower the balance this session
bool g_takeFails = false;   // a removal was refused this session: deposit-only from then on
int g_keepCash = 200;       // deposit-only: this much stays as drug money for re-ups (saved in the life file)
int g_moneyFailMs = -100000;

bool WashOn();             // corner_life.inc: street cash is dirty, clean money comes from the wash
long long& CleanMoney();
long long g_cleanLoan = 0;  // clean money moved into the pocket for a purchase; SettleClean puts back what's left
// After a purchase: whatever's left of the clean money we borrowed goes back to clean. Dirty cash is spent first.
void SettleClean() {
    if (g_cleanLoan <= 0) return;
    const long long back = std::min(g_cleanLoan, std::max(0LL, g_set.earnings));
    g_set.earnings -= back;
    CleanMoney() += back;
    g_cleanLoan = 0;
    g_saveDue = true;
}

// Take dollars from the wallet. True only if the balance went down by that much.
bool TakeRealCash(int dollars) {
    if (dollars <= 0 || !Valid(g_me)) return dollars == 0;
    const int before = RealCashBalance(g_me);
    if (before < dollars) return false;
    GiveRealCash(g_me, -dollars);
    const int after = RealCashBalance(g_me);
    const bool ok = before >= 0 && after >= 0 && after <= before - dollars;
    Log(Fmt("corner: real cash -$%d -> wallet %d -> %d (%s)", dollars, before, after, ok ? "taken" : "NOT taken").c_str());
    if (ok) g_takeWorks = true;
    return ok;
}

// Before spending: move the whole wallet into the pocket so the price can be paid from it.
void PullWallet() {
    if (WashOn()) {  // spend from dirty + clean (+ wallet): lend clean to the pocket, SettleClean takes back what's left
        if (g_set.realMoney && !g_takeFails && Valid(g_me)) {
            const int w = RealCashBalance(g_me);
            if (w > 0) {
                if (TakeRealCash(w)) CleanMoney() += w;
                else {
                    const int left = RealCashBalance(g_me);
                    if (left >= 0 && left < w) CleanMoney() += w - left;  // a partial take still counts
                    g_takeFails = true;
                    Help("The game won't let the mod take cash from your wallet.~n~Paying from drug money.", 6000);
                }
            }
        }
        g_cleanLoan += CleanMoney();
        g_set.earnings += CleanMoney();
        CleanMoney() = 0;
        return;
    }
    if (!g_set.realMoney || g_takeFails || !Valid(g_me)) return;
    const int w = RealCashBalance(g_me);
    if (w <= 0) return;
    const int wBefore = w;
    if (TakeRealCash(w)) g_set.earnings += w;
    else {
        const int left = RealCashBalance(g_me);
        if (left >= 0 && left < wBefore) g_set.earnings += wBefore - left;  // a partial take still counts
        g_takeFails = true;  // the game won't let it take cash: stop trying, keep depositing
        Help(Fmt("The game won't let the mod take cash from your wallet.~n~Paying from drug money. Sales over %s still go in your wallet.",
                 Money(g_keepCash).c_str()), 6000);
    }
}

// Every second: anything in the pocket goes into the wallet. When the wallet can't be charged, a float
// (g_keepCash) stays behind as drug money so you can still re-up, buy houses and pay the crew.
void PushWallet() {
    SettleClean();
    long long& src = WashOn() ? CleanMoney() : g_set.earnings;  // laundering on: only clean money goes in the wallet
    if (!g_set.realMoney || !Valid(g_me) || src <= 0 || g.buyer.state != BuyerState::None) return;
    if (g_now - g_moneyFailMs < 30000) return;  // it failed: don't hammer it
    const long long keep = (g_takeWorks || WashOn()) ? 0 : g_keepCash;
    if (src <= keep) return;
    const long long spare = src - keep;
    const int amt = spare > 1000000000LL ? 1000000000 : static_cast<int>(spare);
    const int before = RealCashBalance(g_me);
    const int grc = GiveRealCash(g_me, amt);
    const int after = RealCashBalance(g_me);
    if ((g_blindDeposit && grc == SHVI_OK) || (grc == SHVI_OK && direct_cash::g_state > 0) || (before >= 0 && after >= before + amt)) {
        src -= amt;
        Help(Fmt("~g~+%s~s~ to your wallet.%s", Money(amt).c_str(), WashOn() ? " (clean money)" : ""), 2500);
        g_saveDue = true;
        Changed();
    } else {
        g_moneyFailMs = g_now;
        Log(Fmt("corner: deposit $%d didn't land (wallet %d -> %d)", amt, before, after).c_str());
    }
}

// Money probe: the 8 ways to pay the wallet (slot x item x count mode). Settings > Money Probe pays $100
// each way, 3 s apart, reading the wallet 4 ways after each. A read that rises locks that way in. If no read
// moves, watch the HUD: the step number that bumped your cash is the Cash Method to pick, with Blind Deposit on.
int g_cashMethod = 1;  // 1-8, saved
int g_textSize = 130;   // text size in percent (menus, help cards, LT menu), saved as text_size
int g_hintSize = 130;   // bottom-of-screen instruction lines (hotbar keys, phone hints), percent, saved as hint_size
float HS() { return static_cast<float>(std::max(80, std::min(220, g_hintSize))) / 100.0f; }
float TS() { return static_cast<float>(std::max(100, std::min(170, g_textSize))) / 100.0f; }
// Instruction lines at the bottom of the screen and the phone are drawn in capitals so they read at a glance.
std::string Caps(std::string s) {
    for (char& ch : s) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    return s;
}
void ApplyCashMethod(int n) {
    n = std::max(1, std::min(8, n));
    g_cashMethod = n;
    const int k = n - 1;
    g_cashMode = (k & 1) ? 0 : 1;
    g_cashHash = (k & 2) ? kItemCash1 : kItemCash;
    g_cashSlot = (k & 4) ? kCashWalletSlot : 0;
}
void MoneyProbe() {
    if (!Valid(g_me)) return;
    int before[4];
    for (int h = 0; h < 4; ++h) before[h] = CashRead(g_me, h);
    Log(Fmt("corner: money probe start, reads %d %d %d %d", before[0], before[1], before[2], before[3]).c_str());
    const int keep = g_cashMethod;
    for (int n = 1; n <= 8; ++n) {
        ApplyCashMethod(n);
        Help(Fmt("Money probe step ~y~%d~s~ of 8: paying $100. Watch your cash on the HUD.", n), 3000);
        GiveRealCash(g_me, 100);
        for (int i = 0; i < 90; ++i) shvi::wait(0);  // let the HUD catch up (~3 s)
        int now[4];
        for (int h = 0; h < 4; ++h) now[h] = CashRead(g_me, h);
        Log(Fmt("corner: money probe step %d -> reads %d %d %d %d", n, now[0], now[1], now[2], now[3]).c_str());
        for (int h = 0; h < 4; ++h)
            if (before[h] >= 0 && now[h] >= before[h] + 100) {
                g_cashRead = h;
                g_blindDeposit = false;
                LifeSave();
                Help(Fmt("~g~Found it.~s~ Cash method %d, wallet read %d. Turn Real money on.", n, h), 6000);
                Log(Fmt("corner: money probe locked method %d read %d", n, h).c_str());
                return;
            }
        for (int h = 0; h < 4; ++h) before[h] = now[h];
    }
    ApplyCashMethod(keep);
    Help("~r~No wallet read moved.~s~~n~If your HUD cash went up on a step, set Cash Method to that step and turn on Blind Deposit (F9 > Settings).", 10000);
}

// ---- Cash Watch: every way we know to read cash, logged when any of them changes. Add money with
// another tool (M0's add money) while it runs; the read that moves with the HUD is the one that works.
struct CashReading { const char* name; int value; };
std::vector<CashReading> CashSnapshot(const Ref& me) {
    std::vector<CashReading> r;
    if (!Valid(me)) return r;
    static const char* kRead[4] = {"ped inv / 7C40", "ped inv / CD10", "ped inv / 7C40 p2", "ped inv / CD10 p2"};
    for (int h = 0; h < 4; ++h) r.push_back({kRead[h], CashRead(me, h)});
    if (Has("GET_PED_MONEY")) r.push_back({"GET_PED_MONEY", static_cast<int>(A::GET_PED_MONEY(me))});
    const bool count = Has("_INVENTORY_GET_INVENTORY_ITEM_COUNT_WITH_ITEMID");
    if (Has("_INVENTORY_GET_INVENTORY_ID_FROM_PED")) r.push_back({"ped inv id", A::_INVENTORY_GET_INVENTORY_ID_FROM_PED(me)});
    if (Has("_INVENTORY_GET_CHARACTER_INVENTORY_ID") && count) {
        static const char* kChar[3][3] = {{"char0 id", "char0 / 7C40", "char0 / CD10"},
                                          {"char1 id", "char1 / 7C40", "char1 / CD10"},
                                          {"char2 id", "char2 / 7C40", "char2 / CD10"}};
        for (int c = 0; c < 3; ++c) {
            const int inv = A::_INVENTORY_GET_CHARACTER_INVENTORY_ID(c);
            r.push_back({kChar[c][0], inv});
            r.push_back({kChar[c][1], A::_INVENTORY_GET_INVENTORY_ITEM_COUNT_WITH_ITEMID(inv, kItemCash, false)});
            r.push_back({kChar[c][2], A::_INVENTORY_GET_INVENTORY_ITEM_COUNT_WITH_ITEMID(inv, kItemCash1, false)});
        }
    }
    if (Has("_INVENTORY_GET_MISSION_INVENTORY_ID") && count) {
        const int inv = A::_INVENTORY_GET_MISSION_INVENTORY_ID(0);
        r.push_back({"mission id", inv});
        r.push_back({"mission / 7C40", A::_INVENTORY_GET_INVENTORY_ITEM_COUNT_WITH_ITEMID(inv, kItemCash, false)});
        r.push_back({"mission / CD10", A::_INVENTORY_GET_INVENTORY_ITEM_COUNT_WITH_ITEMID(inv, kItemCash1, false)});
    }
    if (Has("INVENTORY_IS_PLAYER_INVENTORY_MIRRORING_TRANSACTIONS"))
        r.push_back({"mirroring", A::INVENTORY_IS_PLAYER_INVENTORY_MIRRORING_TRANSACTIONS() ? 1 : 0});
    return r;
}
std::string CashSnapshotText(const std::vector<CashReading>& r) {
    std::string s;
    for (const CashReading& c : r) s += Fmt("%s=%d  ", c.name, c.value);
    return s;
}
bool g_cashWatch = false;
std::vector<CashReading> g_cashWatchLast;
void ToggleCashWatch() {
    g_cashWatch = !g_cashWatch;
    g_cashWatchLast.clear();
    if (g_cashWatch) {
        Log(("corner: cash watch ON: " + CashSnapshotText(CashSnapshot(g_me))).c_str());
        Help("~g~Cash Watch on.~s~ Add money with another tool now. Every change goes in shvi.log.", 6000);
    } else {
        Log("corner: cash watch OFF");
        Help("Cash Watch off.", 3000);
    }
}
void CashWatchTick() {  // once a second
    if (!g_cashWatch || !Valid(g_me)) return;
    const std::vector<CashReading> now = CashSnapshot(g_me);
    if (g_cashWatchLast.size() == now.size()) {
        std::string diff;
        for (std::size_t i = 0; i < now.size(); ++i)
            if (now[i].value != g_cashWatchLast[i].value)
                diff += Fmt("%s %d -> %d  ", now[i].name, g_cashWatchLast[i].value, now[i].value);
        if (!diff.empty()) {
            Log(("corner: cash watch CHANGE: " + diff).c_str());
            Help("~y~Cash Watch:~s~ a cash read changed. Logged.", 2500);
        }
    }
    g_cashWatchLast = now;
}

// Money Probe 2: the routes the first probe never tried. Each step pays $100, waits, and logs every read.
// Watch the HUD: the step that bumps your cash is the one to report.
void MoneyProbe2() {
    if (!Valid(g_me)) return;
    Log(("corner: money probe 2 start: " + CashSnapshotText(CashSnapshot(g_me))).c_str());
    auto settle = [] { for (int i = 0; i < 90; ++i) shvi::wait(0); };
    auto step = [&](int n, const char* what) {
        settle();
        Log(Fmt("corner: money probe 2 step %d (%s) -> %s", n, what, CashSnapshotText(CashSnapshot(g_me)).c_str()).c_str());
    };
    int n = 0;
    if (Has("GET_PED_MONEY") && Has("SET_PED_MONEY")) {
        Help(Fmt("Money probe 2 step ~y~%d~s~: SET_PED_MONEY +$100. Watch your HUD cash.", ++n), 3000);
        A::SET_PED_MONEY(g_me, static_cast<int>(A::GET_PED_MONEY(g_me)) + 100);
        step(n, "SET_PED_MONEY +100");
    }
    if (Has("_ADD_INVENTORY_ITEM_TO_PED")) {
        struct Try { std::uint32_t hash; bool swap; const char* what; };
        const Try tries[] = {{kItemCash, false, "ADD_ITEM 7C40, i1=hash i3=100"},
                             {kItemCash, true, "ADD_ITEM 7C40, i1=100 i3=hash"},
                             {kItemCash1, false, "ADD_ITEM CD10, i1=hash i3=100"},
                             {kItemCash1, true, "ADD_ITEM CD10, i1=100 i3=hash"}};
        for (const Try& t : tries) {
            Help(Fmt("Money probe 2 step ~y~%d~s~: %s. Watch your HUD cash.", ++n, t.what), 3000);
            const std::uint64_t rc = t.swap
                ? A::_ADD_INVENTORY_ITEM_TO_PED(g_me, 100, 0, static_cast<std::int32_t>(t.hash))
                : A::_ADD_INVENTORY_ITEM_TO_PED(g_me, static_cast<std::int32_t>(t.hash), 0, 100);
            Log(Fmt("corner: money probe 2 %s returned %llu", t.what, static_cast<unsigned long long>(rc)).c_str());
            step(n, t.what);
        }
    }
    Help(Fmt("~g~Money probe 2 done (%d steps).~s~~n~Tell us which step number raised your HUD cash, if any.", n), 10000);
}

// Turning it on first proves both directions with $1.
void ToggleRealMoney() {
    if (g_set.realMoney) {
        g_set.realMoney = false;
        Help("Real money off. Drug money stays in the mod.", 3000);
        Changed();
        SaveNow();
        return;
    }
    if (g_blindDeposit && Valid(g_me)) {  // can't read the wallet: deposit only, you check the HUD
        g_takeFails = true;
        g_set.realMoney = true;
        Help("~g~Real money on (blind deposit).~s~ Clean money goes in your wallet; check the HUD.", 5000);
        Changed();
        SaveNow();
        return;
    }
    if (!Valid(g_me) || RealCashBalance(g_me) < 0) { Help("Can't read your wallet here.", 3000); return; }
    // Paying in is what matters: prove a dollar lands first.
    const int before = RealCashBalance(g_me);
    const int grc = GiveRealCash(g_me, 1);
    // The game applies an add a moment later: give it up to ~1 s before reading the wallet again.
    int after = RealCashBalance(g_me);
    for (int i = 0; i < 60 && after < before + 1; ++i) { shvi::wait(0); after = RealCashBalance(g_me); }
    const bool direct = grc == SHVI_OK && direct_cash::g_state > 0;  // the game confirmed the add (tx id)
    Log(Fmt("corner: real money test deposit $1 -> wallet %d -> %d%s", before, after, direct ? " (game confirmed)" : "").c_str());
    if (after < before + 1 && !direct) {
        Help("~r~Your wallet didn't take a test dollar.~s~~n~Real money stays off. Details in shvi.log.", 5000);
        return;
    }
    // Taking out is a bonus: when the game refuses, run deposit-only.
    const bool take = TakeRealCash(1);
    g_takeFails = !take;
    g_set.realMoney = true;
    if (take)
        Help("~g~Real money on.~s~ Sales go in your wallet; re-ups, houses and the crew come out of it.", 5000);
    else
        Help(Fmt("~g~Real money on (deposit only).~s~~n~Sales go in your wallet. The game won't let mods take cash out, so %s stays as drug money for re-ups (F9 > Money > Keep as Drug Money).",
                 Money(g_keepCash).c_str()), 8000);
    Changed();
    SaveNow();
}

void BuyProduct(corner::Product p, int units) {
    PullWallet();
    if (!WithPlug()) {
        Help(Fmt("Boobie's at Jack of Hearts (%.0fm away). Pull up to re-up.", PlugDist()), 3000);
        return;
    }
    if (corner::Unlocked(g_set, p) && !corner::Late(g_set) && !LifeStockOk(0, p, units)) return;
    long long cost = 0;
    switch (corner::BuyFromPlug(g_set, p, units, &cost)) {
        case corner::PlugResult::Ok:
            LifeBought(0, p, units, cost);
            Help(Fmt("Boobie: \"Here go %d %s.\"~n~Paid %s. Drug money: %s", units, g_set.rules[p].name, Money(cost).c_str(),
                     Money(g_set.earnings).c_str()));
            Changed();
            break;
        case corner::PlugResult::Locked:
            Help(Fmt("Boobie: \"I don't know you like that yet.\"~n~%s unlocks at level %d (you're level %d).", g_set.rules[p].name,
                     g_set.rules[p].unlockLevel, corner::Level(g_set)));
            break;
        case corner::PlugResult::Broke:
            Help(Fmt("Boobie: \"Come back with the money.\"~n~%d %s is %s. You have %s.", units, g_set.rules[p].name,
                     Money(cost).c_str(), Money(g_set.earnings).c_str()));
            break;
        case corner::PlugResult::OwesMoney:
            Help(Fmt("Boobie: \"You still owe me %s. Pay up first.\"", Money(g_set.debt).c_str()));
            break;
        case corner::PlugResult::Nothing:
            break;
    }
}

// ---- the intro: Boobie texts you and fronts you a pound ---------------------------------------------------
// The game's phone isn't reachable from a plugin, so texts show as a help box styled like a message.
void GuideFrontTexted();
void Text(const char* body, int ms = 9000) { Help(Fmt("~b~TEXT - Boobie~s~~n~%s", body), ms); }

// Front deadline as game time: "2 days 6 hours" (1 in-game day = corner::kGameDayMinutes minutes of play).
std::string DueText(int playMinutes) {
    if (playMinutes < 0) playMinutes = -playMinutes;
    const int gameHours = playMinutes * 24 / corner::kGameDayMinutes;
    const int d = gameHours / 24, h = gameHours % 24;
    if (d > 0) return h ? Fmt("%d day%s %d hour%s", d, d == 1 ? "" : "s", h, h == 1 ? "" : "s") : Fmt("%d day%s", d, d == 1 ? "" : "s");
    return Fmt("%d hour%s", h, h == 1 ? "" : "s");
}
int g_introNextMs = 0;
// The only scripted part: Boobie's text, then the pickup at Jack of Hearts. After that you're on your own.
void StepIntro() {
    if (!Valid(g_me) || A::IS_PED_DEAD_OR_DYING(g_me, true)) return;
    if (g_set.introStage == 2) { g_set.introStage = 3; Changed(); return; }  // older saves: the baggie hunt is gone
    if (g_set.introStage == 0) {
        if (!g_introNextMs) g_introNextMs = g_now + 5000;  // let the game settle first
        if (g_now < g_introNextMs) return;
        Text("Aye. Heard you tryna get it out the mud. Pull up on me at Jack of Hearts.~n~I got a pound for you. Fronted. Don't play with my money.", 12000);
        g_set.introStage = 1;
        Changed();
        return;
    }
    if (g_set.introStage == 1) {
        // Tester (Build 9): the front was taken without asking. Now Boobie offers; you take it in F9 > Boobie.
        static int askedMs = 0;
        if (WithPlug() && (!askedMs || g_now - askedMs > 60000)) {
            askedMs = g_now;
            Text("You here. I got a pound for you on the front, or buy your own if you got it.~n~Open ~y~F9 > Boobie~s~: Take The Front.", 9000);
        }
    }
}
void TakeFrontNow() {
    if (g_set.introStage != 1) return;
    if (!WithPlug()) { Help(Fmt("Take the front from Boobie in person (%.0fm away).", PlugDist()), 3000); return; }
    {
        {
            corner::TakeFront(g_set);
            g_set.earnings += 50;  // bag money, on the tab
            g_set.debt += 50;
            Help(Fmt("Boobie: \"That's a whole pound. %d eighths. You owe me %s.~n~You got %s to get it back to me.\"",
                     g_set.frontUnits, Money(g_set.frontPrice + 50).c_str(), DueText(g_set.frontDueMinutes).c_str()), 9000);
            Text("Here's $50 too, it's on the tab. You can't sell loose: every sale needs a baggie. Any gas station got 'em, 100 for $25.", 12000);
            GuideFrontTexted();  // this is the guide's step 3 text
            g_set.introStage = 3;
            Changed();
            SaveNow();
            Help(Fmt("~g~Got it:~s~ %d %s on you. Press ~y~I~s~ for your inventory, or check F9 > YOU.", g_set.stash[corner::Weed], g_set.rules[corner::Weed].name), 6000);
        }
    }
}

// Called once a minute of play.
void DebtTick() {
    if (g_set.debt <= 0) return;
    const bool fee = corner::DebtMinute(g_set);
    const int left = g_set.frontDueMinutes - g_set.debtMinutes;
    if (fee)
        Text(Fmt("You late. Another %d%% of the front on top. You owe %s now. I'm not gon keep asking.", g_set.lateFeePct, Money(g_set.debt).c_str()).c_str());
    else if (left == corner::kGameDayMinutes || left == corner::kGameDayMinutes / 4)
        Text(Fmt("%s left. I want my %s.", DueText(left).c_str(), Money(g_set.debt).c_str()).c_str(), 6000);
    else if (left == 0)
        Text(Fmt("Time's up. %s. No more work till you pay me.", Money(g_set.debt).c_str()).c_str());
    Changed();
}

void PayBoobie() {
    PullWallet();
    if (!WithPlug()) {
        Help(Fmt("Pay Boobie in person at Jack of Hearts (%.0fm away).", PlugDist()), 3000);
        return;
    }
    const long long paid = corner::PayDebt(g_set, g_set.debt);
    if (paid > 0) LifeDebtPaid(paid);
    if (paid <= 0) {
        Help(g_set.debt > 0 ? "You don't have anything to pay him with yet." : "You don't owe Boobie anything.", 3000);
        return;
    }
    Help(g_set.debt == 0 ? Fmt("Paid Boobie %s. You're square.~n~Boobie: \"Good business. Come see me when you need more.\"", Money(paid).c_str())
                         : Fmt("Paid Boobie %s. Still owe %s.", Money(paid).c_str(), Money(g_set.debt).c_str()));
    Changed();
    SaveNow();
}

void DropOffProduct(corner::Product p, int units) {
    if (!WithPlug()) {
        Help(Fmt("Drop-offs go through Boobie at Jack of Hearts (%.0fm away).", PlugDist()), 3000);
        return;
    }
    const long long paid = corner::DropOff(g_set, p, units);
    if (paid <= 0) {
        Help(Fmt("You don't have any %s on you.", g_set.rules[p].name), 3000);
        return;
    }
    Help(Fmt("Dropped off with Boobie for %s.~n~Drug money: %s", Money(paid).c_str(), Money(g_set.earnings).c_str()));
    Changed();
}

float PropertyDist(int i) {
    return Dist(g_pos, PropPos(i));
}
bool AtProperty(int i) { return PropertyDist(i) <= g_set.propertyRadius; }

void BuyEstate(int i) {
    PullWallet();
    const corner::PropertyDef& def = corner::kProperties[i];
    if (!AtProperty(i)) {
        Help(Fmt("Go look at %s first (%.0fm away).", def.name, PropertyDist(i)), 3000);
        return;
    }
    switch (corner::BuyProperty(g_set, i)) {
        case corner::EstateResult::Ok:
            Help(def.mansion ? Fmt("You own %s.~n~Street prices +15%%, property income +25%%.", def.name)
                             : Fmt("You own %s.~n~It makes %s a minute. Collect it here.", def.name,
                                   Money(corner::IncomePerMin(g_set, i)).c_str()));
            Changed();
            SaveNow();
            break;
        case corner::EstateResult::Broke:
            Help(Fmt("%s costs %s. You have %s.", def.name, Money(def.price).c_str(), Money(g_set.earnings).c_str()));
            break;
        default:
            break;
    }
}

void UpgradeEstate(int i, corner::Upgrade u) {
    PullWallet();
    const corner::PropertyDef& def = corner::kProperties[i];
    if (!AtProperty(i)) {
        Help(Fmt("Upgrades are done at %s (%.0fm away).", def.name, PropertyDist(i)), 3000);
        return;
    }
    long long cost = 0;
    switch (corner::UpgradeProperty(g_set, i, u, &cost)) {
        case corner::EstateResult::Ok:
            Help(Fmt("%s upgraded to level %d for %s.", corner::kUpgradeNames[u], g_set.props[i].level[u], Money(cost).c_str()));
            Changed();
            break;
        case corner::EstateResult::Broke:
            Help(Fmt("That upgrade is %s. You have %s.", Money(cost).c_str(), Money(g_set.earnings).c_str()));
            break;
        case corner::EstateResult::Maxed:
            Help("That's maxed out.", 2500);
            break;
        case corner::EstateResult::NeedGang:
            Help("You need a gang before you can put a crew in here (F9 > Gang & Crew).", 3500);
            break;
        default:
            break;
    }
}

void CollectEstate(int i) {
    if (!AtProperty(i)) {
        Help(Fmt("Pick the money up at %s (%.0fm away).", corner::kProperties[i].name, PropertyDist(i)), 3000);
        return;
    }
    const long long got = corner::Collect(g_set, i);
    Help(got > 0 ? Fmt("Collected %s.~n~Drug money: %s", Money(got).c_str(), Money(g_set.earnings).c_str())
                 : std::string("Nothing to collect yet."),
         3500);
    if (got > 0) Changed();
}

void GoTo(const Vec3& p) {
    if (!g_set.allowTeleport || !Valid(g_me) || A::IS_PED_IN_ANY_VEHICLE(g_me, false, false, false)) return;
    if (g.open) CloseCorner("Corner closed.");
    A::SET_ENTITY_COORDS(g_me, V(p.x + 2.0f, p.y + 2.0f, p.z + 0.5f), false, false, false, false, 0.0f);
}

// ---- the menu (F10) -------------------------------------------------------------------------------------
std::unique_ptr<ui::Menu> g_menu;
ui::Style g_style;
// Tag badges are filled with these and carry white text, so every one is dark enough for white to read
// (the old bright teal green and yellow washed the text out).
const ui::Color kGreen{21, 128, 61, 255}, kRed{185, 28, 28, 255}, kGold{180, 83, 9, 255}, kGrey{63, 63, 70, 235};

// ---- crew: people from the block who ride with you ----------------------------------------------------
// A recruit is an ambient person picked with the same filters as buyers (never a scripted ped: re-tasking
// those crashes the game). They join your group, so the game itself has them follow you, get in your car
// and fight whoever comes at you. They are not saved as people: the roster is. "Call the crew" fills
// empty spots with new faces from the block around you.
struct CrewLive {
    Ref ped[corner::kMaxCrew] = {};
} g_crew;

// Skill tree ranks (0-3 each), spent in corner_life.inc; read here by the crew code.
enum Skill { SkTongue, SkLowKey, SkPockets, SkFastHands, SkClean, SkSteady, SkShotCaller, SkHardBodies, SkStreetSmart, SkillCount };
int g_skill[SkillCount] = {};

// Backup: up to 3 people from your gang who ride with you without joining the roster (free, not saved).
// Together with crew already out, never more than 3 follow you, so everyone fits in a four-door.
constexpr int kBackupSize = 3;
constexpr int kBackupSlot = 100;  // spawn slots from here on are backup, not roster
Ref g_backup[kBackupSize] = {};
std::uint64_t g_joinedModel = 0;  // a face from the street set you joined, for its backup
int g_backupWant = 0;             // backup spawns still to start

// ---- gang colors: the game's own gang models, already dressed in their set's colors -------------------
struct Look { std::uint64_t model; const char* name; };
constexpr Look kLooks[] = {
    {0xBC50B64D025B33B9ull, "San4San"},           {0x724ABB11BF7F968Full, "Cash City"},
    {0xDB2B16EA614DF668ull, "FAP"},               {0x206AF37D527CB3E0ull, "FAP #2"},
    {0x344FA2B9A6AEA164ull, "FAP #3"},            {0x3A978560BD62CDE3ull, "Guardia"},
    {0xC6781EFA67D2DAE7ull, "Kingfishers"},       {0x738D7DEA1347CCC9ull, "M7 Mara"},
    {0x704825B738D59AD6ull, "M7 Mara #2"},        {0xB71CA950F8EADFE5ull, "La Polilla Negra"},
    {0x99AAB817C549B47Eull, "La Polilla Negra #2"}, {0xA7612A347C55134Dull, "La Polilla Negra #3"},
    {0x24EBDE8C8D81E063ull, "Chop Shop"},         {0x2D0764B63AE0CB7Eull, "Streetwear (no set)"},
};
constexpr int kLookCount = static_cast<int>(sizeof(kLooks) / sizeof(kLooks[0]));
bool LookPicked() { return g_set.crewLook >= 0 && g_set.crewLook < kLookCount; }

// A recruit being created in your colors.
struct CrewSpawn {
    bool active = false;
    int slot = -1;           // roster slot, or kBackupSlot + n for backup
    std::uint64_t model = 0;
    std::uint64_t pin = 0;
    int startMs = 0;
    Vec3 at{};
    std::vector<Ref> before;  // peds of that model already around, so the new one can be told apart
} g_crewSpawn;

void EndCrewSpawn() {
    if (g_crewSpawn.pin) shvi::script_object_unpin(g_crewSpawn.pin);
    g_crewSpawn = CrewSpawn{};
}

std::vector<Ref> PedsOfModel(std::uint64_t model, const Vec3& at, float radius) {
    static std::vector<Ref> all(512);
    std::vector<Ref> out;
    const int n = shvi::world_get_all(SHVI_ENTITY_PED, all.data(), static_cast<int>(all.size()));
    for (int i = 0; i < n && i < static_cast<int>(all.size()); ++i)
        if (Valid(all[i]) && SameModel(ModelOf(all[i]), model) && Dist(A::GET_ENTITY_COORDS(all[i], false), at) <= radius)
            out.push_back(all[i]);
    return out;
}

// Ask the game to create someone in your colors a few meters behind you. False if it can't right now.
// model 0 = your gang's look.
bool SpawnInColors(int slot, std::uint64_t model = 0) {
    if (!model && LookPicked()) model = kLooks[g_set.crewLook].model;
    if (!model || g_crewSpawn.active || !Valid(g_me)) return false;
    if (!SHVI_API_HAS(shvi::api(), script_function_call) || !SHVI_API_HAS(shvi::api(), script_object_pin)) return false;
    const float h = A::GET_ENTITY_HEADING(g_me) * 0.0174533f;
    const float side = static_cast<float>((slot % 3) - 1) * 1.5f;  // spread them out so they don't stack
    const Vec3 at = V(g_pos.x + std::sin(h) * 3.0f + std::cos(h) * side, g_pos.y - std::cos(h) * 3.0f + std::sin(h) * side, g_pos.z);
    std::uint64_t a[13] = {};
    a[0] = model;
    a[1] = shvi_f2u(at.x) | (shvi_f2u(at.y) << 32);
    a[2] = shvi_f2u(at.z);
    a[3] = shvi_f2u(A::GET_ENTITY_HEADING(g_me));
    a[6] = 1;
    a[10] = 1;
    g_crewSpawn.before = PedsOfModel(model, at, 30.0f);
    std::uint64_t task = 0;
    const int rc = shvi::script_function_call(kNativeModule, kCreatePedWrapper, a, 13, &task, 1);
    Log(Fmt("corner: crew spawn (slot %d, model %016llX) -> status %d", slot, static_cast<unsigned long long>(model), rc).c_str());
    if (rc != SHVI_OK || !task) return false;
    std::uint64_t pin = 0;
    if (shvi::script_object_pin(task, &pin) == SHVI_OK) g_crewSpawn.pin = pin;
    g_crewSpawn.active = true;
    g_crewSpawn.slot = slot;
    g_crewSpawn.model = model;
    g_crewSpawn.startMs = g_now;
    g_crewSpawn.at = at;
    return true;
}


void RemoveBlipOf(const Ref& r) {
    if (!Has("GET_BLIP_FROM_ENTITY") || !Has("REMOVE_BLIP") || !Valid(r) || !A::DOES_ENTITY_EXIST(r)) return;
    std::int32_t h = A::GET_BLIP_FROM_ENTITY(r, kBlipEntityKey);
    if (h && (!Has("DOES_BLIP_EXIST") || A::DOES_BLIP_EXIST(h))) A::REMOVE_BLIP(reinterpret_cast<std::uint64_t>(&h));  // takes a pointer to the handle
}

bool IsCrew(const Ref& r) {
    for (const Ref& c : g_crew.ped)
        if (Valid(c) && Same(c, r)) return true;
    for (const Ref& c : g_backup)
        if (Valid(c) && Same(c, r)) return true;
    return false;
}

Ref MyGroup(const Ref& me) {
    Ref grp = A::GET_PED_GROUP_INDEX(me);
    if (Valid(grp) && A::DOES_GROUP_EXIST(grp)) return grp;
    if (!Has("CREATE_GROUP")) return Ref{};
    grp = A::CREATE_GROUP(0);
    if (Valid(grp)) A::SET_PED_AS_GROUP_LEADER(me, grp, false);
    return grp;
}

// Someone close by (4-30 m), on foot, ambient, not already in your crew or buying.
Ref PickRecruit(const Ref& me) {
    static std::vector<Ref> all(512);
    const int n = shvi::world_get_all(SHVI_ENTITY_PED, all.data(), static_cast<int>(all.size()));
    const Ref other = Has("VI_GET_SECONDARY_PLAYER_PED") ? A::VI_GET_SECONDARY_PLAYER_PED() : Ref{};
    const Vec3 at = A::GET_ENTITY_COORDS(me, false);
    Ref best{};
    float bestD = 1e9f;
    for (int i = 0; i < n && i < static_cast<int>(all.size()); ++i) {
        const Ref r = all[i];
        if (!Valid(r) || Same(r, me) || Same(r, other) || Same(r, g_plug.ped) || Same(r, g.buyer.ped) || IsCrew(r)) continue;
        const float d = Dist(A::GET_ENTITY_COORDS(r, false), at);
        if (d > 30.0f || d >= bestD) continue;
        if (A::IS_PED_A_PLAYER(r) || !A::IS_PED_HUMAN(r) || A::IS_PED_DEAD_OR_DYING(r, true)) continue;
        if (A::IS_PED_IN_ANY_VEHICLE(r, false, false, false)) continue;
        if (A::IS_ENTITY_A_MISSION_ENTITY(r) || A::IS_PED_IN_COMBAT(r, Ref{}) || A::IS_PED_FLEEING(r)) continue;
        if (!LookPicked() || !SameModel(ModelOf(r), kLooks[g_set.crewLook].model)) continue;  // only people in your colors
        best = r;
        bestD = d;
    }
    return best;
}

// Put them on your side. Rank sets how tough and how good a shot they are.
bool JoinCrew(const Ref& me, const Ref& r, int rank) {
    const Ref grp = MyGroup(me);
    if (!Valid(grp)) return false;
    A::CLEAR_PED_TASKS(r, true, false);
    if (Has("SET_ENTITY_AS_MISSION_ENTITY")) A::SET_ENTITY_AS_MISSION_ENTITY(r, true, true);  // don't despawn
    A::SET_PED_AS_GROUP_MEMBER(r, grp);
    if (Has("SET_PED_CAN_TELEPORT_TO_GROUP_LEADER")) A::SET_PED_CAN_TELEPORT_TO_GROUP_LEADER(r, grp, false);
    A::SET_PED_KEEP_TASK(r, true);
    A::SET_PED_RELATIONSHIP_GROUP_HASH(r, A::GET_PED_RELATIONSHIP_GROUP_HASH(me));
    A::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(r, false);
    A::SET_PED_FLEE_ATTRIBUTES(r, 0, false);
    A::SET_PED_COMBAT_ATTRIBUTES(r, 46, true);  // always fight
    A::SET_PED_COMBAT_ATTRIBUTES(r, 5, true);   // fight armed people even when unarmed
    A::SET_PED_COMBAT_ATTRIBUTES(r, 0, true);   // use cover
    A::SET_PED_COMBAT_ABILITY(r, rank);         // 0 poor, 1 average, 2 professional
    A::SET_PED_ACCURACY(r, 35 + rank * 25);
    const int hp = 200 + rank * 150 + g_skill[SkHardBodies] * 75;
    A::SET_PED_MAX_HEALTH(r, hp);
    A::SET_ENTITY_HEALTH(r, hp, Ref{}, false, false);
    if (g_showBlips && Has("BLIP_ADD_FOR_ENTITY") && !(Has("GET_BLIP_FROM_ENTITY") && A::GET_BLIP_FROM_ENTITY(r, kBlipEntityKey))) {
        const int b = BlipAddEntity(kBcCrew, r);
        Debug(Fmt("corner: crew blip -> %d", b).c_str());
    }
    return true;
}

void LetGo(Ref r) {
    if (!Valid(r) || !A::DOES_ENTITY_EXIST(r)) return;
    RemoveBlipOf(r);
    A::REMOVE_PED_FROM_GROUP(r);
    A::SET_PED_AS_NO_LONGER_NEEDED(r.lo);
}

// Where each crew member showed up, and whether they're holding it while you're away (tied to the ped).
Vec3 g_crewHome[corner::kMaxCrew] = {};
bool g_crewHomeSet[corner::kMaxCrew] = {};
bool g_crewHolding[corner::kMaxCrew] = {};
Ref g_crewHomeOf[corner::kMaxCrew] = {};
// The spawn finished? Find the new person in your colors and put them on.
int FirstEmptySlot() {
    for (int i = 0; i < g_set.crewCount; ++i)
        if (!Valid(g_crew.ped[i]) && !Posted(i) && !Jailed(i)) return i;
    return -1;
}
int g_crewFillLeft = 0;  // roster spawns still to start after this one (Call the Crew fills every empty spot)
void ContinueFill();

void StepCrewSpawn() {
    if (!g_crewSpawn.active) { ContinueFill(); return; }
    const std::uint64_t model = g_crewSpawn.model;
    for (const Ref& r : PedsOfModel(model, g_crewSpawn.at, 8.0f)) {
        bool old = IsCrew(r);
        for (const Ref& b : g_crewSpawn.before) old = old || Same(b, r);
        if (old || A::IS_PED_DEAD_OR_DYING(r, true)) continue;
        const int slot = g_crewSpawn.slot;
        EndCrewSpawn();
        if (slot >= kBackupSlot && slot < kBackupSlot + kBackupSize && !Valid(g_backup[slot - kBackupSlot]) && JoinCrew(g_me, r, 1)) {
            g_backup[slot - kBackupSlot] = r;
            Help("~g~Backup~s~ pulled up.", 2000);
        } else if (slot >= 0 && slot < g_set.crewCount && !Valid(g_crew.ped[slot]) && JoinCrew(g_me, r, g_set.crewRank[slot])) {
            g_crew.ped[slot] = r;
            Help(Fmt("~g~%s~s~ pulled up in your colors.", corner::CrewName(g_set, slot)), 3000);
        } else {
            LetGo(r);
        }
        return;
    }
    if (g_now - g_crewSpawn.startMs > 5000) {
        Log("corner: crew spawn didn't show in 5 s");
        EndCrewSpawn();
    }
}

int Following() {
    int n = 0;
    for (const Ref& r : g_crew.ped) n += Valid(r);
    for (const Ref& r : g_backup) n += Valid(r);
    return n;
}
// The model backup wears: the street set you joined, else your own gang's colors.
std::uint64_t BackupModel() {
    if (g_set.joinedRel && g_joinedModel) return g_joinedModel;
    if (g_set.gang && LookPicked()) return kLooks[g_set.crewLook].model;
    return 0;
}
// Block soldiers wear your set's colors (or your gang's); with neither, the first street look.
std::uint64_t BlockModel() {
    if (const std::uint64_t m = BackupModel()) return m;
    return kLooks[0].model;
}
// Start the next queued spawn once the last one is done: roster first, then backup.
void ContinueFill() {
    if (g_crewSpawn.active || !Valid(g_me)) return;
    if (g_crewFillLeft > 0) {
        --g_crewFillLeft;
        const int slot = FirstEmptySlot();
        if (slot >= 0 && Following() < kBackupSize + corner::kMaxCrew && SpawnInColors(slot)) return;
    }
    while (g_backupWant > 0) {
        --g_backupWant;
        if (Following() >= kBackupSize) { g_backupWant = 0; break; }
        int b = 0;
        while (b < kBackupSize && Valid(g_backup[b])) ++b;
        if (b < kBackupSize && SpawnInColors(kBackupSlot + b, BackupModel())) return;
    }
}

// Backup: fill up to 3 people riding with you (you + 3 = a four-door).
void CallBackup() {
    if (!Valid(g_me)) return;
    if (!BackupModel()) {
        Help(g_set.joinedRel ? "Scan the block and join the set again so backup knows who to send."
                             : "Join a set (F9 > Gang & Crew > Scan the Block) or start a gang and pick colors first.", 4000);
        return;
    }
    const int want = kBackupSize - Following();
    if (want <= 0) { Help("Car's full: you've already got 3 with you.", 3000); return; }
    g_backupWant = want;
    ContinueFill();
    Help(Fmt("~g~%d~s~ on the way. They ride with you and fight for you.", want), 3000);
}
void SendBackupHome() {
    for (Ref& r : g_backup) { LetGo(r); r = Ref{}; }
    g_backupWant = 0;
}
void StepBackup() {
    for (Ref& r : g_backup) {
        if (!Valid(r)) continue;
        if (!A::DOES_ENTITY_EXIST(r) || A::IS_PED_DEAD_OR_DYING(r, true) || Dist(A::GET_ENTITY_COORDS(r, false), g_pos) > 200.0f) {
            LetGo(r);
            r = Ref{};
        }
    }
}

// Fill roster spots: one person in your colors at a time (the spawn is async), or, with street recruits
// on, people nearby who already wear the look.
int CallCrew(bool quiet = false) {
    if (!Valid(g_me) || shvi::script_owner_tick() != SHVI_OK) return 0;
    if (!LookPicked()) { if (!quiet) Help("Pick your gang colors first (F9 > Gang & Crew > Colors).", 3000); return 0; }
    int came = 0;
    if (g_set.streetRecruits)
        for (int i = 0; i < g_set.crewCount; ++i) {
            if (Valid(g_crew.ped[i]) || Posted(i) || Jailed(i)) continue;
            const Ref r = PickRecruit(g_me);
            if (!Valid(r) || !JoinCrew(g_me, r, g_set.crewRank[i])) break;
            g_crew.ped[i] = r;
            ++came;
        }
    // Everyone missing gets spawned, one after another (each spawn takes a moment).
    int missing = 0;
    for (int i = 0; i < g_set.crewCount; ++i) missing += !Valid(g_crew.ped[i]) && !Posted(i) && !Jailed(i);
    g_crewFillLeft = missing;
    ContinueFill();
    if (!quiet)
        Help(missing ? Fmt("%d of the crew on the way.", came + missing) : Fmt("Crew's with you (%d).", g_set.crewCount), 3000);
    return came;
}

void RecruitNearby(Ref pick = Ref{}) {
    PullWallet();
    if (!Valid(g_me)) return;
    if (!LookPicked()) { Help("Pick your gang colors first (F9 > Gang & Crew > Colors). Only people in your colors get put on.", 4000); return; }
    // No waiting: hold for a tick that may own peds, and if someone's still spawning, the new one queues behind them.
    for (int t = 0; t < 100 && shvi::script_owner_tick() != SHVI_OK; ++t) shvi::wait(0);
    const Ref street = Valid(pick) ? pick : g_set.streetRecruits ? PickRecruit(g_me) : Ref{};
    switch (corner::Recruit(g_set)) {
        case corner::CrewResult::NoGang: Help("Start a gang first (F9 > Gang & Crew).", 3000); return;
        case corner::CrewResult::Full:
            Help(Fmt("Crew's full (%d). Crew upgrades at your properties and lieutenants make room.", corner::CrewCap(g_set)), 3500);
            return;
        case corner::CrewResult::Broke: Help(Fmt("Putting someone on costs %s.", Money(g_set.recruitCost).c_str()), 3000); return;
        default: break;
    }
    const int i = g_set.crewCount - 1;
    if (Valid(street) && shvi::script_owner_tick() == SHVI_OK && JoinCrew(g_me, street, g_set.crewRank[i])) g_crew.ped[i] = street;
    else if (g_crewSpawn.active || shvi::script_owner_tick() != SHVI_OK || !SpawnInColors(i)) { ++g_crewFillLeft; ContinueFill(); }
    Help(Fmt("~g~%s~s~ is down with %s, repping %s colors.~n~Corner Boy. Costs %s a minute.", corner::CrewName(g_set, i),
             g_set.gangName.c_str(), kLooks[g_set.crewLook].name, Money(corner::kRankUpkeep[0]).c_str()), 5000);
    Changed();
    SaveNow();
}

void ApplyRank(int i) {
    if (i >= 0 && i < corner::kMaxCrew && Valid(g_crew.ped[i]) && A::DOES_ENTITY_EXIST(g_crew.ped[i]) && Valid(g_me))
        JoinCrew(g_me, g_crew.ped[i], g_set.crewRank[i]);
}

void PromoteCrew(int i) {
    PullWallet();
    switch (corner::Promote(g_set, i, corner::Level(g_set))) {
        case corner::CrewResult::Ok:
            ApplyRank(i);
            LoyaltyPromoted(i);
            Help(Fmt("%s is a %s now.", corner::CrewName(g_set, i), corner::kRankNames[g_set.crewRank[i]]), 3500);
            Changed();
            SaveNow();
            break;
        case corner::CrewResult::LowLevel:
            Help(Fmt("You need level %d to make that move.", corner::kPromoteLevel[g_set.crewRank[i]]), 3000);
            break;
        case corner::CrewResult::OneLieutenantPerLevel:
            Help("One lieutenant to start, one more every 20 levels.", 3000);
            break;
        case corner::CrewResult::Broke:
            Help(Fmt("That costs %s.", Money(corner::kPromoteCost[g_set.crewRank[i]]).c_str()), 3000);
            break;
        default: break;
    }
}

void CutCrew(int i) {
    if (i < 0 || i >= g_set.crewCount) return;
    Help(Fmt("You cut %s loose.", corner::CrewName(g_set, i)), 3000);
    LetGo(g_crew.ped[i]);
    for (int j = i; j + 1 < corner::kMaxCrew; ++j) g_crew.ped[j] = g_crew.ped[j + 1];
    g_crew.ped[corner::kMaxCrew - 1] = Ref{};
    LifeCrewRemoved(i); corner::RemoveCrew(g_set, i);
    Changed();
    SaveNow();
}

void SendCrewHome() {
    for (Ref& r : g_crew.ped) { LetGo(r); r = Ref{}; }
    g_crewFillLeft = 0;
    SendBackupHome();
    Help("Crew went back to the block. Call them when you need them.", 3000);
}

std::uint32_t CurrentWeapon();
extern std::uint32_t g_fists;
// Send one member home: they leave now and come back with the next Call the Crew (still on the roster).
void SendOneHome(int i) {
    if (i < 0 || i >= g_set.crewCount || !Valid(g_crew.ped[i])) return;
    Help(Fmt("%s headed home.", corner::CrewName(g_set, i)), 2500);
    Log(Fmt("crew: %s sent home", corner::CrewName(g_set, i)).c_str());
    LetGo(g_crew.ped[i]);
    g_crew.ped[i] = Ref{};
    g_dirty = true;  // the page's Status and Send Home change
}
// Bodyguards (every second): stay in your group and your set, draw when you draw, ride with you. Seats run
// out (a two-door): the rest take the nearest empty car and follow you in it.
void StepBodyguards() {
    if (!Valid(g_me)) return;
    static bool wasArmed = false;
    static int taskedAt[corner::kMaxCrew] = {};
    static Ref chase{};  // the follow car
    const unsigned myRel = Has("GET_PED_RELATIONSHIP_GROUP_HASH") ? A::GET_PED_RELATIONSHIP_GROUP_HASH(g_me) : 0u;
    const Ref grp = MyGroup(g_me);
    constexpr std::uint32_t kUnarmed = 0x5595784Fu;
    const std::uint32_t mine = CurrentWeapon();
    const bool armed = mine && mine != kUnarmed && mine != g_fists;
    const bool armChanged = armed != wasArmed;
    wasArmed = armed;
    const bool inCar = A::IS_PED_IN_ANY_VEHICLE(g_me, false, false, false) && Has("GET_VEHICLE_PED_IS_USING");
    const Ref myCar = inCar ? A::GET_VEHICLE_PED_IS_USING(g_me, false) : Ref{};
    int seatsLeft = 0;
    if (Valid(myCar) && Has("GET_VEHICLE_MAX_NUMBER_OF_PASSENGERS")) seatsLeft = A::GET_VEHICLE_MAX_NUMBER_OF_PASSENGERS(myCar);
    std::vector<int> wantSeat;  // free passenger seats of your car
    if (Valid(myCar) && Has("IS_VEHICLE_SEAT_FREE"))
        for (int seat = 0; seat < seatsLeft; ++seat) if (A::IS_VEHICLE_SEAT_FREE(myCar, seat)) wantSeat.push_back(seat);
    int overflowDriver = -1;
    for (int i = 0; i < g_set.crewCount; ++i) {
        const Ref r = g_crew.ped[i];
        if (!Valid(r) || !A::DOES_ENTITY_EXIST(r) || A::IS_PED_DEAD_OR_DYING(r, true)) continue;
        // your group and your set (joining a set moves you; they follow)
        if (myRel && A::GET_PED_RELATIONSHIP_GROUP_HASH(r) != myRel) {
            A::SET_PED_RELATIONSHIP_GROUP_HASH(r, myRel);
            Log(Fmt("crew: %s moved to your group %08X", corner::CrewName(g_set, i), myRel).c_str());
        }
        if (g_crewHolding[i]) continue;  // holding their spot until you come back
        if (Valid(grp) && Has("IS_PED_GROUP_MEMBER") && !A::IS_PED_GROUP_MEMBER(r, grp, false)) {
            A::SET_PED_AS_GROUP_MEMBER(r, grp);
            Log(Fmt("crew: %s was out of your group; put back", corner::CrewName(g_set, i)).c_str());
        }
        // guns: out when yours is, away when yours is
        if ((armChanged || taskedAt[i] == 0) && Has("SET_CURRENT_PED_WEAPON")) {
            std::uint32_t best = Has("GET_BEST_PED_WEAPON") ? A::GET_BEST_PED_WEAPON(r, false, false) : 0u;
            if (armed && armChanged && (!best || best == kUnarmed)) {  // empty-handed: hand them the kind you're holding
                GiveGameItem(r, mine, 1);
                best = Has("GET_BEST_PED_WEAPON") ? A::GET_BEST_PED_WEAPON(r, false, false) : 0u;
                if (!best || best == kUnarmed) best = mine;
            }
            if (armed && best && best != kUnarmed) A::SET_CURRENT_PED_WEAPON(r, best, true, 0, false, false, 0);
            else if (!armed) A::SET_CURRENT_PED_WEAPON(r, kUnarmed, true, 0, false, false, 0);
            if (armChanged) Log(Fmt("crew: %s %s (their best 0x%08X)", corner::CrewName(g_set, i), armed ? "drew" : "put it away", best).c_str());
        }
        // cars
        const bool theyIn = A::IS_PED_IN_ANY_VEHICLE(r, false, false, false);
        const float d = Dist(A::GET_ENTITY_COORDS(r, false), g_pos);
        if (!Valid(myCar) || theyIn || d > 60.0f || !Has("TASK_ENTER_VEHICLE")) { if (!taskedAt[i]) taskedAt[i] = 1; continue; }
        if (g_now - taskedAt[i] < 8000) { if (!wantSeat.empty()) wantSeat.pop_back(); continue; }  // already walking to a seat
        if (!wantSeat.empty()) {
            const int seat = wantSeat.front(); wantSeat.erase(wantSeat.begin());
            A::TASK_ENTER_VEHICLE(r, myCar, 15000, seat, 2.0f, 1);
            taskedAt[i] = g_now;
            Log(Fmt("crew: %s getting in your car, seat %d", corner::CrewName(g_set, i), seat).c_str());
            continue;
        }
        // no room: the follow car
        if (!Valid(chase) || !A::DOES_ENTITY_EXIST(chase)) {
            chase = Has("GET_CLOSEST_VEHICLE") ? A::GET_CLOSEST_VEHICLE(A::GET_ENTITY_COORDS(r, false), 45.0f, 0u, 70) : Ref{};
            if (Valid(chase) && (chase.lo == myCar.lo || (Has("GET_PED_IN_VEHICLE_SEAT") && Valid(A::GET_PED_IN_VEHICLE_SEAT(chase, -1)) &&
                                                         !IsCrew(A::GET_PED_IN_VEHICLE_SEAT(chase, -1))))) chase = Ref{};
            if (Valid(chase)) Log("crew: no room in your car; found a car to follow in");
            else { static int nag = 0; if (g_now - nag > 20000) { nag = g_now; Help("No room in your car and no empty car nearby for the rest of the crew.", 3500); } }
        }
        if (!Valid(chase)) continue;
        const int seat = overflowDriver < 0 ? -1 : 0;
        if (seat == -1) overflowDriver = i;
        A::TASK_ENTER_VEHICLE(r, chase, 20000, seat, 2.0f, 1);
        taskedAt[i] = g_now;
        Log(Fmt("crew: %s taking the follow car (%s)", corner::CrewName(g_set, i), seat == -1 ? "driving" : "passenger").c_str());
    }
    // the follow car's driver: stay on your bumper; you're on foot again: everybody out
    if (Valid(chase) && A::DOES_ENTITY_EXIST(chase) && Has("GET_PED_IN_VEHICLE_SEAT")) {
        const Ref drv = A::GET_PED_IN_VEHICLE_SEAT(chase, -1);
        static int followAt = 0;
        if (Valid(drv) && IsCrew(drv) && Valid(myCar) && g_now - followAt > 5000 && Has("TASK_VEHICLE_FOLLOW")) {
            followAt = g_now;
            A::TASK_VEHICLE_FOLLOW(drv, chase, myCar, 40.0f, 786603u, 10, false);
        }
        if (!inCar && Valid(drv) && IsCrew(drv) && Dist(A::GET_ENTITY_COORDS(chase, false), g_pos) < 40.0f && Has("TASK_LEAVE_VEHICLE")) {
            for (int s2 = -1; s2 < 3; ++s2) {
                const Ref p2 = A::GET_PED_IN_VEHICLE_SEAT(chase, s2);
                if (Valid(p2) && IsCrew(p2)) A::TASK_LEAVE_VEHICLE(p2, chase, 0, Ref{}, 0, 0);
            }
            Log("crew: you got out; the follow car empties");
            chase = Ref{};
        }
    }
    if (!inCar) for (int& t : taskedAt) if (t > 1) t = 1;
}

// Every second: who's down, who wandered off.
void StepCrew() {
    StepBackup();
    StepBodyguards();
    for (int i = 0; i < g_set.crewCount; ++i) {
        Ref& r = g_crew.ped[i];
        if (!Valid(r)) continue;
        if (!A::DOES_ENTITY_EXIST(r)) { r = Ref{}; continue; }  // despawned: a new face fills in on the next call
        if (A::IS_PED_DEAD_OR_DYING(r, true)) {
            Help(Fmt("~r~%s got clipped.~s~ %s is down one %s.", corner::CrewName(g_set, i), g_set.gangName.c_str(),
                     corner::kRankNames[g_set.crewRank[i]]), 6000);
            RemoveBlipOf(r);
            A::SET_PED_AS_NO_LONGER_NEEDED(r.lo);
            for (int j = i; j + 1 < corner::kMaxCrew; ++j) {
                g_crew.ped[j] = g_crew.ped[j + 1];
                g_crewHome[j] = g_crewHome[j + 1]; g_crewHomeSet[j] = g_crewHomeSet[j + 1];
                g_crewHolding[j] = g_crewHolding[j + 1]; g_crewHomeOf[j] = g_crewHomeOf[j + 1];
            }
            g_crew.ped[corner::kMaxCrew - 1] = Ref{};
            g_crewHomeSet[corner::kMaxCrew - 1] = g_crewHolding[corner::kMaxCrew - 1] = false;
            g_crewHomeOf[corner::kMaxCrew - 1] = Ref{};
            LifeCrewRemoved(i); corner::RemoveCrew(g_set, i);
            --i;
            Changed();
            g_saveDue = true;
            continue;
        }
        // They stay out: never dropped for distance. Far from you, they go back to where they showed up and hold it.
        const Vec3 at = A::GET_ENTITY_COORDS(r, false);
        if (g_crewHomeOf[i].lo != r.lo || g_crewHomeOf[i].hi != r.hi) { g_crewHomeOf[i] = r; g_crewHomeSet[i] = false; g_crewHolding[i] = false; }
        if (!g_crewHomeSet[i]) { g_crewHome[i] = at; g_crewHomeSet[i] = true; }
        const float d = Dist(at, g_pos);
        if (!g_crewHolding[i] && d > 120.0f && !A::IS_PED_IN_ANY_VEHICLE(r, false, false, false)) {
            A::REMOVE_PED_FROM_GROUP(r);
            if (Dist(at, g_crewHome[i]) > 25.0f) A::SET_ENTITY_COORDS(r, g_crewHome[i], false, false, false, false, 0.0f);
            if (Has("TASK_GUARD_CURRENT_POSITION")) A::TASK_GUARD_CURRENT_POSITION(r, 10.0f, 20.0f, true);
            g_crewHolding[i] = true;
            Log(Fmt("crew: %s holding their spot", corner::CrewName(g_set, i)).c_str());
        } else if (g_crewHolding[i] && d < 60.0f) {
            g_crewHolding[i] = false;  // you're back: the group step puts them back with you
            Log(Fmt("crew: %s back with you", corner::CrewName(g_set, i)).c_str());
        }
    }
}

// ---- street sets: the gangs the game already has ---------------------------------------------------
// Every ped belongs to a relationship group; the game's gangs each have their own (rel_gang_fap, ...).
// Scan reads the groups of the people around you. Joining one puts you (and your crew) in that group, so
// its members treat you as one of their own. Leaving puts you back in your own group.
struct SetSeen {
    unsigned rel = 0;
    int count = 0;
    std::uint64_t model = 0;
    float nearest = 0;
};
std::vector<SetSeen> g_sets;
int g_setsScannedMs = -1;

const char* SetLabel(unsigned rel) {
    struct N { unsigned h; const char* name; };
    static const N kNames[] = {{Joaat("rel_gang"), "Street gang"},         {Joaat("rel_gang_fap"), "FAP"},
                               {Joaat("rel_gang_cashcity"), "Cash City"},   {Joaat("rel_player_ally"), "Player allies"},
                               {Joaat("rel_player_like"), "Friendly to you"}, {Joaat("rel_player_dislike"), "Don't like you"},
                               {Joaat("rel_player_enemy"), "Enemies"},     {Joaat("rel_player_cop"), "Cops"},
                               {Joaat("civmale"), "Civilians"},           {Joaat("civfemale"), "Civilians"},
                               {Joaat("cop"), "Cops"},                    {Joaat("player"), "Player"},
                               // seen in game (scan log 2026-12-08), named by the models in them
                               {0x701A77A4u, "PTT Gang"},                {0x35ABD691u, "San4San"},
                               {0xA49E591Cu, "Cops"},                    {0x6F0783F5u, "You (player)"},
                               {0x137E9769u, "Hood criminals"},             {0xD2D4FFEFu, "Tweakers"},
                               {0x1DCC24F6u, "Civilians"},               {0x63401522u, "Civilians"},
                               {0x02836DADu, "Civilians"},               {0xBAB1EA96u, "Civilians"},
                               {0x6B0618A6u, "Workers"},                 {0xB85C6736u, "Security"},
                               // second scan, named from the trainer's model names
                               {0x04A37795u, "Leonida civilians (not a gang)"}, {0x94A315B3u, "Club bouncers"},
                               {0x1C02219Eu, "Construction workers"},     {0x77FB9D19u, "Junkies"},
                               {0xCFCB30E8u, "Boobie's people"},          {0x8E069602u, "Cyclists"},
                               {0x7BA5D029u, "FAP"}};
    for (const N& n : kNames)
        if (n.h == rel) return n.name;
    return nullptr;
}
std::string SetName(unsigned rel) {
    if (const char* l = SetLabel(rel)) return l;
    for (const SetSeen& s : g_sets)  // unknown group: name it by who's in it
        if (s.rel == rel && s.model) {
            if (const char* gang = GangOf(s.model)) return gang;
            const std::string c = CrowdName(s.model);
            if (!c.empty()) return c + " crowd";
        }
    return Fmt("Set %08X", rel);
}

// ---- discovery log: everything new the mod sees, written to corner_discover.log ----------------------------
// Gangs (relationship groups) with the models in them, ped models, car models and guns. Each is written once
// per session; new gangs also pop up on screen. Use it to learn hashes this build has no names for.
bool g_discoverOn = true;
void Discover(const std::string& line) {
    static std::string path = PluginDir() + "corner_discover.log";
    if (FILE* f = std::fopen(path.c_str(), "a")) {
        SYSTEMTIME t; GetLocalTime(&t);
        std::fprintf(f, "[%02d:%02d:%02d] %s  @ %.0f,%.0f,%.0f\n", t.wHour, t.wMinute, t.wSecond, line.c_str(), g_pos.x, g_pos.y, g_pos.z);
        std::fclose(f);
    }
}
void DiscoverTick() {
    if (!g_discoverOn || !Valid(g_me)) return;
    static std::set<unsigned> rels;
    static std::set<std::uint64_t> pedModels, carModels;
    static std::set<std::uint32_t> guns;
    static std::vector<Ref> all(768);
    const bool rel = Has("GET_PED_RELATIONSHIP_GROUP_HASH");
    int n = shvi::world_get_all(SHVI_ENTITY_PED, all.data(), static_cast<int>(all.size()));
    for (int i = 0; i < n && i < static_cast<int>(all.size()); ++i) {
        const Ref r = all[i];
        if (!Valid(r) || r.lo == g_me.lo) continue;
        if (Dist(A::GET_ENTITY_COORDS(r, false), g_pos) > 120.0f) continue;
        const std::uint64_t m = ModelOf(r);
        if (m && pedModels.insert(m).second) {
            const char* gang = GangOf(m);
            const std::string crowd = CrowdName(m);
            Discover(Fmt("PED   model 0x%016llX  %s", static_cast<unsigned long long>(m), gang ? gang : crowd.empty() ? "(unknown)" : crowd.c_str()));
        }
        if (rel) {
            const unsigned g = A::GET_PED_RELATIONSHIP_GROUP_HASH(r);
            if (g && rels.insert(g).second) {
                const std::string name = SetName(g);
                Discover(Fmt("GANG  group 0x%08X  %s  (first seen on model 0x%016llX)", g, name.c_str(), static_cast<unsigned long long>(m)));
                if (GangOf(m) || SetLabel(g)) Help(Fmt("~y~New set spotted:~s~ %s", name.c_str()), 2500);
            }
        }
    }
    n = shvi::world_get_all(SHVI_ENTITY_VEHICLE, all.data(), static_cast<int>(all.size()));
    for (int i = 0; i < n && i < static_cast<int>(all.size()); ++i) {
        const Ref r = all[i];
        if (!Valid(r) || Dist(A::GET_ENTITY_COORDS(r, false), g_pos) > 150.0f) continue;
        const std::uint64_t m = ModelOf(r);
        if (m && carModels.insert(m).second) Discover(Fmt("CAR   model 0x%016llX", static_cast<unsigned long long>(m)));
    }
    std::uint64_t w64 = 0;
    if (Has("GET_CURRENT_PED_WEAPON")) A::GET_CURRENT_PED_WEAPON(g_me, reinterpret_cast<std::uint64_t>(&w64), 0, true);
    const std::uint32_t w = static_cast<std::uint32_t>(w64);
    if (w && guns.insert(w).second) Discover(Fmt("GUN   weapon 0x%08X (in your hands)", w));
}

void ScanSets() {
    if (!Valid(g_me) || !Has("GET_PED_RELATIONSHIP_GROUP_HASH")) return;
    static std::vector<Ref> all(512);
    const int n = shvi::world_get_all(SHVI_ENTITY_PED, all.data(), static_cast<int>(all.size()));
    const unsigned mine = A::GET_PED_RELATIONSHIP_GROUP_HASH(g_me);
    g_sets.clear();
    for (int i = 0; i < n && i < static_cast<int>(all.size()); ++i) {
        const Ref r = all[i];
        if (!Valid(r) || Same(r, g_me) || IsCrew(r) || !A::IS_PED_HUMAN(r) || A::IS_PED_DEAD_OR_DYING(r, true)) continue;
        const float d = Dist(A::GET_ENTITY_COORDS(r, false), g_pos);
        if (d > 100.0f) continue;
        const unsigned rel = A::GET_PED_RELATIONSHIP_GROUP_HASH(r);
        if (!rel || rel == mine) continue;
        SetSeen* s = nullptr;
        for (SetSeen& x : g_sets)
            if (x.rel == rel) s = &x;
        if (!s) { g_sets.push_back(SetSeen{rel, 0, ModelOf(r), d}); s = &g_sets.back(); }
        ++s->count;
        if (d < s->nearest) { s->nearest = d; s->model = ModelOf(r); }
    }
    std::sort(g_sets.begin(), g_sets.end(), [](const SetSeen& a, const SetSeen& b) { return a.count > b.count; });
    Log(Fmt("corner: set scan, my group %08X, %d groups around:", mine, static_cast<int>(g_sets.size())).c_str());
    for (const SetSeen& s : g_sets)
        Log(Fmt("corner:   group %08X (%s) x%d, nearest %.0fm, model %016llX", s.rel, SetName(s.rel).c_str(), s.count, s.nearest,
                static_cast<unsigned long long>(s.model)).c_str());
    g_setsScannedMs = g_now;
    Changed();
}

void ApplySet() {
    if (!Valid(g_me) || !g_set.joinedRel || !Has("SET_PED_RELATIONSHIP_GROUP_HASH")) return;
    if (g_set.joinedName.rfind("Set ", 0) == 0 && SetLabel(g_set.joinedRel)) g_set.joinedName = SetName(g_set.joinedRel);  // older saves
    const unsigned cur = A::GET_PED_RELATIONSHIP_GROUP_HASH(g_me);
    if (cur != g_set.joinedRel) {
        static int lastLog = -100000;
        if (g_now - lastLog > 10000) { lastLog = g_now; Log(Fmt("corner: group reset to %08X by the game, putting you back in %08X", cur, g_set.joinedRel).c_str()); }
        A::SET_PED_RELATIONSHIP_GROUP_HASH(g_me, g_set.joinedRel);
    }
    // Make the set friendly to you both ways, every second (game scripts like stash houses can reset it).
    // Companion (0) with their own group, and with your home group in case the game puts you back there.
    if (Has("SET_RELATIONSHIP_BETWEEN_GROUPS")) {
        A::SET_RELATIONSHIP_BETWEEN_GROUPS(0, g_set.joinedRel, g_set.joinedRel);
        if (g_set.homeRel && g_set.homeRel != g_set.joinedRel) {
            A::SET_RELATIONSHIP_BETWEEN_GROUPS(0, g_set.joinedRel, g_set.homeRel);
            A::SET_RELATIONSHIP_BETWEEN_GROUPS(0, g_set.homeRel, g_set.joinedRel);
        }
    }
    // Their people already shooting at you keep going after a relationship change: stop them.
    static int nextCalm = 0;
    if (g_now >= nextCalm) {
        nextCalm = g_now + 1000;
        static std::vector<Ref> all(512);
        const int n = shvi::world_get_all(SHVI_ENTITY_PED, all.data(), static_cast<int>(all.size()));
        for (int i = 0; i < n && i < static_cast<int>(all.size()); ++i) {
            const Ref r = all[i];
            if (!Valid(r) || Same(r, g_me) || !A::IS_PED_HUMAN(r)) continue;
            if (A::GET_PED_RELATIONSHIP_GROUP_HASH(r) != g_set.joinedRel) continue;
            if (Dist(A::GET_ENTITY_COORDS(r, false), g_pos) > 60.0f || !A::IS_PED_IN_COMBAT(r, g_me)) continue;
            A::CLEAR_PED_TASKS(r, false, false);
            Log(Fmt("corner: calmed a %s member who was fighting you", g_set.joinedName.c_str()).c_str());
        }
    }
    for (int i = 0; i < g_set.crewCount; ++i)
        if (Valid(g_crew.ped[i]) && A::DOES_ENTITY_EXIST(g_crew.ped[i]) &&
            A::GET_PED_RELATIONSHIP_GROUP_HASH(g_crew.ped[i]) != g_set.joinedRel)
            A::SET_PED_RELATIONSHIP_GROUP_HASH(g_crew.ped[i], g_set.joinedRel);
}

void JoinSet(unsigned rel) {
    if (!Valid(g_me) || !Has("SET_PED_RELATIONSHIP_GROUP_HASH")) return;
    if (!g_set.joinedRel) {
        const unsigned cur = A::GET_PED_RELATIONSHIP_GROUP_HASH(g_me);
        if (cur != rel) g_set.homeRel = cur;
    }
    g_set.joinedRel = rel;
    g_set.joinedName = SetName(rel);
    for (const SetSeen& s : g_sets)
        if (s.rel == rel && s.model) g_joinedModel = s.model;  // their backup wears this face
    ApplySet();
    Log(Fmt("corner: joined group %08X (home %08X), now %08X", rel, g_set.homeRel, A::GET_PED_RELATIONSHIP_GROUP_HASH(g_me)).c_str());
    Help(Fmt("You're down with ~g~%s~s~ now.~n~Their people should have your back. Watch how they act around you.", g_set.joinedName.c_str()), 6000);
    Changed();
    SaveNow();
}

void LeaveSet() {
    if (!g_set.joinedRel) return;
    if (Valid(g_me) && g_set.homeRel) {
        A::SET_PED_RELATIONSHIP_GROUP_HASH(g_me, g_set.homeRel);
        for (int i = 0; i < g_set.crewCount; ++i)
            if (Valid(g_crew.ped[i]) && A::DOES_ENTITY_EXIST(g_crew.ped[i])) A::SET_PED_RELATIONSHIP_GROUP_HASH(g_crew.ped[i], g_set.homeRel);
    }
    Log(Fmt("corner: left group %08X -> home %08X", g_set.joinedRel, g_set.homeRel).c_str());
    Help(Fmt("You walked away from %s.", g_set.joinedName.c_str()), 4000);
    g_set.joinedRel = 0;
    g_set.joinedName.clear();
    g_joinedModel = 0;
    SendBackupHome();
    Changed();
    SaveNow();
}

// Boobie meets you wherever you set it: stand in the back room and mark it. A Boobie we spawned walks
// there (placed, not tasked); the game's own Boobie stays at the club and a new one shows at the spot.
void SetMeetSpot(const char* name) {
    if (!Valid(g_me) || A::IS_PED_IN_ANY_VEHICLE(g_me, false, false, false)) { Help("Get out of the car and stand where he should be.", 3000); return; }
    const float h = A::GET_ENTITY_HEADING(g_me);
    const float rad = h * 0.0174533f;
    // Boobie stands a step in front of you, facing you.
    g_set.plugX = g_pos.x - std::sin(rad) * 1.6f;
    g_set.plugY = g_pos.y + std::cos(rad) * 1.6f;
    g_set.plugZ = g_pos.z;
    g_set.plugHeading = h + 180.0f >= 360.0f ? h - 180.0f : h + 180.0f;
    g_set.plugSpot = name;
    if (Valid(g_plug.ped) && g_plug.ours && A::DOES_ENTITY_EXIST(g_plug.ped)) {
        A::SET_ENTITY_COORDS(g_plug.ped, PlugPos(), false, false, false, false, 0.0f);
        A::SET_ENTITY_HEADING(g_plug.ped, g_set.plugHeading);
    } else {
        g_plug.ped = Ref{};  // the game's Boobie stays at the club; ours spawns at the new spot
        g_plug.ours = false;
        g_plug.nextTryMs = g_now;
    }
    MovePlugBlip();
    Log(Fmt("corner: meet spot -> %s at %.1f %.1f %.1f", name, g_set.plugX, g_set.plugY, g_set.plugZ).c_str());
    Help(Fmt("Boobie meets you here now (%s).~n~Re-ups and drop-offs happen here, off the street.", name), 5000);
    Changed();
    SaveNow();
}

// Your block respects you: around a property you own, every group living there (gangs, locals, tweakers,
// not the cops) is set to respect you and your crew, both ways. Without it the local set shoots at the new
// owner of the trap. Relationship 1 = respect (GTA V's scale: 0 companion .. 5 hate; same native in VI).
std::vector<unsigned> g_respected;
void StepBlockRespect() {
    if (!Valid(g_me) || !Has("SET_RELATIONSHIP_BETWEEN_GROUPS")) return;
    bool home = false;
    for (int i = 0; i < corner::kPropertyCount; ++i)
        if (g_set.props[i].owned && PropertyDist(i) <= 150.0f) home = true;
    if (!home) return;
    const unsigned mine = A::GET_PED_RELATIONSHIP_GROUP_HASH(g_me);
    static unsigned lastMine = 0;
    static int nextReset = 0;
    if (mine != lastMine || g_now >= nextReset) {  // scripts can undo it: set it all again now and then
        g_respected.clear();
        lastMine = mine;
        nextReset = g_now + 10000;
    }
    static std::vector<Ref> all(512);
    const int n = shvi::world_get_all(SHVI_ENTITY_PED, all.data(), static_cast<int>(all.size()));
    for (int i = 0; i < n && i < static_cast<int>(all.size()); ++i) {
        const Ref r = all[i];
        if (!Valid(r) || Same(r, g_me) || !A::IS_PED_HUMAN(r)) continue;
        if (Dist(A::GET_ENTITY_COORDS(r, false), g_pos) > 120.0f) continue;
        const unsigned rel = A::GET_PED_RELATIONSHIP_GROUP_HASH(r);
        if (!rel || rel == mine || rel == 0xA49E591Cu || rel == Joaat("cop")) continue;  // cops stay cops
        bool done = false;
        for (unsigned x : g_respected) done = done || x == (rel ^ mine);
        if (done) continue;
        A::SET_RELATIONSHIP_BETWEEN_GROUPS(1, rel, mine);
        A::SET_RELATIONSHIP_BETWEEN_GROUPS(1, mine, rel);
        static std::vector<unsigned> logged;  // log each pair once, not every re-apply
        const bool first = std::find(logged.begin(), logged.end(), rel ^ mine) == logged.end();
        if (first) logged.push_back(rel ^ mine);
        g_respected.push_back(rel ^ mine);
        if (first) Log(Fmt("corner: block respect: %s (%08X) <-> you (%08X)", SetName(rel).c_str(), rel, mine).c_str());
    }
}

#include "corner_life.inc"

// The menu wears your gang's color: the set you're down with, else your own gang's colors, else black.
// Panels stay dark and only tinted, so white text keeps reading; the highlight bar is the color itself.
ui::Color GangColor(const std::string& name) {
    struct G { const char* key; ui::Color c; };
    static const G kG[] = {{"San4San", {124, 58, 237, 255}}, {"Cash City", {202, 138, 4, 255}}, {"FAP", {220, 38, 38, 255}},
                           {"Guardia", {37, 99, 235, 255}},  {"Kingfishers", {8, 145, 178, 255}}, {"M7 Mara", {30, 64, 175, 255}},
                           {"Polilla", {120, 113, 108, 255}}, {"PTT", {234, 88, 12, 255}},        {"Chop Shop", {101, 163, 13, 255}},
                           {"Billy", {146, 64, 14, 255}}};
    for (const G& g2 : kG)
        if (name.find(g2.key) != std::string::npos) return g2.c;
    return {82, 82, 91, 255};  // no colors: black menu, grey bar
}
std::string MenuGang() {
    if (g_set.joinedRel && !g_set.joinedName.empty()) return g_set.joinedName;
    if (g_set.gang && LookPicked()) return kLooks[g_set.crewLook].name;
    return std::string();
}
ui::Color Mix(ui::Color c, int pct, unsigned char alpha) {  // pct of the color over black
    return {static_cast<unsigned char>(c.r * pct / 100), static_cast<unsigned char>(c.g * pct / 100),
            static_cast<unsigned char>(c.b * pct / 100), alpha};
}
ui::Color Light(ui::Color c) {  // the color lifted toward white for text
    return {static_cast<unsigned char>(c.r + (255 - c.r) * 45 / 100), static_cast<unsigned char>(c.g + (255 - c.g) * 45 / 100),
            static_cast<unsigned char>(c.b + (255 - c.b) * 45 / 100), 255};
}
void StyleMenu() {
    const ui::Color c = GangColor(MenuGang());
    g_style.accent = Light(c);
    g_style.sectionText = Light(c);
    g_style.header = Mix(c, 30, 240);
    g_style.sub = Mix(c, 18, 235);
    g_style.background = Mix(c, 6, 225);
    g_style.section = Mix(c, 14, 230);
    g_style.footer = Mix(c, 10, 235);
    g_style.highlight = Mix(c, 80, 235);
    g_style.scrollTrack = {255, 255, 255, 40};
    // Bigger rows and tags so the amounts read clearly.
    // Settings > Text Size scales all of it.
    const float k = TS();
    g_style.itemHeight = 0.040f * k; g_style.itemScale = 0.34f * k; g_style.tagScale = 0.32f * k; g_style.hintScale = 0.27f * k;
    g_style.titleScale = 0.62f * std::min(k, 1.25f); g_style.subScale = 0.25f * k;
    g_style.width = std::min(0.29f * k, 0.46f); g_style.x = 0.985f - g_style.width;
    g_style.rootCaption = MenuGang().empty() ? "ZOELIFE" : MenuGang();
    g_style.maxVisible = std::max(8, static_cast<int>(13.0f / k + 0.5f));
}

#include "corner_blips.inc"
#include "corner_inventory.inc"
#include "corner_meet.inc"

// ---- HUD: toasts and the GPS readout, bottom right ------------------------------------------------------
// Game text codes: ~n~ is a new line; ~r~ ~g~ ~y~ ~b~ set the stripe color; any other ~x~ is dropped.
std::vector<std::string> ToastLines(const std::string& raw, float maxW, float scale, ui::Color* tint) {
    std::string flat;
    bool tinted = false;
    for (std::size_t i = 0; i < raw.size(); ++i) {
        if (raw[i] == '~') {
            const std::size_t e = raw.find('~', i + 1);
            if (e != std::string::npos && e - i <= 4) {
                const std::string code = raw.substr(i + 1, e - i - 1);
                if (code == "n") flat += '\n';
                else if (!tinted && (code == "r" || code == "g" || code == "y" || code == "b")) {
                    tinted = true;
                    *tint = code == "r" ? kRed : code == "g" ? kGreen : code == "y" ? kGold : ui::Color{37, 99, 235, 255};
                }
                i = e;
                continue;
            }
        }
        flat += raw[i];
    }
    std::vector<std::string> out;
    std::size_t start = 0;
    while (start <= flat.size()) {
        const std::size_t nl = flat.find('\n', start);
        const std::string para = flat.substr(start, nl == std::string::npos ? std::string::npos : nl - start);
        std::string line, word;
        auto flush = [&] {
            if (word.empty()) return;
            const std::string next = line.empty() ? word : line + " " + word;
            if (!line.empty() && ui::TextWidth(next, scale, ui::font::Regular, g_style) > maxW) { out.push_back(line); line = word; }
            else line = next;
            word.clear();
        };
        for (char ch : para) { if (ch == ' ') flush(); else word += ch; }
        flush();
        out.push_back(line);
        if (nl == std::string::npos) break;
        start = nl + 1;
    }
    return out;
}

#include "corner_phone.inc"
#include "corner_progress.inc"
#include "corner_extras.inc"
#include "corner_iphone.inc"
#include "corner_start.inc"

void DrawHud(ui::Backend& b, bool menuOpen) {
    const float k = TS();
    const float w = std::min(0.235f * k, 0.40f), pad = 0.008f * k, scale = 0.27f * k, lineH = 0.021f * k;
    const float right = menuOpen ? g_style.x - 0.01f : 0.985f;  // step left of the menu when it's open
    float bottom = 0.955f;
    static ULONGLONG hudLast = GetTickCount64();
    const ULONGLONG hudNow = GetTickCount64();
    const float dtHud = static_cast<float>(std::min<ULONGLONG>(hudNow - hudLast, 100)) / 1000.0f;
    hudLast = hudNow;
    static float rightCur = right;  // glide sideways when the menu opens or closes
    rightCur += (right - rightCur) * std::min(1.0f, dtHud * 12.0f);
    if (ip::g.p > 0.0f || ip::g.open) {  // the trap phone is out: it takes the corner, toasts float above it
        IPhoneDraw(b, rightCur);
        bottom = std::min(bottom, 0.975f - ip::Height() * ip::Ease(ip::g.p) - 0.01f);
    } else DrawPhone(b, rightCur, &bottom);  // texts: the phone sits lowest, everything else floats above it
    // A rounded card with a colored pill on the left. tst: a toast, which glides to its spot and slides in.
    auto box = [&](const std::vector<std::string>& lines, ui::Color stripe, int alpha, bool boldFirst, Toast* tst = nullptr) {
        const float h = static_cast<float>(lines.size()) * lineH + 2 * pad;
        float bot = bottom, slide = 0.0f;
        if (tst) {
            if (tst->y < 0) tst->y = bot;
            else tst->y += (bot - tst->y) * std::min(1.0f, dtHud * 12.0f);
            bot = tst->y;
            const float age = static_cast<float>(hudNow - tst->start);
            slide = (1.0f - EaseOut(age / 280.0f)) * 0.06f;
        }
        const float x = rightCur - w + slide, y = bot - h;
        RRect(b, x, y, w, h, 0.012f, {14, 14, 18, static_cast<std::uint8_t>(alpha * 228 / 255)});
        RRect(b, x + 0.0035f, y + 0.007f, 0.0026f, h - 0.014f, 0.003f, {stripe.r, stripe.g, stripe.b, static_cast<std::uint8_t>(alpha)});
        for (std::size_t i = 0; i < lines.size(); ++i) {
            ui::DrawCmd t;
            t.kind = ui::DrawCmd::Text; t.x = x + pad + 0.005f; t.y = y + pad + static_cast<float>(i) * lineH;
            t.text = lines[i]; t.scale = scale; t.font = boldFirst && i == 0 ? ui::font::Bold : ui::font::Regular;
            t.color = {255, 255, 255, static_cast<std::uint8_t>(alpha)};
            b.Draw(t);
        }
        bottom = bottom - h - 0.007f;  // lay out by where things are going, not where they are mid-glide
    };
    // Heat, lowest card, while you're working or hot.
    if (g.open || g_life.heat >= 25.0f) {
        const float ht = g_life.heat;
        const int bars = static_cast<int>(ht / 10.0f + 0.5f);
        box({Fmt("HEAT %.0f%%  %s%s", ht, std::string(static_cast<std::size_t>(bars), '|').c_str(),
                 ht >= 70 ? "  undercovers out" : ht >= 50 ? "  cops notice" : "")},
            ht >= 70 ? ui::Color{239, 68, 68, 255} : ht >= 50 ? ui::Color{251, 146, 60, 255} : ui::Color{34, 197, 94, 255}, 255, true);
    }
    // GPS first, at the very bottom, while it's set.
    if (g_lr.track >= 0) {
        const float d = Dist(V(g_pos.x, g_pos.y, 0), V(g_lr.trackAt.x, g_lr.trackAt.y, 0));
        box({ui::FitText("GPS: " + g_lr.trackName, w - 2 * pad, scale, ui::font::Bold, g_style),
             Fmt("%.0f m %s  -  %s", d, Compass(g_lr.trackAt), TurnTo(g_lr.trackAt)),
             "Pin's on your map. F9 > Map & GPS to change."},
            kGold, 255, true);
    }
    // LT target menu: beside the crosshair, like qb-target. Up/Down picks, D-pad Right / G does it.
    if (g_pitchUp && !menuOpen && !g_tgtLabels.empty()) {
        const float px = 0.535f, py = 0.43f, pw = 0.17f * k, rowH = 0.026f * k;
        const int n = static_cast<int>(g_tgtLabels.size());
        ui::DrawCmd r;
        r.kind = ui::DrawCmd::Rect; r.x = px; r.y = py; r.w = pw; r.h = rowH; r.color = {10, 10, 14, 235};
        b.Draw(r);
        ui::DrawCmd t;
        t.kind = ui::DrawCmd::Text; t.x = px + 0.008f; t.y = py + 0.004f * k; t.scale = 0.27f * k; t.font = ui::font::Bold;
        t.text = ui::FitText(g_tgtTitle, pw - 0.016f, 0.27f * k, ui::font::Bold, g_style); t.color = g_style.accent;
        b.Draw(t);
        for (int i = 0; i < n; ++i) {
            const float y = py + rowH * (i + 1);
            r.y = y; r.x = px; r.w = pw; r.color = i == g_tgtSel ? g_style.highlight : ui::Color{18, 18, 22, 215};
            b.Draw(r);
            r.w = 0.0035f; r.color = g_tgtOk[i] ? kGreen : kRed;
            b.Draw(r);
            r.w = pw;
            t.x = px + 0.011f; t.y = y + 0.004f * k; t.font = i == g_tgtSel ? ui::font::Bold : ui::font::Regular;
            t.text = ui::FitText(g_tgtLabels[i], pw - 0.02f, 0.27f * k, t.font, g_style);
            t.color = g_tgtOk[i] ? ui::Color{255, 255, 255, 255} : ui::Color{170, 170, 178, 255};
            b.Draw(t);
        }
        t.x = px; t.y = py + rowH * (n + 1) + 0.003f; t.scale = 0.22f * k * HS(); t.font = ui::font::Bold; t.color = {245, 245, 250, 255};
        t.text = Caps("D-pad Up/Down pick   Right do it   (keys: arrows, G)");
        b.Draw(t);
    }
    const ULONGLONG now = GetTickCount64();
    g_toasts.erase(std::remove_if(g_toasts.begin(), g_toasts.end(), [now](const Toast& t) { return now - t.start > static_cast<ULONGLONG>(t.ms); }),
                   g_toasts.end());
    for (auto it = g_toasts.rbegin(); it != g_toasts.rend(); ++it) {  // newest lowest
        ui::Color tint = g_style.accent;
        const auto lines = ToastLines(it->text, w - 2 * pad - 0.004f, scale, &tint);
        const ULONGLONG left = static_cast<ULONGLONG>(it->ms) - (now - it->start);
        const int alpha = left < 400 ? static_cast<int>(left * 255 / 400) : 255;
        box(lines, tint, alpha, false, &*it);
    }
}

void BuildMenu() {
    StyleMenu();
    const bool wasOpen = g_menu && g_menu->IsOpen();
    const std::vector<int> path = g_menu ? g_menu->Path() : std::vector<int>{};
    const std::vector<std::string> pathLabels = g_menu ? g_menu->PathLabels() : std::vector<std::string>{};  // entries come and go (Getting Started)
    auto m = std::make_unique<ui::Menu>("ZOELIFE");
    ui::Page& stash = m->AddPage("STASH");
    ui::Page& plug = m->AddPage("BOOBIE");
    ui::Page& territory = m->AddPage("TERRITORY");
    ui::Page& estate = m->AddPage("REAL ESTATE");
    ui::Page& gang = m->AddPage("GANG & CREW");
    ui::Page& settings = m->AddPage("SETTINGS");
    // Category pages: the main page is the status lines plus one entry per category.
    ui::Page& street = m->AddPage("STREET");
    ui::Page& plugs = m->AddPage("PLUGS & SUPPLY");
    ui::Page& money = m->AddPage("MONEY");
    ui::Page& hustle = m->AddPage("FLIPS & SIDE HUSTLES");
    ui::Page& map = m->AddPage("MAP & GPS");
    ui::Page& player = m->AddPage("PLAYER");
    ui::Page* propPages[corner::kPropertyCount];
    for (int i = 0; i < corner::kPropertyCount; ++i) propPages[i] = &m->AddPage(corner::kProperties[i].name);
    const int here = TurfHere();

    // Root.
    ui::Page& root = m->Root();
    BuildGuideMenu(*m, root, street, settings);  // Getting Started: on top while it runs (and in Street); its toggle heads Settings
    root.Section("YOU")
        .Button(WashOn() ? "Dirty Cash" : "Drug Money", [] {}).Tag(Money(g_set.earnings), WashOn() ? kGold : kGreen)
        .Hint(WashOn() ? "On you. A bust takes half. Take it to Yaz to wash it." : "Spend it on re-ups, houses and your gang.");
    if (WashOn())
        root.Button("Clean Money", [] {}).Tag(Money(CleanMoney()), kGreen)
            .Hint(g_set.realMoney ? "Goes into your real wallet." : "Safe from busts. Spent after your dirty cash runs out.");
    for (int p = 0; p < corner::ProductCount; ++p)  // tester: product you're holding wasn't shown anywhere
        if (g_set.stash[p] > 0) root.Button(Fmt("On you: %s", g_set.rules[p].name), [] {}).Tag(Fmt("%d", g_set.stash[p]), kGreen)
            .Hint("What you're carrying. Press I for the full inventory.");
    root
        .Button("Owe Boobie", [] {})
        .Tag(g_set.debt > 0 ? Money(g_set.debt) : "SQUARE", g_set.debt > 0 ? (corner::Late(g_set) ? kRed : kGold) : kGreen)
        .Button("Level", [] {}).Tag(Fmt("%d", corner::Level(g_set)), kGold)
        .Hint(Fmt("%d units sold. Next level at %d. Lean at 10, meth at 20, coke at 30.", g_set.rep, corner::RepForLevel(corner::Level(g_set) + 1)))
        .Button("You're in", [] {})
        .Tag(TurfLabel(here), here < 0 ? kGrey : g_set.turf[here].kind == corner::TurfKind::Hot ? kRed : kGreen);
    int held = 0;
    for (const corner::Turf& t : g_set.turf) held += corner::TurfHeld(t) ? 1 : 0;
    root.Section("MENU")
        .Submenu("Street", street)
        .Tag(g.open ? "CORNER OPEN" : Fmt("HEAT %.0f%%", g_life.heat), g.open ? kGreen : g_life.heat > 50 ? kRed : kGrey)
        .Hint("Your corner, what you're selling, heat, turf and the Getting Started guide.")
        .Submenu("Plugs & Supply", plugs)
        .Tag(WithPlug() ? "BOOBIE HERE" : g_set.debt > 0 ? Fmt("OWE %s", Money(g_set.debt).c_str()) : "",
             WithPlug() ? kGreen : corner::Late(g_set) ? kRed : kGold)
        .Hint("Boobie, Big Loc, and crafting: what you need to cook.")
        .Submenu("Money", money)
        .Tag(Fmt("%d IN STASH", g_set.stash[0] + g_set.stash[1] + g_set.stash[2] + g_set.stash[3]), kGrey)
        .Hint("Your stash, Yaz to wash money, and real money.")
        .Submenu("Gang & Crew", gang)
        .Tag(g_set.gang ? "ACTIVE" : g_set.joinedRel ? "IN A SET" : "NONE", g_set.gang || g_set.joinedRel ? kGreen : kGrey)
        .Hint("Street sets, backup, your gang, crew, workers, colors and ranks.")
        .Submenu("Real Estate", estate)
        .Tag(Fmt("%d owned", corner::OwnedCount(g_set)), kGrey)
        .Hint("Buy properties, collect, upgrades, the kitchen and the stash inside.")
        .Submenu("Flips & Side Hustles", hustle)
        .Hint("Sneakers, merch and the car meet.")
        .Submenu("Map & GPS", map)
        .Tag(g_lr.track >= 0 ? Fmt("GPS %s", Where(g_lr.trackAt).c_str()) : "", kGold)
        .Hint("Every place on the map. Pick one to set GPS, or clear it.")
        .Submenu("Player", player)
        .Hint("Skill tree, phone messages, Tal KB and your home.")
        .Submenu("Settings", settings);

    street.Section("CORNER")
        .Button(g.open ? "Close corner" : "Open corner here", [] { g_keyToggle = true; })
        .Tag(g.open ? "OPEN" : "CLOSED", g.open ? kGreen : kGrey).Hint("End does the same.");
    std::vector<std::string> names;
    for (int p = 0; p < corner::ProductCount; ++p)
        names.push_back(corner::Unlocked(g_set, static_cast<corner::Product>(p)) ? g_set.rules[p].name
                                                                                 : std::string(g_set.rules[p].name) + " (locked)");
    g_menuProduct = g.product;
    street.Choice("Selling", &g_menuProduct, names, [] {
            const auto p = static_cast<corner::Product>(g_menuProduct);
            g_dirty = true;  // the rebuild puts a locked choice back
            if (!corner::Unlocked(g_set, p)) {
                Help(Fmt("%s unlocks at level %d.", g_set.rules[p].name, g_set.rules[p].unlockLevel), 2500);
                return;
            }
            ReleaseBuyer();
            g.product = p;
        })
        .Hint("Page Up cycles products.");
    street.Section("STREET");
    plugs.Submenu("Boobie (the plug)", plug)
        .Tag(WithPlug() ? "HERE" : Fmt("%.0fm", PlugDist()), WithPlug() ? kGreen : kGrey);
    money.Section("MONEY");
    money.Button(WashOn() ? "Dirty Cash" : "Drug Money", [] {}).Tag(Money(g_set.earnings), WashOn() ? kGold : kGreen);
    if (WashOn()) money.Button("Clean Money", [] {}).Tag(Money(CleanMoney()), kGreen);
    money.Submenu("Stash", stash)
        .Tag(Fmt("%d", g_set.stash[0] + g_set.stash[1] + g_set.stash[2] + g_set.stash[3]), kGrey)
        .Hint("What you hold, carry load, dirty money and bust settings.");

    // Stash.
    for (int p = 0; p < corner::ProductCount; ++p) {
        const corner::ProductRules& r = g_set.rules[p];
        stash.Button(r.name, [] {})
            .Tag(Fmt("%d", g_set.stash[p]), g_set.stash[p] > 0 ? kGreen : kGrey)
            .Hint(Fmt("Street %s-%s. Boobie %s each.", Money(r.priceMin).c_str(), Money(r.priceMax).c_str(),
                      Money(r.resupplyCost).c_str()));
    }

    // Boobie.
    const bool with = WithPlug();
    plug.Section(with ? "Boobie's Here" : "Boobie")
        .Button(g_set.plugSpot, [] {})
        .Tag(with ? "HERE" : Fmt("%.0f m", PlugDist()), with ? kGreen : kGrey)
        .Hint(Fmt("Where Boobie meets you. Pull up to re-up or drop off."));
    {
        int at = -1;
        for (int i = 0; i < corner::kPropertyCount; ++i)
            if (g_set.props[i].owned && PropertyDist(i) <= g_set.propertyRadius) at = i;
        plug.Button("Meet Boobie Here (Back Room)", [at] {
                SetMeetSpot(at >= 0 ? Fmt("%s back room", corner::kProperties[at].name).c_str() : "the spot you picked");
            })
            .Hint(at >= 0 ? "Stand in the back room of your spot. Boobie moves the meet here, off the street."
                          : "Stand where Boobie should wait for you. Best inside one of your properties.");
        if (g_set.plugSpot != "Jack of Hearts")
            plug.Button("Move the Meet Back to Jack of Hearts", [] {
                    g_set.plugX = -676.6f; g_set.plugY = 1231.9f; g_set.plugZ = 2.8f; g_set.plugHeading = 0.0f;
                    g_set.plugSpot = "Jack of Hearts";
                    g_plug.ped = Ref{}; g_plug.ours = false; g_plug.nextTryMs = g_now; MovePlugBlip();
                    Changed(); SaveNow();
                    Help("Boobie's back at Jack of Hearts.", 3000);
                });
    }
    if (g_set.introStage == 1)
        plug.Button("Take The Front", [] { TakeFrontNow(); }).Tag(Fmt("OWE %s", Money(g_set.frontPrice + 50).c_str()), kGold).Dim(!with)
            .Hint(Fmt("A pound on credit plus $50 for baggies. Due in %s (game time).", DueText(g_set.frontDueMinutes).c_str()));
    plug.Button("Set GPS to Boobie", [] { SetGps("Boobie", PlugPos()); }).Hint("Drop a pin and follow the readout. You drive there.");
    if (g_set.debt > 0)
        plug.Button("Pay What You Owe", [] { PayBoobie(); })
            .Tag(Money(g_set.debt), corner::Late(g_set) ? kRed : kGold)
            .Dim(!with || g_set.earnings <= 0)
            .Hint(corner::Late(g_set) ? "You're late: no re-ups, and 5% of the front is added each game day (up to 10 times)."
                                      : Fmt("Due in %s (game time).", DueText(g_set.frontDueMinutes - g_set.debtMinutes).c_str()));
    plug.Int("Amount", &g_plugQty, 5, 200, 5, [] { g_dirty = true; }).Hint("25+ is 5% off, 50+ 10% off, 100+ 15% off.");
    plug.Section("RE-UP");
    for (int p = 0; p < corner::ProductCount; ++p) {
        const auto prod = static_cast<corner::Product>(p);
        const bool unlocked = corner::Unlocked(g_set, prod);
        plug.Button(Fmt("Buy %d %s", g_plugQty, g_set.rules[p].name), [prod] { BuyProduct(prod, g_plugQty); })
            .Tag(unlocked ? Money(corner::PlugCost(g_set, prod, g_plugQty)) : Fmt("LV %d", g_set.rules[p].unlockLevel),
                 unlocked ? kGold : kRed)
            .Dim(!with || !unlocked);
    }
    plug.Section("DROP OFF");
    for (int p = 0; p < corner::ProductCount; ++p) {
        const auto prod = static_cast<corner::Product>(p);
        const int units = g_plugQty < g_set.stash[p] ? g_plugQty : g_set.stash[p];
        plug.Button(Fmt("Drop off %d %s", units, g_set.rules[p].name), [prod] { DropOffProduct(prod, g_plugQty); })
            .Tag(Money(corner::DropOffValue(g_set, prod, units)), kGreen)
            .Dim(!with || units == 0)
            .Hint(Fmt("Boobie pays %d%% of street. No buyers, no snitches.", g_set.dropOffPct));
    }

    // Territory.
    territory.Section("WHERE YOU ARE")
        .Button(TurfLabel(here), [] {})
        .Tag(here < 0 ? "NO SALES" : g_set.turf[here].kind == corner::TurfKind::Hot ? "HOT" : Fmt("%d%%", g_set.turf[here].control),
             here < 0 ? kGrey : g_set.turf[here].kind == corner::TurfKind::Hot ? kRed : kGreen)
        .Hint("Sell on hood turf to take it over. 50% makes it your block: +10% prices, half the snitches.");
    territory.Section("TURF");
    for (int i = 0; i < static_cast<int>(g_set.turf.size()); ++i) {
        const corner::Turf& t = g_set.turf[i];
        const bool hot = t.kind == corner::TurfKind::Hot;
        territory.Button(t.name, [] {})
            .Tag(hot ? "HOT" : corner::TurfHeld(t) ? Fmt("YOURS %d%%", t.control) : Fmt("%d%%", t.control),
                 hot ? kRed : corner::TurfHeld(t) ? kGreen : kGold)
            .Hint(Fmt("%.0fm away.", Dist(g_pos, V(t.x, t.y, g_pos.z))));
        {
            const float x = t.x, y = t.y;
            const std::string nm = t.name;
            territory.Button(Fmt("  Set GPS: %s", t.name.c_str()), [x, y, nm] { SetGps(nm, V(x, y, 0.0f)); })
                .Hint("Drop a pin and follow the readout. You drive there.");
        }
    }
    territory.Section("MAP IT")
        .Button("Mark This Spot As Hood Turf", [] { MarkTurf(corner::TurfKind::Hood); })
        .Hint("Adds a 150m hood circle here to zoelife_turf.ini.")
        .Button("Mark This Spot As a Hot Spot", [] { MarkTurf(corner::TurfKind::Hot); })
        .Hint("Malls, the beach, nice areas: sells, but brings heat.");

    // Real estate.
    estate.Section("PROPERTIES");
    for (int i = 0; i < corner::kPropertyCount; ++i) {
        const corner::PropertyDef& def = corner::kProperties[i];
        const corner::PropertyState& st = g_set.props[i];
        estate.Submenu(def.name, *propPages[i])
            .Tag(st.owned ? (def.mansion ? "OWNED" : Money(st.bank)) : Money(def.price), st.owned ? kGreen : kGold)
            .Hint(def.mansion ? "The house. +15% street prices, +25% income everywhere."
                              : Fmt("%s a minute at level 0.", Money(def.incomePerMin).c_str()));

        ui::Page& pp = *propPages[i];
        const bool at = AtProperty(i);
        pp.Button("Distance", [] {}).Tag(at ? "HERE" : Fmt("%.0fm", PropertyDist(i)), at ? kGreen : kGrey);
        pp.Button("Set GPS Here", [i] { SetGps(corner::kProperties[i].name, PropPos(i)); });
        pp.Button("Move Property Here", [i] {
            g_propMove[i][0] = g_pos.x; g_propMove[i][1] = g_pos.y; g_propMove[i][2] = g_pos.z;
            LifeSave();
            Help(Fmt("%s now sits right here. The map marker moves after you reload the mod or the game.", corner::kProperties[i].name), 5000);
        }).Hint("Door blocked or gated? Stand at a better door (a real safehouse has the closet, fridge and TV) and move it here. Stash and upgrades stay.");
        if (!st.owned) {
            pp.Button("Buy", [i] { BuyEstate(i); }).Tag(Money(def.price), kGold).Dim(!at || g_set.earnings + (WashOn() ? CleanMoney() : 0) < def.price);
            continue;
        }
        if (def.mansion) {
            pp.Button("Status", [] {}).Tag("YOUR HOUSE", kGreen).Hint("Boosts street prices and every property's income.");
            continue;
        }
        pp.Button("Collect", [i] { CollectEstate(i); })
            .Tag(Fmt("%s / %s", Money(st.bank).c_str(), Money(corner::StorageCap(st)).c_str()), kGreen)
            .Dim(!at || st.bank == 0);
        pp.Button("Income", [] {}).Tag(Fmt("%s/min", Money(corner::IncomePerMin(g_set, i)).c_str()), kGrey);
        pp.Button("Raid Risk", [] {})
            .Tag(Fmt("%d%%/hr", corner::RaidPctPerHour(g_set, i)), kRed)
            .Hint("A raid takes half of what's waiting to be collected. Security lowers it.");
        pp.Section("UPGRADES");
        for (int u = 0; u < corner::UpgradeCount; ++u) {
            const int lv = st.level[u];
            const auto up = static_cast<corner::Upgrade>(u);
            pp.Button(Fmt("%s  %d/%d", corner::kUpgradeNames[u], lv, corner::kMaxUpgrade), [i, up] { UpgradeEstate(i, up); })
                .Tag(lv >= corner::kMaxUpgrade ? "MAX" : Money(corner::UpgradeCost(i, lv)), lv >= corner::kMaxUpgrade ? kGreen : kGold)
                .Dim(!at || lv >= corner::kMaxUpgrade || (u == corner::Crew && !g_set.gang))
                .Hint(u == corner::Security ? "Lowers raid risk."
                      : u == corner::Storage ? "Holds $5,000 more before it's full."
                      : u == corner::Lab     ? "Kitchen: needed to cut coke and cook meth. Faster batches, fewer blow-ups."
                                             : "+50% income a level. Needs a gang.");
        }
    }

    // Street sets: the game's own gangs.
    gang.Section("Street Sets");
    if (g_set.joinedRel)
        gang.Button(Fmt("Leave %s", g_set.joinedName.c_str()), [] { LeaveSet(); }).Tag("DOWN WITH", kGreen)
            .Hint("Go back to your own group.");
    gang.Button("Scan the Block for Sets", [] { ScanSets(); })
        .Tag(g_setsScannedMs < 0 ? "" : Fmt("%d found", static_cast<int>(g_sets.size())), kGrey)
        .Hint("Reads which group the people within 100 m belong to. Stand near the set you want.");
    for (const SetSeen& st : g_sets) {
        const unsigned rel = st.rel;
        gang.Button(Fmt("Join %s", SetName(rel).c_str()), [rel] { JoinSet(rel); })
            .Tag(rel == g_set.joinedRel ? "JOINED" : Fmt("%d here", st.count), rel == g_set.joinedRel ? kGreen : kGrey)
            .Hint(Fmt("Nearest %.0f m. Group %08X.", st.nearest, rel));
    }
    if (g_set.joinedRel || g_set.gang) {
        int backup = 0;
        for (const Ref& r : g_backup) backup += Valid(r);
        gang.Button("Call Backup (3)", [] { CallBackup(); })
            .Tag(Fmt("%d / 3 WITH YOU", std::min(3, Following())), Following() ? kGreen : kGrey)
            .Dim(!BackupModel())
            .Hint("Spawns people from your gang right behind you, up to 3 with you in all, so everyone fits in a four-door. Free; they leave when you send them home.");
        gang.Button("Send Backup Home", [] { SendBackupHome(); Help("Backup went home.", 2000); }).Dim(backup == 0);
    }

    // Gang.
    if (!g_set.gang) {
        gang.Button("Start a Gang", [] {
                PullWallet();
                switch (corner::StartGang(g_set)) {
                    case corner::GangResult::Ok:
                        Help(Fmt("%s is official.~n~Street prices +10%%, property income +25%%, crews unlocked.", g_set.gangName.c_str()));
                        Changed();
                        SaveNow();
                        break;
                    case corner::GangResult::NeedProperty:
                        Help("You need a base first. Buy a trap house.", 3000);
                        break;
                    case corner::GangResult::Broke:
                        Help(Fmt("Starting a gang costs %s.", Money(g_set.gangCost).c_str()), 3000);
                        break;
                    default:
                        break;
                }
            })
            .Tag(Money(g_set.gangCost), kGold)
            .Dim(corner::OwnedCount(g_set) == 0)
            .Hint("Needs a property. +10% street prices, +25% property income, unlocks Crew upgrades.");
    } else {
        int crew = 0;
        for (const corner::PropertyState& st : g_set.props) crew += st.owned ? st.level[corner::Crew] : 0;
        gang.Button(g_set.gangName, [] {}).Tag("ACTIVE", kGreen).Hint("Rename it in zoelife_save.ini (gang_name).");
        gang.Button("Crews", [] {}).Tag(Fmt("%d", crew), kGrey).Hint("Crew upgrades across your properties.");
        gang.Button("Blocks Held", [] {}).Tag(Fmt("%d", held), held ? kGreen : kGrey);
        gang.Section("Crew");
        ui::Page& colors = m->AddPage("COLORS");
        for (int k = 0; k < kLookCount; ++k)
            colors.Button(kLooks[k].name, [k] {
                    g_set.crewLook = k;
                    Help(Fmt("%s rep %s colors now. New recruits pull up dressed in them.", g_set.gangName.c_str(), kLooks[k].name), 4000);
                    Changed();
                    SaveNow();
                })
                .Tag(k == g_set.crewLook ? "WEARING" : "", kGreen);
        colors.Toggle("Also Recruit Off the Street", &g_set.streetRecruits, [] { Changed(); SaveNow(); })
            .Hint("Only people already wearing your colors. Nobody else gets put on.");
        gang.Submenu("Colors", colors)
            .Tag(LookPicked() ? kLooks[g_set.crewLook].name : "PICK ONE", LookPicked() ? kGreen : kRed)
            .Hint("Your set's look. Recruits show up dressed in it.");
        int out = 0;
        for (int i = 0; i < g_set.crewCount; ++i) out += Valid(g_crew.ped[i]);
        gang.Button("Put Someone on", [] { RecruitNearby(); })
            .Tag(Money(g_set.recruitCost), kGold)
            .Dim(g_set.crewCount >= corner::CrewCap(g_set))
            .Hint(Fmt("Recruits the closest person on the block. Crew %d / %d.", g_set.crewCount, corner::CrewCap(g_set)));
        gang.Button("Call the Crew", [] { CallCrew(); })
            .Tag(Fmt("%d / %d out", out, g_set.crewCount), out ? kGreen : kGrey)
            .Dim(g_set.crewCount == 0)
            .Hint("Fills empty spots with people from around you. They follow, ride with you and fight for you.");
        gang.Button("Send the Crew Home", [] { SendCrewHome(); }).Dim(out == 0);
        gang.Button("Upkeep", [] {}).Tag(Fmt("%s/min", Money(corner::CrewUpkeep(g_set)).c_str()), kGrey)
            .Hint("Paid from drug money every minute. Can't pay, the newest one walks.");
        for (int i = 0; i < g_set.crewCount; ++i) {
            const int r = g_set.crewRank[i];
            ui::Page& who = m->AddPage(corner::CrewName(g_set, i));
            who.Button("Rank", [] {}).Tag(corner::kRankNames[r], r == corner::Lieutenant ? kGold : kGreen);
            who.Button("Status", [] {}).Tag(Valid(g_crew.ped[i]) ? "WITH YOU" : "ON THE BLOCK", Valid(g_crew.ped[i]) ? kGreen : kGrey);
            who.Button("Loyalty", [] {}).Tag(Fmt("%d  %s", g_crewLoyal[i], LoyaltyWord(g_crewLoyal[i])),
                                              g_crewLoyal[i] >= 55 ? kGreen : g_crewLoyal[i] >= 30 ? kGold : kRed)
                .Hint("Grows slowly with time on the team; a promotion adds 20. Posted workers with low loyalty skim, and a snake may talk.");
            if (r < corner::Lieutenant)
                who.Button(Fmt("Promote to %s", corner::kRankNames[r + 1]), [i] { PromoteCrew(i); })
                    .Tag(Money(corner::kPromoteCost[r]), kGold)
                    .Dim(corner::Level(g_set) < corner::kPromoteLevel[r])
                    .Hint(Fmt("Needs level %d. Tougher, better shot.%s", corner::kPromoteLevel[r],
                              r + 1 == corner::Lieutenant ? " Each lieutenant makes room for one more." : ""));
            if (Valid(g_crew.ped[i])) who.Button("Send Home", [i] { SendOneHome(i); }).Hint("They leave now, and come back next time you call the crew.");
            who.Button("Cut Them Loose", [i] { CutCrew(i); }).Tag("", kRed);
            gang.Submenu(corner::CrewName(g_set, i), who).Tag(corner::kRankNames[r], r == corner::Lieutenant ? kGold : kGrey);
        }
    }

    BuildLifeMenu(*m, street, plugs, money, hustle, map, player, plug, territory, gang, stash, propPages);
    street.Submenu("Territory", territory).Tag(Fmt("%d held", held), held ? kGreen : kGrey).Hint("Your turf, who runs each block, and marking new turf.");
    BuildExtrasMenu(*m, settings, player);
    BuildMeetMenu(*m, hustle);

    // Player.
    player.Section("YOU");
    player.Button("Play As Tal KB / Switch Back", [] { g_keyModel = true; }).Hint("F1 does the same.");
    player.Button(g_life.homeSet ? "Move Home Here" : "Set Home Here", [] {
        if (!Valid(g_me)) return;
        g_life.homeSet = true; g_life.homeX = g_pos.x; g_life.homeY = g_pos.y; g_life.homeZ = g_pos.z; g_life.homeH = A::GET_ENTITY_HEADING(g_me);
        LifeSave(); g_dirty = true;
        Log(Fmt("corner: home set at %.2f, %.2f, %.2f heading %.1f", g_pos.x, g_pos.y, g_pos.z, g_life.homeH).c_str());
        Help("~g~Home set.~s~ Your stash house: you spawn here when the game loads.", 4000);
    }).Hint("Stand inside the apartment Boobie gave you and pick this.");
    player.Toggle("Spawn at Home", &g_life.spawnHome, [] { LifeSave(); g_dirty = true; });

    // Money: real money.
    money.Section("REAL MONEY");
    money.Button(g_set.realMoney ? "Real money: ON" : "Real money: OFF", [] { ToggleRealMoney(); })
        .Tag(g_set.realMoney ? "WALLET" : "MOD", g_set.realMoney ? kGreen : kGrey)
        .Hint("ON: drug money goes in your real in-game wallet. Tests $1 first. If the game won't let the mod take cash back out, it runs deposit-only.");
    if (g_set.realMoney)
        money.Int("Keep as Drug Money", &g_keepCash, 0, 50000, 500, [] { LifeSave(); g_dirty = true; })
            .Hint("Deposit-only: this much stays in the mod for re-ups and buys; everything over it goes in your wallet.");

    // Map & GPS: the GPS readout is on the map page (Clear GPS heads it while a pin is set).

    // Settings.

    settings.Toggle("Debug Log", &g_set.debugLog).Hint("Buyer searches and steps go to shvi.log.");
    settings.Int("Hint Text Size (%)", &g_hintSize, 80, 220, 10, [] { LifeSave(); g_dirty = true; })
        .Hint("Size of the key instructions at the bottom of the screen and the phone (hotbar keys, A/B hints).");
    settings.Int("Text Size (%)", &g_textSize, 100, 170, 10, [] { StyleMenu(); LifeSave(); g_dirty = true; })
        .Hint("Makes the menu, help cards and the LT sell menu bigger. 130 is the default.");
    settings.Button("Write Inventory and Position to Log", [] { g_keyDiag = true; });
    if (g_realCash)
        settings.Button("Cash Out $1,000 to Wallet (experimental)", [] { g_cashOut = true; })
            .Tag("EXP", kRed)
            .Hint("Tries to give you the game's cash item. Untested.");
    settings.Button(g_cashWatch ? "Cash Watch: ON" : "Cash Watch: OFF", [] { ToggleCashWatch(); g_dirty = true; })
            .Hint("Logs every way of reading your cash once a second. Turn on, add money with another tool, then send shvi.log.");
        settings.Button("Money Probe (pays up to $800)", [] { MoneyProbe(); })
            .Hint("Pays $100 eight different ways, 3 s apart. Watch your HUD cash and note which step number made it go up.");
        settings.Int("Cash Method", &g_cashMethod, 1, 8, 1, [] { ApplyCashMethod(g_cashMethod); LifeSave(); g_dirty = true; })
            .Hint("Which of the probe's 8 ways pays your wallet.");
        settings.Button(g_blindDeposit ? "Blind Deposit: ON" : "Blind Deposit: OFF", [] {
            g_blindDeposit = !g_blindDeposit;
            if (g_blindDeposit && Valid(g_me)) {
                GiveRealCash(g_me, 100);
                Help(Fmt("~y~Blind Deposit test: $100 paid with Cash Method %d.~s~~n~Your HUD cash must have gone up $100. If it didn't, turn Blind Deposit OFF now or your clean money will vanish.", g_cashMethod), 10000);
            }
            LifeSave();
            g_dirty = true;
        })
            .Hint("Use when the wallet can't be read: clean money is paid in without checking the balance.");
    BuildBlipPage(*m, settings);
    settings.Toggle("Discovery Log", &g_discoverOn, [] { g_dirty = true; }).Hint("Writes new gangs, people, cars and guns to corner_discover.log.");
    settings.Toggle("Place Name Tags", &g_placeTags, [] { g_dirty = true; }).Hint("Floating names over Boobie, Yaz, your houses and turf.");
    settings.Toggle("R3 Blocks Look-Behind", &g_life.r3BlockLook, [] { LifeSave(); g_dirty = true; })
        .Hint("On foot, holding R3 for a combo won't turn the camera. Turn off to keep the game's look-behind on foot.");
    settings.Toggle("Show Hotbar", &g_life.hotbarOn, [] { LifeSave(); g_dirty = true; })
        .Hint("Off: D-pad Up gun, Right next product, Down eat, Left phone. On: the old 5-slot bar.");
    settings.Toggle("Hot Tips", &g_life.tipsOn, [] { LifeSave(); g_dirty = true; })
        .Hint("A tip about something you can do, every 10 to 15 minutes.");
    settings.Toggle("Hand-off Skill Check", &g_skillCheckOn, [] { g_dirty = true; })
        .Hint("During a deal, press D-pad Right / G in the green for more money. Off: deals just go through.");
    settings.Toggle("Hand-off Props", &g_handoffProps, [] { g_dirty = true; })
        .Hint("Show the bag and the cash changing hands. Off (default): no floating bag; you still get paid the same.");
    settings.Button("Clean Up Props", [] { g_cleanupProps = true; Help("Removing every prop ZoeLife made.", 2500); })
        .Hint("Stall, hand-off bags and cash: use it if something got stuck in the world.");
    settings.Button("Close Menu", [] { if (g_menu) g_menu->SetOpen(false); });

    m->SetOpen(wasOpen);
    if (!path.empty()) m->RestorePath(path, pathLabels);
    g_menu = std::move(m);
    g_dirty = false;
}

// ---- one step of the corner, every 100 ms --------------------------------------------------------------
// ---- LT pitch ----------------------------------------------------------------------------------------
// Who you're locked on to with LT, read from the game's own targeting (corroborated natives only; the
// game's interaction-prompt natives are still guesswork, so the prompt is drawn by the mod).
Ref g_pitchTarget{};
bool g_pitchLogged[3] = {};
bool IsCrew(const Ref& r);
Ref PitchTarget(const Ref& me) {
    if (!Has("GET_PLAYER_INDEX") || A::IS_PED_IN_ANY_VEHICLE(me, false, false, false)) return Ref{};
    const std::int32_t pl = A::GET_PLAYER_INDEX();
    alignas(16) std::uint64_t out[4] = {};
    const auto addr = reinterpret_cast<std::uint64_t>(&out[0]);
    int via = -1;
    if (Has("GET_PLAYER_TARGET_ENTITY") && A::GET_PLAYER_TARGET_ENTITY(pl, addr) && (out[0] || out[1])) via = 0;
    // The interaction lookup can answer while you just walk past people: only trust it while you're aiming.
    const bool aiming = !Has("IS_PLAYER_FREE_AIMING") || A::IS_PLAYER_FREE_AIMING(pl) ||
                        (Has("IS_PLAYER_TARGETTING_ANYTHING") && A::IS_PLAYER_TARGETTING_ANYTHING(pl));
    if (via < 0 && aiming && Has("GET_PLAYER_INTERACTION_TARGET_ENTITY")) {
        out[0] = out[1] = 0;
        if (A::GET_PLAYER_INTERACTION_TARGET_ENTITY(pl, addr, false, false) && (out[0] || out[1])) via = 1;
    }
    if (via < 0 && Has("GET_ENTITY_PLAYER_IS_FREE_AIMING_AT")) {
        out[0] = out[1] = 0;
        if (A::GET_ENTITY_PLAYER_IS_FREE_AIMING_AT(pl, addr) && (out[0] || out[1])) via = 2;
    }
    if (via < 0) return Ref{};
    Ref r{};
    r.lo = out[0];
    r.hi = out[1];
    if (!g_pitchLogged[via]) {
        g_pitchLogged[via] = true;
        static const char* kVia[] = {"GET_PLAYER_TARGET_ENTITY", "GET_PLAYER_INTERACTION_TARGET_ENTITY", "GET_ENTITY_PLAYER_IS_FREE_AIMING_AT"};
        Log(Fmt("corner: LT target seen through %s (%016llx %016llx)", kVia[via], static_cast<unsigned long long>(r.lo),
                static_cast<unsigned long long>(r.hi)).c_str());
    }
    if (!A::DOES_ENTITY_EXIST(r) || (Has("IS_ENTITY_A_PED") && !A::IS_ENTITY_A_PED(r))) return Ref{};
    if (!A::IS_PED_HUMAN(r) || A::IS_PED_DEAD_OR_DYING(r, true) || A::IS_PED_A_PLAYER(r) || (!IsCrew(r) && !IsClerk(r) && !SafeToTask(r))) return Ref{};
    if (Dist(A::GET_ENTITY_COORDS(r, false), A::GET_ENTITY_COORDS(me, false)) > 12.0f) return Ref{};
    return r;
}

void OpenCorner();
enum TgAct { TgSell, TgRecruit, TgAsk, TgPromote, TgPost, TgCut, TgBuyBags, TgBuyCandy };
std::vector<int> g_tgtActs;
Ref g_tgtLast{};
int g_cutArmMs = -100000;
int CrewIndexOf(const Ref& r) {
    for (int i = 0; i < g_set.crewCount && i < corner::kMaxCrew; ++i)
        if (Valid(g_crew.ped[i]) && Same(g_crew.ped[i], r)) return i;
    return -1;
}
void StepPitch(const Ref& me, int now) {
    const bool busy = g.buyer.state != BuyerState::None || (g_menu && g_menu->IsOpen()) || g_inv.open || A::GET_PLAYER_WANTED_LEVEL(me) > 0;
    g_pitchTarget = busy ? Ref{} : PitchTarget(me);
    g_pitchUp = Valid(g_pitchTarget);
    g_tgtActs.clear(); g_tgtLabels.clear(); g_tgtOk.clear();
    if (!Valid(g_pitchTarget)) { g_keyPitch = false; g_keyTgtUp = false; g_keyTgtDown = false; g_tgtSel = 0; return; }
    const Ref r = g_pitchTarget;
    if (!Same(r, g_tgtLast)) { g_tgtSel = 0; g_cutArmMs = -100000; }
    g_tgtLast = r;
    auto add = [](int act, const std::string& label, bool ok) { g_tgtActs.push_back(act); g_tgtLabels.push_back(label); g_tgtOk.push_back(ok); };
    const int crew = CrewIndexOf(r);
    const int t = TurfHere();
    const char* name = g_set.rules[g.product].name;
    if (crew >= 0) {
        g_tgtTitle = Fmt("%s  -  %s", corner::CrewName(g_set, crew), corner::kRankNames[g_set.crewRank[crew]]);
        add(TgPromote, "Promote", true);
        add(TgPost, Fmt("Post Up Here (%d %s)", std::min(g_plugQty, g_set.stash[g.product]), name),
            t >= 0 && g_set.turf[t].kind == corner::TurfKind::Hood && g_set.stash[g.product] > 0);
        add(TgCut, now - g_cutArmMs < 3000 ? "Cut Loose: press again" : "Cut Loose", true);
    } else if (IsClerk(r)) {  // the gas station clerk: baggies, soda and candy
        g_tgtTitle = "Gas Station Clerk";
        const long long cash = g_set.earnings + (g_set.realMoney ? RealCashBalance(me) : 0) + (WashOn() ? CleanMoney() : 0);
        add(TgBuyBags, Fmt("Buy 100 Baggies  ($%d)  - have %d", kRaw[1].price, g_kit.raw[1]), cash >= kRaw[1].price);
        add(TgBuyCandy, Fmt("Buy Soda and Candy  ($%d)", kRaw[4].price), cash >= kRaw[4].price);
    } else if (IsCrew(r)) {  // backup: yours, but not on the roster. Never re-task them (crashes the game).
        g_tgtTitle = "Your Backup";
        add(TgAsk, "Who Runs This Block?", true);
    } else {
        const bool stock = g_set.stash[g.product] > 0, bag = HaveBag(g.product), served = Served(r);
        g_tgtTitle = "Stranger";
        add(TgSell, served ? std::string("Sell: they already copped") : !stock ? Fmt("Sell: out of %s", name)
                    : !bag ? std::string("Sell: need baggies") : Fmt("Sell %s  (%d on you)", name, g_set.stash[g.product]),
            stock && bag && !served);
        if (g_set.gang && LookPicked() && SameModel(ModelOf(r), kLooks[g_set.crewLook].model))
            add(TgRecruit, Fmt("Put Them On  (%s)", Money(g_set.recruitCost).c_str()), g_set.earnings >= g_set.recruitCost);
        add(TgAsk, "Who Runs This Block?", true);
    }
    const int n = static_cast<int>(g_tgtActs.size());
    if (g_keyTgtUp.exchange(false)) g_tgtSel = (g_tgtSel + n - 1) % n;
    if (g_keyTgtDown.exchange(false)) g_tgtSel = (g_tgtSel + 1) % n;
    if (g_tgtSel >= n) g_tgtSel = 0;
    if (!g_keyPitch.exchange(false)) return;
    switch (g_tgtActs[g_tgtSel]) {
        case TgSell: {
            if (Served(r)) return Help("They already copped from you. Find somebody new.", 2500);
            if (g_set.stash[g.product] <= 0) return Help(Fmt("You're out of %s. Re-up or switch product (hotbar).", name), 3000);
            if (!HaveBag(g.product)) return Help("~r~You need baggies first.~s~~n~Get 100 for $25 at any gas station.", 4000);
            if (!g.open) {
                OpenCorner();  // the pitch opens your corner right here (same checks as End)
                if (!g.open) return;
            }
            CallBuyer(me, r, now);
            g.emptySearches = 0;
            g.nextBuyerMs = now + g_set.rules[g.product].buyerEveryMs;
            Help(Fmt("\"You good? I got %s.\"", name), 2500);
            return;
        }
        case TgRecruit: RecruitNearby(r); return;
        case TgBuyBags: g_lr.atGas = true; BuyRaw(1, 1); return;
        case TgBuyCandy: g_lr.atGas = true; BuyRaw(4, 1); return;
        case TgAsk:
            if (t < 0) Help("\"Ain't nobody's block. Nobody buying out here either.\"", 3500);
            else Help(Fmt("~b~\"This %s. %s runs it.\"~s~", TurfLabel(t).c_str(), Controller(t).c_str()), 4000);
            return;
        case TgPromote: PromoteCrew(crew); return;
        case TgPost: PostCrew(crew); return;
        case TgCut:
            if (now - g_cutArmMs < 3000) { g_cutArmMs = -100000; CutCrew(crew); }
            else g_cutArmMs = now;
            return;
        default: return;
    }
}

void Step() {
    const Ref me = g_me;
    if (!Valid(me)) return;
    const int now = g_now;
    const Vec3 pos = g_pos;
    LifeStep();
    MeetStep();

    if (g_keyWhere.exchange(false)) {
        // F3: write where you stand to zoelife_spots.txt so it can be sent to the dev.
        const float h = A::GET_ENTITY_HEADING(A::PLAYER_PED_ID());
        if (FILE* f = std::fopen((PluginDir() + "zoelife_spots.txt").c_str(), "a")) {
            std::fprintf(f, "%.2f, %.2f, %.2f, heading %.1f\n", pos.x, pos.y, pos.z, h);
            std::fclose(f);
        }
        Log(Fmt("corner: SPOT %.2f, %.2f, %.2f heading %.1f", pos.x, pos.y, pos.z, h).c_str());
        {
            const int t = TurfHere();
            const std::string area = t >= 0 ? g_set.turf[t].name : Where(pos);
            const unsigned inter = Has("GET_INTERIOR_AT_COORDS") ? static_cast<unsigned>(A::GET_INTERIOR_AT_COORDS(pos)) : 0u;
            Log(Fmt("corner: SPOT area=%s interior=%08X", area.c_str(), inter).c_str());
            IPhoneScout(pos, h, area, inter);  // the phone asks what kind of spot it is
        }
    }
    if (g_keyModel.exchange(false)) {
        if (g.open) CloseCorner("Corner closed.");
        ToggleDreQuan();
        return;  // the player ped changed: start fresh next step
    }
    if (g_keyDiag.exchange(false)) {
        LogInventory(me);
        Help("Inventory and position written to shvi.log.", 3000);
    }
    if (g_cashOut.exchange(false)) {
        SettleClean();
        long long& from = WashOn() ? CleanMoney() : g_set.earnings;  // laundering on: only clean money cashes out
        if (from < 1000) {
            Help(WashOn() ? "You need $1,000 in clean money to cash out. Take your dirty cash to Yaz."
                          : "You need $1,000 in drug money to cash out.", 3000);
        } else {
            const int before = RealCashBalance(me);
            const int rc = GiveRealCash(me, 1000);
            const int after = RealCashBalance(me);
            const bool worked = rc == SHVI_OK && (g_blindDeposit || (before >= 0 && after >= before + 1000));
            if (worked) {
                from -= 1000;
                Changed();
            }
            Help(worked ? "Cashed out $1,000 into your wallet." : "The wallet didn't take it (see shvi.log). Nothing was spent.", 4000);
            Log(Fmt("corner: cash out -> rc %d, wallet %d -> %d", rc, before, after).c_str());
        }
    }
    if (g_keyProduct.exchange(false)) NextProduct();
    if (g_keyBackup) { g_keyBackup = false; CallBackup(); }
    if (g_keyClearGps) { g_keyClearGps = false; if (g_lr.track >= 0) { StopGps(); Help("GPS cleared.", 2000); } }
    if (g_keyResupply.exchange(false)) {
        if (WithPlug()) BuyProduct(g.product, g_plugQty);
        else Help(Fmt("Re-ups go through Boobie at Jack of Hearts (%.0fm away).", PlugDist()), 3000);
    }
    StepPitch(me, now);
    if (g_keyToggle.exchange(false)) {
        if (g.open) {
            CloseCorner("Corner closed.");
        } else if (false && g_autoDreQuan) {
            g_autoDreQuan = false;  // only once a session
            ToggleDreQuan();
            return;  // the corner opens on the next End, with the new ped
        } else {
            OpenCorner();
        }
    }
    if (!g.open) return;

    // Reasons the corner closes.
    if (A::IS_PED_DEAD_OR_DYING(me, true)) return CloseCorner("Corner closed.");
    if (A::IS_PED_IN_ANY_VEHICLE(me, false, false, false)) return CloseCorner("You left your corner.");
    if (Dist(pos, g.spot) > g_set.cornerRadius) return CloseCorner("You left your corner.");
    if (A::GET_PLAYER_WANTED_LEVEL(me) > 0) return CloseCorner("Cops! Corner closed. Lose them, then open up again.");

    Buyer& b = g.buyer;
    if (b.state != BuyerState::None) {
        if (!SafeToTask(b.ped)) {
            prompt::Remove(b.promptId);
            if (b.state == BuyerState::Dealing) {
                DropProp(g_dealProps.product, 0);
                DropProp(g_dealProps.cash, 0);
            }
            g_dealProps = DealProps{};
            g.buyer = Buyer{};
            g.dealt = false;
            return;
        }
        const float d = Dist(A::GET_ENTITY_COORDS(b.ped, false), pos);
        if (b.state == BuyerState::Walking) {
            if (d < b.bestDist - 0.5f) {
                b.bestDist = d;
                b.lastProgressMs = now;
            }
            // Not getting closer for 4 s: try the plain go-to-coordinate task once.
            if (!b.fallback && now - b.lastProgressMs > 4000 && d > g_set.dealDistance) {
                b.fallback = true;
                b.lastProgressMs = now;
                A::CLEAR_PED_TASKS(b.ped, true, false);
                A::TASK_GO_TO_COORD_ANY_MEANS(b.ped, pos, 1.0f, Ref{}, false, 0, 0.0f);
                A::SET_PED_KEEP_TASK(b.ped, true);
                Debug(Fmt("corner: buyer stuck at %.1fm, trying go-to-coord", d).c_str());
            }
            // #15: at arm's length, the game's "Sell" prompt on him. Press it to deal; no press in 8 s (or no
            // prompt at all on this build) and the deal goes ahead like before, so selling never stalls.
            if (d <= g_set.dealDistance && g_set.sellPrompt && !b.promptDone) {
                if (!b.promptId && !b.promptAt) {
                    b.promptAt = now;
                    A::TASK_STAND_STILL(b.ped, 9000);
                    const auto& rule = g_set.rules[g.product];
                    b.promptId = prompt::Add(b.ped, Fmt("Sell %s", rule.name).c_str());
                    if (!b.promptId) b.promptDone = true;
                }
                if (b.promptId && (prompt::Pressed(b.promptId) || now - b.promptAt > 8000)) {
                    prompt::Remove(b.promptId);
                    b.promptDone = true;
                }
            }
            if (d <= g_set.dealDistance && (!g_set.sellPrompt || b.promptDone)) {
                Debug(Fmt("corner: buyer arrived after %d ms%s", now - b.sinceMs, b.fallback ? " (fallback task)" : "").c_str());
                b.state = BuyerState::Dealing;
                b.sinceMs = now;
                // Face to face, buyer holds still; your product in your hand, his cash in his.
                FaceEachOther(b.ped, me);
                A::TASK_STAND_STILL(b.ped, 4000);
                A::TASK_TURN_PED_TO_FACE_ENTITY(me, b.ped, 1500, 0.0f, 0.0f, 0.0f);
                if (LifeRobbery(b.ped)) {
                    g.buyer = Buyer{};
                    g.nextBuyerMs = now + 8000;
                    return;
                }
                g_dealProps = DealProps{};
                g.controlBefore = g.turf >= 0 ? g_set.turf[g.turf].control : 0;
                g.deal = corner::MakeDeal(g_set, g.product, g_rng, g.turf);
                LifeAdjustDeal(g.deal, g.turf);
                ExtrasAdjustDeal(g.deal, g.turf);
                if (g.deal.outcome == corner::Outcome::Sold) UseBag(g.product);
                g.dealt = true;
                if (g.deal.outcome == corner::Outcome::Sold) {
                    SkillCheckStart();
                    ProgressStart("Making the hand-off", 2800, kGreen);
                }
                if (g.deal.outcome == corner::Outcome::Sold && g_handoffProps) {
                    g_dealProps.productModel = ProductProp(g.product, g.deal.units);
                    g_dealProps.cashModel = CashProp(g.deal.paid);
                    g_dealProps.product = HoldProp(g_dealProps.productModel, me);
                    g_dealProps.cash = HoldProp(g_dealProps.cashModel, b.ped);
                }
            } else if (!b.promptId && now - b.sinceMs > g_set.buyerTimeoutMs) {  // not while he waits at the Sell prompt
                Debug(Fmt("corner: buyer gave up at %.1fm (closest %.1fm)", d, b.bestDist).c_str());
                ReleaseBuyer();  // couldn't reach you
                g.nextBuyerMs = now + 5000;
            }
        } else if (!g_dealProps.swapped && now - b.sinceMs > 1300) {
            // The hand-off: product to the buyer, cash to you.
            g_dealProps.swapped = true;
            DropProp(g_dealProps.product);
            DropProp(g_dealProps.cash);
            // The bags are pickups in this game: they're deleted while still in a hand, never dropped (see DeleteObj).
            if (g_dealProps.productModel) {
                g_dealProps.product = HoldProp(g_dealProps.productModel, b.ped);  // you hand him the bag
                g_dealProps.cash = HoldProp(g_dealProps.cashModel, me);
            }
        } else if (now - b.sinceMs > 2800 && (!g_sc.active || g_sc.result != 0 || now - b.sinceMs > 4500)) {
            if (g_sc.active) { SkillCheckApply(g.deal); HaggleApply(g.deal, g_sc.result); }  // the skill check, then haggling
            SkillCheckEnd();
            ProgressStop();
            DropProp(g_dealProps.cash, 800);         // you pocket the money
            DropProp(g_dealProps.product, 1200);     // he pockets it (a bag left out became loot)
            g_dealProps = DealProps{};
            FinishDeal(me);
            int every = g_set.rules[g.product].buyerEveryMs;
            if (g_set.gang) every = every * 100 / 120;
            if (g.turf >= 0 && corner::TurfHeld(g_set.turf[g.turf])) every = every * 100 / 125;  // your block, your customers
            every = every * LifeBuyerEveryPct(g.turf) / 100;
            g.nextBuyerMs = now + every;
        }
        return;
    }

    if (now < g.nextBuyerMs) return;
    if (g_set.stash[g.product] <= 0) {
        Help(Fmt("Out of %s. Re-up with Boobie or switch with Page Up.", g_set.rules[g.product].name), 4000);
        g.nextBuyerMs = now + 10000;
        return;
    }
    if (!HaveBag(g.product)) {
        Help(Fmt("~r~You need baggies first.~s~~n~Every %s sale goes out in a bag. Get 100 for $25 at any gas station (F9 > Plugs & Supply > Crafting).",
                 g_set.rules[g.product].name), 6000);
        g.nextBuyerMs = now + 15000;
        return;
    }
    const Ref r = PickBuyer(me, pos);
    if (Valid(r)) {
        CallBuyer(me, r, now);
        g.emptySearches = 0;
        Help("Someone's coming over to buy.", 2500);
    } else if (++g.emptySearches == 5) {  // once per dry spell, not over and over
        Help("Nobody around to sell to. Try a busier block.", 3000);
    }
    g.nextBuyerMs = now + (Valid(r) ? g_set.rules[g.product].buyerEveryMs : 3000);
}

// ---- once a second: properties, Boobie, saving ---------------------------------------------------------
int g_lastSaveMs = 0;
void Tick1s(int elapsedMs) {
    { static int dsc = 0; if (++dsc >= 5) { dsc = 0; DiscoverTick(); } }
    CashWatchTick();
    { static int lastStore = -2; const int st = StoreHere(); if (st != lastStore) { lastStore = st; g_dirty = true; } }  // Flips' store section
    // Real money was never switched on in older saves, so sales never reached the wallet: try it once.
    static bool directTried = false;  // one try per session; a failed test retries next load
    if (!directTried && !g_set.realMoneyDirectAsked && !g_set.realMoney && Valid(g_me) && DirectBalance() >= 0 && RealCashBalance(g_me) >= 0) {
        directTried = true;
        Log("corner: game wallet readable; turning Real money on");
        ToggleRealMoney();
        g_set.realMoneyDirectAsked = g_set.realMoney;  // only stop trying once it's on (a failed test retries next session)
        g_saveDue = true;
    } else if (!g_set.realMoneyAsked && !g_set.realMoney && Valid(g_me) && RealCashBalance(g_me) >= 0) {
        g_set.realMoneyAsked = true;
        Log("corner: turning Real money on automatically (once)");
        ToggleRealMoney();
        g_saveDue = true;
    }
    if (elapsedMs > 5000) elapsedMs = 5000;  // pauses and loads don't count as time at the properties
    const int raided = corner::TickProperties(g_set, elapsedMs, g_rng);
    if (raided >= 0) {
        LifeRaided(raided);
        Help(Fmt("%s got raided. Half the money waiting there is gone.~n~Security upgrades lower the risk.",
                 corner::kProperties[raided].name), 6000);
        Changed();
    }
    if (corner::OwnedCount(g_set) > 0) g_saveDue = true;  // the banks grow
    StepPlug();
    MakeBlips();
    GasListStep();
    LifeTick1s();
    StepIntro();
    GuideTick();
    static int playMs = 0;
    playMs += elapsedMs;
    if (playMs >= 60000) {
        playMs -= 60000;
        DebtTick();
        LifeMinute();
        if (corner::CrewUpkeep(g_set) > g_set.earnings) PullWallet();
        const int walked = corner::PayCrew(g_set);
        if (walked >= 0) {
            LetGo(g_crew.ped[walked]);
            g_crew.ped[walked] = Ref{};
            Help("You couldn't pay the crew. Your newest one walked.", 4000);
            Changed();
        }
    }
    StepCrew();
    ApplySet();  // a model swap or load can reset your group
    PushWallet();  // also settles clean money lent for a purchase
    TipTick();
    static int respectTick = 0;
    if (++respectTick % 3 == 0) StepBlockRespect();
    if (g_menu && g_menu->IsOpen()) g_dirty = true;  // live numbers
    if (g_saveDue && g_now - g_lastSaveMs > 15000) {
        SaveNow();
        g_lastSaveMs = g_now;
    }
}

void PollPad();
void BlockGameControls();
bool PadR3Held();

// F9 menu header: the ZoeLife logo on a band above the menu (the menu moves down by the band's height).
// Real-time animation: 250 ms slide-in + fade on open, a soft red glow pulse (2.4 s), and the drip strip
// (bottom 18% of the logo) creeping down 1.5% of the logo height over 3 s, fading out before it resets.
// Returns the band height (0: no logo, the menu draws as before).
bool g_menuLogoWasOpen = false;
float DrawMenuLogo(bool justOpened) {
    static ULONGLONG openAt = 0;
    const ULONGLONG now = GetTickCount64();
    if (justOpened) openAt = now;
    if (!g_logo || g_logoRatio <= 0.0f) return 0.0f;
    const float W = g_style.width;
    ip::UpdateAspect();
    const float lw = W * 0.92f * 0.60f, lh = lw * g_logoRatio / ip::g_kX;  // 60% size, centred; screen fractions, true pixel aspect
    const float pad = lh * 0.06f, bandH = lh + 2 * pad;
    const float t = std::min(1.0f, static_cast<float>(now - openAt) / 250.0f);
    const float e = 1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t);  // ease-out cubic
    const float slide = -0.03f * (1.0f - e);
    const auto alpha = [&](float a) { return static_cast<std::uint32_t>(std::clamp(a * e, 0.0f, 1.0f) * 255.0f); };
    const ui::Color hc = g_style.header;
    ui::DrawCmd band; band.kind = ui::DrawCmd::Rect; band.x = g_style.x; band.y = g_style.y; band.w = W; band.h = bandH;
    band.color = {hc.r, hc.g, hc.b, static_cast<unsigned char>(hc.a * e)};
    shvi::vi::EngineBackend().Draw(band);
    const float lx = g_style.x + (W - lw) * 0.5f, ly = g_style.y + pad + slide;
    // glow: the same texture, 6% larger, red tint, alpha 0.10..0.25
    const float ph = static_cast<float>(now % 2400) / 2400.0f * 6.2831853f;
    const float ga = 0.175f + 0.075f * std::sin(ph);
    const float gw = lw * 1.06f, gh = lh * 1.06f;
    shvi::vi::DrawImage(g_logo, lx - (gw - lw) * 0.5f, ly - (gh - lh) * 0.5f, gw, gh, 0xE0202000u | alpha(ga));
    shvi::vi::DrawImage(g_logo, lx, ly, lw, lh, 0xFFFFFF00u | alpha(1.0f));
    // drips: bottom 18% strip, sliding down 0..1.5% of the logo height, fading out near the end of each cycle
    const float dp = static_cast<float>(now % 3000) / 3000.0f;
    const float fade = dp < 0.15f ? dp / 0.15f : dp > 0.8f ? (1.0f - dp) / 0.2f : 1.0f;
    const float v0 = 0.82f;
    shvi::vi::DrawImage(g_logo, lx, ly + lh * v0 + lh * 0.015f * dp, lw, lh * (1.0f - v0), 0xFFFFFF00u | alpha(0.45f * fade),
                        0.0f, v0, 1.0f, 1.0f);
    return bandH;
}

void ScriptMain(void*) {
    Log("corner: ZoeLife loaded (End corner, PgUp product, PgDn re-up at Boobie, F9 menu, F1 Tal KB)");
    StyleMenu();
    LoadLogo();
    Log(g_logo ? "corner: ZoeLife logo loaded" : "corner: ZoeLife logo not loaded; text title");
    if (g_swapIni && !PswapLoaded()) EnsureSwapIni();  // the swap mod's ini is set up already (jason = tal_kb)
    shvi::vi::EngineBackend backend;
    int lastStep = 0, lastSec = 0;
    bool first = true;
    for (;;) {
        g_me = A::PLAYER_PED_ID();
        g_now = A::GET_GAME_TIMER();
        if (Valid(g_me)) g_pos = A::GET_ENTITY_COORDS(g_me, true);
        if (first || g_now < lastSec) {
            if (!first) Log("corner: game timer went back; restarting timers");
            lastStep = lastSec = g_lastSaveMs = g_now;
            g.nextBuyerMs = g_now;
            g_plug.nextTryMs = g_now;
            g_introNextMs = g_now + 5000;
            g_tipNextMs = 0;  // re-rolls 10-15 minutes from now
            g_sc.start = g_prog.start = g.buyer.sinceMs = g_now;  // keep the hand-off check from sticking
            g_sc.shownUntil = 0;
            if (first) Help(g_logo ? "ZoeLife loaded. Press F9 for the menu, F2 for the phone." : "ZoeLife loaded (logo file missing: reinstall). Press F9 for the menu.", 8000);
            first = false;
        }
        if (g_dirty || !g_menu) BuildMenu();
        for (ui::Action a; (a = g_input->Pop()) != ui::Action::None;) {
            const int slot = a == ui::Action::Up ? 0 : a == ui::Action::Down ? 1 : a == ui::Action::Left ? 2 : a == ui::Action::Right ? 3 : -1;
            if (slot >= 0 && !DirOk(slot, SrcKeys)) continue;  // the pad already moved for this press
            g_menu->Handle(a);
            if (g_dirty) BuildMenu();  // a button changed something: rebuild before the next key
        }
        { const ULONGLONG t0 = GetTickCount64(); PollPad(); IPhoneStep(); KeepTalStep(); if (g_newLifeDue) NewLifeNow(); (void)t0; }
        InvStep();
        SkillCheckGuard();
        if (!g_inv.open && !(g_menu && g_menu->IsOpen()) && !IPhoneOpen()) SkillCheckStep();
        else if (g_sc.active && g_sc.result == 0) g_sc.start += g_now - g_lastFrameMs;  // paused while hidden
        g_lastFrameMs = g_now;
        BlipPreviewStep(g_me);
        BlipPulseStep();
        GasBlipsStep();
        StepProps();
        PropTestStep();
        ExtrasTick();
        StepCrewSpawn();
        if (g_now - lastStep >= 100 || g_now < lastStep) {
            Step();
            GasPromptStep();
            lastStep = g_now;
        }
        if (g_now - lastSec >= 1000 || g_now < lastSec) {
            Tick1s(g_now - lastSec);
            lastSec = g_now;
        }
        if (g_dirty) BuildMenu();
        if (g_menu->IsOpen()) {
            shvi::vi::DisableMenuControls();
            BlockGameControls();
            const float band = DrawMenuLogo(!g_menuLogoWasOpen);
            g_menuLogoWasOpen = true;
            if (band > 0.0f) {
                ui::Style st = g_style;
                st.y += band;
                st.maxVisible = std::max(4, st.maxVisible - static_cast<int>(std::ceil(band / st.itemHeight)));
                ui::Submit(backend, g_menu->Layout(st));
            } else {
                ui::Submit(backend, g_menu->Layout(g_style));
            }
        } else {
            g_menuLogoWasOpen = false;
        }
        if (g_inv.open) {
            shvi::vi::DisableMenuControls();
            BlockGameControls();
            if (Has("DISABLE_CONTROL_ACTION"))  // Space / Tab are the inventory's while it's open
                for (std::uint32_t c : {Joaat("INPUT_JUMP"), Joaat("INPUT_SELECT_WEAPON"), Joaat("INPUT_SPRINT"), Joaat("INPUT_ENTER")})
                    A::DISABLE_CONTROL_ACTION(0, c, false);
            DrawInventory(backend);
        }
        g_menuOpenAtomic = g_menu && g_menu->IsOpen();
        // R3 is the combo button: while it's held on foot, the game's look-behind stays off (setting).
        if (g_life.r3BlockLook && PadR3Held() && Has("DISABLE_CONTROL_ACTION") && Valid(g_me) &&
            !A::IS_PED_IN_ANY_VEHICLE(g_me, false, false, false))
            A::DISABLE_CONTROL_ACTION(0, Joaat("INPUT_LOOK_BEHIND"), false);
        if (g_sc.active && g_sc.result == 0 && Has("DISABLE_CONTROL_ACTION"))  // the check has D-pad Right
            for (std::uint32_t c : {Joaat("INPUT_FRONTEND_RIGHT"), Joaat("INPUT_CONTEXT")}) A::DISABLE_CONTROL_ACTION(0, c, false);
        if (g_pitchUp && Has("DISABLE_CONTROL_ACTION"))  // the target menu has the D-pad / arrows (but not aim)
            // ...and the game's own talk-to-ped prompts (they share the D-pad and context buttons, so both fired).
            for (std::uint32_t c : {Joaat("INPUT_PHONE"), Joaat("INPUT_FRONTEND_UP"), Joaat("INPUT_FRONTEND_DOWN"), Joaat("INPUT_FRONTEND_RIGHT"),
                                    Joaat("INPUT_FRONTEND_LEFT"), Joaat("INPUT_FRONTEND_ACCEPT"),
                                    Joaat("INPUT_GAMEPAD_DPAD_UP"), Joaat("INPUT_GAMEPAD_DPAD_DOWN"), Joaat("INPUT_GAMEPAD_DPAD_LEFT"), Joaat("INPUT_GAMEPAD_DPAD_RIGHT"),
                                    Joaat("INPUT_CONTEXT"), Joaat("INPUT_CONTEXT_A"), Joaat("INPUT_CONTEXT_B"), Joaat("INPUT_CONTEXT_X"),
                                    Joaat("INPUT_CONTEXT_Y"), Joaat("INPUT_CONTEXT_SECONDARY"), Joaat("INPUT_CONTEXT_LT"), Joaat("INPUT_CONTEXT_RT"),
                                    Joaat("INPUT_SELECT_WEAPON")})
                A::DISABLE_CONTROL_ACTION(0, c, false);
        if (!g_inv.open && !(g_menu && g_menu->IsOpen())) {
            DrawPlaceTags(backend);
            if (g_life.hotbarOn) DrawHotbar(backend);
            DrawProgressAndCheck(backend);
            if (!IPhoneOpen()) DrawGuide(backend);  // Getting Started card (top left) + the gas station prompt
        }
        DrawHud(backend, g_menu && g_menu->IsOpen());
        shvi::wait(0);
    }
}

// ---- controller (XInput, polled on the script fiber) ----------------------------------------------------
// larp reads Xbox pads through XInput; reads aren't exclusive, so the game still sees every button.
// Hold RB, then: D-pad Up corner, Right product, Down re-up, Left menu; hold RB + Y half a second for Tal KB.
// In the menu: D-pad moves and changes values, A selects, B goes back (B on the main page closes it).
struct XPad {
    DWORD packet;
    WORD buttons;
    BYTE lt, rt;
    SHORT lx, ly, rx, ry;
};
using XInputGetStateFn = DWORD(WINAPI*)(DWORD, XPad*);
XInputGetStateFn g_xget = nullptr;
constexpr WORD kUp = 0x0001, kDown = 0x0002, kLeft = 0x0004, kRight = 0x0008, kRB = 0x0080 /* R3 / right stick click */, kA = 0x1000, kB = 0x2000, kX = 0x4000, kY = 0x8000;
WORD g_padPrev = 0;
// D-pad repeat runs on the real-time clock: GET_GAME_TIMER pauses, jumps after a hitch or load, and can be
// reset, and a jump past the repeat time fired a second step from one tap.
ULONGLONG g_padRepeatAt = 0;
int g_padHoldMs = 0, g_yHeldSince = 0, g_rbAloneSince = 0;

// One tap, one step, whichever source reports it. The same direction from a different source (keyboard
// arrows the runtime or Steam makes from the D-pad, the HID DualSense read, the game's own controls) within
// 150 ms is the same press seen twice and is dropped. Called from the window thread and the script fiber.
std::atomic<ULONGLONG> g_dirAt[8];
std::atomic<int> g_dirSrc[8];
bool DirOk(int slot, int src) {
    const ULONGLONG t = GetTickCount64();
    if (g_dirSrc[slot].load() != src && t - g_dirAt[slot].load() < 150) return false;
    g_dirSrc[slot] = src;
    g_dirAt[slot] = t;
    return true;
}
// Pad buttons with dropouts smoothed over: a bit counts as released only after it reads up for 50 ms. Short
// zero reads (a HID report of another kind, a disabled game control for a frame, a pad source switching)
// made a held D-pad look released and pressed again, and every new edge moved the cursor.
WORD PadDebounce(WORD raw) {
    static ULONGLONG seen[16] = {};
    static WORD stable = 0;
    const ULONGLONG t = GetTickCount64();
    WORD out = raw;
    for (int b = 0; b < 16; ++b) {
        const WORD m = static_cast<WORD>(1u << b);
        if (raw & m) seen[b] = t;
        else if ((stable & m) && t - seen[b] < 50) out |= m;
    }
    stable = out;
    return out;
}
bool g_yFired = false;

// ---- DualSense, read straight from the pad (USB or Bluetooth HID) -------------------------------------------
// larp reads PlayStation pads itself, so XInput never sees them, and the game's control names are guesses.
// A HID handle opened for shared reading gets a copy of every input report, beside larp's own, so this
// changes nothing for the game. A thread keeps the newest buttons; PollPad reads them.
// Report layout (Sony's, well known): USB id 0x01 and Bluetooth id 0x31 carry the same block, Bluetooth one
// byte later. In it: byte 7 = D-pad (low 4 bits, 0 N .. 7 NW, 8 none) + square/cross/circle/triangle (bits
// 4-7); byte 8 = L1, R1, L2, R2, create, options, L3, R3 (bits 0-7).
std::atomic<WORD> g_dsButtons{0};
std::atomic<bool> g_dsOn{false};

struct HiddAttr { ULONG size; USHORT vendor, product, version; };
using HidGetGuidFn = void(WINAPI*)(GUID*);
using HidGetAttrFn = BOOLEAN(WINAPI*)(HANDLE, HiddAttr*);
struct SpDevIfData { DWORD size; GUID cls; DWORD flags; ULONG_PTR reserved; };
using SpGetClassDevsFn = HANDLE(WINAPI*)(const GUID*, PCWSTR, HWND, DWORD);
using SpEnumIfFn = BOOL(WINAPI*)(HANDLE, void*, const GUID*, DWORD, SpDevIfData*);
using SpGetIfDetailFn = BOOL(WINAPI*)(HANDLE, SpDevIfData*, void*, DWORD, DWORD*, void*);
using SpDestroyFn = BOOL(WINAPI*)(HANDLE);

WORD DsToPad(const BYTE* r, DWORD n) {
    int base;
    if (r[0] == 0x01 && n >= 10) base = 1;        // USB
    else if (r[0] == 0x31 && n >= 11) base = 2;   // Bluetooth, full report
    else return 0;
    const BYTE face = r[base + 7], shoulder = r[base + 8];
    WORD w = 0;
    switch (face & 0x0F) {
        case 0: w |= kUp; break;
        case 1: w |= kUp | kRight; break;
        case 2: w |= kRight; break;
        case 3: w |= kDown | kRight; break;
        case 4: w |= kDown; break;
        case 5: w |= kDown | kLeft; break;
        case 6: w |= kLeft; break;
        case 7: w |= kUp | kLeft; break;
        default: break;
    }
    if (face & 0x10) w |= kX;   // square
    if (face & 0x20) w |= kA;   // cross
    if (face & 0x40) w |= kB;   // circle
    if (face & 0x80) w |= kY;   // triangle
    if (shoulder & 0x80) w |= kRB;  // R3 (R1 clashed with the game)
    if (shoulder & 0x01) w |= 0x0100;  // L1 (XInput LB): phone tabs
    if (shoulder & 0x02) w |= 0x0200;  // R1 (XInput RB): phone tabs, inventory swap
    return w;
}

HANDLE OpenDualSense() {
    HMODULE hid = LoadLibraryW(L"hid.dll"), sp = LoadLibraryW(L"setupapi.dll");
    if (!hid || !sp) return INVALID_HANDLE_VALUE;
    auto getGuid = reinterpret_cast<HidGetGuidFn>(GetProcAddress(hid, "HidD_GetHidGuid"));
    auto getAttr = reinterpret_cast<HidGetAttrFn>(GetProcAddress(hid, "HidD_GetAttributes"));
    auto classDevs = reinterpret_cast<SpGetClassDevsFn>(GetProcAddress(sp, "SetupDiGetClassDevsW"));
    auto enumIf = reinterpret_cast<SpEnumIfFn>(GetProcAddress(sp, "SetupDiEnumDeviceInterfaces"));
    auto detail = reinterpret_cast<SpGetIfDetailFn>(GetProcAddress(sp, "SetupDiGetDeviceInterfaceDetailW"));
    auto destroy = reinterpret_cast<SpDestroyFn>(GetProcAddress(sp, "SetupDiDestroyDeviceInfoList"));
    if (!getGuid || !getAttr || !classDevs || !enumIf || !detail || !destroy) return INVALID_HANDLE_VALUE;
    GUID g;
    getGuid(&g);
    HANDLE set = classDevs(&g, nullptr, nullptr, 0x12 /* DIGCF_PRESENT | DIGCF_DEVICEINTERFACE */);
    if (set == INVALID_HANDLE_VALUE) return set;
    HANDLE found = INVALID_HANDLE_VALUE;
    for (DWORD i = 0; found == INVALID_HANDLE_VALUE; ++i) {
        SpDevIfData ifd{sizeof(SpDevIfData)};
        if (!enumIf(set, nullptr, &g, i, &ifd)) break;
        DWORD need = 0;
        detail(set, &ifd, nullptr, 0, &need, nullptr);
        if (need < 8) continue;
        std::vector<BYTE> buf(need);
        *reinterpret_cast<DWORD*>(buf.data()) = sizeof(void*) == 8 ? 8 : 6;  // cbSize of SP_DEVICE_INTERFACE_DETAIL_DATA_W
        if (!detail(set, &ifd, buf.data(), need, nullptr, nullptr)) continue;
        const wchar_t* path = reinterpret_cast<const wchar_t*>(buf.data() + 4);
        HANDLE h = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
        if (h == INVALID_HANDLE_VALUE) continue;
        HiddAttr a{sizeof(HiddAttr)};
        if (getAttr(h, &a) && a.vendor == 0x054C && (a.product == 0x0CE6 || a.product == 0x0DF2)) found = h;  // DualSense / Edge
        else CloseHandle(h);
    }
    destroy(set);
    return found;
}

DWORD WINAPI DualSenseThread(void*) {
    for (;;) {
        HANDLE h = OpenDualSense();
        if (h == INVALID_HANDLE_VALUE) { Sleep(3000); continue; }  // plug it in any time
        g_dsOn = true;
        Log("corner: DualSense found: hold R3 + D-pad (R3 + Left opens the menu)");
        BYTE r[128];
        DWORD n = 0;
        // Only reports that carry the buttons update them: any other report used to read as "nothing held".
    while (ReadFile(h, r, sizeof(r), &n, nullptr) && n > 0)
        if ((r[0] == 0x01 && n >= 10) || (r[0] == 0x31 && n >= 11)) g_dsButtons = DsToPad(r, n);
        CloseHandle(h);
        g_dsOn = false;
        g_dsButtons = 0;
        Log("corner: DualSense disconnected");
    }
}

void LoadXInput() {
    wchar_t sys[MAX_PATH] = {};
    GetSystemDirectoryW(sys, MAX_PATH);
    const std::wstring path = std::wstring(sys) + L"/xinput1_4.dll";
    if (HMODULE x = LoadLibraryW(path.c_str())) g_xget = reinterpret_cast<XInputGetStateFn>(GetProcAddress(x, "XInputGetState"));
    Log(g_xget ? "corner: controller support on (hold R3 + D-pad)" : "corner: XInput not found; controller support off");
}

// DualSense and other pads larp reads through SDL don't show up in XInput: read them through the game's
// own controls instead. The INPUT_FRONTEND_* names follow GTA V; unverified for VI.
WORD PadFromGame() {
    if (!Has("IS_CONTROL_PRESSED")) return 0;
    if (Has("IS_USING_KEYBOARD_AND_MOUSE") && A::IS_USING_KEYBOARD_AND_MOUSE(0)) return 0;  // arrows/Enter come in as keys
    struct M { std::uint32_t c; WORD bit; };
    static const M kMap[] = {{Joaat("INPUT_FRONTEND_RS"), kRB},     {Joaat("INPUT_FRONTEND_UP"), kUp},
                             {Joaat("INPUT_FRONTEND_DOWN"), kDown}, {Joaat("INPUT_FRONTEND_LEFT"), kLeft},
                             {Joaat("INPUT_FRONTEND_RIGHT"), kRight}, {Joaat("INPUT_FRONTEND_ACCEPT"), kA},
                             {Joaat("INPUT_FRONTEND_CANCEL"), kB},  {Joaat("INPUT_FRONTEND_Y"), kY},
                             {Joaat("INPUT_FRONTEND_X"), kX}};
    WORD w = 0;
    for (const M& m : kMap)
        if (A::IS_CONTROL_PRESSED(0, m.c)) w |= m.bit;
    return w;
}

WORD PadDirsOk(WORD fire) {
    const WORD bit[4] = {kUp, kDown, kLeft, kRight};
    for (int i = 0; i < 4; ++i)
        if ((fire & bit[i]) && !DirOk(i, SrcPad)) fire &= static_cast<WORD>(~bit[i]);
    return fire;
}

void PollPad() {
    XPad st{};
    WORD now = 0;
    bool xpad = false;
    if (g_xget)
        for (DWORD i = 0; i < 4; ++i)
            if (g_xget(i, &st) == 0) {
                now = st.buttons;
                xpad = true;
                break;
            }
    if (!xpad && g_dsOn) { now = g_dsButtons; xpad = true; }  // DualSense, read directly
    if (!xpad) now = PadFromGame();  // last resort: the game's controls
    now = PadDebounce(now);
    if (g_gamePaused) { g_padPrev = now; return; }  // the map's up: the D-pad belongs to the game
    const ULONGLONG rt = GetTickCount64();  // repeat clock
    const WORD pressed = now & ~g_padPrev;
    const bool menuOpen = g_menu && g_menu->IsOpen();
    auto menu = [](ui::Action a) {
        g_menu->Handle(a);
        if (g_dirty) BuildMenu();
    };
    {   // D-pad Left (shortcut mode): tap opens the phone on release, hold 0.4 s opens the quick wheel
        static int leftSince = 0; static bool leftLong = false;
        if (g_inv.open || IPhoneOpen() || menuOpen || (now & kRB) || g_life.hotbarOn) { leftSince = 0; leftLong = false; }
        else if (leftSince) {
            if (!(now & kLeft)) { if (!leftLong && !IPhoneWheelUp()) g_phoneKey = true; leftSince = 0; leftLong = false; }
            else if (!leftLong && g_now - leftSince >= 400) { leftLong = true; IPhoneWheelPad(); }
        } else if ((pressed & kLeft) && !IPhoneWheelUp() && !g_pitchUp && !(g_sc.active && g_sc.result == 0) && !g_meetPrompt) leftSince = g_now ? g_now : 1;
    }
    if (g_inv.open) {  // the inventory has the pad: D-pad with repeat, A/X/B, R1 switches side
        const WORD dirs = now & (kUp | kDown | kLeft | kRight);
        WORD fire = pressed & dirs;
        if (dirs && !fire && rt >= g_padRepeatAt) fire = dirs;
        if (fire) g_padRepeatAt = rt + ((pressed & dirs) ? 300 : 110);
        fire = PadDirsOk(fire);
        InvPad(pressed, fire);
        g_padPrev = now;
        return;
    }
    if (IPhoneOpen() || IPhoneWheelUp()) {  // the phone (or the quick wheel) has the pad: D-pad with repeat, A/B/Y/X, L1/R1
        const WORD dirs = now & (kUp | kDown | kLeft | kRight);
        WORD fire = pressed & dirs;
        if (dirs && !fire && rt >= g_padRepeatAt) fire = dirs;
        if (fire) g_padRepeatAt = rt + ((pressed & dirs) ? 300 : 110);
        fire = PadDirsOk(fire);
        unsigned k = 0;
        if (fire & kUp) k |= 1; if (fire & kDown) k |= 2; if (fire & kLeft) k |= 4; if (fire & kRight) k |= 8;
        if (pressed & kA) k |= 16; if (pressed & kB) k |= 32; if (pressed & kY) k |= 64; if (pressed & kX) k |= 128;
        if (pressed & 0x0100) k |= 256; if (pressed & 0x0200) k |= 512;
        if (k) IPhoneKey(k);
        g_padPrev = now;
        return;
    }
    if (now & kRB) {
        // Hold R1 alone for a moment: the cheat sheet pops up.
        if (pressed & kRB) g_rbAloneSince = g_now;
        if (now & ~kRB) g_rbAloneSince = 0;
        if (g_rbAloneSince && g_now - g_rbAloneSince > 700 && !menuOpen) {
            g_rbAloneSince = 0;
            Help("~y~R3 +~s~~n~Left: menu   Up: open/close corner~n~Right: next product   Down: re-up at Boobie~n~"
                 "Cross: call backup   Square: clear GPS   Circle: inventory~n~Hold Triangle: Tal KB", 6000);
        }
        if (pressed & kA) g_keyBackup = true;
        if (pressed & kX) g_keyClearGps = true;
        if ((pressed & kB) && !menuOpen) g_invKeys |= IkToggle;  // R3 + Circle/B: inventory
        if (pressed & kUp) g_keyToggle = true;
        if (pressed & kRight) g_keyProduct = true;
        if (pressed & kDown) g_keyResupply = true;
        if (pressed & kLeft) menu(ui::Action::Open);
        if (now & kY) {
            if (!g_yHeldSince) g_yHeldSince = g_now;
            if (!g_yFired && g_now - g_yHeldSince >= 500) {
                g_yFired = true;
                g_keyModel = true;
            }
        } else {
            g_yHeldSince = 0;
            g_yFired = false;
        }
    } else if (menuOpen) {
        // D-pad with repeat after 300 ms, then every 80 ms.
        const WORD dirs = now & (kUp | kDown | kLeft | kRight);
        WORD fire = pressed & dirs;
        if (dirs && !fire && rt >= g_padRepeatAt) fire = dirs;
        if (fire) g_padRepeatAt = rt + ((pressed & dirs) ? 300 : 80);
        fire = PadDirsOk(fire);
        if (fire & kUp) menu(ui::Action::Up);
        if (fire & kDown) menu(ui::Action::Down);
        if (fire & kLeft) menu(ui::Action::Left);
        if (fire & kRight) menu(ui::Action::Right);
        if (pressed & kA) menu(ui::Action::Select);
        if (pressed & kB) menu(ui::Action::Back);
    }
    if (!(now & kRB) && !menuOpen) {
        if (g_pitchUp) {  // LT target menu
            if (pressed & kRight) g_keyPitch = true;
            if (pressed & kUp) g_keyTgtUp = true;
            if (pressed & kDown) g_keyTgtDown = true;
        } else if (g_sc.active && g_sc.result == 0) {  // hand-off skill check has D-pad Right
            if (pressed & kRight) g_keyCheck = true;
        } else if (g_meetPrompt && (pressed & kRight)) {  // a prompt (sneaker connect) takes D-pad Right
            g_keyAct = true;
        } else {          // hotbar
            if (pressed & kUp) g_hotKey = 300;     // next gun
            if (g_life.hotbarOn) {
                if (pressed & kLeft) g_hotKey = -1;
                if (pressed & kRight) { if (g_gasPrompt) g_keyGasBuy = true; else g_hotKey = 100; }  // +1 (at a gas station: buy baggies)
                if (pressed & kDown) g_hotKey = 200;   // use the slot
            } else {  // D-pad shortcuts, no bar on screen
                if (pressed & kRight) { if (g_gasPrompt) g_keyGasBuy = true; else g_hotKey = 400; }  // next product (at a gas station: buy baggies; R3 + Right still switches)
                if (pressed & kDown) g_hotKey = 500;   // eat soda and candy
                // D-pad Left: the trap phone (tap) / quick wheel (hold), handled above
            }
        }
    }
    if (!(now & kRB)) {
        g_yHeldSince = 0;
        g_yFired = false;
    }
    g_padPrev = now;
}

bool PadR3Held() { return (g_padPrev & kRB) != 0; }

// Keep the phone, weapon wheel and attacks quiet while the menu is open (every frame).
void BlockGameControls() {
    static const std::uint32_t kControls[] = {
        Joaat("INPUT_FRONTEND_UP"), Joaat("INPUT_FRONTEND_DOWN"), Joaat("INPUT_FRONTEND_LEFT"),
        Joaat("INPUT_FRONTEND_RIGHT"), Joaat("INPUT_FRONTEND_ACCEPT"), Joaat("INPUT_FRONTEND_CANCEL"),
        Joaat("INPUT_PHONE"), Joaat("INPUT_CHARACTER_WHEEL"), Joaat("INPUT_SELECT_WEAPON_UNARMED"),
        Joaat("INPUT_ATTACK"), Joaat("INPUT_AIM"), Joaat("INPUT_MELEE_ATTACK"),
        // Cross / Square / Circle select in the menu: keep the player from jumping, reloading, rolling or sprinting.
        Joaat("INPUT_JUMP"), Joaat("INPUT_SPRINT"), Joaat("INPUT_ENTER"), Joaat("INPUT_RELOAD"), Joaat("INPUT_COVER"),
        Joaat("INPUT_DUCK"), Joaat("INPUT_CONTEXT"), Joaat("INPUT_SELECT_WEAPON"), Joaat("INPUT_LOOK_BEHIND"),
        Joaat("INPUT_MELEE_ATTACK_LIGHT"), Joaat("INPUT_MELEE_ATTACK_HEAVY"), Joaat("INPUT_MELEE_ATTACK_ALTERNATE")};
    if (!Has("DISABLE_CONTROL_ACTION")) return;
    for (std::uint32_t c : kControls) A::DISABLE_CONTROL_ACTION(0, c, false);
}

// Runs on the window thread. Held keys repeat "down", so only the first press of each key counts for the
// mod's own keys; the menu gets every press (holding an arrow scrolls).
void OnKey(std::uint32_t vk, int down, void*) {
    static bool held[256] = {};
    static ULONGLONG heldAt[256] = {};
    if (g_gamePaused && down) return;  // pause menu / map: keys are the game's
    if (g_input) ui::InputQueue::OnKey(vk, down, g_input.get());
    if (vk >= 256) return;
    // A key-up lost to alt-tab left the key "held" and swallowed its next real press: OS auto-repeat
    // refreshes a held key every ~30-500 ms, so a "down" after 1.2 s of silence is a new press.
    const ULONGLONG nowMs = GetTickCount64();
    const bool first = down && (!held[vk] || nowMs - heldAt[vk] > 1200);
    held[vk] = down != 0;
    if (down) heldAt[vk] = nowMs;
    if (vk == 0x71 && first) { IPhoneToggle(); return; }  // F2: the trap phone
    if (vk == 0x72 && first) { g_keyWhere = true; return; }  // F3: scout this spot (phone open or not)
    if (vk == 0x51) IPhoneQ(down != 0);  // Q held 0.4 s with the phone away: the quick wheel
    if (IPhoneOpen() || IPhoneWheelUp()) {  // the phone (or the quick wheel) has the keyboard
        if (!down) return;
        unsigned k = 0;
        if (vk == VK_UP) k = DirOk(0, SrcKeys) ? 1 : 0; else if (vk == VK_DOWN) k = DirOk(1, SrcKeys) ? 2 : 0;
        else if (vk == VK_LEFT) k = DirOk(2, SrcKeys) ? 4 : 0; else if (vk == VK_RIGHT) k = DirOk(3, SrcKeys) ? 8 : 0;
        else if (vk == VK_RETURN && first) k = 16; else if ((vk == VK_BACK || vk == VK_ESCAPE) && first) k = 32;
        else if (vk == VK_SPACE && first) k = 64; else if (vk == 0x51 && first && IPhoneOpen()) k = 256; else if (vk == 0x45 && first) k = 512;
        else if (vk == VK_DELETE && first) k = 128;
        if (k) IPhoneKey(k);
        return;
    }
    if (down && g_invOpenAtomic && vk >= VK_LEFT && vk <= VK_DOWN) {  // inventory arrows: same press from the pad? drop it
        const int slot = vk == VK_UP ? 0 : vk == VK_DOWN ? 1 : vk == VK_LEFT ? 2 : 3;
        if (!DirOk(slot, SrcKeys)) return;
    }
    if (down && InvKey(vk, first)) return;
    if (!first) return;
    if (vk == 0x47 && !g_pitchUp && g_sc.active && g_sc.result == 0) g_keyCheck = true;  // G: the hand-off skill check
    if (vk == 0x47 && !g_pitchUp && g_meetPrompt) g_keyAct = true;  // G: answer a prompt
    // G at a gas station: buy baggies. Only when nothing above owns G (target menu, hand-off check, a prompt).
    if (vk == 0x47 && !g_pitchUp && !g_meetPrompt && !(g_sc.active && g_sc.result == 0) && g_gasPrompt) g_keyGasBuy = true;
    if (vk == g_set.keyToggle) g_keyToggle = true;
    else if (vk == g_set.keyProduct) g_keyProduct = true;
    else if (vk == g_set.keyResupply) g_keyResupply = true;
    else if (vk == g_set.keyModel) g_keyModel = true;
    else if (vk == 0x72) g_keyWhere = true;  // F3: save where you stand
    else if (vk == 0x47 && g_pitchUp) g_keyPitch = true;  // G while aiming at someone: do the picked option
    else if (vk == VK_UP && g_pitchUp) g_keyTgtUp = true;
    else if (vk == VK_DOWN && g_pitchUp) g_keyTgtDown = true;
    else if (vk == 0x36 && !g_invOpenAtomic && !g_menuOpenAtomic) g_hotKey = 300;  // 6: next gun
    else if (vk >= 0x31 && vk <= 0x35 && !g_invOpenAtomic && !g_menuOpenAtomic) g_hotKey = static_cast<int>(vk - 0x30);  // 1-5: hotbar
}

// Keys corner_logic doesn't keep (they only matter to this plugin).
void ReadPluginKeys(const char* path) {
    FILE* f = std::fopen(path, "r");
    if (!f) return;
    char line[256];
    while (std::fgets(line, sizeof(line), f)) {
        std::string t = line;
        t = t.substr(0, t.find_first_of(";#"));
        const auto eq = t.find('=');
        if (eq == std::string::npos) continue;
        const std::string key = corner::Trim(t.substr(0, eq));
        const bool on = std::atoi(corner::Trim(t.substr(eq + 1)).c_str()) != 0;
        if (key == "experimental_real_cash") g_realCash = on;
        else if (key == "play_as_drequan") g_autoDreQuan = on;
        else if (key == "auto_drequan") g_swapIni = on;
        else if (key == "keep_tal") g_keepTal = on;
        else if (key == "show_blips") g_showBlips = on;
        else if (key == "skill_check") g_skillCheckOn = on;
        else if (key == "handoff_props") g_handoffProps = on;
        else if (key == "hand_bone") g_handBone = std::atoi(corner::Trim(t.substr(eq + 1)).c_str());
    }
    std::fclose(f);
}

}  // namespace

extern "C" SHVI_PLUGIN_EXPORT int shvi_plugin_load(const shvi_api* a) {
    if (!shvi_api_compatible(a)) return SHVI_E_ABI_MISMATCH;
    if (!SHVI_API_HAS(a, script_native_task)) return SHVI_E_UNSUPPORTED;  // needs ABI 1.9
    shvi::api() = a;
    const std::string dir = PluginDir();
    // Rename migration (Corner Selling -> ZoeLife): copy each old file to its new name if the new one is
    // missing. The old file is never deleted, so stash, money and settings carry over.
    {
        static const char* const kRenames[][2] = {
            {"corner_selling.ini", "zoelife.ini"},
            {"corner_selling_save.ini", "zoelife_save.ini"},
            {"corner_selling_save.ini.bak", "zoelife_save.ini.bak"},
            {"corner_selling_turf.ini", "zoelife_turf.ini"},
            {"corner_selling_blips.ini", "zoelife_blips.ini"},
            {"corner_selling_life.ini", "zoelife_life.ini"},
            {"corner_selling_spots.txt", "zoelife_spots.txt"},
        };
        for (const auto& r : kRenames) {
            const std::string from = dir + r[0], to = dir + r[1];
            if (GetFileAttributesA(to.c_str()) != INVALID_FILE_ATTRIBUTES) continue;
            if (GetFileAttributesA(from.c_str()) == INVALID_FILE_ATTRIBUTES) continue;
            if (CopyFileA(from.c_str(), to.c_str(), TRUE)) Log(Fmt("corner: migrated %s -> %s", r[0], r[1]).c_str());
        }
    }
    // Start New Life (F9) from an older build: move the saves aside before anything loads.
    if (GetFileAttributesA((dir + "zoelife_newlife.pending").c_str()) != INVALID_FILE_ATTRIBUTES) {
        if (MoveSavesAside(dir)) DeleteFileA((dir + "zoelife_newlife.pending").c_str());
    }
    g_settingsPath = dir + "zoelife.ini";
    g_savePath = dir + "zoelife_save.ini";
    g_turfPath = dir + "zoelife_turf.ini";
    corner::Load(g_set, g_settingsPath.c_str());  // the rules
    const int turfs = corner::LoadTurf(g_set, g_turfPath.c_str());  // before the save: control is per turf
    g_set.saveVersion = 0;
    const bool hadSave = corner::Load(g_set, g_savePath.c_str()) || corner::Load(g_set, (g_savePath + ".bak").c_str());  // stash, money, rep, turf control, properties
    g_gameHelpBox = g_set.gameHelpBox;
    LifeInit();
    IPhoneInit();
    if (hadSave && g_set.saveVersion < 2 && (g_set.earnings > 0 || g_set.rep > 0)) g_set.introStage = 2;
    // Saves from before the baggie step: anyone already playing skips it.
    if (hadSave && g_set.saveVersion < 3 && g_set.introStage == 2 && (g_set.rep > 0 || g_kit.raw[1] > 0)) g_set.introStage = 3;
    ReadPluginKeys(g_settingsPath.c_str());
    BlipLoad(PluginDir() + "zoelife_blips.ini");
    if (const int fixed = corner::Clamp(g_set)) Log(Fmt("corner: %d setting(s) were out of range and were adjusted", fixed).c_str());
    g_set.allowTeleport = false;  // no teleports: you drive (GPS pins instead)
    Log(turfs < 0 ? "corner: no zoelife_turf.ini: no turf, corners only work with sell_anywhere = 1"
                  : Fmt("corner: %d turf zones loaded", turfs).c_str());
    ui::KeyMap keys;
    keys.open = {g_set.keyMenu};
    g_input = std::make_unique<ui::InputQueue>(keys);
    a->keyboard_register(OnKey, nullptr);
    LoadXInput();
    if (HANDLE t = CreateThread(nullptr, 0, DualSenseThread, nullptr, 0, nullptr)) CloseHandle(t);
    return a->script_register(SHVI_THIS_MODULE, ScriptMain, nullptr);
}
