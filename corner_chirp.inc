// ---- Chirp: the city's X-style feed. People who don't have your number talk about you here -----------------
// Every account is an NPC with a life story made up once (from a seed, saved): where they grew up, what they do,
// what they're known for, and how they feel about you. They post about the city on their own, and they @ you:
// fans hype you, haters taunt you, rival crews start beef when you take blocks or sell on their side.
// Mentions land as banners (like texts). You answer from the phone: clap back, laugh it off, tell them to pull
// up, or let it go. Beef grows with every clap back; at 100 it settles: more clout than them and you win followers,
// less and you take the L in front of everybody. Saved in zoelife_chirp.ini. Logged with "phone: chirp".
// Included inside namespace ip, after the other apps (it uses their drawing helpers).

struct ChirpNpc {
    std::string name, handle, hood, crew, hustle, story, lately;
    int vibe = 2;        // 0 fan, 1 hater, 2 neutral
    int beef = 0;        // 0..100 with you
    long long followers = 0;
    int wins = 0, losses = 0;  // settled beefs with you (theirs)
};
struct ChirpPost {
    int npc = -1;        // -1: you
    std::string text, when;
    int likes = 0, reposts = 0;
    bool mention = false, read = true;
    int replyTo = -1;    // the npc this answers (your replies)
};
struct ChirpState {
    unsigned seed = 0;
    std::string handle = "@ZoeLife305";
    std::vector<ChirpNpc> npcs;
    std::vector<ChirpPost> feed;  // newest first
    int unread = 0;
    int pickNpc = -1, pickPost = -1;  // the mention being answered / the profile open
    std::vector<std::pair<ULONGLONG, int>> comebacks;  // when an npc answers your reply
    int salesSeen = 0, blocksSeen = -1;
    bool dirty = false;
    // the back-and-forth open on the reply sheet (not saved: it's a few seconds of talk)
    int convNpc = -1, convStep = 0;
    std::string convLast;  // their last line, shown over your options
} g_ch;

constexpr std::size_t kChirpFeedMax = 60;
const char* const kChirpHoodsFallback[] = {"Southside", "Little Cuba", "North Vice", "the Ville", "Ocean Dr", "the Bottoms"};
const char* const kChirpCrews[] = {"San4San", "Cash City", "FAP", "Kingfishers", "M7 Mara", "nobody (solo)", "nobody (solo)"};
const char* const kChirpHustles[] = {"moves packs on the low", "runs a sneaker resale page", "raps (badly)", "does hair out the kitchen",
                                     "drives for whoever pays", "flips cars from auctions", "sells plates at the park", "works the door at the club",
                                     "is a hype man for anybody", "streams GTA all day", "runs a tow truck and a side thing", "tattoos out the garage"};
const char* const kChirpPast[] = {"did two years upstate and came home quiet", "was the fastest on the block in middle school",
                                  "got kicked off the football team senior year", "lost a brother to the street and talks about it every June",
                                  "used to sell candy on the bus, never stopped hustling", "moved down from up north at twelve",
                                  "grew up in their grandma's house with nine cousins", "got famous for one fight video",
                                  "was a church drummer before the money came"};
const char* const kChirpQuirks[] = {"Never seen without a fresh pair.", "Posts at 4 AM every night.", "Swears they knew you first.",
                                    "Talks big online, quiet in person.", "Knows everybody's business.", "Owes half the block money.",
                                    "Keeps receipts on everybody.", "Thinks every song is about them."};

std::string ChirpPath() { return PluginDir() + "zoelife_chirp.ini"; }
std::string ChirpNow() {
    SYSTEMTIME st; GetLocalTime(&st);
    return Fmt("%d:%02d", st.wHour % 12 == 0 ? 12 : st.wHour % 12, st.wMinute);
}
// The hoods NPCs come from: your turf file's hood names, else a few defaults.
std::vector<std::string> ChirpHoods() {
    std::vector<std::string> v;
    for (const auto& t : g_set.turf) if (t.kind == corner::TurfKind::Hood && !t.name.empty()) v.push_back(t.name);
    if (v.empty()) for (const char* h : kChirpHoodsFallback) v.push_back(h);
    return v;
}
// A small deterministic generator, so the same seed makes the same people.
struct ChirpGen {
    std::uint64_t s;
    unsigned Next() { s ^= s << 13; s ^= s >> 7; s ^= s << 17; return static_cast<unsigned>(s >> 11); }
    int Pick(int n) { return n <= 0 ? 0 : static_cast<int>(Next() % static_cast<unsigned>(n)); }
};
std::string ChirpHandleFor(const std::string& name, ChirpGen& r) {
    std::string h;
    for (char ch : name) if (std::isalnum(static_cast<unsigned char>(ch))) h += static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    static const char* kSuf[] = {"305", "_vice", ".mob", "tv", "official", "x", "_era", ".gg", "4real", "_og"};
    return "@" + h + kSuf[r.Pick(10)];
}
void ChirpMakePeople() {
    g_ch.npcs.clear();
    ChirpGen r{0x9E3779B97F4A7C15ull ^ g_ch.seed};
    const auto hoods = ChirpHoods();
    for (int i = 0; i < 24; ++i) {
        ChirpNpc n;
        n.name = kStreetNames[(i * 7 + static_cast<int>(g_ch.seed % 30)) % 30];
        n.handle = ChirpHandleFor(n.name, r);
        for (const auto& o : g_ch.npcs) if (o.handle == n.handle) n.handle += Fmt("%d", r.Pick(90) + 10);
        n.hood = hoods[static_cast<std::size_t>(r.Pick(static_cast<int>(hoods.size())))];
        n.crew = kChirpCrews[r.Pick(7)];
        n.hustle = kChirpHustles[r.Pick(12)];
        n.vibe = r.Pick(10) < 3 ? 0 : r.Pick(10) < 5 ? 1 : 2;
        n.followers = 200 + r.Pick(4000) + (r.Pick(6) == 0 ? r.Pick(60000) : 0);
        n.beef = n.vibe == 1 ? 5 + r.Pick(15) : 0;
        n.story = Fmt("%s grew up in %s and %s. Now %s %s. Runs with %s. %s", n.name.c_str(), n.hood.c_str(), kChirpPast[r.Pick(9)],
                      n.name.c_str(), n.hustle.c_str(), n.crew.c_str(), kChirpQuirks[r.Pick(8)]);
        n.lately = n.vibe == 0 ? "Been repping you since day one." : n.vibe == 1 ? "Can't stand you. Says you're fake." : "Watching from the side.";
        g_ch.npcs.push_back(n);
    }
    Logf(Fmt("chirp: made %d people (seed %u)", static_cast<int>(g_ch.npcs.size()), g_ch.seed));
}

