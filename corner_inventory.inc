// ---- inventory: tile grid, FiveM (qb-inventory) style ------------------------------------------------------
// I or R3 + Circle opens it. Your pockets on the left, the stash of the property you're standing at on the
// right (only you alone when you're not at one, centred). D-pad / arrows move, A / Enter picks a tile up and
// drops it on the other side (moves it all), X / Space opens the item's actions, R3 / Tab switches side,
// B / Backspace / I closes. Slots 1-5 carry a hotbar number like qb-inventory.
// Included after corner_life.inc and StyleMenu(): uses g_kit, kRaw, g_life.propStash, StashQ and the colors.

enum InvKey : unsigned { IkUp = 1, IkDown = 2, IkLeft = 4, IkRight = 8, IkPick = 16, IkMenu = 32, IkSwap = 64, IkClose = 128, IkToggle = 256 };
std::atomic<unsigned> g_invKeys{0};
std::atomic<bool> g_invOpenAtomic{false};  // copy of g_inv.open for the window thread  // OnKey (window thread) ORs keys in; the script thread takes them

constexpr int kInvCols = 5, kInvRows = 4, kInvSlots = kInvCols * kInvRows;
enum class InvKind { Product, Raw, Money };
struct InvItem {
    InvKind kind;
    int id;            // product or raw index
    int count;
    std::string name, abbr;
    ui::Color tint;
};
struct InvState {
    bool open = false;
    int side = 0;          // 0 pockets, 1 property stash
    int cur[2] = {0, 0};   // cursor slot per side
    int held = -1;         // product index picked up, -1 none
    int heldSide = 0;
    bool ctx = false;      // item actions open
    int ctxCur = 0;
    int prop = -1;         // property whose stash is on the right
} g_inv;

ui::Color ProductTint(int p) {
    static const ui::Color k[corner::ProductCount] = {{74, 160, 60, 255}, {139, 92, 246, 255}, {56, 189, 248, 255}, {226, 232, 240, 255}};
    return k[p];
}
const char* ProductAbbr(int p) {
    static const char* k[corner::ProductCount] = {"W", "LN", "ME", "CK"};
    return k[p];
}

int InvProperty() {
    for (int i = 0; i < corner::kPropertyCount; ++i)
        if (g_set.props[i].owned && !corner::kProperties[i].mansion && AtProperty(i)) return i;
    return -1;
}

std::vector<InvItem> InvItems(int side) {
    std::vector<InvItem> v;
    if (side == 0) {
        for (int p = 0; p < corner::ProductCount; ++p)
            if (g_set.stash[p] > 0) v.push_back({InvKind::Product, p, g_set.stash[p], g_set.rules[p].name, ProductAbbr(p), ProductTint(p)});
        static const char* kRawAbbr[kRawCount] = {"LW", "BG", "CT", "SY", "SC", "PK"};
        static const ui::Color kRawTint[kRawCount] = {{101, 163, 13, 255}, {161, 161, 170, 255}, {244, 244, 245, 255},
                                                     {168, 85, 247, 255}, {251, 146, 60, 255}, {234, 179, 8, 255}};
        for (int r = 0; r < kRawCount; ++r)
            if (g_kit.raw[r] > 0) v.push_back({InvKind::Raw, r, g_kit.raw[r], kRaw[r].name, kRawAbbr[r], kRawTint[r]});
        if (g_set.earnings > 0)
            v.push_back({InvKind::Money, 0, static_cast<int>(std::min<long long>(g_set.earnings, 2000000000LL)), "Drug Money", "$", {202, 138, 4, 255}});
    } else if (g_inv.prop >= 0) {
        for (int p = 0; p < corner::ProductCount; ++p)
            if (g_life.propStash[g_inv.prop][p] > 0)
                v.push_back({InvKind::Product, p, g_life.propStash[g_inv.prop][p], g_set.rules[p].name, ProductAbbr(p), ProductTint(p)});
    }
    return v;
}

// Move `units` of product p between your pockets and the stash at g_inv.prop, keeping quality honest.
void InvMove(int p, int fromSide, int units) {
    const int i = g_inv.prop;
    if (i < 0 || !AtProperty(i)) { Help("Walk back to the property to use its stash.", 3000); return; }
    int& from = fromSide == 0 ? g_set.stash[p] : g_life.propStash[i][p];
    int& to = fromSide == 0 ? g_life.propStash[i][p] : g_set.stash[p];
    units = std::min(units, from);
    if (units <= 0) return;
    if (fromSide == 0) MergeQ(g_kit.q[i][p], to, units, Q(g_kit.carryQ[p]));
    else MergeQ(g_kit.carryQ[p], to, units, Q(g_kit.q[i][p]));
    from -= units;
    to += units;
    if (from == 0 && fromSide == 0) g_kit.carryQ[p] = 0;
    Help(Fmt("%s %d %s.", fromSide == 0 ? "Stashed" : "Took", units, g_set.rules[p].name), 2500);
    Changed();
}

void InvSetSelling(int p) {
    if (!corner::Unlocked(g_set, static_cast<corner::Product>(p))) { Help(Fmt("Boobie hasn't put you on %s yet.", g_set.rules[p].name), 3000); return; }
    ReleaseBuyer();
    g.product = static_cast<corner::Product>(p);
    Help(Fmt("Now selling %s (%d on you).", g_set.rules[p].name, g_set.stash[p]), 3000);
    g_dirty = true;
}

void InvOpen(bool on) {
    if (on == g_inv.open) return;
    if (on && g_menu && g_menu->IsOpen()) return;  // F9 menu first
    g_inv.open = on;
    g_invOpenAtomic = on;
    g_inv.held = -1;
    g_inv.ctx = false;
    if (on) {
        g_inv.prop = InvProperty();
        g_inv.side = 0;
    }
}

