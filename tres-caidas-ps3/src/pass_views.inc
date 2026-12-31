// Native 640 x 480 battle-pass and quest views.
// Geometry follows the modular short-landscape interface.  The panels are
// composited into the existing framebuffer; reward and quest art stays in the
// atlases rather than being replaced by screenshots.

static const unsigned passInk = 0xff1d0b1fu;
static const unsigned passPanel = 0xff16101fu;
static const unsigned passMuted = 0xff3a2740u;
static const unsigned passCream = 0xfff6ead0u;
static const unsigned passBlue = 0xff0c5fa8u;

static int passRarity(int lane, int level) {
    static const unsigned char freeR[12] = {0,0,1,1,1,1,2,2,2,2,2,3};
    static const unsigned char goldR[12] = {1,1,1,1,1,2,2,2,2,2,3,3};
    return lane ? goldR[level] : freeR[level];
}
static unsigned passRarityBase(int rarity) {
    static const unsigned colors[4] = {0xff2586c9u,0xff0c5fa8u,0xff6b2b91u,0xff8a4300u};
    return colors[rarity >= 0 && rarity < 4 ? rarity : 0];
}
static unsigned passRarityInk(int rarity) {
    static const unsigned colors[4] = {0xfff6ead0u,0xff46aefcu,0xffbb58ffu,0xffffd83du};
    return colors[rarity >= 0 && rarity < 4 ? rarity : 0];
}
static int passAtlasSize(art::Face face) {
    return face == art::Slab ? 16 : face == art::Display ? 34 : 17;
}
static void passText(int x, int y, int w, const char *text, unsigned color,
                     art::Face face = art::Body, float size = 14, bool center = false) {
    storeTextPx(x, y, w, text, color, face, size, passAtlasSize(face), center);
}
static void passParagraph(int x, int y, int w, const char *text, unsigned color,
                          art::Face face = art::Body, float size = 12, int maxLines = 3) {
    if (!text || !*text) return;
    char line[192] = {};
    int used = 0, lines = 0;
    const float average = face == art::Slab ? .46f : .48f;
    const char *p = text;
    while (*p && lines < maxLines) {
        const char *end = strchr(p, ' ');
        if (!end) end = p + strlen(p);
        int len = int(end - p);
        if (len <= 0) break;
        int next = used + len + (used ? 1 : 0);
        if (used && next * size * average > w) {
            line[used] = 0;
            passText(x, y + lines * int(size * 1.35f), w, line, color, face, size, false);
            ++lines;
            used = 0;
            line[0] = 0;
            if (lines >= maxLines) break;
            while (*p == ' ') ++p;
            end = strchr(p, ' ');
            if (!end) end = p + strlen(p);
            len = int(end - p);
            next = len;
        }
        if (used) line[used++] = ' ';
        int copy = len;
        if (used + copy >= int(sizeof(line))) copy = int(sizeof(line)) - used - 1;
        memcpy(line + used, p, copy);
        used += copy;
        line[used] = 0;
        p = end + !!*end;
    }
    if (used && lines < maxLines)
        passText(x, y + lines * int(size * 1.35f), w, line, color, face, size, false);
}
static void passCircleClip(int cx, int cy, int radius, int x, int y, int w, int h,
                           unsigned color) {
    for (int j = -radius; j <= radius; ++j) {
        int yy = cy + j;
        if (yy < y || yy >= y + h) continue;
        int dx = int(sqrtf(std::max(0, radius * radius - j * j)));
        int left = std::max(x, cx - dx), right = std::min(x + w, cx + dx + 1);
        if (right > left) ui_quad(left, yy, right, yy + 1, color);
    }
}
static void passRays(int x, int y, int w, int h, int rarity) {
    storeRound(x, y, w, h, passRarityBase(rarity), 12);
    int cx = x + w / 2, cy = y + h / 2;
    passCircleClip(cx, cy, int(std::min(w, h) * .62f), x + 3, y + 3, w - 6, h - 6,
                   0x33ffffffu);
    passCircleClip(cx, cy, int(std::min(w, h) * .43f), x + 3, y + 3, w - 6, h - 6,
                   0x22ffffffu);
    for (int k = 0; k < 20; ++k) {
        float a = k * 6.2831853f / 20.f;
        int x0 = cx + int(cosf(a) * 18), y0 = cy + int(sinf(a) * 18);
        int x1 = cx + int(cosf(a) * std::min(w, h) * .62f);
        int y1 = cy + int(sinf(a) * std::min(w, h) * .62f);
        int steps = std::max(std::abs(x1 - x0), std::abs(y1 - y0));
        for (int j = 0; j <= steps; j += 3) {
            int xx = x0 + (x1 - x0) * j / std::max(1, steps);
            int yy = y0 + (y1 - y0) * j / std::max(1, steps);
            if (xx >= x + 3 && xx < x + w - 3 && yy >= y + 3 && yy < y + h - 3)
                ui_quad(xx, yy, xx + 3, yy + 3, 0x18ffffffu);
        }
    }
}
static void passButton(int x, int y, int w, int h, const char *text,
                       unsigned fill, unsigned ink = art::white, bool active = true) {
    storeRoundBox(x, y, w, h, fill, active ? art::white : 0xff6b5a70u, 8);
    passText(x + 5, y + int(h * .22f), w - 10, text, ink, art::Slab,
             std::min(14.f, h * .48f), true);
}
static void passPicado() {
    for (int x = 0; x < 640; x += 250)
        art::image(art::iconBase + 2, x, 46, 250, 18, false);
}
static void passHeader(const Account &a) {
    ui_quad(0, 46, 640, 480, 0xff2a0d38u);
    ui_quad(0, 54, 640, 94, 0xff140618u);
    ui_quad(0, 92, 640, 94, 0x66ffffffu);
    passPicado();
    storeRoundBox(8, 57, 28, 30, 0xffffd21fu, art::white, 6);
    passText(8, 63, 28, "T1", passInk, art::Slab, 17, true);
    passText(42, 56, 122, "TEMPORADA 1", art::yellow, art::Body, 9, false);
    passText(42, 67, 142, "NOCHE DE PANTEÓN", art::white, art::Display, 14, false);
    bool quests = a.page == 4;
    passButton(145, 59, 91, 24, "RECOMPENSAS", quests ? passMuted : art::pink,
               art::white, !quests);
    passButton(241, 59, 91, 24, "MISIONES", quests ? art::pink : passMuted,
               art::white, quests);
    int readyQuests = 0;
    for (int q = 0; q < 8; ++q)
        readyQuests += !(a.data.done & (1u << q)) && a.data.progress[q] >= goals[q];
    if (readyQuests) {
        storeCircle(326, 62, 8, passInk);
        storeCircle(326, 62, 6, art::yellow);
        char n[8]; snprintf(n, sizeof(n), "%d", readyQuests);
        passText(320, 57, 12, n, passInk, art::Body, 10, true);
    }
    char level[32]; snprintf(level, sizeof(level), "Nv. %d", a.data.tier);
    passButton(354, 59, 45, 23, level, art::pink, art::white, false);
    ui_quad(401, 61, 476, 79, art::white);
    ui_quad(403, 63, 474, 77, 0xff120416u);
    float fraction = a.data.tier >= 12 ? 1.f : float(a.data.passXP) / 300.f;
    ui_quad(403, 63, 403 + int(71 * fraction), 77, 0xfff5a614u);
    char xp[32]; snprintf(xp, sizeof(xp), "%d/300 XP", a.data.passXP);
    passText(403, 65, 71, xp, art::white, art::Body, 9, true);
    if (a.available > 0) {
        passButton(480, 59, 72, 23, "RECLAMAR", art::pink, art::white, true);
    } else {
        passButton(480, 59, 72, 23, "RECOMPENSAS", passMuted, art::white, false);
    }
    passButton(558, 59, 74, 23, a.data.gold ? "ORO ACTIVO" : "PASE ORO · 500",
               a.data.gold ? 0xff8a4300u : 0xffffd21fu,
               a.data.gold ? art::white : passInk, false);
}
static void passCast(const Account &a, int x, int y) {
    passText(x, y - 15, 58, "PROBAR EN", art::white, art::Body, 9, false);
    passText(x + 60, y - 15, 130, FIGHTER_NAMES[a.passCast], art::yellow,
             art::Slab, 10, false);
    for (int p = 0; p < 6; ++p) {
        int xx = x + p * 31;
        if (p == a.passCast) storeRound(xx - 2, y - 2, 29, 29, art::yellow, 6);
        art::image(art::portrait(p, a.data.skin[p]), xx, y, 25, 25, true);
    }
}
static const char *passAction(const Account &a, int index) {
    int lane = index / 12, level = index % 12;
    if (level >= a.data.tier || (lane && !a.data.gold)) return "BLOQUEADO";
    if (!(a.data.claimed[lane] & (1u << level))) return "RECLAMAR";
    int item = rewardItemId(index);
    if (item >= 0) {
        bool worn = item < 11 ? a.data.skin[a.passCast] == item
                              : a.data.fest[a.passCast] == item - 11;
        return worn ? "EQUIPADO" : "EQUIPAR";
    }
    if (rewardTitleId(index)) return a.data.title == index ? "QUITAR" : "EQUIPAR";
    if (rewardFrameId(index)) return a.data.frame == index ? "QUITAR" : "EQUIPAR";
    return "TUYO";
}
static void passHero(const Account &a) {
    int lane = a.page - 2, level = a.row, index = lane * 12 + level;
    int rarity = passRarity(lane, level);
    bool claimed = (a.data.claimed[lane] & (1u << level)) != 0;
    bool locked = level >= a.data.tier || (lane && !a.data.gold);
    storeRound(14, 101, 210, 196, art::white, 12);
    passRays(16, 103, 206, 192, rarity);
    art::image(art::prizeArt[index], 28, 125, 182, 126, true);
    passButton(20, 106, 62, 20, lane ? "ORO" : "GRATIS",
               lane ? 0xff8a4300u : passCream, passInk, false);
    char levelText[32]; snprintf(levelText, sizeof(levelText), "NIVEL %d", level + 1);
    passButton(20, 267, 72, 21, levelText, passInk, art::white, false);
    passButton(133, 267, 84, 21, locked ? "BLOQUEADO" : claimed ? "RECLAMADO" : "DISPONIBLE",
               claimed ? passMuted : art::pink, art::white, false);

    storeRoundBox(236, 101, 390, 196, passPanel, art::white, 12);
    static const char *const rarityNames[4] = {"COMÚN", "RARO", "ÉPICO", "LEYENDA"};
    passButton(246, 108, 122, 20, rarityNames[rarity], passRarityInk(rarity), passInk, false);
    char meta[40]; snprintf(meta, sizeof(meta), "NIVEL %d DE 12", level + 1);
    passText(500, 112, 112, meta, art::white, art::Body, 10, false);
    passText(246, 136, 220, art::prizeName[index], art::white, art::Slab, 18, false);
    passParagraph(246, 158, 220, art::description[index], art::white, art::Body, 11, 3);
    passButton(477, 174, 139, 28, passAction(a, index),
               locked ? passMuted : claimed ? passBlue : art::pink, art::white, false);
    passButton(477, 218, 139, 28, "+1 NIVEL · 120", 0xff2a0d38u, art::yellow, false);
    if (rewardItemId(index) >= 0) passCast(a, 390, 260);
    else passParagraph(246, 230, 210, "Gana XP jugando luchas o completando misiones.",
                       art::white, art::Body, 11, 2);
}