// ---- save --------------------------------------------------------------------------------------------------
std::string ChirpClean(std::string o) {  // one line, no field breaks (posts run longer than SafeName's 60)
    for (char& ch : o) if (ch == '|') ch = '/'; else if (ch == 13 || ch == 10) ch = 32;
    if (o.size() > 400) o.resize(400);
    return o;
}
void ChirpSave() {
    const std::string p = ChirpPath(), tmp = p + ".tmp";
    FILE* f = std::fopen(tmp.c_str(), "w");
    if (!f) { Logf("chirp: save failed"); return; }
    std::fprintf(f, "; ZoeLife: Chirp (the city's feed). handle= is your @ name: edit it with the game closed.\nseed=%u\nhandle=%s\nunread=%d\nsales_seen=%d\n",
                 g_ch.seed, ChirpClean(g_ch.handle).c_str(), g_ch.unread, g_ch.salesSeen);
    for (std::size_t i = 0; i < g_ch.npcs.size(); ++i) {
        const auto& n = g_ch.npcs[i];
        std::fprintf(f, "npc=%d|%d|%d|%lld|%d|%d|%s\n", static_cast<int>(i), n.vibe, n.beef, n.followers, n.wins, n.losses, ChirpClean(n.lately).c_str());
    }
    for (auto it = g_ch.feed.rbegin(); it != g_ch.feed.rend(); ++it)  // oldest first, so loading in order rebuilds newest-first
        std::fprintf(f, "post=%d|%d|%d|%d|%d|%d|%s|%s\n", it->npc, it->likes, it->reposts, it->mention ? 1 : 0, it->read ? 1 : 0, it->replyTo,
                     ChirpClean(it->when).c_str(), ChirpClean(it->text).c_str());
    std::fclose(f);
    MoveFileExA(tmp.c_str(), p.c_str(), MOVEFILE_REPLACE_EXISTING);
    g_ch.dirty = false;
}
std::vector<std::string> ChirpSplit(const std::string& v, std::size_t want) {
    std::vector<std::string> c; std::size_t a = 0;
    while (c.size() + 1 < want) { const auto e = v.find('|', a); if (e == std::string::npos) break; c.push_back(v.substr(a, e - a)); a = e + 1; }
    c.push_back(v.substr(a));
    return c;
}
void ChirpLoad() {
    FILE* f = std::fopen(ChirpPath().c_str(), "r");
    std::vector<std::string> npcLines, postLines;
    if (f) {
        char line[1024];
        while (std::fgets(line, sizeof(line), f)) {
            std::string t = line;
            while (!t.empty() && (t.back() == '\n' || t.back() == '\r')) t.pop_back();
            const auto eq = t.find('=');
            if (eq == std::string::npos || t[0] == ';') continue;
            const std::string k = t.substr(0, eq), v = t.substr(eq + 1);
            if (k == "seed") g_ch.seed = static_cast<unsigned>(std::strtoul(v.c_str(), nullptr, 10));
            else if (k == "handle" && !v.empty()) g_ch.handle = v[0] == '@' ? v : "@" + v;
            else if (k == "unread") g_ch.unread = std::clamp(std::atoi(v.c_str()), 0, 99);
            else if (k == "sales_seen") g_ch.salesSeen = std::max(0, std::atoi(v.c_str()));
            else if (k == "npc") npcLines.push_back(v);
            else if (k == "post") postLines.push_back(v);
        }
        std::fclose(f);
    }
    if (!g_ch.seed) g_ch.seed = static_cast<unsigned>(GetTickCount64() ^ (static_cast<unsigned>(DayNum()) * 2654435761u)) | 1u;
    ChirpMakePeople();
    for (const auto& v : npcLines) {
        const auto c = ChirpSplit(v, 7);
        if (c.size() < 7) continue;
        const int i = std::atoi(c[0].c_str());
        if (i < 0 || i >= static_cast<int>(g_ch.npcs.size())) continue;
        auto& n = g_ch.npcs[static_cast<std::size_t>(i)];
        n.vibe = std::clamp(std::atoi(c[1].c_str()), 0, 2); n.beef = std::clamp(std::atoi(c[2].c_str()), 0, 100);
        n.followers = std::clamp(std::atoll(c[3].c_str()), 0LL, 100000000LL);
        n.wins = std::max(0, std::atoi(c[4].c_str())); n.losses = std::max(0, std::atoi(c[5].c_str()));
        if (!c[6].empty()) n.lately = c[6];
    }
    for (const auto& v : postLines) {
        const auto c = ChirpSplit(v, 8);
        if (c.size() < 8) continue;
        ChirpPost p;
        p.npc = std::clamp(std::atoi(c[0].c_str()), -1, static_cast<int>(g_ch.npcs.size()) - 1);
        p.likes = std::max(0, std::atoi(c[1].c_str())); p.reposts = std::max(0, std::atoi(c[2].c_str()));
        p.mention = std::atoi(c[3].c_str()) != 0; p.read = std::atoi(c[4].c_str()) != 0;
        p.replyTo = std::clamp(std::atoi(c[5].c_str()), -1, static_cast<int>(g_ch.npcs.size()) - 1);
        p.when = c[6]; p.text = c[7];
        g_ch.feed.insert(g_ch.feed.begin(), p);
    }
    if (g_ch.feed.size() > kChirpFeedMax) g_ch.feed.resize(kChirpFeedMax);
    Logf(Fmt("chirp: loaded as %s, %d posts, %d unread mentions", g_ch.handle.c_str(), static_cast<int>(g_ch.feed.size()), g_ch.unread));
}

