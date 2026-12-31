static const char *passShortName(int index) {
    static const char *const names[24] = {
        "50 FICHAS", "TÍTULO", "75 FICHAS", "TROMPO", "PICADO", "100 FICHAS",
        "ALMA", "150 FICHAS", "VELA", "ALEBRIJE", "200 FICHAS", "ORO",
        "DONA", "FORZUDO", "SARAPE", "120 FICHAS", "TALAVERA", "LAGARTIJAS",
        "CEMPASÚCHIL", "MEDIANOCHE", "FLAMAS", "250 FICHAS", "MAROMA", "PANTEÓN"
    };
    return index >= 0 && index < 24 ? names[index] : "";
}
static void passTrackCard(const Account &a, int lane, int level, int x, int y) {
    int index = lane * 12 + level;
    bool selected = a.page == lane + 2 && a.row == level;
    bool claimed = (a.data.claimed[lane] & (1u << level)) != 0;
    bool locked = level >= a.data.tier || (lane && !a.data.gold);
    unsigned fill = locked ? 0xff2a2034u : claimed ? 0xff315b62u : passRarityBase(passRarity(lane, level));
    storeRoundBox(x, y, 94, 58, fill, selected ? art::yellow : art::white, 7);
    if (locked) ui_quad(x + 3, y + 3, x + 91, y + 55, 0x66120416u);
    art::image(art::prizeArt[index], x + 5, y + 4, 84, 32, true);
    passText(x + 4, y + 38, 86, passShortName(index), locked ? 0xffb9a8bd : art::white,
             art::Slab, 10, true);
    ui_quad(x + 4, y + 52, x + 90, y + 55,
            locked ? 0xff6b5a70u : claimed ? 0xff17a34fu : art::pink);
}
static void passFooter(const Account &a, const char *text) {
    ui_quad(0, 466, 640, 480, passInk);
    passText(12, 469, 616, text, art::white, art::Body, 11, true);
    (void)a;
}
static void passTrack(const Account &a) {
    passHero(a);
    ui_quad(0, 310, 640, 339, passPanel);
    // Colored swatches instead of bullet glyphs: the PS3 body font has no "●".
    static const struct { const char *label; unsigned ink; int x; } legend[] = {
        {"RECLAMADO", 0xff17a34fu, 14}, {"DISPONIBLE", 0xfff5248cu, 104},
        {"ACTUAL", 0xffffd21fu, 200}, {"BLOQUEADO", 0xff5a455fu, 268},
    };
    for (const auto &item : legend) {
        ui_quad(item.x, 320, item.x + 8, 328, item.ink);
        passText(item.x + 11, 316, 80, item.label, art::white, art::Body, 9, false);
    }
    passButton(492, 313, 62, 20, "MI NIVEL", 0xff2a0d38u, art::yellow, false);
    passButton(560, 313, 28, 20, "<", passMuted, art::white, false);
    passButton(594, 313, 28, 20, ">", passMuted, art::white, false);
    ui_quad(0, 339, 640, 466, 0xff120416u);
    ui_quad(0, 339, 54, 466, passPanel);
    passText(4, 346, 46, "GRATIS", art::yellow, art::Slab, 10, true);
    char count[32]; snprintf(count, sizeof(count), "%d/12", a.data.tier);
    passText(4, 361, 46, count, art::white, art::Body, 9, true);
    passText(4, 387, 46, "NV.", art::white, art::Body, 10, true);
    passText(4, 414, 46, "ORO", a.data.gold ? art::yellow : 0xffb9a8bd,
             art::Slab, 10, true);
    passText(4, 429, 46, a.data.gold ? "ACTIVO" : "BLOQ.", art::white,
             art::Body, 8, true);
    int first = std::max(0, std::min(6, a.row - 2));
    for (int lane = 0; lane < 2; ++lane) {
        int y = lane ? 405 : 342;
        for (int column = 0; column < 6; ++column) {
            int level = first + column;
            if (level < 12) passTrackCard(a, lane, level, 64 + column * 102, y);
        }
    }
    ui_quad(64, 400, 640, 403, 0xff6b5a70u);
    for (int column = 0; column < 6; ++column) {
        int level = first + column;
        if (level >= 12) continue;
        int x = 64 + column * 102 + 47;
        storeCircle(x, 401, 7, level + 1 == a.data.tier ? art::pink : passMuted);
        char n[8]; snprintf(n, sizeof(n), "%d", level + 1);
        passText(x - 7, 397, 14, n, art::white, art::Body, 8, true);
    }
    passFooter(a, "L1/R1 PISTA   X ACCIÓN   TRIÁNGULO LUCHADOR   O VOLVER");
}

