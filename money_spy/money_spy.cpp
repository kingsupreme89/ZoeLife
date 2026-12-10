// money_spy: a log-only ScriptHook VI plugin. It hooks the game's own inventory / money functions (the RVAs
// M0 Mod Menu lists in trainer\rvas.json) and writes every call to money_spy.log: which module called it
// (game, M0's dxgi.dll, ...), the call stack, the first 8 arguments, 48 bytes behind each pointer argument,
// and the result. It never pays, takes or changes anything; each hook calls the real function unchanged.
//
// Use: play, add or spend money (M0's add money, a store, a mission), quit, send money_spy.log.
// Only for the build M0's rvas.json was made for (Larp, schema v37.0). If the bytes at an RVA don't look
// like the start of a function, that hook is skipped and the log says so.
#include <shvi/shvi.h>

#include <MinHook.h>
#include <windows.h>
#include <psapi.h>

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <intrin.h>

#pragma intrinsic(_ReturnAddress)

namespace {

const shvi_api* g_api = nullptr;
CRITICAL_SECTION g_lock;
FILE* g_log = nullptr;
std::uintptr_t g_base = 0, g_end = 0;
thread_local int t_depth = 0;  // a hooked function calling another hooked one: log both, but don't recurse into logging

using Fn = std::uint64_t (*)(std::uint64_t, std::uint64_t, std::uint64_t, std::uint64_t, std::uint64_t, std::uint64_t,
                             std::uint64_t, std::uint64_t);

struct Hook {
    const char* name;
    std::uint32_t rva;
    unsigned char expect[4];  // first bytes in larp-image-b99f876b74d4a77f.dll; anything else = wrong build, skip
    Fn real;
    bool on;
    // dedupe: the same caller with the same args and result is counted, not logged again
    std::uintptr_t lastCaller;
    std::uint64_t lastArgs[4];
    std::uint64_t lastRet;
    unsigned repeats;
};

// From M0's trainer\rvas.json (schema v37.0).
Hook g_hooks[] = {
    {"inv_get_currency_balance", 0xb1ef00, {0x56, 0x57, 0x53, 0x48}},
    {"inv_add_item_by_hash", 0x2ee71b0, {0x41, 0x57, 0x41, 0x56}},
    {"inv_add_item_direct", 0x1bdfab0, {0x41, 0x57, 0x41, 0x56}},
    {"inv_add_item_direct_slot", 0x2ec47e0, {0x41, 0x57, 0x41, 0x56}},
    {"inv_submit_single_req", 0x1b111b0, {0x41, 0x56, 0x56, 0x57}},
    {"inv_create_batch_tx", 0x2ec2410, {0x48, 0x83, 0xec, 0x28}},
    {"inv_submit_batch_tx", 0xdaaba0, {0x56, 0x57, 0x53, 0x48}},
    {"get_ped_inv_alt", 0x4dd470, {0x48, 0x83, 0xec, 0x28}},
};
constexpr int kHooks = sizeof(g_hooks) / sizeof(g_hooks[0]);

// Hashes worth calling out in the log.
struct Named { std::uint32_t v; const char* name; };
const Named kNamed[] = {
    {0x7c407083u, "CASH(currency_cash)"}, {0xcd1039bdu, "CASH#1"},        {0x545aa73au, "SLOT_WALLET"},
    {0x96f2de61u, "SLOT_POCKET"},         {0x3cc9bcdcu, "SLOT_BANK"},     {0xa1768710u, "SLOT_SAFE"},
    {0x060676cbu, "SLOT_HOLDING"},        {0x54a4fbdbu, "SLOT_ATM_ALT"},  {0xbc9403c8u, "ADD_REASON"},
    {0xa1212100u, "SLOT_NONE"},           {0x396f1939u, "ITEM_WALLET_BAG"},
};
const char* NameOf(std::uint64_t v) {
    for (const Named& n : kNamed)
        if (static_cast<std::uint32_t>(v) == n.v || static_cast<std::uint32_t>(v >> 32) == n.v) return n.name;
    return nullptr;
}

void Out(const char* s) {
    EnterCriticalSection(&g_lock);
    if (g_log) {
        SYSTEMTIME t;
        GetLocalTime(&t);
        std::fprintf(g_log, "[%02d:%02d:%02d.%03d] %s\n", t.wHour, t.wMinute, t.wSecond, t.wMilliseconds, s);
        std::fflush(g_log);
    }
    LeaveCriticalSection(&g_lock);
}

// "dxgi.dll+0x1234" or "GAME+0x1234" for an address.
void Where(std::uintptr_t a, char* out, std::size_t n) {
    if (a >= g_base && a < g_end) { std::snprintf(out, n, "GAME+0x%llx", static_cast<unsigned long long>(a - g_base)); return; }
    HMODULE m = nullptr;
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCSTR>(a), &m) && m) {
        char path[MAX_PATH] = {};
        GetModuleFileNameA(m, path, MAX_PATH);
        const char* file = std::strrchr(path, '\\');
        std::snprintf(out, n, "%s+0x%llx", file ? file + 1 : path,
                      static_cast<unsigned long long>(a - reinterpret_cast<std::uintptr_t>(m)));
        return;
    }
    std::snprintf(out, n, "0x%llx", static_cast<unsigned long long>(a));
}