std::vector<std::string> InvActions(const InvItem& it, int side) {
    std::vector<std::string> a;
    if (it.kind == InvKind::Product) {
        if (side == 0) a.push_back(g.product == it.id ? "Selling This" : "Sell This");
        if (g_inv.prop >= 0) {
            a.push_back(side == 0 ? "Stash All" : "Take All");
            if (it.count > 1) a.push_back(side == 0 ? "Stash Half" : "Take Half");
        }
    }
    a.push_back("Close");
    return a;
}

void InvRunAction(const InvItem& it, int side, const std::string& act) {
    if (act == "Sell This") InvSetSelling(it.id);
    else if (act == "Stash All" || act == "Take All") InvMove(it.id, side, it.count);
    else if (act == "Stash Half" || act == "Take Half") InvMove(it.id, side, it.count / 2);
    g_inv.ctx = false;
}

void HotStep();
void GpsRetry();
// Script thread, every frame while open (and once per frame to catch the open key).
void InvStep() {
    const unsigned k = g_invKeys.exchange(0);
    if (k & IkToggle) InvOpen(!g_inv.open);
    GpsRetry();
    if (!g_inv.open) HotStep();
    if (!g_inv.open) return;
    if (g_menu && g_menu->IsOpen()) { InvOpen(false); return; }  // F9 wins
    const int propWas = g_inv.prop, sideWas = g_inv.side;
    g_inv.prop = InvProperty();
    if (g_inv.prop < 0) g_inv.side = 0;
    if (g_inv.prop != propWas || g_inv.side != sideWas) { g_inv.ctx = false; if (g_inv.prop < 0) g_inv.held = -1; }
    const int sides = g_inv.prop >= 0 ? 2 : 1;
    auto items = InvItems(g_inv.side);
    int& cur = g_inv.cur[g_inv.side];
    if (g_inv.ctx) {
        if (cur >= static_cast<int>(items.size())) { g_inv.ctx = false; return; }
        const auto acts = InvActions(items[cur], g_inv.side);
        if (g_inv.ctxCur >= static_cast<int>(acts.size())) g_inv.ctxCur = static_cast<int>(acts.size()) - 1;
        if (k & IkUp) g_inv.ctxCur = (g_inv.ctxCur + static_cast<int>(acts.size()) - 1) % static_cast<int>(acts.size());
        if (k & IkDown) g_inv.ctxCur = (g_inv.ctxCur + 1) % static_cast<int>(acts.size());
        if (k & IkPick) InvRunAction(items[cur], g_inv.side, acts[g_inv.ctxCur]);
        if (k & (IkClose | IkMenu)) g_inv.ctx = false;
        return;
    }
    if (k & IkClose) {
        if (g_inv.held >= 0) g_inv.held = -1;
        else InvOpen(false);
        return;
    }
    if ((k & IkUp) && cur >= kInvCols) cur -= kInvCols;
    if ((k & IkDown) && cur + kInvCols < kInvSlots) cur += kInvCols;
    if (k & IkLeft) {
        if (cur % kInvCols) --cur;
        else if (g_inv.side == 1) { g_inv.side = 0; g_inv.cur[0] = cur + kInvCols - 1; }  // step across to the facing edge
    } else if (k & IkRight) {
        if (cur % kInvCols != kInvCols - 1) ++cur;
        else if (sides == 2 && g_inv.side == 0) { g_inv.side = 1; g_inv.cur[1] = cur - (kInvCols - 1); }
    }
    if ((k & IkSwap) && sides == 2) g_inv.side ^= 1;
    items = InvItems(g_inv.side);
    const int c = g_inv.cur[g_inv.side];
    const bool onItem = c < static_cast<int>(items.size());
    if (k & IkMenu) {
        if (onItem) { g_inv.ctx = true; g_inv.ctxCur = 0; }
    }
    if (k & IkPick) {
        if (g_inv.held >= 0) {
            if (g_inv.side != g_inv.heldSide) {
                const int have = g_inv.heldSide == 0 ? g_set.stash[g_inv.held] : (g_inv.prop >= 0 ? g_life.propStash[g_inv.prop][g_inv.held] : 0);
                InvMove(g_inv.held, g_inv.heldSide, have);
            }
            g_inv.held = -1;
        } else if (onItem && items[c].kind == InvKind::Product && sides == 2) {
            g_inv.held = items[c].id;
            g_inv.heldSide = g_inv.side;
        } else if (onItem && items[c].kind == InvKind::Product && g_inv.side == 0) {
            InvSetSelling(items[c].id);  // pockets only: A on a product sells it
        }
    }
}

// Every frame while open: the grid, drawn with the overlay's rects and text.