static const char *const questNames[8] = {
    "FUNCIÓN DEL DÍA", "VUELTA POR EL PASE", "CAMBIO DE LOOK",
    "ESTRELLA DEL CARTEL", "CAZADOR DE TESOROS", "ESTILO PROPIO",
    "REY DE LA LONA", "NOCHE DE PANTEÓN"
};
static const char *const questDescriptions[8] = {
    "Juega 1 lucha en cualquier modo.", "Explora la pista de recompensas hoy.",
    "Equipa un traje, festejo o título.", "Termina 3 luchas completas.",
    "Reclama 2 recompensas del Pase.", "Personaliza a tus luchadores 2 veces.",
    "Consigue 1 victoria en cualquier modo.", "Lucha en el mapa Panteón."
};
static void questCard(const Account &a, int q, int x, int y) {
    bool done = (a.data.done & (1u << q)) != 0;
    bool ready = !done && a.data.progress[q] >= goals[q];
    bool selected = a.row == q;
    int h = 88;
    storeRoundBox(x, y, 300, h, passCream, selected ? art::yellow : art::white, 9);
    ui_quad(x + 2, y + 2, x + 8, y + h - 2, q < 3 ? art::pink : passBlue);
    storeRoundBox(x + 12, y + 24, 40, 40, passInk, art::white, 7);
    shop::image(shop::SH_QUEST_0 + q, x + 18, y + 30, 28, 28, false);
    passText(x + 60, y + 9, 132, questNames[q], passInk, art::Slab, 12, false);
    passParagraph(x + 60, y + 27, 132, questDescriptions[q], 0xff5a4058u,
                  art::Body, 9, 2);
    char xp[32]; snprintf(xp, sizeof(xp), "+%d XP", prizes[q]);
    passButton(x + 198, y + 9, 92, 20, xp, passInk, art::yellow, false);
    const char *action = done ? "HECHO" : ready ? "RECLAMAR" : "+1 PROGRESO";
    passButton(x + 198, y + 39, 92, 27, action,
               done ? passMuted : ready ? art::pink : passBlue, art::white, false);
    ui_quad(x + 60, y + 68, x + 190, y + 73, 0xffd8c8dc);
    float fraction = float(a.data.progress[q]) / goals[q];
    ui_quad(x + 60, y + 68, x + 60 + int(130 * fraction), y + 73,
            done ? 0xff17a34fu : ready ? art::pink : 0xff17a34fu);
    char progress[32]; snprintf(progress, sizeof(progress), "%d/%d", a.data.progress[q], goals[q]);
    passText(x + 60, y + 75, 130, progress, passInk, art::Body, 9, false);
}
static void passQuests(const Account &a) {
    int done = 0, ready = 0, xp = 0;
    for (int q = 0; q < 8; ++q) {
        if (a.data.done & (1u << q)) ++done;
        else {
            xp += prizes[q];
            ready += a.data.progress[q] >= goals[q];
        }
    }
    storeRoundBox(13, 108, 614, 58, passPanel, art::white, 10);
    passText(25, 116, 100, "COMPLETADOS", art::white, art::Body, 9, false);
    char value[32]; snprintf(value, sizeof(value), "%d/8", done);
    passText(25, 132, 100, value, 0xff2ee66bu, art::Slab, 18, false);
    passText(137, 116, 100, "POR RECLAMAR", art::white, art::Body, 9, false);
    snprintf(value, sizeof(value), "%d", ready);
    passText(137, 132, 100, value, art::pink, art::Slab, 18, false);
    passText(249, 116, 150, "XP DISPONIBLE", art::white, art::Body, 9, false);
    snprintf(value, sizeof(value), "+%d XP", xp);
    passText(249, 132, 150, value, art::yellow, art::Slab, 18, false);
    passButton(454, 117, 157, 36, "+150 XP RÁPIDO", art::pink, art::white, true);

    const int xs[2] = {13, 327};
    for (int column = 0; column < 2; ++column) {
        storeRoundBox(xs[column], 180, 300, 54, passPanel, art::white, 9);
        passText(xs[column] + 12, 190, 210, column ? "DESAFÍOS DE PANTEÓN" : "RETOS DEL DÍA",
                 art::white, art::Slab, 16, false);
        passButton(xs[column] + 218, 190, 70, 22, column ? "TEMPORADA 1" : "REINICIO EN 11H",
                   column ? art::pink : passMuted, art::white, false);
    }
    // Each column keeps its own native scroll position.  The selected quest
    // remains visible without turning the D-pad into a different page action.
    // Two full cards fit above the footer (241..466).  The selected card in
    // each column is kept in the lower visible slot; partially covered cards
    // are never drawn, so no quest is cut by the footer.
    for (int q = 0; q < 8; ++q) {
        int column = q < 3 ? 0 : 1;
        int local = column ? q - 3 : q;
        int selectedLocal = a.row >= 3 ? a.row - 3 : a.row;
        bool selectedColumn = (a.row >= 3) == (column == 1);
        int scroll = selectedColumn ? std::max(0, std::min(1, selectedLocal - 1)) : 0;
        int y = 241 + (local - scroll) * 95;
        if (y < 241 || y + 88 > 466) continue;
        questCard(a, q, xs[column], y);
    }
    passFooter(a, "CRUCETA MISIÓN   X AVANZAR / RECLAMAR   O VOLVER");
}
static void passUpgrade(const Account &a, int ch) {
    for (int i = 0; i < 2; ++i) {
        int x = 27 + i * 300;
        storeRoundBox(x, 131, 280, 254, a.row == i ? art::pink : passPanel,
                      a.row == i ? art::yellow : art::white, 12);
        art::image(i ? art::prizeArt[23] : art::iconBase + 1,
                   x + 38, 151, 204, 139, true);
        passText(x + 15, 301, 250, i ? "PASE ORO" : "SUBIR UN NIVEL",
                 art::white, art::Slab, 22, true);
        char price[64];
        snprintf(price, sizeof(price), "%s", i ? (a.data.gold ? "ACTIVO" : "500 FICHAS")
                                           : (a.data.tier == 12 ? "MÁXIMO" : "120 FICHAS"));
        passText(x + 15, 336, 250, price, art::yellow, art::Slab, 18, true);
    }
    char status[100];
    snprintf(status, sizeof(status), "NV %d    %d XP    %d CORONAS", a.data.level,
             a.data.xp, a.data.crowns[ch]);
    passText(20, 402, 600, status, art::yellow, art::Body, 13, true);
    passFooter(a, "X COMPRAR / ACTIVAR   O VOLVER");
}
static void passGoldModal(const Account &a) {
    ui_quad(0, 0, 640, 480, 0xb01d0b1fu);
    storeRound(20, 18, 600, 444, art::yellow, 20);
    storeRound(26, 24, 588, 432, 0xff6b2b91u, 16);
    ui_quad(34, 32, 606, 86, 0xfff5248cu);
    ui_quad(34, 65, 606, 86, 0xff8a4300u);
    passText(45, 38, 520, "¡PASE ORO · PANTEÓN!", art::white, art::Display, 24, false);
    passText(45, 67, 520, "DESBLOQUEA LOS 12 NIVELES DORADOS DE LA TEMPORADA 1",
             art::white, art::Body, 11, false);
    storeCircle(590, 46, 15, art::pink);
    passText(580, 36, 20, "X", art::white, art::Slab, 18, true);
    for (int x = 34; x < 606; x += 250)
        art::image(art::iconBase + 2, x, 86, 250, 12, false);
    const int ids[3] = {18, 22, 23};
    const char *badges[3] = {"NV. 12 · EXCLUSIVO", "NV. 11 · LEYENDA", "NV. 12 · LEYENDA"};
    for (int i = 0; i < 3; ++i) {
        int x = 45 + i * 190;
        storeRoundBox(x, 108, 170, 190, passCream, art::yellow, 10);
        passButton(x + 10, 116, 150, 20, badges[i], art::pink, art::white, false);
        art::image(art::prizeArt[ids[i]], x + 12, 140, 146, 112, true);
        passText(x + 10, 258, 150, art::prizeName[ids[i]], passInk, art::Slab, 16, true);
    }
    const char *perks[4] = {
        "2 TRAJES EXCLUSIVOS DE TEMPORADA 1", "5 TRAJES ADICIONALES DE LUJO",
        "3 FESTEJOS ANIMADOS PARA EL RING", "+370 FICHAS DE RETORNO DIRECTO"
    };
    for (int i = 0; i < 4; ++i) {
        int x = 45 + (i % 2) * 280, y = 315 + (i / 2) * 30;
        storeRoundBox(x, y, 260, 24, 0x33120416u, 0x33ffffffu, 7);
        passText(x + 8, y + 4, 18, "✓", art::yellow, art::Body, 13, false);
        passText(x + 28, y + 4, 224, perks[i], art::white, art::Body, 10, false);
    }
    bool demo = a.data.coins < 500;
    char status[100];
    snprintf(status, sizeof(status), demo ? "FALTAN %d FICHAS" : "SALDO TRAS COMPRA   %d",
             demo ? 500 - a.data.coins : a.data.coins - 500);
    passText(45, 382, 540, status, art::white, art::Body, 12, false);
    passButton(45, 414, 270, 30, demo ? "X ACTIVAR PRUEBA GRATIS" : "X ACTIVAR POR 500 FICHAS",
               demo ? passMuted : art::pink, art::white, true);
    passButton(325, 414, 260, 30, "O CANCELAR", passMuted, art::white, false);
}
static void drawPassAccount(const Account &a, int ch) {
    storeTop(a, false);
    passHeader(a);
    if (a.page <= 3) passTrack(a);
    else if (a.page == 4) passQuests(a);
    else passUpgrade(a, ch);
    if (a.modal) passGoldModal(a);
}