// Up to 48 bytes behind a pointer, or false if it isn't readable. No C++ objects here (SEH).
bool Peek(std::uint64_t p, unsigned char* buf) {
    if (p < 0x10000 || p > 0x7FFFFFFFFFFFull) return false;
    __try {
        std::memcpy(buf, reinterpret_cast<const void*>(p), 48);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

void LogCall(Hook& h, std::uintptr_t caller, const std::uint64_t (&a)[8], std::uint64_t ret) {
    if (h.lastCaller == caller && std::memcmp(h.lastArgs, a, sizeof(h.lastArgs)) == 0 && h.lastRet == ret) {
        ++h.repeats;  // the HUD reading the balance every frame, etc.
        return;
    }
    char line[4096];
    int k = 0;
    if (h.repeats) {
        std::snprintf(line, sizeof(line), "   (%s: last call repeated %u more times)", h.name, h.repeats);
        Out(line);
    }
    h.lastCaller = caller;
    std::memcpy(h.lastArgs, a, sizeof(h.lastArgs));
    h.lastRet = ret;
    h.repeats = 0;

    char who[160];
    Where(caller, who, sizeof(who));
    k += std::snprintf(line + k, sizeof(line) - k, "%s  from %s  ret=0x%llx (%lld)", h.name, who,
                       static_cast<unsigned long long>(ret), static_cast<long long>(static_cast<std::int32_t>(ret)));
    Out(line);

    // Call stack: shows the path through M0 or the game's scripts.
    void* frames[8] = {};
    const USHORT got = RtlCaptureStackBackTrace(2, 8, frames, nullptr);
    k = std::snprintf(line, sizeof(line), "   stack:");
    for (USHORT i = 0; i < got && k < static_cast<int>(sizeof(line)) - 200; ++i) {
        Where(reinterpret_cast<std::uintptr_t>(frames[i]), who, sizeof(who));
        k += std::snprintf(line + k, sizeof(line) - k, " %s", who);
    }
    Out(line);

    for (int i = 0; i < 8; ++i) {
        const char* nm = NameOf(a[i]);
        k = std::snprintf(line, sizeof(line), "   a%d = 0x%016llx  (%lld)%s%s", i, static_cast<unsigned long long>(a[i]),
                          static_cast<long long>(static_cast<std::int32_t>(a[i])), nm ? "  <- " : "", nm ? nm : "");
        unsigned char b[48];
        if (Peek(a[i], b)) {
            k += std::snprintf(line + k, sizeof(line) - k, "\n        *a%d:", i);
            for (int j = 0; j < 48; ++j) k += std::snprintf(line + k, sizeof(line) - k, "%s%02x", j % 8 ? "" : " ", b[j]);
            for (int j = 0; j + 4 <= 48; j += 4) {
                std::uint32_t v;
                std::memcpy(&v, b + j, 4);
                if (const char* n2 = NameOf(v)) k += std::snprintf(line + k, sizeof(line) - k, "  [+0x%02x %s]", j, n2);
            }
        }
        Out(line);
    }
}

template <int I>
std::uint64_t Detour(std::uint64_t a0, std::uint64_t a1, std::uint64_t a2, std::uint64_t a3, std::uint64_t a4,
                     std::uint64_t a5, std::uint64_t a6, std::uint64_t a7) {
    Hook& h = g_hooks[I];
    const std::uintptr_t caller = reinterpret_cast<std::uintptr_t>(_ReturnAddress());
    ++t_depth;
    const std::uint64_t ret = h.real(a0, a1, a2, a3, a4, a5, a6, a7);
    --t_depth;
    const std::uint64_t a[8] = {a0, a1, a2, a3, a4, a5, a6, a7};
    EnterCriticalSection(&g_lock);  // one call's lines stay together (the lock is re-entrant)
    LogCall(h, caller, a, ret);
    LeaveCriticalSection(&g_lock);
    return ret;
}

template <int... I>
struct Detours {
    static inline void* const kList[] = {reinterpret_cast<void*>(&Detour<I>)...};
};
using All = Detours<0, 1, 2, 3, 4, 5, 6, 7>;
static_assert(sizeof(All::kList) / sizeof(void*) == kHooks, "one detour per hook");

// ---- probes: entry-only hooks that never call the function themselves ------------------------------------
// Detour<> above calls the real function with 8 arguments, which broke inv_add_req_ctor (it takes more).
// A probe is a tiny machine-code thunk: it saves rcx/rdx/r8/r9 and xmm0-3, logs the call, puts everything
// back exactly as it was (stack included) and jumps into the original. Whatever the function's signature,
// it runs untouched. Only installed where the byte before the RVA is padding (cc/c3/90), i.e. a function start.
struct Probe {
    const char* name;
    std::uint32_t rva;
    void* tramp;
    bool on;
    std::uint64_t lastArgs[4];
    std::uintptr_t lastCaller;
    unsigned repeats;
};
Probe g_probes[] = {
    {"inv_resolve_duffel_slot", 0x0d302c0},  {"inv_remove_item_by_guid", 0x114a4c0}, {"inv_remove_category", 0x2ed7180},
    {"inv_add_equip_item", 0x2ed5d60},       {"inv_equip_slot_direct", 0x0b49290},   {"inv_add_req_ctor", 0x2eba520},
    {"inv_can_carry_item", 0x4ab23c0},       {"inv_add_weapon", 0x2ee4c60},
};
constexpr int kProbes = sizeof(g_probes) / sizeof(g_probes[0]);

// regs: [0]=r11 [1]=r10 [2]=r9 [3]=r8 [4]=rdx [5]=rcx [6]=rax [7]=flags [8]=return address [9..12]=shadow [13..16]=stack args 5-8
extern "C" void __cdecl ProbeEnter(std::uint32_t idx, const std::uint64_t* regs) {
    if (idx >= static_cast<std::uint32_t>(kProbes) || t_depth > 0) return;
    Probe& p = g_probes[idx];
    const std::uint64_t a[8] = {regs[5], regs[4], regs[3], regs[2], regs[13], regs[14], regs[15], regs[16]};
    const std::uintptr_t caller = static_cast<std::uintptr_t>(regs[8]);
    ++t_depth;
    EnterCriticalSection(&g_lock);
    if (caller == p.lastCaller && std::memcmp(a, p.lastArgs, sizeof(p.lastArgs)) == 0 && p.repeats < 1000000) {
        if (++p.repeats % 200 == 0) {
            char l[160];
            std::snprintf(l, sizeof(l), "   (%s: same call x%u)", p.name, p.repeats);
            Out(l);
        }
    } else {
        p.lastCaller = caller;
        std::memcpy(p.lastArgs, a, sizeof(p.lastArgs));
        p.repeats = 0;
        char line[2048], who[160];
        Where(caller, who, sizeof(who));
        int k = std::snprintf(line, sizeof(line), "%s  (entry probe)  from %s", p.name, who);
        Out(line);
        // A rough call path without unwinding through the thunk: game addresses found on the caller's stack.
        k = std::snprintf(line, sizeof(line), "   stack~:");
        const std::uint64_t* sp = regs + 9;
        int found = 0;
        for (int i = 0; i < 96 && found < 8; ++i)
            if (sp[i] >= g_base && sp[i] < g_end) { Where(static_cast<std::uintptr_t>(sp[i]), who, sizeof(who)); k += std::snprintf(line + k, sizeof(line) - k, " %s", who); ++found; }
        Out(line);
        for (int i = 0; i < 8; ++i) {
            const char* nm = NameOf(a[i]);
            k = std::snprintf(line, sizeof(line), "   a%d = 0x%016llx  (%lld)%s%s", i, static_cast<unsigned long long>(a[i]),
                              static_cast<long long>(static_cast<std::int32_t>(a[i])), nm ? "  <- " : "", nm ? nm : "");
            unsigned char b[48];
            if (Peek(a[i], b)) {
                k += std::snprintf(line + k, sizeof(line) - k, "\n        *a%d:", i);
                for (int j = 0; j < 48; ++j) k += std::snprintf(line + k, sizeof(line) - k, "%s%02x", j % 8 ? "" : " ", b[j]);
                for (int j = 0; j + 4 <= 48; j += 4) {
                    std::uint32_t v;
                    std::memcpy(&v, b + j, 4);
                    if (const char* n2 = NameOf(v)) k += std::snprintf(line + k, sizeof(line) - k, "  [+0x%02x %s]", j, n2);
                }
            }
            Out(line);
        }
    }
    LeaveCriticalSection(&g_lock);
    --t_depth;
}

// Builds one thunk (RWX page). Saves EVERY volatile register (rax, rcx, rdx, r8-r11, flags, xmm0-15): the game
// is built with whole-program optimisation, and its internal calls may count on "scratch" registers surviving.
// The first version kept only the argument registers and a game function crashed reading a clobbered one.
void* MakeThunk(std::uint32_t idx, void* tramp) {
    unsigned char* m = static_cast<unsigned char*>(VirtualAlloc(nullptr, 512, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
    if (!m) return nullptr;
    unsigned char* c = m;
    auto put = [&](std::initializer_list<unsigned char> b) { for (unsigned char x : b) *c++ = x; };
    auto d32 = [&](std::uint32_t v) { std::memcpy(c, &v, 4); c += 4; };
    put({0x9C, 0x50, 0x51, 0x52, 0x41, 0x50, 0x41, 0x51, 0x41, 0x52, 0x41, 0x53});  // pushfq; push rax rcx rdx r8 r9 r10 r11
    put({0x48, 0x81, 0xEC}); d32(0x128);                                            // sub rsp, 0x128 (16-byte aligned)
    for (int x = 0; x < 16; ++x) {                                                  // movdqu [rsp+0x20+16x], xmmX
        put({0xF3}); if (x >= 8) put({0x44});
        put({0x0F, 0x7F, static_cast<unsigned char>(0x84 | ((x & 7) << 3)), 0x24}); d32(0x20 + 16 * x);
    }
    put({0xB9}); d32(idx);                                                          // mov ecx, idx
    put({0x48, 0x8D, 0x94, 0x24}); d32(0x128);                                      // lea rdx, [rsp+0x128]
    put({0x48, 0xB8}); const std::uint64_t fn = reinterpret_cast<std::uint64_t>(&ProbeEnter); std::memcpy(c, &fn, 8); c += 8;
    put({0xFF, 0xD0});                                                              // call rax
    for (int x = 0; x < 16; ++x) {                                                  // movdqu xmmX, [rsp+0x20+16x]
        put({0xF3}); if (x >= 8) put({0x44});
        put({0x0F, 0x6F, static_cast<unsigned char>(0x84 | ((x & 7) << 3)), 0x24}); d32(0x20 + 16 * x);
    }
    put({0x48, 0x81, 0xC4}); d32(0x128);                                            // add rsp, 0x128
    put({0x41, 0x5B, 0x41, 0x5A, 0x41, 0x59, 0x41, 0x58, 0x5A, 0x59, 0x58, 0x9D});  // pop r11 r10 r9 r8 rdx rcx rax; popfq
    put({0xFF, 0x25, 0, 0, 0, 0});                                                  // jmp [rip+0]
    const std::uint64_t t = reinterpret_cast<std::uint64_t>(tramp); std::memcpy(c, &t, 8); c += 8;
    FlushInstructionCache(GetCurrentProcess(), m, 512);
    return m;
}

void InstallProbes() {
    char line[256];
    for (int i = 0; i < kProbes; ++i) {
        Probe& p = g_probes[i];
        const std::uintptr_t at = g_base + p.rva;
        if (at <= g_base || at >= g_end) continue;
        const auto* b = reinterpret_cast<const unsigned char*>(at);
        std::snprintf(line, sizeof(line), "money_spy: probe %s @GAME+0x%x bytes %02x %02x %02x %02x %02x %02x %02x %02x (before: %02x)",
                      p.name, p.rva, b[0], b[1], b[2], b[3], b[4], b[5], b[6], b[7], b[-1]);
        Out(line);
        if (b[-1] != 0xCC && b[-1] != 0xC3 && b[-1] != 0x90) { std::snprintf(line, sizeof(line), "money_spy: probe %s: not a function start, skipped (safe)", p.name); Out(line); continue; }
        // Create first with a placeholder target, then point the thunk at the trampoline MinHook gives back.
        unsigned char* thunk = static_cast<unsigned char*>(MakeThunk(static_cast<std::uint32_t>(i), nullptr));
        if (!thunk) continue;
        void* tramp = nullptr;
        if (MH_CreateHook(reinterpret_cast<void*>(at), thunk, &tramp) != MH_OK || !tramp) {
            std::snprintf(line, sizeof(line), "money_spy: probe %s hook failed", p.name); Out(line);
            VirtualFree(thunk, 0, MEM_RELEASE);
            continue;
        }
        unsigned char* tail = thunk + 512 - 14;  // the jmp is the last thing written: search back from the end
        while (tail > thunk && !(tail[0] == 0xFF && tail[1] == 0x25 && tail[2] == 0 && tail[3] == 0 && tail[4] == 0 && tail[5] == 0)) --tail;
        const std::uint64_t t = reinterpret_cast<std::uint64_t>(tramp);
        std::memcpy(tail + 6, &t, 8);
        FlushInstructionCache(GetCurrentProcess(), thunk, 512);
        if (MH_EnableHook(reinterpret_cast<void*>(at)) != MH_OK) { std::snprintf(line, sizeof(line), "money_spy: probe %s enable failed", p.name); Out(line); continue; }
        p.tramp = tramp;
        p.on = true;
        std::snprintf(line, sizeof(line), "money_spy: probe %s on", p.name);
        Out(line);
    }
}

// The game code is not larp.exe: Larp maps it as larp-image-<hash>.dll. Find that module.
HMODULE FindGameImage(char* name, std::size_t n) {
    HMODULE mods[1024];
    DWORD bytes = 0;
    HMODULE best = nullptr;
    DWORD bestSize = 0;
    if (!K32EnumProcessModules(GetCurrentProcess(), mods, sizeof(mods), &bytes)) return nullptr;
    for (DWORD i = 0; i < bytes / sizeof(HMODULE); ++i) {
        char path[MAX_PATH] = {};
        GetModuleFileNameA(mods[i], path, MAX_PATH);
        const char* file = std::strrchr(path, '\\');
        file = file ? file + 1 : path;
        if (_strnicmp(file, "larp-image-", 11) != 0) continue;
        MODULEINFO mi = {};
        K32GetModuleInformation(GetCurrentProcess(), mods[i], &mi, sizeof(mi));
        if (mi.SizeOfImage > bestSize) { best = mods[i]; bestSize = mi.SizeOfImage; std::snprintf(name, n, "%s", file); }
    }
    return best;  // the biggest one is the game (the others are small helper images)
}

void Install() {
    char exe[MAX_PATH] = {};
    HMODULE game = FindGameImage(exe, sizeof(exe));
    if (!game) { Out("money_spy: no larp-image-*.dll loaded yet; nothing hooked"); return; }
    g_base = reinterpret_cast<std::uintptr_t>(game);
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(g_base);
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(g_base + dos->e_lfanew);
    g_end = g_base + nt->OptionalHeader.SizeOfImage;
    char line[512];
    std::snprintf(line, sizeof(line), "money_spy: game %s base 0x%llx size 0x%x timestamp 0x%08x", exe,
                  static_cast<unsigned long long>(g_base), nt->OptionalHeader.SizeOfImage, nt->FileHeader.TimeDateStamp);
    Out(line);
    if (MH_Initialize() != MH_OK) { Out("money_spy: MinHook didn't start; nothing hooked"); return; }
    for (int i = 0; i < kHooks; ++i) {
        Hook& h = g_hooks[i];
        const std::uintptr_t at = g_base + h.rva;
        if (at >= g_end) { std::snprintf(line, sizeof(line), "money_spy: %s RVA 0x%x is outside the exe, skipped", h.name, h.rva); Out(line); continue; }
        const auto* b = reinterpret_cast<const unsigned char*>(at);
        std::snprintf(line, sizeof(line), "money_spy: %s @GAME+0x%x bytes %02x %02x %02x %02x %02x %02x %02x %02x (before: %02x)",
                      h.name, h.rva, b[0], b[1], b[2], b[3], b[4], b[5], b[6], b[7], b[-1]);
        Out(line);
        if (std::memcmp(b, h.expect, 4) != 0) { std::snprintf(line, sizeof(line), "money_spy: %s bytes don't match the known build, skipped (safe)", h.name); Out(line); continue; }
        void* tramp = nullptr;
        if (MH_CreateHook(reinterpret_cast<void*>(at), All::kList[i], &tramp) != MH_OK || MH_EnableHook(reinterpret_cast<void*>(at)) != MH_OK) {
            std::snprintf(line, sizeof(line), "money_spy: %s hook failed", h.name);
            Out(line);
            continue;
        }
        h.real = reinterpret_cast<Fn>(tramp);
        h.on = true;
        std::snprintf(line, sizeof(line), "money_spy: %s hooked", h.name);
        Out(line);
    }
    InstallProbes();
    Out("money_spy: ready. Add or spend money in game; every call is logged here.");
}

void ScriptMain(void*) {
    Install();  // here, not at load: by now the game image is mapped
    for (;;) g_api->script_wait(60000);  // nothing to do per frame: the hooks do the work
}

}  // namespace

extern "C" SHVI_PLUGIN_EXPORT int shvi_plugin_load(const shvi_api* api) {
    if (!shvi_api_compatible(api)) return SHVI_E_ABI_MISMATCH;
    g_api = api;
    InitializeCriticalSection(&g_lock);
    char path[MAX_PATH] = {};
    HMODULE self = nullptr;
    GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       reinterpret_cast<LPCSTR>(&shvi_plugin_load), &self);
    GetModuleFileNameA(self, path, MAX_PATH);
    if (char* slash = std::strrchr(path, '\\')) std::strcpy(slash + 1, "money_spy.log");
    g_log = std::fopen(path, "a");
    Out("==== money_spy loaded ====");
    return api->script_register(SHVI_THIS_MODULE, ScriptMain, nullptr);
}
