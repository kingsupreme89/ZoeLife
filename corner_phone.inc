// ---- phone: texts slide up at the bottom right on a little phone, like a chat thread --------------------------
// The game's own feed / phone notifications can't be posted from script on this build, so the mod draws its own.
// Included right before DrawHud (after ToastLines). Rounded shapes are built from rects; everything eases.

constexpr float kAspect = 9.0f / 16.0f;  // screen units: x is wider than y

float EaseOut(float t) { t = t < 0 ? 0 : t > 1 ? 1 : t; const float u = 1 - t; return 1 - u * u * u; }

// A rounded rectangle from non-overlapping rects (so see-through colors don't double up at the seams).
void RRect(ui::Backend& b, float x, float y, float w, float h, float ry, ui::Color c) {
    ry = std::min(ry, h / 2);
    float rx = std::min(ry * kAspect, w / 2);
    ui::DrawCmd r; r.kind = ui::DrawCmd::Rect; r.color = c;
    auto rect = [&](float rx0, float ry0, float rw, float rh) { if (rw > 0 && rh > 0) { r.x = rx0; r.y = ry0; r.w = rw; r.h = rh; b.Draw(r); } };
    rect(x + rx, y, w - 2 * rx, h);              // middle column, full height
    rect(x, y + ry, rx, h - 2 * ry);             // left column
    rect(x + w - rx, y + ry, rx, h - 2 * ry);    // right column
    const int kSteps = std::clamp(static_cast<int>(ry * 1080.0f / 2.0f), 1, 12);  // strips per corner: smooth on big ones
    const float sh = ry / kSteps;
    for (int i = 0; i < kSteps; ++i) {
        const float d = 1.0f - (i + 0.5f) / kSteps;          // distance from the corner's center, 0..1
        const float hw = std::sqrt(std::max(0.0f, 1 - d * d)) * rx;
        rect(x + rx - hw, y + i * sh, hw, sh);                          // top left
        rect(x + w - rx, y + i * sh, hw, sh);                           // top right
        rect(x + rx - hw, y + h - (i + 1) * sh, hw, sh);                // bottom left
        rect(x + w - rx, y + h - (i + 1) * sh, hw, sh);                 // bottom right
    }
}

ui::Color SenderColor(const std::string& s) {
    static const ui::Color k[] = {{52, 199, 89, 255}, {10, 132, 255, 255}, {255, 159, 10, 255}, {191, 90, 242, 255}, {255, 69, 58, 255}, {100, 210, 255, 255}};
    unsigned h = 0;
    for (char ch : s) h = h * 31u + static_cast<unsigned char>(ch);
    return k[h % (sizeof(k) / sizeof(k[0]))];
}