void ChirpEnsure() { if (g_ch.npcs.empty()) ChirpLoad(); }  // first use: the turf file is loaded by then
int ChirpUnread() { return g_ch.unread; }
// ---- posting -------------------------------------------------------------------------------------------------
// {me} is your handle, {hood} their hood, {crew} their crew, {lv} your level, {cash} your dirty cash.
std::string ChirpFill(std::string t, const ChirpNpc& n) {
    auto put = [&](const char* key, const std::string& val) {
        for (std::size_t at = t.find(key); at != std::string::npos; at = t.find(key, at + val.size())) t.replace(at, std::strlen(key), val);
    };
    put("{me}", g_ch.handle); put("{hood}", n.hood); put("{crew}", n.crew); put("{name}", n.name);
    put("{lv}", Fmt("%d", corner::Level(g_set))); put("{cash}", Money(g_set.earnings));
    return t;
}
int ChirpRandomNpc(int vibe = -1) {
    std::vector<int> v;
    for (int i = 0; i < static_cast<int>(g_ch.npcs.size()); ++i)
        if ((vibe < 0 || g_ch.npcs[static_cast<std::size_t>(i)].vibe == vibe) && g_ch.npcs[static_cast<std::size_t>(i)].crew != "boss") v.push_back(i);
    if (v.empty()) return g_ch.npcs.empty() ? -1 : 0;
    return v[static_cast<std::size_t>(g_rng.Range(0, static_cast<int>(v.size()) - 1))];
}
void ChirpAdd(int npc, const std::string& text, bool mention, int replyTo = -1) {
    ChirpPost p;
    p.npc = npc; p.text = text; p.when = ChirpNow(); p.mention = mention; p.read = !mention; p.replyTo = replyTo;
    const long long fol = npc >= 0 ? g_ch.npcs[static_cast<std::size_t>(npc)].followers : g.followers;
    p.likes = g_rng.Range(0, 5 + static_cast<int>(std::min<long long>(4000, fol / 20)));
    p.reposts = p.likes / std::max(2, g_rng.Range(4, 12));
    g_ch.feed.insert(g_ch.feed.begin(), p);
    if (g_ch.feed.size() > kChirpFeedMax) g_ch.feed.resize(kChirpFeedMax);
    g_ch.dirty = true;
    Logf(Fmt("chirp: %s%s: %s", npc >= 0 ? g_ch.npcs[static_cast<std::size_t>(npc)].handle.c_str() : g_ch.handle.c_str(), mention ? " (mention)" : "", text.c_str()));
    if (mention && npc >= 0) {
        ++g_ch.unread;
        Notify(3, g_ch.npcs[static_cast<std::size_t>(npc)].handle + " mentioned you", text);
        if (!g.dnd) { if (!g_textTone.empty()) PlayTone(g_textTone[2], 1); Rumble(120); }
    }
}
// ---- meet people through posts: a fan who @s you turns into a customer who texts an order soon ------------
void ChirpMeetFromPost(int npc) {
    const ChirpNpc& n = g_ch.npcs[static_cast<std::size_t>(npc)];
    if (n.crew == "boss") return;
    if (!FindClient(n.name)) {
        int prod = corner::Weed;
        for (int t = 0; t < 6; ++t) { const int q = g_rng.Range(0, corner::ProductCount - 1); if (corner::Unlocked(g_set, static_cast<corner::Product>(q))) { prod = q; break; } }
        g.clients.push_back({n.name, prod, 0});
    }
    g.pending.push_back({n.name, GetTickCount64() + static_cast<ULONGLONG>(g_rng.Range(30, 90)) * 1000, 3});
    Logf(Fmt("chirp: %s (%s) will text an order", n.handle.c_str(), n.name.c_str()));
}
// ---- street beef: a rival set's people pull up when you're in their hood and the beef is hot ---------------
std::uint64_t ChirpSetModel(const std::string& crew) {
    for (const PedName& pn : kPedNames)
        if (std::strstr(pn.name, crew.c_str()) && std::strstr(pn.name, "(M)") && !std::strstr(pn.name, "Boss")) return pn.model;
    return 0x724ABB11BF7F968Full;  // g_m_m_cashcity_00: a street crew face when the set has none
}
void ChirpStreetBeef() {
    if (!Valid(g_me) || A::IS_PED_IN_ANY_VEHICLE(g_me, false, false, false)) return;
    const int t = corner::TurfAt(g_set, g_pos.x, g_pos.y);
    if (t < 0) return;
    const std::string& here = g_set.turf[t].name;
    static ULONGLONG nextAt = 0;
    const ULONGLONG now = GetTickCount64();
    if (now < nextAt) return;
    for (int i = 0; i < static_cast<int>(g_ch.npcs.size()); ++i) {
        ChirpNpc& n = g_ch.npcs[static_cast<std::size_t>(i)];
        if (n.beef < 60 || n.crew == "boss" || n.hood != here || !g_rng.Chance(25)) continue;
        const std::uint64_t m = ChirpSetModel(n.crew.rfind("nobody", 0) == 0 ? std::string("Cash City") : n.crew);
        const int count = n.beef >= 85 ? 3 : 2;
        for (int k = 0; k < count; ++k) QueueSpawn(m, AroundMe(20.0f + 3.0f * k), 0, 2, -1);
        Help(Fmt("~r~%s's people pulled up.~s~ %s from %s. Handle it or leave.", n.handle.c_str(),
                 n.crew.rfind("nobody", 0) == 0 ? "Their homies" : n.crew.c_str(), n.hood.c_str()), 7000);
        ChirpAdd(i, ChirpFill("Told {me} stay out of {hood}. We outside.", n), true);
        Logf(Fmt("chirp: street beef: %s (%s) sent %d at you in %s", n.handle.c_str(), n.crew.c_str(), count, here.c_str()));
        nextAt = now + 10 * 60 * 1000;  // one pull-up per 10 minutes at most
        return;
    }
}
// ---- the bosses post too: Boobie, Yaz, Big Loc @ you with work -------------------------------------------
void ChirpEnsureBosses() {
    struct B { const char* name; const char* handle; const char* hood; };
    static const B kB[] = {{"Boobie", "@BoobieDaPlug", "North Vice"}, {"Yaz", "@YazCleansIt", "Little Cuba"}, {"Big Loc", "@BigLocOfficial", "Southside"}};
    for (const B& b : kB) {
        bool have = false;
        for (const ChirpNpc& n : g_ch.npcs) have = have || n.handle == b.handle;
        if (have) continue;
        ChirpNpc n; n.name = b.name; n.handle = b.handle; n.hood = b.hood; n.crew = "boss"; n.vibe = 0; n.followers = 25000;
        n.hustle = "the connect"; n.story = "Runs things. Doesn't post much."; n.lately = "Watching.";
        g_ch.npcs.push_back(n);
    }
}
void ChirpBossPost() {
    int boss = -1;
    const int pick = g_rng.Range(0, 2);
    static const char* kHandles[] = {"@BoobieDaPlug", "@YazCleansIt", "@BigLocOfficial"};
    for (int i = 0; i < static_cast<int>(g_ch.npcs.size()); ++i) if (g_ch.npcs[static_cast<std::size_t>(i)].handle == kHandles[pick]) boss = i;
    if (boss < 0) return;
    int low = 0;
    for (int q = 0; q < corner::ProductCount; ++q) low += g_set.stash[q];
    std::string t;
    if (pick == 0) t = low < 10 ? "{me} you dry? Pull up. I got you." : "{me} moving good. Keep that same energy, I'm watching.";
    else if (pick == 1) t = g_set.earnings > 2000 ? "{me} that pocket looking heavy. Come see me before somebody else does." : "{me} when you need it clean, you know where I'm at.";
    else t = g_life.locStage >= 3 ? "{me} got a run if you want it. Don't be late." : "{me} heard about you. Boobie vouch? We'll see.";
    ChirpAdd(boss, ChirpFill(t, g_ch.npcs[static_cast<std::size_t>(boss)]), true);
}

