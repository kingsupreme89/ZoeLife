// ---- progress bar + skill check (qb-progressbar / qb-skillbar style) -----------------------------------------
// The hand-off on a corner deal shows a progress bar, and a skill check: a needle sweeps across a bar, press
// D-pad Right / G while it's in the green. Hit: smoother deal, more money and less chance they snitch. Perfect
// (the bright middle): more still. Miss: you fumbled, a bit less. No press: the deal goes as rolled.
// Included right before DrawHud (needs RRect/EaseOut from corner_phone.inc).

int g_lastFrameMs = 0;
bool g_skillCheckOn = true;                // ini: skill_check=0 turns it off
std::atomic<bool> g_keyCheck{false};       // OnKey / PollPad: the check key

struct Progress { bool on = false; std::string label; int start = 0, ms = 0; ui::Color color{}; } g_prog;
void ProgressStart(const std::string& label, int ms, ui::Color c = {37, 99, 235, 255}) { g_prog = Progress{true, label, g_now, ms, c}; }
void ProgressStop() { g_prog.on = false; }

struct SkillCheck {
    bool active = false;
    int start = 0;
    float zone = 0.5f, half = 0.08f;  // green zone center and half-width, 0..1 along the bar
    int result = 0;                   // 0 none yet, 1 hit, 2 perfect, -1 miss, -2 no press
    int shownUntil = 0;               // keep the result on screen a moment
    float hitAt = 0.0f;
} g_sc;
constexpr int kCheckWindowMs = 2400, kCheckSweepMs = 1300;

float CheckNeedle() {
    const int t = (g_now - g_sc.start) % kCheckSweepMs;
    const float f = static_cast<float>(t) / (kCheckSweepMs / 2.0f);
    return f < 1.0f ? f : 2.0f - f;
}

void SkillCheckStart() {
    g_keyCheck = false;
    if (!g_skillCheckOn) { g_sc = SkillCheck{}; return; }
    g_sc = SkillCheck{};
    g_sc.active = true;
    g_sc.start = g_now;
    g_sc.zone = 0.30f + static_cast<float>(g_rng.Range(0, 50)) / 100.0f;
    g_sc.half = 0.075f + 0.015f * static_cast<float>(g_skill[SkTongue]);  // Silver Tongue widens the green
}

// Apply the result to the deal that's already been rolled (stash and earnings are already counted).
void SkillCheckApply(corner::Deal& d) {
    if (d.outcome != corner::Outcome::Sold) return;
    int pct = 0;
    if (g_sc.result == 2) pct = 25;
    else if (g_sc.result == 1) pct = 12;
    else if (g_sc.result == -1) pct = -10;
    long long delta = static_cast<long long>(d.paid) * pct / 100;
    if (delta < 0) delta = std::max<long long>(delta, -g_set.earnings);  // can't take back money already spent
    d.paid += static_cast<int>(delta);
    g_set.earnings += delta;
    if (g_sc.result > 0 && d.snitched && g_rng.Chance(g_sc.result == 2 ? 75 : 50)) d.snitched = false;  // smooth: they relax
}

// Script thread, every frame. Returns true once the check is settled (or there isn't one).
bool SkillCheckStep() {
    if (!g_sc.active) return true;
    if (g_sc.result != 0) return true;
    if (g_keyCheck.exchange(false)) {
        const float n = CheckNeedle();
        const float off = std::fabs(n - g_sc.zone);
        g_sc.hitAt = n;
        g_sc.result = off <= g_sc.half * 0.4f ? 2 : off <= g_sc.half ? 1 : -1;
    } else if (g_now - g_sc.start > kCheckWindowMs) {
        g_sc.result = -2;
    }
    if (g_sc.result != 0) g_sc.shownUntil = g_now + 900;
    return g_sc.result != 0;
}
void SkillCheckEnd() { g_sc.active = false; }
// Every frame: the check and the hand-off bar only live while a buyer is in the hand-off.
void SkillCheckGuard() {
    if (g.buyer.state == BuyerState::Dealing) return;
    if (g_sc.active) g_sc.shownUntil = 0;  // the deal ended early: no result card
    g_sc.active = false;
    if (g_prog.on && g_prog.label == "Making the hand-off") g_prog.on = false;
}