// Draws the phone if it's out and moves *bottom up above it. right = the right edge to line up with.
void DrawPhone(ui::Backend& b, float right, float* bottom) {
    const ULONGLONG now = GetTickCount64();
    static ULONGLONG last = now;
    const float dt = static_cast<float>(std::min<ULONGLONG>(now - last, 100)) / 1000.0f;
    last = now;
    const bool want = now < g_phoneHideAt && !g_phoneMsgs.empty();
    g_phoneP += (want ? dt / 0.38f : -dt / 0.32f);  // ~0.4 s up, ~0.3 s away
    g_phoneP = std::clamp(g_phoneP, 0.0f, 1.0f);
    if (g_phoneP <= 0.0f) { if (!want) g_phoneMsgs.clear(); return; }
    const float e = EaseOut(g_phoneP);

    // iPhone 17 proportions (19.5:9) and look: titanium band, thin black bezel, Dynamic Island.
    // Grows with Settings > Text Size (up to 20%) so the texts inside stay readable.
    const float ph = 0.44f * std::clamp(TS(), 1.0f, 1.2f), pw = ph * (1080.0f / 1920.0f) / 2.10f;
    const float yUp = 0.975f - ph, yDown = 1.03f;
    float x = right - pw;
    const float y = yDown + (yUp - yDown) * e;
    const ULONGLONG buzz = now - g_phoneBuzzAt;  // a little buzz when a text lands
    if (buzz < 300) x += std::sin(static_cast<float>(buzz) * 0.09f) * 0.0022f * (1.0f - static_cast<float>(buzz) / 300.0f);

    auto text = [&](const std::string& s, float tx, float ty, float sc, int f, ui::Color c, ui::Align al = ui::Align::Left) {
        ui::DrawCmd t; t.kind = ui::DrawCmd::Text; t.x = tx; t.y = ty; t.text = s; t.scale = sc; t.font = f; t.color = c; t.align = al; b.Draw(t);
    };
    auto bar = [&](float rx, float ry, float rw, float rh, ui::Color c) {
        ui::DrawCmd r; r.kind = ui::DrawCmd::Rect; r.x = rx; r.y = ry; r.w = rw; r.h = rh; r.color = c; b.Draw(r);
    };
    const float R = 0.036f;  // corner radius (y units)
    // side buttons, drawn first so the band covers their inner edge
    const float bw0 = 0.0016f;
    RRect(b, x - bw0, y + ph * 0.17f, bw0 * 2, ph * 0.05f, 0.002f, {150, 150, 158, 255});   // action button
    RRect(b, x - bw0, y + ph * 0.25f, bw0 * 2, ph * 0.09f, 0.002f, {150, 150, 158, 255});   // volume up
    RRect(b, x - bw0, y + ph * 0.36f, bw0 * 2, ph * 0.09f, 0.002f, {150, 150, 158, 255});   // volume down
    RRect(b, x + pw - bw0, y + ph * 0.27f, bw0 * 2, ph * 0.13f, 0.002f, {150, 150, 158, 255});  // side button
    RRect(b, x + pw - bw0, y + ph * 0.56f, bw0 * 2, ph * 0.07f, 0.002f, {110, 110, 118, 255});  // camera control
    // titanium band: light edge, darker body, then the glass
    RRect(b, x - 0.0012f, y - 0.0022f, pw + 0.0024f, ph + 0.0044f, R + 0.002f, {178, 178, 186, 255});
    RRect(b, x, y, pw, ph, R, {92, 92, 100, 255});
    RRect(b, x + 0.0009f, y + 0.0016f, pw - 0.0018f, ph - 0.0032f, R - 0.0015f, {6, 6, 8, 255});  // bezel
    const float sx = x + 0.0035f, sy = y + 0.0062f, sw = pw - 0.007f, shh = ph - 0.0124f;
    RRect(b, sx, sy, sw, shh, R - 0.005f, {0, 0, 0, 255});  // OLED black
    // status bar: real clock left of the island, signal / 5G / battery right of it
    SYSTEMTIME st; GetLocalTime(&st);
    text(Fmt("%d:%02d", st.wHour % 12 == 0 ? 12 : st.wHour % 12, st.wMinute), sx + sw * 0.20f, sy + 0.0085f, 0.22f, ui::font::Bold,
         {255, 255, 255, 255}, ui::Align::Center);
    {
        const float bx = sx + sw * 0.66f;
        for (int i = 0; i < 4; ++i) { const float h = 0.0035f + i * 0.0018f; bar(bx + i * 0.0019f, sy + 0.0195f - h, 0.0013f, h, {255, 255, 255, 255}); }
        text("5G", bx + 0.0095f, sy + 0.0095f, 0.17f, ui::font::Bold, {255, 255, 255, 255});
        const float tx = sx + sw * 0.86f;
        RRect(b, tx, sy + 0.0115f, 0.0105f, 0.0085f, 0.0026f, {120, 120, 126, 255});
        RRect(b, tx + 0.0006f, sy + 0.0124f, 0.0080f, 0.0067f, 0.0020f, {255, 255, 255, 255});
        bar(tx + 0.0107f, sy + 0.0142f, 0.0007f, 0.003f, {120, 120, 126, 255});
    }
    // Dynamic Island
    RRect(b, x + pw / 2 - 0.0185f, sy + 0.0075f, 0.037f, 0.0165f, 0.00825f, {0, 0, 0, 255});
    RRect(b, x + pw / 2 + 0.0105f, sy + 0.0118f, 0.0046f, 0.0080f, 0.0040f, {18, 22, 34, 255});  // camera lens
    // header: frosted bar, back chevron, avatar, name
    const PhoneMsg& top = g_phoneMsgs.back();
    bar(sx, sy + 0.030f, sw, 0.078f, {22, 22, 24, 240});
    text("<", sx + 0.008f, sy + 0.042f, 0.36f, ui::font::Regular, {10, 132, 255, 255});
    const float avH = 0.034f, avW = avH * kAspect;
    const ui::Color ac = SenderColor(top.sender);
    RRect(b, sx + sw / 2 - avW / 2, sy + 0.035f, avW, avH, avH / 2, {static_cast<std::uint8_t>(ac.r * 3 / 4), static_cast<std::uint8_t>(ac.g * 3 / 4), static_cast<std::uint8_t>(ac.b * 3 / 4), 255});
    RRect(b, sx + sw / 2 - avW / 2 + 0.0008f, sy + 0.0355f, avW - 0.0016f, avH - 0.003f, avH / 2 - 0.0015f, ac);
    text(top.sender.empty() ? "?" : top.sender.substr(0, 1), sx + sw / 2, sy + 0.0395f, 0.32f, ui::font::Bold, {255, 255, 255, 255}, ui::Align::Center);
    text(ui::FitText(top.sender + " >", sw - 0.02f, 0.20f, ui::font::Regular, g_style), sx + sw / 2, sy + 0.0735f, 0.20f, ui::font::Regular,
         {235, 235, 240, 255}, ui::Align::Center);
    bar(sx, sy + 0.108f, sw, 0.0008f, {255, 255, 255, 28});
    text(Fmt("iMessage  -  Today %d:%02d", st.wHour % 12 == 0 ? 12 : st.wHour % 12, st.wMinute), sx + sw / 2, sy + 0.113f, 0.16f,
         ui::font::Regular, {142, 142, 147, 255}, ui::Align::Center);
    // the thread: newest at the bottom, older ones pushed up; the newest pops in
    const float areaTop = sy + 0.128f, inputY = sy + shh - 0.044f;
    float cy = inputY - 0.008f;
    const float bsc = 0.25f * TS(), bubMax = sw - 0.024f, bp = 0.0065f, lh = bsc * 0.0760f;  // Text Size scales the texts (0.325 at the default 130%)
    const bool many = [&] { for (const auto& m : g_phoneMsgs) if (m.sender != top.sender) return true; return false; }();
    for (auto it = g_phoneMsgs.rbegin(); it != g_phoneMsgs.rend(); ++it) {
        const float inner = bubMax - 2 * bp * kAspect * 1.8f;
        if (it->tw < 0) {  // wrap once, not every frame
            ui::Color dummy{};
            it->lines = ToastLines(it->body, inner, bsc, &dummy);
            if (it->lines.size() > 6) { it->lines.resize(6); it->lines.back() += "..."; }
            it->tw = 0;
            for (auto& l : it->lines) {
                l = ui::FitText(l, inner, bsc, ui::font::Regular, g_style);  // long words can't spill out
                it->tw = std::max(it->tw, ui::TextWidth(l, bsc, ui::font::Regular, g_style));
            }
        }
        const auto& lines = it->lines;
        const float tw = it->tw;
        const float bw = std::min(bubMax, tw + 2 * bp * kAspect * 1.8f), bh = static_cast<float>(lines.size()) * lh + 2 * bp;
        const float age = static_cast<float>(now - it->at);
        const float pop = EaseOut(age / 260.0f);  // slide up + fade in
        const auto a8 = static_cast<std::uint8_t>(255 * pop);
        const float byL = cy - bh;  // layout spot; the pop offset is only drawn
        if (byL < areaTop + (many ? 0.016f : 0.0f)) break;  // no room for older ones
        const float by = byL + (1.0f - pop) * 0.014f;
        const float bx = sx + 0.010f;
        RRect(b, bx, by, bw, bh, 0.0145f, {38, 38, 41, a8});  // iMessage grey
        if (it == g_phoneMsgs.rbegin()) {  // tail on the newest bubble
            RRect(b, bx - 0.0016f, by + bh - 0.0095f, 0.0055f, 0.0095f, 0.0045f, {38, 38, 41, a8});
            RRect(b, bx - 0.0042f, by + bh - 0.0078f, 0.0030f, 0.0080f, 0.0040f, {0, 0, 0, 255});
        }
        for (std::size_t i = 0; i < lines.size(); ++i)
            text(lines[i], bx + bp * kAspect * 1.8f, by + bp - 0.002f + static_cast<float>(i) * lh, bsc, ui::font::Regular, {245, 245, 250, a8});
        cy = byL - 0.006f;
        if (many) {
            const ui::Color sc = SenderColor(it->sender);
            text(it->sender, bx + 0.003f, by - 0.0165f * TS(), 0.19f * TS(), ui::font::Bold, {sc.r, sc.g, sc.b, a8});
            cy -= 0.016f * TS();
        }
    }
    // input pill + home bar
    const float plusW = 0.024f * kAspect;
    RRect(b, sx + 0.007f, inputY, plusW, 0.024f, 0.012f, {38, 38, 41, 255});
    text("+", sx + 0.007f + plusW / 2, inputY + 0.0015f, 0.30f, ui::font::Regular, {160, 160, 166, 255}, ui::Align::Center);
    const float pillX = sx + 0.010f + plusW;
    RRect(b, pillX, inputY, sx + sw - 0.007f - pillX, 0.024f, 0.012f, {58, 58, 62, 255});  // outline
    RRect(b, pillX + 0.0006f, inputY + 0.0011f, sx + sw - 0.007f - pillX - 0.0012f, 0.0218f, 0.0109f, {0, 0, 0, 255});
    text("iMessage", pillX + 0.006f, inputY + 0.0045f, 0.20f, ui::font::Regular, {110, 110, 116, 255});
    RRect(b, sx + sw / 2 - 0.024f, sy + shh - 0.011f, 0.048f, 0.0042f, 0.0021f, {240, 240, 245, 255});  // home indicator
    *bottom = std::min(*bottom, y - 0.01f);
}