// An npc @s you. kind: 0 hype, 1 taunt, 2 beef.
void ChirpMention(int npc, int kind) {
    if (npc < 0) return;
    ChirpNpc& n = g_ch.npcs[static_cast<std::size_t>(npc)];
    static const char* kHype[] = {"{me} the realest out of {hood} and I'll stand on that.", "Just copped from {me}. Different. Y'all sleeping.",
                                  "{me} level {lv} already?? Blessed.", "Shoutout {me}, kept it solid when nobody else did.",
                                  "Everybody hating on {me} cause they moving and you not."};
    static const char* kTaunt[] = {"{me} still out there selling dimes on the corner lol", "Saw {me} running from one cop car. One.",
                                   "{me} talking big with {cash} to their name. That's rent money.", "{me} fell off and nobody told them.",
                                   "Who even is {me}? Level {lv} and acting like the plug.", "{me} gotta stop posting the same corner every day.",
                                   "{me} product mid and the prices crazy. Stop buying."};
    static const char* kBeef[] = {"{me} you on {crew} side now? Don't let me catch you in {hood}.", "{me} took a block and think they run something. {hood} don't forget.",
                                  "Last warning {me}. Stay off our corners.", "{me} keep my name out your mouth.",
                                  "Everybody in {hood} know what {me} did. Ask around.", "{me} you not built for this. Pull up and prove it."};
    const char* const* list = kind == 0 ? kHype : kind == 1 ? kTaunt : kBeef;
    const int count = kind == 0 ? 5 : kind == 1 ? 7 : 6;
    if (kind == 2) n.beef = std::min(100, n.beef + g_rng.Range(5, 12));
    std::string text = ChirpFill(list[g_rng.Range(0, count - 1)], n);
    if (kind == 2 && n.crew.rfind("nobody", 0) != 0) text = "[" + n.crew + ", " + n.hood + "] " + text;  // who and what set
    ChirpAdd(npc, text, true);
    if (kind == 0 && n.vibe == 0 && g_rng.Chance(35)) ChirpMeetFromPost(npc);
}
void ChirpAmbient() {
    const int i = ChirpRandomNpc();
    if (i < 0) return;
    const ChirpNpc& n = g_ch.npcs[static_cast<std::size_t>(i)];
    static const char* kLines[] = {"{hood} too hot tonight. Cops on every corner.", "Who got the plug for Concords size 10?", "Club line wrapped around the block.",
                                   "If you ain't up at 4 AM you ain't hungry.", "Somebody got jumped on {hood} by the store. Stay safe.",
                                   "New mixtape dropping Friday. Real ones know.", "{crew} doing numbers this month.", "Rent due and my bank account said lol.",
                                   "Free all my dogs locked up.", "Somebody tell the ice cream truck to come back to {hood}."};
    ChirpAdd(i, ChirpFill(kLines[g_rng.Range(0, 9)], n), false);
}
// Every minute (phone Minute()): people post; fans and haters @ you more the bigger you get.
void ChirpMinute() {
    ChirpEnsure();
    if (g_ch.npcs.empty()) return;
    ChirpEnsureBosses();
    if (g_rng.Chance(45)) ChirpAmbient();
    if (g_rng.Chance(10)) ChirpBossPost();
    ChirpStreetBeef();
    const int fame = static_cast<int>(std::min<long long>(30, g.followers / 200));  // +1% per 200 followers, up to +30
    if (g_rng.Chance(8 + fame)) {
        const int roll = g_rng.Range(1, 100);
        if (roll <= 40) ChirpMention(ChirpRandomNpc(0), 0);
        else ChirpMention(ChirpRandomNpc(1), 1);
    }
    for (int i = 0; i < static_cast<int>(g_ch.npcs.size()); ++i) {  // a beef that's going keeps going
        ChirpNpc& n = g_ch.npcs[static_cast<std::size_t>(i)];
        if (n.beef >= 40 && g_rng.Chance(n.beef / 10)) ChirpMention(i, 2);
        if (n.beef > 0 && n.beef < 40 && g_rng.Chance(20)) n.beef = std::max(0, n.beef - 1);  // small ones cool off
    }
    {   // a new block of yours: a rival crew notices
        int blocks = 0;
        for (const auto& t : g_set.turf) blocks += corner::TurfHeld(t) ? 1 : 0;
        if (g_ch.blocksSeen >= 0 && blocks > g_ch.blocksSeen) {
            const int h = ChirpRandomNpc(1);
            if (h >= 0) { g_ch.npcs[static_cast<std::size_t>(h)].beef = std::min(100, g_ch.npcs[static_cast<std::size_t>(h)].beef + 20); ChirpMention(h, 2); }
        }
        g_ch.blocksSeen = blocks;
    }
    const ULONGLONG now = GetTickCount64();  // answers to your replies
    for (std::size_t i = 0; i < g_ch.comebacks.size();) {
        if (now < g_ch.comebacks[i].first) { ++i; continue; }
        const int npc = g_ch.comebacks[i].second;
        g_ch.comebacks.erase(g_ch.comebacks.begin() + static_cast<std::ptrdiff_t>(i));
        if (npc >= 0 && npc < static_cast<int>(g_ch.npcs.size())) ChirpMention(npc, g_ch.npcs[static_cast<std::size_t>(npc)].beef >= 40 ? 2 : 1);
    }
    if (g_ch.dirty) ChirpSave();
}
// A corner sale: now and then somebody saw it.
void ChirpOnSale(int units) {
    ChirpEnsure();
    ++g_ch.salesSeen;
    if (g_ch.npcs.empty() || !g_rng.Chance(units >= 8 ? 30 : 10)) return;
    ChirpMention(ChirpRandomNpc(g_rng.Chance(60) ? 0 : 1), g_rng.Chance(60) ? 0 : 1);
}
// Beef at 100 settles: your clout against theirs.
void ChirpSettle(int npc) {
    ChirpNpc& n = g_ch.npcs[static_cast<std::size_t>(npc)];
    const bool won = g.followers + g_rng.Range(0, 2000) >= n.followers / 2 + g_rng.Range(0, 2000);
    const long long swing = std::max(50LL, n.followers / 10);
    if (won) {
        g.followers = std::min(100000000LL, g.followers + swing); ++n.losses; n.followers = std::max(0LL, n.followers - swing / 2);
        n.lately = "Took an L to you in public. Still salty.";
        ChirpAdd(-1, Fmt("Beef with %s is over. Check the scoreboard. +%lld followers.", n.handle.c_str(), swing), false, npc);
        Help(Fmt("~g~You won the beef with %s.~s~ +%lld followers.", n.handle.c_str(), swing), 5000);
    } else {
        g.followers = std::max(0LL, g.followers - swing / 2); ++n.wins; n.followers += swing;
        n.lately = "Beat you in a beef. Won't let it go.";
        ChirpAdd(npc, "{me} went quiet. That's what I thought. Scoreboard.", false);
        g_ch.feed.front().text = ChirpFill(g_ch.feed.front().text, n);
        Help(Fmt("~r~You lost the beef with %s.~s~ -%lld followers.", n.handle.c_str(), swing / 2), 5000);
    }
    n.beef = 0; n.vibe = won ? 2 : 1;
    Logf(Fmt("chirp: beef with %s settled: %s", n.handle.c_str(), won ? "won" : "lost"));
    g_ch.dirty = true;
}
// The tone of a back-and-forth: 0 fan, 1 hater, 2 rival (real beef, or a hater with a crew behind them).
int ChirpTone(const ChirpNpc& n) {
    if (n.vibe == 0 && n.beef < 40) return 0;
    if (n.beef >= 40 || (n.vibe == 1 && n.crew.rfind("nobody", 0) != 0)) return 2;
    return 1;
}
const char* ChirpPick(const char* const* l, int n) { return l[g_rng.Range(0, n - 1)]; }
#define CHIRP_PICK(arr) ChirpPick(arr, static_cast<int>(sizeof(arr) / sizeof(arr[0])))
// What you can say, by tone and how far in you are. 0 hard, 1 easy, 2 big move, 3 walk away.
std::string ChirpOption(int tone, int step, int how) {
    static const char* kFan[2][4] = {{"Show love", "Appreciate it", "Pull up, I got you", "Leave it on read"},
                                     {"Real one fr", "Say less", "Tell your people", "Leave it on read"}};
    static const char* kHate[3][4] = {{"Clap back", "Laugh it off", "Pull up then", "Let it go"},
                                      {"Keep going", "Still laughing", "Drop the pin", "Let it go"},
                                      {"Finish them", "Back to the money", "I'm outside", "Let it go"}};
    if (tone == 0) return kFan[step > 0 ? 1 : 0][std::clamp(how, 0, 3)];
    return kHate[std::clamp(step, 0, 2)][std::clamp(how, 0, 3)];
}
void ChirpConvStart(int npc, const std::string& theirLine) {
    g_ch.convNpc = npc; g_ch.convStep = 0; g_ch.convLast = theirLine;
    if (theirLine.empty() && npc >= 0)  // from a profile: the last thing they said
        for (const auto& p : g_ch.feed) if (p.npc == npc) { g_ch.convLast = p.text; break; }
}
// Your answer, then theirs right away. Returns true while the talk goes on (up to 3 exchanges).
// Tone sets the stakes: fans give followers (and sometimes an order), haters and rivals build beef toward 100.
bool ChirpReply(int npc, int how) {
    if (npc < 0 || npc >= static_cast<int>(g_ch.npcs.size())) return false;
    ChirpNpc& n = g_ch.npcs[static_cast<std::size_t>(npc)];
    const int tone = ChirpTone(n), step = g_ch.convNpc == npc ? g_ch.convStep : 0;
    if (g_ch.convNpc != npc) ChirpConvStart(npc, "");
    static const char* kClap[] = {"{name} been broke since 9th grade, nobody listening.", "Funny how {name} only post about me.", "Ratio. Go get a job {name}.",
                                  "{name} you from {hood} and scared of {hood}. Sit down.", "Screenshot this {name}. You gon need it."};
    static const char* kLaugh[] = {"Love to see it. Keep watching.", "Lol ok. Back to the money.", "Appreciate the free promo {name}.", "You mad and I'm paid. Fair."};
    static const char* kPull[] = {"I'm in {hood} right now. Pull up.", "Say less. You know where I be.", "Drop a pin {name}. I'll be there."};
    static const char* kLove[] = {"Day one {name}. Appreciate you.", "{hood} stand up. Love {name}.", "Real ones like {name} keep me going."};
    static const char* kFanPull[] = {"{name} pull up, I got you on the low.", "Text me {name}. Family discount.", "{name} slide through, I'll look out."};
    // their answers: [tone][how]
    static const char* kFanBack[] = {"Forever repping {me}.", "Told y'all. Real one.", "{me} noticed me, I'm screaming.", "Ayy {me}! Day ones only."};
    static const char* kFanPullBack[] = {"Fr? On my way, don't play.", "Say less, sending the addy.", "Bet bet bet."};
    static const char* kFanRead[] = {"Damn ok. Still a fan tho.", "Left me on read lol. Big time now.", "Aight {me}, I see you."};
    static const char* kHateClap[] = {"Mad cause it's true.", "You typed all that? Lol.", "Keep crying {me}.", "Ratio yourself {me}."};
    static const char* kHateLaugh[] = {"Yeah laugh. Everybody see you.", "Whatever. You still mid.", "Smiling for the cameras lol."};
    static const char* kHatePull[] = {"You ain't pulling up nowhere.", "Bet. {hood}. Don't be late.", "Pull up where? You don't even drive."};
    static const char* kRivalClap[] = {"Keep talking. {crew} got the screenshots.", "You know what it is in {hood}.", "Your name came up at the meeting {me}."};
    static const char* kRivalLaugh[] = {"Laugh now. We'll see.", "Funny guy. {hood} ain't laughing.", "Keep that same energy in person."};
    static const char* kRivalPull[] = {"Say the time. {crew} be there.", "We already outside {me}.", "Pin dropped. Come alone."};
    std::string text, back;
    int fol = 0;
    if (tone == 0) {
        switch (how) {
            case 0: text = CHIRP_PICK(kLove); fol = g_rng.Range(15, 60); n.beef = std::max(0, n.beef - 5); back = CHIRP_PICK(kFanBack); break;
            case 1: text = CHIRP_PICK(kLaugh); fol = g_rng.Range(5, 25); back = CHIRP_PICK(kFanBack); break;
            case 2: text = CHIRP_PICK(kFanPull); fol = g_rng.Range(10, 40); back = CHIRP_PICK(kFanPullBack);
                if (g.orders.size() < 3 && g_rng.Chance(45)) {  // a fan turns into a buyer
                    if (!FindClient(n.name)) { if (g.clients.size() >= 40) g.clients.erase(g.clients.begin()); g.clients.push_back({n.name, corner::Weed, 0}); }
                    g.pending.push_back({n.name, GetTickCount64() + static_cast<ULONGLONG>(g_rng.Range(15, 45)) * 1000, 0});
                    Logf(Fmt("chirp: fan %s is texting for an order", n.handle.c_str()));
                }
                break;
            default: fol = -g_rng.Range(0, 5); back = CHIRP_PICK(kFanRead); if (g_rng.Chance(20)) n.vibe = 2; break;
        }
    } else {
        const int mul = tone == 2 ? 13 : 10;  // rivals heat up faster
        switch (how) {
            case 0: text = CHIRP_PICK(kClap); n.beef = std::min(100, n.beef + 15 * mul / 10); fol = g_rng.Range(20, 120); back = tone == 2 ? CHIRP_PICK(kRivalClap) : CHIRP_PICK(kHateClap); break;
            case 1: text = CHIRP_PICK(kLaugh); n.beef = std::max(0, n.beef - 8); fol = g_rng.Range(5, 40); back = tone == 2 ? CHIRP_PICK(kRivalLaugh) : CHIRP_PICK(kHateLaugh); break;
            case 2: text = CHIRP_PICK(kPull); n.beef = std::min(100, n.beef + 30 * mul / 10); fol = g_rng.Range(60, 250); back = tone == 2 ? CHIRP_PICK(kRivalPull) : CHIRP_PICK(kHatePull); break;
            default: n.beef = std::max(0, n.beef - 3); fol = -g_rng.Range(0, 15); break;
        }
    }
    g.followers = std::clamp(g.followers + fol, 0LL, 100000000LL);
    g_ch.dirty = true;
    Logf(Fmt("chirp: talk with %s (%s) step %d: %s, beef %d, followers %+d", n.handle.c_str(), tone == 0 ? "fan" : tone == 1 ? "hater" : "rival", step + 1,
             ChirpOption(tone, step, how).c_str(), n.beef, fol));
    if (how == 3 && tone != 0) {
        Help(Fmt("You let %s talk. Some people think you're scared.", n.handle.c_str()), 3000);
        g_ch.convNpc = -1;
        return false;
    }
    if (!text.empty()) {
        if (tone != 0 && how != 1 && n.vibe == 2) n.vibe = 1;  // you made it personal
        ChirpAdd(-1, n.handle + " " + ChirpFill(text, n), false, npc);
    }
    if (how == 2 && tone != 0) {  // the pin to their hood: the GPS
        for (const auto& t : g_set.turf) if (t.name == n.hood) { SetGps(n.handle + " (" + n.hood + ")", V(t.x, t.y, 0)); break; }
    }
    if (n.beef >= 100) { g_ch.convNpc = -1; ChirpSettle(npc); return false; }
    if (!back.empty()) {  // they answer on the spot
        back = ChirpFill(back, n);
        ChirpAdd(npc, back, false);
        g_ch.convLast = back;
    }
    g_ch.convStep = step + 1;
    const bool more = how != 3 && g_ch.convStep < 3;
    if (!more) {
        g_ch.convNpc = -1;
        if (tone != 0 && how != 1 && g_rng.Chance(50))  // a hater gets the last word later
            g_ch.comebacks.push_back({GetTickCount64() + static_cast<ULONGLONG>(g_rng.Range(20, 60)) * 1000, npc});
        if (tone == 0 && how != 3) { n.lately = "Rides for you. You show love back."; }
    }
    Help(tone == 0 ? Fmt("%s: followers %+d.", n.handle.c_str(), fol) : Fmt("Replied to %s. Beef %d/100, followers %+d.", n.handle.c_str(), n.beef, fol), 2500);
    return more;
}