// ---- item icons: little pictures drawn from shapes (the UI layer has no textures/sprites on this build) ------------
// (cx, cy) = icon centre, h = icon height in screen units; x is scaled by 9/16 so shapes keep their proportions.
void DrawItemIcon(ui::Backend& b, const InvItem& it, float cx, float cy, float h, std::uint8_t a) {
    const float k = 9.0f / 16.0f;
    auto R = [&](float x0, float y0, float w0, float h0, ui::Color c) {  // in "icon units": -0.5..0.5 of h
        ui::DrawCmd r; r.kind = ui::DrawCmd::Rect;
        r.x = cx + x0 * h * k; r.y = cy + y0 * h; r.w = w0 * h * k; r.h = h0 * h;
        r.color = {c.r, c.g, c.b, static_cast<std::uint8_t>(c.a * a / 255)};
        b.Draw(r);
    };
    auto baggie = [&](ui::Color fill, ui::Color grain) {
        R(-0.30f, -0.38f, 0.60f, 0.80f, {225, 230, 235, 120});   // clear plastic
        R(-0.30f, -0.38f, 0.60f, 0.07f, {200, 40, 40, 255});      // red zip strip
        R(-0.26f, 0.02f, 0.52f, 0.36f, fill);                     // what's inside
        for (int i = 0; i < 6; ++i)
            R(-0.22f + (i % 3) * 0.16f, 0.07f + (i / 3) * 0.15f, 0.08f, 0.07f, grain);
        R(-0.30f, -0.31f, 0.03f, 0.73f, {255, 255, 255, 90});     // shine
    };
    if (it.kind == InvKind::Money) {
        for (int i = 2; i >= 0; --i) {
            const float o = i * 0.06f;
            R(-0.42f + o, -0.22f + o * 0.5f, 0.78f, 0.40f, {40, static_cast<std::uint8_t>(110 + i * 15), 50, 255});
            R(-0.38f + o, -0.18f + o * 0.5f, 0.70f, 0.32f, {70, static_cast<std::uint8_t>(150 + i * 10), 80, 255});
        }
        R(-0.08f, -0.12f, 0.16f, 0.22f, {30, 90, 40, 255});
        ui::DrawCmd t; t.kind = ui::DrawCmd::Text; t.text = "$"; t.font = ui::font::Bold; t.align = ui::Align::Center;
        t.x = cx; t.y = cy - h * 0.22f; t.scale = h * 9.0f; t.color = {230, 255, 230, a}; b.Draw(t);
        return;
    }
    if (it.kind == InvKind::Product) {
        switch (it.id) {
            case corner::Weed: baggie({70, 140, 40, 255}, {120, 190, 60, 255}); return;
            case corner::Meth: baggie({150, 200, 235, 200}, {200, 235, 255, 255}); return;
            case corner::Coke: baggie({245, 245, 245, 255}, {255, 255, 255, 255}); return;
            case corner::Lean:  // the double cup: white foam, purple on top
                for (int i = 0; i < 8; ++i) {
                    const float y0 = -0.38f + i * 0.095f, hw = 0.30f - i * 0.018f;
                    R(-hw, y0, hw * 2, 0.10f, i == 0 ? ui::Color{170, 70, 220, 255} : ui::Color{245, 245, 240, 255});
                }
                R(-0.32f, -0.40f, 0.64f, 0.04f, {255, 255, 255, 255});   // rim
                R(-0.27f, -0.26f, 0.54f, 0.02f, {210, 210, 205, 255});   // second cup's edge
                R(0.10f, -0.62f, 0.04f, 0.26f, {255, 80, 80, 255});      // straw
                return;
        }
    }
    if (it.kind == InvKind::Raw) {
        switch (it.id) {
            case 0:  // leaf (loose weed)
                R(-0.02f, -0.05f, 0.04f, 0.45f, {60, 110, 30, 255});
                for (int i = 0; i < 5; ++i) {
                    const float w0 = 0.12f + 0.10f * (i < 3 ? i : 4 - i);
                    R(-w0 / 2, -0.40f + i * 0.08f, w0, 0.08f, {101, 163, 13, 255});
                }
                R(-0.36f, -0.12f, 0.30f, 0.08f, {101, 163, 13, 255});
                R(0.06f, -0.12f, 0.30f, 0.08f, {101, 163, 13, 255});
                return;
            case 1:  // empty baggies
                R(-0.36f, -0.30f, 0.40f, 0.55f, {225, 230, 235, 110}); R(-0.36f, -0.30f, 0.40f, 0.06f, {200, 40, 40, 255});
                R(-0.04f, -0.18f, 0.40f, 0.55f, {225, 230, 235, 140}); R(-0.04f, -0.18f, 0.40f, 0.06f, {200, 40, 40, 255});
                return;
            case 2:  // cut: a white pile on a dark plate
                R(-0.40f, 0.22f, 0.80f, 0.08f, {60, 60, 66, 255});
                for (int i = 0; i < 4; ++i) R(-0.32f + i * 0.08f, 0.22f - (i + 1) * 0.09f, 0.64f - i * 0.16f, 0.09f, {244, 244, 245, 255});
                return;
            case 3:  // syrup bottle: amber with a purple label
                R(-0.07f, -0.45f, 0.14f, 0.08f, {240, 240, 240, 255});   // cap
                R(-0.05f, -0.37f, 0.10f, 0.12f, {150, 80, 30, 255});     // neck
                R(-0.20f, -0.25f, 0.40f, 0.68f, {150, 80, 30, 255});     // body
                R(-0.20f, -0.08f, 0.40f, 0.30f, {168, 85, 247, 255});    // label
                R(-0.16f, -0.22f, 0.04f, 0.60f, {255, 255, 255, 60});
                return;
            case 4:  // soda can + candy
                R(-0.34f, -0.36f, 0.34f, 0.72f, {220, 40, 40, 255});
                R(-0.34f, -0.36f, 0.34f, 0.06f, {200, 200, 205, 255});
                R(-0.34f, 0.30f, 0.34f, 0.06f, {200, 200, 205, 255});
                R(0.04f, 0.06f, 0.32f, 0.16f, {251, 146, 60, 255});
                R(0.00f, 0.10f, 0.05f, 0.08f, {251, 146, 60, 255}); R(0.35f, 0.10f, 0.05f, 0.08f, {251, 146, 60, 255});
                return;
            case 5:  // pack: a taped box
                R(-0.36f, -0.26f, 0.72f, 0.56f, {180, 135, 70, 255});
                R(-0.36f, -0.26f, 0.72f, 0.10f, {150, 110, 55, 255});
                R(-0.05f, -0.26f, 0.10f, 0.56f, {234, 179, 8, 255});
                return;
        }
    }
    ui::DrawCmd t; t.kind = ui::DrawCmd::Text; t.text = it.abbr; t.font = ui::font::Display; t.align = ui::Align::Center;
    t.x = cx; t.y = cy - h * 0.3f; t.scale = h * 9.0f; t.color = {it.tint.r, it.tint.g, it.tint.b, a}; b.Draw(t);
}