void DrawProgressAndCheck(ui::Backend& b) {
    auto text = [&](const std::string& s, float x, float y, float sc, int f, ui::Color c, ui::Align al = ui::Align::Center) {
        ui::DrawCmd t; t.kind = ui::DrawCmd::Text; t.x = x; t.y = y; t.text = s; t.scale = sc; t.font = f; t.color = c; t.align = al; b.Draw(t);
    };
    // progress bar
    if (g_prog.on) {
        const float f = std::clamp(static_cast<float>(g_now - g_prog.start) / static_cast<float>(std::max(1, g_prog.ms)), 0.0f, 1.0f);
        if (f >= 1.0f && g_now - g_prog.start > g_prog.ms + 250) g_prog.on = false;
        const float w = 0.20f, h = 0.012f, x = 0.5f - w / 2, y = 0.835f;
        text(g_prog.label, 0.5f, y - 0.026f, 0.26f, ui::font::Bold, {255, 255, 255, 240});
        RRect(b, x, y, w, h, h / 2, {20, 20, 26, 220});
        if (f > 0.01f) RRect(b, x, y, w * EaseOut(f) * 0.15f + w * f * 0.85f, h, h / 2, g_prog.color);
        text(Fmt("%d%%", static_cast<int>(f * 100)), x + w + 0.004f, y - 0.006f, 0.22f, ui::font::Regular, {200, 200, 205, 230}, ui::Align::Left);
    }
    // skill check
    const bool show = g_sc.active || g_now < g_sc.shownUntil;
    if (!show || (!g_sc.active && g_sc.result == 0)) return;
    const float w = 0.26f, h = 0.016f, x = 0.5f - w / 2, y = 0.75f;
    RRect(b, x - 0.004f, y - 0.034f, w + 0.008f, h + 0.05f, 0.012f, {12, 12, 16, 215});
    const char* title = g_sc.result == 2 ? "PERFECT HAND-OFF" : g_sc.result == 1 ? "SMOOTH" : g_sc.result == -1 ? "FUMBLED IT" :
                        g_sc.result == -2 ? "HAND-OFF" : "PRESS IN THE GREEN   (D-pad Right / G)";
    const ui::Color tc = g_sc.result > 0 ? ui::Color{134, 239, 172, 255} : g_sc.result == -1 ? ui::Color{248, 113, 113, 255} : ui::Color{255, 255, 255, 255};
    text(title, 0.5f, y - 0.029f, 0.26f, ui::font::Bold, tc);
    RRect(b, x, y, w, h, h / 2, {43, 41, 48, 255});
    const float zl = std::clamp(g_sc.zone - g_sc.half, 0.0f, 1.0f), zr = std::clamp(g_sc.zone + g_sc.half, 0.0f, 1.0f);
    RRect(b, x + w * zl, y, w * (zr - zl), h, h / 2, {34, 197, 94, 230});
    const float pl = std::clamp(g_sc.zone - g_sc.half * 0.4f, 0.0f, 1.0f), pr = std::clamp(g_sc.zone + g_sc.half * 0.4f, 0.0f, 1.0f);
    RRect(b, x + w * pl, y, w * (pr - pl), h, h / 2, {187, 247, 208, 255});
    const float n = g_sc.result != 0 ? g_sc.hitAt : CheckNeedle();
    if (g_sc.result != -2) {
        ui::DrawCmd r; r.kind = ui::DrawCmd::Rect;
        r.x = x + w * n - 0.0015f; r.y = y - 0.006f; r.w = 0.003f; r.h = h + 0.012f;
        r.color = g_sc.result == -1 ? ui::Color{248, 113, 113, 255} : ui::Color{255, 255, 255, 255};
        b.Draw(r);
    }
}

// ---- hot tips ------------------------------------------------------------------------------------------------
// Every 10-15 minutes, one thing you can do. Shuffled, no repeats until all have shown. Waits while a menu is
// open or a deal is going.
const char* const kTips[] = {
    "Aim at anyone (LT / right mouse) to pitch them: sell, put them on your crew, or ask who runs the block.",
    "Gas station clerks sell baggies, soda and candy. Aim at the clerk (LT) to buy.",
    "Every sale needs a baggie, except lean. 100 baggies run $25.",
    "Your inventory: I or F2 on keyboard, R3 + B on controller.",
    "Switch what you're selling with 1-5, or D-pad Left / Right.",
    "Hit the green zone on the hand-off (G / D-pad Right) for a bigger tip. Miss it and they pay less.",
    "Busted with dirty cash? Half of it's gone. Take it to Yaz to wash it: F9 > Money > Yaz.",
    "Stash product at a property before you do anything risky. The stash is safe if you get busted.",
    "Lean: 4 codeine syrup + 2 soda and candy, in the Kitchen at any property you own. 20 cups, no baggies needed.",
    "Pay Boobie on time. Late fees stack up every time you miss.",
    "Big Loc sells codeine syrup and more. More rep with a plug unlocks meth and coke.",
    "Hot spots like malls and the beach pay more, but they bring heat fast.",
    "Heat drops on its own a little each minute. Lay low when it's high.",
    "Carrying too much means more heat and more people trying to jack you. Check Carry Load in F9 > Money > Stash.",
    "Sneaker drops come up in the city. F9 > Flips & Side Hustles > Flips: buy at retail, sell for more.",
    "Start a gang to recruit people and post them on corners. They sell while you're gone.",
    "Own the Mansion and Yaz takes a smaller cut when he washes your money.",
    "A rival dealer on hood turf cuts your prices. Take him out and prices there go up 15% for 10 minutes.",
    "Game missed a gas station or a block? Mark it yourself from F9.",
    "Don't like the map icons? Change them in F9 > Settings > Map Icons.",
    "Merch sells itself from your spots, and it pays in clean money.",
};
constexpr int kTipCount = static_cast<int>(sizeof(kTips) / sizeof(kTips[0]));
int g_tipNextMs = 0;
void TipTick() {
    static int order[kTipCount];
    static int pos = kTipCount;
    if (!g_life.tipsOn || g_set.introStage < 3) return;  // not during Boobie's intro
    if (!g_tipNextMs) { g_tipNextMs = g_now + g_rng.Range(10, 15) * 60000; return; }
    if (g_now < g_tipNextMs) return;
    if ((g_menu && g_menu->IsOpen()) || g_inv.open || g.buyer.state != BuyerState::None || g_sc.active) return;  // later
    if (pos >= kTipCount) {
        for (int i = 0; i < kTipCount; ++i) order[i] = i;
        for (int i = kTipCount - 1; i > 0; --i) std::swap(order[i], order[g_rng.Range(0, i)]);
        pos = 0;
    }
    const char* tip = kTips[order[pos++]];
    if (!WashOn() && (std::strstr(tip, "Yaz") || std::strstr(tip, "clean money"))) return;  // laundering's off: next tick, next tip
    Help(Fmt("~y~HOT TIP~s~~n~%s", tip), 10000);
    g_tipNextMs = g_now + g_rng.Range(10, 15) * 60000;
}