// ---- the app -------------------------------------------------------------------------------------------------
// tab 0 timeline, tab 1 mentions, tab 2 beefs (people you're into it with). page 1 profile, page 2 reply sheet.
std::vector<int> ChirpList() {  // feed indexes for the current tab
    std::vector<int> v;
    for (int i = 0; i < static_cast<int>(g_ch.feed.size()); ++i)
        if (g.tab == 0 || (g.tab == 1 && g_ch.feed[static_cast<std::size_t>(i)].mention)) v.push_back(i);
    return v;
}
std::vector<int> ChirpBeefs() {  // npcs, most heated first; everyone you have history with
    std::vector<int> v;
    for (int i = 0; i < static_cast<int>(g_ch.npcs.size()); ++i) {
        const auto& n = g_ch.npcs[static_cast<std::size_t>(i)];
        if (n.beef > 0 || n.vibe != 2 || n.wins || n.losses) v.push_back(i);
    }
    std::sort(v.begin(), v.end(), [](int a, int b) { return g_ch.npcs[static_cast<std::size_t>(a)].beef > g_ch.npcs[static_cast<std::size_t>(b)].beef; });
    return v;
}
int ChirpRows() {
    ChirpEnsure();
    if (g.page == 2) return 4;
    if (g.page == 1) return 1;
    return g.tab == 2 ? static_cast<int>(ChirpBeefs().size()) : static_cast<int>(ChirpList().size());
}
void ChirpSelect(int row) {
    if (g.page == 2) {  // one exchange; the sheet stays up while they keep talking
        if (ChirpReply(g_ch.pickNpc, std::clamp(row, 0, 3))) { g.row = 0; return; }
        while (g.page != 0 && !g.back.empty()) Pop();  // back to the feed, whichever way you came in
        return;
    }
    if (g.page == 1) { ChirpConvStart(g_ch.pickNpc, ""); Push(2); return; }  // profile: A replies to them
    if (g.tab == 2) {
        const auto b = ChirpBeefs();
        if (row >= 0 && row < static_cast<int>(b.size())) { g_ch.pickNpc = b[static_cast<std::size_t>(row)]; Push(1); }
        return;
    }
    const auto l = ChirpList();
    if (row < 0 || row >= static_cast<int>(l.size())) return;
    ChirpPost& p = g_ch.feed[static_cast<std::size_t>(l[static_cast<std::size_t>(row)])];
    if (!p.read) { p.read = true; g_ch.unread = std::max(0, g_ch.unread - 1); g_ch.dirty = true; }
    const int who = p.npc >= 0 ? p.npc : p.replyTo;
    if (who < 0) return;
    g_ch.pickNpc = who;
    if (p.mention) ChirpConvStart(who, p.text);
    Push(p.mention ? 2 : 1);  // a mention goes straight to the reply sheet; anything else opens their profile
}
void ChirpOpened() {  // opening the app clears the badge for what's on screen
    for (auto& p : g_ch.feed) p.read = true;
    if (g_ch.unread) { g_ch.unread = 0; g_ch.dirty = true; }
}