void DrawInventory(ui::Backend& b) {
    if (!g_inv.open) return;
    auto rect = [&](float x, float y, float w, float h, ui::Color c) {
        ui::DrawCmd r; r.kind = ui::DrawCmd::Rect; r.x = x; r.y = y; r.w = w; r.h = h; r.color = c; b.Draw(r);
    };
    auto text = [&](const std::string& s, float x, float y, float sc, int f, ui::Color c, ui::Align al = ui::Align::Left) {
        ui::DrawCmd t; t.kind = ui::DrawCmd::Text; t.x = x; t.y = y; t.text = s; t.scale = sc; t.font = f; t.color = c; t.align = al; b.Draw(t);
    };
    auto frame = [&](float x, float y, float w, float h, ui::Color c, float t) {
        rect(x, y, w, t, c); rect(x, y + h - t, w, t, c); rect(x, y, t, h, c); rect(x + w - t, y, t, h, c);
    };
    rect(0, 0, 1, 1, {0, 0, 0, 110});  // dim the world
    const ui::Color accent = Light(GangColor(MenuGang()));
    const int sides = g_inv.prop >= 0 ? 2 : 1;
    const float pw = 0.28f, ph = 0.47f, py = 0.5f - ph / 2;
    const float gap = 0.0016f, head = 0.05f;
    for (int s = 0; s < sides; ++s) {
        const float px = sides == 1 ? 0.5f - pw / 2 : (s == 0 ? 0.14f : 1.0f - 0.14f - pw);
        const bool active = g_inv.side == s;
        rect(px, py, pw, ph, {18, 18, 22, 225});
        if (active) frame(px, py, pw, ph, accent, 0.0015f);
        const std::string title = s == 0 ? "POCKETS" : std::string(corner::kProperties[g_inv.prop].name);
        text(ui::FitText(title, pw - 0.09f, 0.34f, ui::font::Bold, g_style), px + 0.01f, py + 0.008f, 0.34f, ui::font::Bold, {255, 255, 255, 255});
        // weight bar: pockets only (the stash has no limit)
        if (s == 0) {
            const int load = CarryLoad(), cap = std::max(1, CarryCap());
            const float f = std::min(1.0f, static_cast<float>(load) / cap);
            const ui::Color bar = f < 0.6f ? ui::Color{155, 216, 128, 255} : f < 0.9f ? ui::Color{255, 186, 71, 255} : ui::Color{179, 38, 30, 255};
            text(Fmt("%d / %d", load, cap), px + pw - 0.01f, py + 0.01f, 0.26f, ui::font::Regular, {200, 200, 205, 255}, ui::Align::Right);
            rect(px + 0.01f, py + 0.038f, pw - 0.02f, 0.005f, {43, 41, 48, 255});
            rect(px + 0.01f, py + 0.038f, (pw - 0.02f) * f, 0.005f, bar);
        } else {
            text("STASH", px + pw - 0.01f, py + 0.01f, 0.26f, ui::font::Regular, {200, 200, 205, 255}, ui::Align::Right);
        }
        const auto items = InvItems(s);
        const float gx = px + 0.006f, gy = py + head;
        const float sw = (pw - 0.012f - gap * (kInvCols - 1)) / kInvCols;
        const float sh = (ph - head - 0.006f - gap * (kInvRows - 1)) / kInvRows;
        for (int i = 0; i < kInvSlots; ++i) {
            const float x = gx + (i % kInvCols) * (sw + gap), y = gy + (i / kInvCols) * (sh + gap);
            const bool sel = active && g_inv.cur[s] == i;
            rect(x, y, sw, sh, sel ? ui::Color{60, 60, 68, 220} : ui::Color{30, 30, 30, 153});
            frame(x, y, sw, sh, sel ? accent : ui::Color{70, 70, 78, 160}, sel ? 0.0014f : 0.0006f);
            if (s == 0 && i < 5) {  // hotbar number
                rect(x, y, 0.011f, 0.019f, {255, 218, 214, 255});
                text(Fmt("%d", i + 1), x + 0.0055f, y + 0.001f, 0.24f, ui::font::Bold, {65, 0, 2, 255}, ui::Align::Center);
            }
            if (i >= static_cast<int>(items.size())) continue;
            const InvItem& it = items[i];
            const bool held = g_inv.held >= 0 && g_inv.heldSide == s && it.kind == InvKind::Product && it.id == g_inv.held;
            // "icon": a tinted badge with the item's short name
            const float iw = sw * 0.46f, ih = sh * 0.40f;
            ui::Color tint = it.tint;
            if (held) tint.a = 90;
            (void)iw;
            DrawItemIcon(b, it, x + sw / 2, y + sh * 0.22f + ih / 2, ih * 1.25f, held ? 90 : 255);
            // count, top right
            const std::string cnt = it.kind == InvKind::Money ? Money(it.count) : Fmt("x%d", it.count);
            text(ui::FitText(cnt, sw - 0.014f, 0.24f, ui::font::Bold, g_style), x + sw - 0.003f, y + 0.002f, 0.24f, ui::font::Bold, {255, 255, 255, 230}, ui::Align::Right);
            // name strip, bottom
            rect(x, y + sh - 0.019f, sw, 0.019f, {0, 0, 0, 150});
            std::string nm = it.name;
            for (char& ch : nm) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
            text(ui::FitText(nm, sw - 0.006f, 0.22f, ui::font::Bold, g_style), x + sw / 2, y + sh - 0.0175f, 0.22f, ui::font::Bold, {235, 235, 240, 255}, ui::Align::Center);
            // selling marker / quality
            if (it.kind == InvKind::Product) {
                const int q = s == 0 ? Q(g_kit.carryQ[it.id]) : Q(g_kit.q[g_inv.prop][it.id]);
                text(Fmt("%d%%", q), x + 0.003f, y + sh - 0.039f, 0.21f, ui::font::Regular, q < 70 ? ui::Color{248, 113, 113, 255} : ui::Color{134, 239, 172, 255});
                if (s == 0 && g.product == it.id) rect(x, y + sh - 0.021f, sw, 0.002f, kGreen);
            }
        }
        // item actions, beside the selected tile
        if (g_inv.ctx && active && g_inv.cur[s] < static_cast<int>(items.size())) {
            const int i = g_inv.cur[s];
            const auto acts = InvActions(items[i], s);
            const float mw = 0.085f, rowH = 0.024f;
            const float x = gx + (i % kInvCols) * (sw + gap) + sw * 0.6f;
            const float ty = gy + (i / kInvCols) * (sh + gap);
            const float y = i / kInvCols >= 2 ? ty + sh * 0.7f - rowH * acts.size() : ty + sh * 0.3f;
            rect(x, y, mw, rowH * acts.size(), {12, 12, 16, 245});
            frame(x, y, mw, rowH * acts.size(), accent, 0.001f);
            for (std::size_t a = 0; a < acts.size(); ++a) {
                if (static_cast<int>(a) == g_inv.ctxCur) rect(x, y + a * rowH, mw, rowH, Mix(GangColor(MenuGang()), 80, 235));
                text(acts[a], x + 0.006f, y + a * rowH + 0.003f, 0.26f, ui::font::Regular, {255, 255, 255, 255});
            }
        }
    }
    // the selected item's line, and the controls
    const auto items = InvItems(g_inv.side);
    const int c = g_inv.cur[g_inv.side];
    std::string info = c < static_cast<int>(items.size()) ? items[c].name : std::string("Empty slot");
    if (c < static_cast<int>(items.size()) && items[c].kind == InvKind::Raw) info += Fmt("  -  %s", kRaw[items[c].id].unit);
    if (g_inv.held >= 0) info = Fmt("Holding %s: put it on the other side with A", g_set.rules[g_inv.held].name);
    text(info, 0.5f, py + ph + 0.012f, 0.3f, ui::font::Bold, {255, 255, 255, 255}, ui::Align::Center);
    text(sides == 2 ? "D-pad move   A pick up / drop   X actions   R3 switch side   B close"
                    : "D-pad move   A sell this   X actions   B close   (stand at your property for its stash)",
         0.5f, py + ph + 0.038f, 0.25f, ui::font::Regular, {200, 200, 205, 255}, ui::Align::Center);
}

// Controller, from PollPad (pressed = new this frame, fire = D-pad with repeat). True: the pad is ours.
bool InvPad(unsigned short pressed, unsigned short fire) {
    if (!g_inv.open) return false;
    unsigned k = 0;
    if (fire & 0x0001) k |= IkUp;
    if (fire & 0x0002) k |= IkDown;
    if (fire & 0x0004) k |= IkLeft;
    if (fire & 0x0008) k |= IkRight;
    if (pressed & 0x1000) k |= IkPick;
    if (pressed & 0x4000) k |= IkMenu;
    if (pressed & 0x2000) k |= IkClose;
    if (pressed & 0x0200) k |= IkSwap;
    g_invKeys |= k;
    return true;
}

// Keyboard, from OnKey (window thread). True: the key was the inventory's.
bool InvKey(std::uint32_t vk, bool first) {
    if (vk == 0x49 && first) { g_invKeys |= IkToggle; return true; }  // I (F2 is the Trap Phone now)
    if (!g_invOpenAtomic) return false;
    unsigned k = 0;
    switch (vk) {
        case VK_UP: k = IkUp; break;
        case VK_DOWN: k = IkDown; break;
        case VK_LEFT: k = IkLeft; break;
        case VK_RIGHT: k = IkRight; break;
        case VK_RETURN: k = first ? IkPick : 0; break;
        case VK_SPACE: k = first ? IkMenu : 0; break;
        case VK_TAB: k = first ? IkSwap : 0; break;
        case VK_BACK: k = first ? IkClose : 0; break;
        default: return false;
    }
    g_invKeys |= k;
    return true;
}

// Use what's in a hotbar slot: press its number again (keyboard) or D-pad Down (pad).
void HotUse(const InvItem& it) {
    if (it.kind == InvKind::Product) {
        if (g.product != it.id) InvSetSelling(it.id);
        else Help(Fmt("Selling %s. %d on you.", it.name.c_str(), it.count), 2000);
        return;
    }
    if (it.kind == InvKind::Money) {
        Help(WashOn() ? Fmt("Dirty cash %s~n~Clean money %s", Money(g_set.earnings).c_str(), Money(CleanMoney()).c_str())
                      : Fmt("Drug money %s", Money(g_set.earnings).c_str()), 3000);
        return;
    }
    if (it.id == 4) {  // Soda and Candy: snack for health
        if (!Valid(g_me) || !Has("GET_ENTITY_HEALTH") || !Has("SET_ENTITY_HEALTH")) return Help("Can't eat right now.", 1500);
        const int hp = A::GET_ENTITY_HEALTH(g_me);
        const int mx = Has("GET_ENTITY_MAX_HEALTH") ? A::GET_ENTITY_MAX_HEALTH(g_me, false) : 200;
        if (hp <= 0) return;
        if (mx > 0 && hp >= mx) return Help("You're not hungry.", 1500);
        const int add = std::max(25, mx / 4);
        A::SET_ENTITY_HEALTH(g_me, mx > 0 ? std::min(mx, hp + add) : hp + add, Ref{}, false, false);
        --g_kit.raw[4];
        LifeSave();  // the kitchen lives in the life file
        Help(Fmt("Soda and candy. +%d health. %d left.", add, g_kit.raw[4]), 2000);
        return;
    }
    Help(Fmt("%s: %d %s. Used for cooking at a property (F9 > Real Estate).", it.name.c_str(), it.count, kRaw[it.id].unit), 2500);
}