ui::Color ChirpBeefColor(int beef) { return beef >= 70 ? kRedC : beef >= 40 ? kOrange : beef > 0 ? ui::Color{255, 214, 10, 255} : kGreen; }
void ChirpPostRow(const Scr& s, float y, float rh, const ChirpPost& p, bool sel) {
    const float x = s.x + s.w * 0.04f, w = s.w * 0.92f;
    Fill(x, y + s.h * 0.004f, w, rh - s.h * 0.008f, s.h * 0.02f, sel ? ui::Color{48, 48, 54, 255} : kRow);
    if (p.mention) Fill(x, y + s.h * 0.004f, s.w * 0.012f, rh - s.h * 0.008f, s.h * 0.004f, {29, 155, 240, 255});
    const std::string who = p.npc >= 0 ? g_ch.npcs[static_cast<std::size_t>(p.npc)].handle : g_ch.handle;
    const ui::Color c = p.npc >= 0 ? SenderColor(who) : ui::Color{29, 155, 240, 255};
    const float av = rh * 0.38f;
    Dot(x + s.w * 0.075f, y + rh * 0.30f, av * 0.5f, c);
    Txt(who.size() > 1 ? who.substr(1, 1) : "?", x + s.w * 0.075f, y + rh * 0.30f - TxtH(s.h * 0.2f) * 0.55f, s.h * 0.2f, ui::font::Bold, kWhite, ui::Align::Center);
    const float tx = x + s.w * 0.14f, tw = x + w * 0.97f - tx;
    TxtFit(who, tx, y + rh * 0.08f, tw * 0.70f, s.h * 0.2f, ui::font::Bold, kWhite);
    TxtFit(p.when, x + w * 0.97f, y + rh * 0.08f, tw * 0.28f, s.h * 0.17f, ui::font::Regular, kGreyT, ui::Align::Right);
    const auto two = TwoLines(p.text, tw, s.h * 0.2f, ui::font::Regular);
    Txt(two.first, tx, y + rh * 0.34f, s.h * 0.2f, ui::font::Regular, {235, 235, 240, 255});
    Txt(two.second, tx, y + rh * 0.34f + TxtH(s.h * 0.2f) * 1.05f, s.h * 0.2f, ui::font::Regular, {235, 235, 240, 255});
    TxtFit(Fmt("%d reposts   %d likes", p.reposts, p.likes), tx, y + rh * 0.76f, tw, s.h * 0.16f, ui::font::Regular, kGreyT);
}
void AppChirp(const Scr& s) {
    ChirpEnsure();
    // page 1: a profile with their story
    if (g.page == 1 || g.page == 2) {
        if (g_ch.pickNpc < 0 || g_ch.pickNpc >= static_cast<int>(g_ch.npcs.size())) { g.page = 0; return; }
        const ChirpNpc& n = g_ch.npcs[static_cast<std::size_t>(g_ch.pickNpc)];
        TopGrad(s, s.h * 0.20f, {29, 155, 240, 255}, {12, 70, 140, 255});
        const ui::Color c = SenderColor(n.handle);
        Dot(s.x + s.w * 0.15f, s.y + s.h * 0.20f, s.h * 0.045f, {0, 0, 0, 255});
        Dot(s.x + s.w * 0.15f, s.y + s.h * 0.20f, s.h * 0.040f, c);
        Txt(n.name.substr(0, 1), s.x + s.w * 0.15f, s.y + s.h * 0.20f - TxtH(s.h * 0.4f) * 0.55f, s.h * 0.4f, ui::font::Bold, kWhite, ui::Align::Center);
        TxtFit(n.name, s.x + s.w * 0.06f, s.y + s.h * 0.255f, s.w * 0.88f, s.h * 0.32f, ui::font::Bold, kWhite);
        TxtFit(Fmt("%s  -  %s", n.handle.c_str(), n.hood.c_str()), s.x + s.w * 0.06f, s.y + s.h * 0.295f, s.w * 0.88f, s.h * 0.2f, ui::font::Regular, kGreyT);
        TxtFit(Fmt("%lld followers   beefs with you: won %d, lost %d", n.followers, n.wins, n.losses), s.x + s.w * 0.06f, s.y + s.h * 0.33f, s.w * 0.88f, s.h * 0.18f, ui::font::Regular, kGreyT);
        // beef meter
        const float bx = s.x + s.w * 0.06f, bw = s.w * 0.88f, by = s.y + s.h * 0.37f, bh = s.h * 0.012f;
        Fill(bx, by, bw, bh, bh / 2, {58, 58, 62, 255});
        if (n.beef > 0) Fill(bx, by, bw * static_cast<float>(n.beef) / 100.0f, bh, bh / 2, ChirpBeefColor(n.beef));
        TxtFit(n.beef >= 70 ? Fmt("BEEF %d/100: it settles at 100", n.beef) : n.beef > 0 ? Fmt("Beef %d/100", n.beef) : std::string(n.vibe == 0 ? "A fan" : n.vibe == 1 ? "Doesn't like you" : "No beef"),
               bx, by + s.h * 0.018f, bw, s.h * 0.18f, ui::font::Bold, ChirpBeefColor(n.beef));
        // the story, wrapped
        float y = s.y + s.h * 0.44f;
        Txt("Story", s.x + s.w * 0.06f, y, s.h * 0.24f, ui::font::Bold, kWhite);
        y += s.h * 0.045f;
        std::string rest = n.story + " Lately: " + n.lately;
        const float sc = s.h * 0.2f, lw = s.w * 0.88f;
        for (int line = 0; line < 9 && !rest.empty(); ++line) {
            const auto two = TwoLines(rest, lw, sc, ui::font::Regular);
            Txt(two.first, s.x + s.w * 0.06f, y, sc, ui::font::Regular, {225, 225, 232, 255});
            y += TxtH(sc) * 1.12f;
            rest = two.first.size() < rest.size() ? rest.substr(std::min(rest.size(), two.first.size() + 1)) : std::string();
        }
        if (g.page == 2) {  // reply sheet over the profile
            const float sh = s.h * 0.40f, sy = s.y + s.h - sh;
            Glass(s.x + s.w * 0.02f, sy, s.w * 0.96f, sh - s.h * 0.01f, s.h * 0.04f, 1.0f, {30, 30, 34, 235});
            const int tone = ChirpTone(n), step = g_ch.convNpc == g_ch.pickNpc ? g_ch.convStep : 0;
            TxtFit(g_ch.convLast.empty() ? "Answer " + n.handle : n.handle + ": " + g_ch.convLast, s.x + s.w / 2, sy + s.h * 0.015f, s.w * 0.9f, s.h * 0.2f, ui::font::Bold, kWhite, ui::Align::Center);
            static const char* kWhat[4] = {"beef +15", "beef -8", "beef +30, GPS", "followers -"};
            static const char* kFanWhat[4] = {"followers +", "followers +", "might buy", "cools off"};
            float ry = sy + s.h * 0.055f;
            for (int i = 0; i < 4; ++i) ry = Row(s, ry, i, g.row, ChirpOption(tone, step, i), tone == 0 ? kFanWhat[i] : kWhat[i], {}, 4, false);
            TxtFit(Fmt("%s  -  %d of 3", tone == 0 ? "fan" : tone == 1 ? "hater" : "rival", step + 1), s.x + s.w / 2, ry + s.h * 0.005f, s.w * 0.9f, s.h * 0.16f, ui::font::Regular, kGreyT, ui::Align::Center);
            Hint(s, "A send   B back");
        } else Hint(s, "A reply   B back");
        return;
    }
    // header: title + tabs
    TxtFit("Chirp", s.x + s.w * 0.05f, s.y + s.h * 0.06f, s.w * 0.5f, s.h * 0.45f, ui::font::Display, kWhite);
    TxtFit(g_ch.handle, s.x + s.w * 0.95f, s.y + s.h * 0.085f, s.w * 0.42f, s.h * 0.19f, ui::font::Bold, {29, 155, 240, 255}, ui::Align::Right);
    {
        static const char* kTabs[3] = {"For You", "Mentions", "Beefs"};
        const float tx = s.x + s.w * 0.04f, tw = s.w * 0.92f, ty = s.y + s.h * 0.125f, th = s.h * 0.04f;
        Fill(tx, ty, tw, th, th / 2, {44, 44, 48, 255});
        Fill(tx + tw * g.tab / 3.0f + s.w * 0.005f, ty + s.h * 0.003f, tw / 3.0f - s.w * 0.01f, th - s.h * 0.006f, th / 2, {29, 155, 240, 255});
        for (int i = 0; i < 3; ++i) {
            std::string lbl = kTabs[i];
            if (i == 1 && g_ch.unread > 0) lbl += Fmt(" (%d)", g_ch.unread);
            TxtFit(lbl, tx + tw * (i + 0.5f) / 3.0f, ty + s.h * 0.006f, tw / 3.0f - s.w * 0.02f, s.h * 0.18f, g.tab == i ? ui::font::Bold : ui::font::Regular, kWhite, ui::Align::Center);
        }
    }
    float y = s.y + s.h * 0.18f;
    if (g.tab == 2) {
        const auto b = ChirpBeefs();
        if (b.empty()) { TxtFit("No beef yet. Give it time.", s.x + s.w / 2, y + s.h * 0.15f, s.w * 0.9f, s.h * 0.22f, ui::font::Regular, kGreyT, ui::Align::Center); Hint(s, "L1/R1 tabs   B home"); return; }
        const int n = static_cast<int>(b.size()), fits = RowsFit(s, y, s.h * 0.062f), f0 = FirstRow(g.row, n, fits);
        for (int i = f0; i < std::min(n, f0 + fits); ++i) {
            const auto& np = g_ch.npcs[static_cast<std::size_t>(b[static_cast<std::size_t>(i)])];
            y = Row(s, y, i - f0, g.row - f0, np.handle, np.beef > 0 ? Fmt("beef %d", np.beef) : np.vibe == 0 ? "fan" : "hater", ChirpBeefColor(np.beef), std::min(fits, n - f0));
        }
        Hint(s, "A profile   L1/R1 tabs   B home");
        return;
    }
    const auto l = ChirpList();
    if (l.empty()) {
        TxtFit(g.tab == 1 ? "Nobody's @ing you yet." : "Quiet out here. Check back in a minute.", s.x + s.w / 2, y + s.h * 0.15f, s.w * 0.9f, s.h * 0.22f, ui::font::Regular, kGreyT, ui::Align::Center);
        Hint(s, "L1/R1 tabs   B home");
        return;
    }
    const float rh = s.h * 0.125f;
    const int n = static_cast<int>(l.size()), fits = RowsFit(s, y, rh), f0 = FirstRow(g.row, n, fits);
    for (int i = f0; i < std::min(n, f0 + fits); ++i) {
        ChirpPostRow(s, y, rh, g_ch.feed[static_cast<std::size_t>(l[static_cast<std::size_t>(i)])], i == g.row);
        y += rh;
    }
    Hint(s, "A open   L1/R1 tabs   B home");
}