// ---- hotbar: pocket slots 1-5 along the bottom of the screen ----------------------------------------------------
// 1-5 on the keyboard or D-pad Left/Right (not aiming) switch slots; landing on a product makes it what you sell.
// Bright for a few seconds after a change, then it fades back so it doesn't sit over the game.
int g_hotSel = 0;
int g_hotShownMs = -100000;
// ---- guns: learned as you hold them (this build has no weapon name list), cycled with 6 / D-pad Up ----------
std::vector<std::uint32_t> g_guns;   // every gun seen in your hands this session
std::uint32_t g_fists = 0x5595784Fu;           // what "current weapon" reads with nothing out
int g_gunAt = -1;
std::uint32_t CurrentWeapon() {
    if (!Valid(g_me) || !Has("GET_CURRENT_PED_WEAPON")) return 0;
    std::uint64_t h = 0;  // Hash*: a full 8-byte cell, in case the game writes one
    A::GET_CURRENT_PED_WEAPON(g_me, reinterpret_cast<std::uint64_t>(&h), 0, true);
    return static_cast<std::uint32_t>(h);
}
void GunLearn() {  // a few times a second
    static int next = 0;
    if (g_now < next) return;
    next = g_now + 250;
    const std::uint32_t h = CurrentWeapon();
    if (!h) return;
    constexpr std::uint32_t kUnarmed = 0x5595784Fu;  // "Unarmed" in the weapon table
    // IS_PED_ARMED lagged once and called the Duke 1922 "unarmed"; the hash itself is the truth.
    const bool armed = h != kUnarmed && (!Has("IS_PED_ARMED") || A::IS_PED_ARMED(g_me, 6) || g_fists == kUnarmed);
    if (!armed) { if (g_fists != h) { g_fists = h; Log(Fmt("corner: unarmed weapon hash 0x%08X", h).c_str()); } return; }
    for (std::size_t i = 0; i < g_guns.size(); ++i) if (g_guns[i] == h) { g_gunAt = static_cast<int>(i); return; }
    g_guns.push_back(h);
    g_gunAt = static_cast<int>(g_guns.size()) - 1;
    Log(Fmt("corner: learned gun 0x%08X (%d known)", h, static_cast<int>(g_guns.size())).c_str());
}
void GunNext() {
    if (!Valid(g_me) || !Has("SET_CURRENT_PED_WEAPON")) return;
    if (Has("HAS_PED_GOT_WEAPON")) {  // drop guns you no longer carry (unless the check says you have none at all: then don't trust it)
        std::vector<std::uint32_t> keep;
        for (std::uint32_t h : g_guns) if (A::HAS_PED_GOT_WEAPON(g_me, h, 0, false)) keep.push_back(h);
        if (!keep.empty()) g_guns = keep;
    }
    if (g_guns.empty()) { Help("No guns learned yet. Pull each gun out once with the weapon wheel and the mod remembers it.", 4000); return; }
    const int n = static_cast<int>(g_guns.size());
    const std::uint32_t cur = CurrentWeapon();
    int at = -1;
    for (int i = 0; i < n; ++i) if (g_guns[i] == cur) at = i;
    // cycle: gun 1 .. gun n, then fists (if known), then gun 1 again
    if (at == n - 1 && g_fists) {
        A::SET_CURRENT_PED_WEAPON(g_me, g_fists, true, 0, false, false, 0);
        Help("Fists", 1200);
        return;
    }
    const int to = (at + 1) % n;
    A::SET_CURRENT_PED_WEAPON(g_me, g_guns[to], true, 0, false, false, 0);
    g_gunAt = to;
    Help(Fmt("Gun %d of %d", to + 1, n), 1200);
}

// ---- item watch: every change to the game's own drug, bag and cash items goes to corner_discover.log ----
// so pickups (a weed bag going into a duffel, bricks, lean) show up with their item ids.
void ItemWatch() {
    static int next = 0;
    if (g_now < next || !g_discoverOn || !Valid(g_me)) return;
    next = g_now + 1000;
    if (!Has("_INVENTORY_GET_INVENTORY_ID_FROM_PED") || !Has("_INVENTORY_GET_INVENTORY_ITEM_COUNT_WITH_ITEMID")) return;
    struct W { std::uint32_t hash; const char* name; };
    static const W kWatch[] = {
        {0xBEFB879Fu, "Weed"}, {0xA1DE5A95u, "Joint"}, {0xE60D02F5u, "Cocaine"}, {0x86C4F67Du, "Coke Baggie"},
        {0xC4068DE5u, "Half Brick Cocaine"}, {0x446B2FFDu, "Crystal"}, {0x2344AD8Cu, "Purple Drank"},
        {0x8F9D8CFAu, "Pills"}, {0xF7E34C21u, "Molly"}, {0xED5FEE9Fu, "Ecstasy"}, {0x49128045u, "Stash Bag of Narcotics"},
        {0x09B0EC87u, "Bag of Drugs"}, {0x65BBF8FBu, "Bag (duffel)"}, {0x2EE67FFCu, "Backpack"}, {0x8C703474u, "Stash Bag"},
        {kItemCash, "Cash"}};
    constexpr int kN = static_cast<int>(sizeof(kWatch) / sizeof(kWatch[0]));
    static int last[kN];
    static bool primed = false;
    const int inv = A::_INVENTORY_GET_INVENTORY_ID_FROM_PED(g_me);
    for (int i = 0; i < kN; ++i) {
        const int c = A::_INVENTORY_GET_INVENTORY_ITEM_COUNT_WITH_ITEMID(inv, kWatch[i].hash, false);
        if (primed && c != last[i])
            Discover(Fmt("ITEM  %s (0x%08X) %d -> %d (%+d)%s", kWatch[i].name, kWatch[i].hash, last[i], c, c - last[i],
                         g.buyer.state != BuyerState::None ? "  [during a sale]" : ""));
        last[i] = c;
    }
    if (!primed) {
        std::string all = "ITEM  start:";
        for (int i = 0; i < kN; ++i) if (last[i] > 0) all += Fmt(" %s=%d", kWatch[i].name, last[i]);
        Discover(all);
    }
    primed = true;
}

void HotStep() {
    if (g_phoneKey.exchange(false)) IPhoneToggle();  // D-pad Left: the trap phone
    const int k = g_hotKey.exchange(0);
    GunLearn();
    ItemWatch();
    if (k == 300) { if (g.buyer.state == BuyerState::None) GunNext(); return; }
    const auto items = InvItems(0);
    if (k == 400 || k == 500) {  // D-pad shortcuts (hotbar hidden)
        if (g.buyer.state != BuyerState::None) { Help("Finish this deal first.", 1500); return; }
        if (k == 500) {
            for (const InvItem& it : InvItems(0)) if (it.kind != InvKind::Product && it.kind != InvKind::Money && it.id == 4) { HotUse(it); return; }
            Help("No soda and candy on you. Any gas station clerk sells it.", 2500);
            return;
        }
        std::vector<int> prods;
        for (const InvItem& it : InvItems(0)) if (it.kind == InvKind::Product && it.count > 0) prods.push_back(it.id);
        if (prods.empty()) { Help("Nothing to sell. Re-up first.", 2000); return; }
        std::size_t at = 0;
        for (std::size_t i = 0; i < prods.size(); ++i) if (prods[i] == g.product) at = i + 1;
        const int to = prods[at % prods.size()];
        if (to == g.product && prods.size() == 1) { Help("That's the only product you're holding.", 1500); return; }
        InvSetSelling(to);
        return;
    }
    const int n = std::min(5, static_cast<int>(items.size()));
    // follow the product you're selling when it changes some other way
    static int lastProduct = -1;
    if (g.product != lastProduct) { lastProduct = g.product; g_hotShownMs = g_now; }
    for (int i = 0; i < n; ++i)  // slots shift when something sells out: keep the highlight on what you sell
        if (items[i].kind == InvKind::Product && items[i].id == g.product &&
            !(items[std::min(g_hotSel, std::max(n - 1, 0))].kind != InvKind::Product && g_now - g_hotShownMs < 4000))
            g_hotSel = i;
    if (!k) return;
    if (g.buyer.state != BuyerState::None) { Help("Finish this deal first.", 1500); return; }
    g_hotShownMs = g_now;
    if (n == 0) { Help("Hotbar's empty. Re-up first.", 2000); return; }
    if (k == 200) { if (g_hotSel < n) HotUse(items[g_hotSel]); return; }  // use the highlighted slot
    if (k >= 1 && k <= 5 && k - 1 == g_hotSel && k - 1 < n) { HotUse(items[g_hotSel]); return; }  // same number again
    int next = g_hotSel;
    if (k == -1) next = (g_hotSel + n - 1) % n;
    else if (k == 100) next = (g_hotSel + 1) % n;
    else if (k >= 1 && k <= 5) next = k - 1;
    if (next >= n) { Help(Fmt("Slot %d is empty.", next + 1), 1500); return; }
    g_hotSel = next;
    if (items[next].kind == InvKind::Product && items[next].id != g.product) {
        InvSetSelling(items[next].id);
        lastProduct = g.product;
    }
}

void DrawHotbar(ui::Backend& b) {
    const auto items = InvItems(0);
    const int age = g_now - g_hotShownMs;
    const int fade = age < 4000 ? 255 : age < 4600 ? 255 - (age - 4000) * 135 / 600 : 120;
    auto A8 = [fade](int a) { return static_cast<std::uint8_t>(a * fade / 255); };
    const float sw = 0.042f, sh = 0.068f, gap = 0.004f;
    const float total = 5 * sw + 4 * gap, x0 = 0.5f - total / 2, y0 = 0.885f;
    const ui::Color accent = Light(GangColor(MenuGang()));
    for (int i = 0; i < 5; ++i) {
        const float x = x0 + i * (sw + gap);
        const bool sel = i == g_hotSel && i < static_cast<int>(items.size());
        ui::DrawCmd r; r.kind = ui::DrawCmd::Rect;
        r.x = x; r.y = y0; r.w = sw; r.h = sh; r.color = {20, 20, 24, A8(sel ? 225 : 170)};
        b.Draw(r);
        const ui::Color edge = sel ? accent : ui::Color{80, 80, 88, 200};
        const float th = sel ? 0.0016f : 0.0006f;
        r.color = {edge.r, edge.g, edge.b, A8(edge.a)};
        r.h = th; b.Draw(r);
        r.y = y0 + sh - th; b.Draw(r);
        r.y = y0; r.w = th * 0.6f; r.h = sh; b.Draw(r);
        r.x = x + sw - th * 0.6f; b.Draw(r);
        ui::DrawCmd t; t.kind = ui::DrawCmd::Text;
        // slot number
        r.x = x; r.y = y0; r.w = 0.010f; r.h = 0.017f; r.color = {255, 218, 214, A8(255)}; b.Draw(r);
        t.x = x + 0.005f; t.y = y0 + 0.0005f; t.scale = 0.22f; t.font = ui::font::Bold; t.align = ui::Align::Center;
        t.text = Fmt("%d", i + 1); t.color = {65, 0, 2, A8(255)}; b.Draw(t);
        if (i >= static_cast<int>(items.size())) continue;
        const InvItem& it = items[i];
        DrawItemIcon(b, it, x + sw / 2, y0 + sh * 0.48f, sh * 0.52f, A8(255));
        t.x = x + sw - 0.003f; t.y = y0 + 0.001f; t.scale = 0.21f; t.font = ui::font::Bold; t.align = ui::Align::Right;
        t.text = ui::FitText(it.kind == InvKind::Money ? Money(it.count) : Fmt("x%d", it.count), sw - 0.012f, 0.21f, ui::font::Bold, g_style);
        t.color = {255, 255, 255, A8(235)}; b.Draw(t);
        std::string nm = it.name;
        for (char& ch : nm) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
        r.x = x; r.y = y0 + sh - 0.017f; r.w = sw; r.h = 0.017f; r.color = {0, 0, 0, A8(150)}; b.Draw(r);
        t.x = x + sw / 2; t.y = y0 + sh - 0.0165f; t.scale = 0.19f; t.font = ui::font::Bold; t.align = ui::Align::Center;
        t.text = ui::FitText(nm, sw - 0.004f, 0.19f, ui::font::Bold, g_style); t.color = {235, 235, 240, A8(255)}; b.Draw(t);
        if (it.kind == InvKind::Product && it.id == g.product) {  // what you're selling
            r.x = x; r.y = y0 + sh - 0.019f; r.w = sw; r.h = 0.002f; r.color = {kGreen.r, kGreen.g, kGreen.b, A8(255)}; b.Draw(r);
        }
    }
    ui::DrawCmd t; t.kind = ui::DrawCmd::Text;
    t.text = Caps("1-5 / D-pad L R  pick    again / D-pad Down  use    6 / D-pad Up  gun");
    t.scale = 0.24f * HS(); t.font = ui::font::Bold; t.align = ui::Align::Center; t.color = {245, 245, 250, A8(255)};
    {   // dark backing so the keys read on grass, sky or snow
        const float tw = ui::TextWidth(t.text, t.scale, t.font, g_style) + 0.016f, th = t.scale * g_style.textHeight + 0.006f;
        ui::DrawCmd bg; bg.kind = ui::DrawCmd::Rect;
        bg.x = 0.5f - tw / 2; bg.y = y0 + sh + 0.002f; bg.w = tw; bg.h = th; bg.color = {0, 0, 0, A8(170)}; b.Draw(bg);
    }
    t.x = 0.5f; t.y = y0 + sh + 0.004f;
    b.Draw(t);
}

// ---- test helpers (Settings > Testing) ----------------------------------------------------------------
// Fill Inventory: 100 of every product, 50 of every raw (crafting), $50k drug money, and the game's own
// drug and bag items (hashes from Larp's trainer item list) so crafting and selling can be tested at once.
void FillInventory() {
    for (int p = 0; p < corner::ProductCount; ++p) g_set.stash[p] += 100;
    for (int r = 0; r < kRawCount; ++r) g_kit.raw[r] += 50;
    g_set.earnings += 50000;
    struct GameItem { std::uint32_t hash; int count; };
    static const GameItem kItems[] = {
        {0xBEFB879Fu, 10},  // Weed
        {0xA1DE5A95u, 10},  // Joint
        {0xE60D02F5u, 10},  // Cocaine
        {0x86C4F67Du, 10},  // Coke Baggie
        {0xC4068DE5u, 2},   // Half Brick Cocaine
        {0x446B2FFDu, 10},  // Crystal
        {0x2344AD8Cu, 10},  // Purple Drank (lean)
        {0x8F9D8CFAu, 10},  // Pills (promethazine stand-in)
        {0xF7E34C21u, 10},  // Molly
        {0xED5FEE9Fu, 10},  // Ecstasy
        {0x49128045u, 2},   // Stash Bag of Narcotics
        {0x09B0EC87u, 2},   // Bag of Drugs
        {0x65BBF8FBu, 1},   // Bag (duffel)
        {0x2EE67FFCu, 1},   // Backpack
        {0x8C703474u, 1},   // Stash Bag
    };
    int ok = 0;
    if (Valid(g_me))
        for (const GameItem& it : kItems) ok += GiveGameItem(g_me, it.hash, it.count) == SHVI_OK;
    g_saveDue = true;
    LifeSave();
    Changed();
    Help(Fmt("~g~Inventory filled.~s~ +100 of each product, +50 of each raw, +$50,000.~n~Game items: %d of %d given (see shvi.log).",
             ok, static_cast<int>(sizeof(kItems) / sizeof(kItems[0]))), 6000);
}

// Prop Test: each deal prop goes in your hand for 2.5 s, one after another. shvi.log says made / not made.
int g_propTestAt = -1, g_propTestMs = 0, g_propTestId = 0;
void PropTestStart() {
    g_propsOff = false;  // give spawning another chance
    g_propTestAt = 0;
    g_propTestMs = 0;
    Help("Prop test: 10 props, one at a time in your right hand. Results in shvi.log.", 4000);
}
void PropTestStep() {
    if (g_propTestAt < 0 || g_now < g_propTestMs) return;
    if (g_propTestId) DropProp(g_propTestId, 0);
    g_propTestId = 0;
    constexpr int n = static_cast<int>(sizeof(kPropTest) / sizeof(kPropTest[0]));
    if (g_propTestAt >= n) { g_propTestAt = -1; Help("Prop test done.", 2000); return; }
    g_propTestId = HoldProp(kPropTest[g_propTestAt], g_me);
    Help(Fmt("Prop %d of %d", g_propTestAt + 1, n), 2000);
    ++g_propTestAt;
    g_propTestMs = g_now + 2500;
}
