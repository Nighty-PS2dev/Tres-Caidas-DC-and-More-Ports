static const char *passShortName(int index) {
    static const char *const names[24] = {
        "50 FICHAS", "TÍTULO", "75 FICHAS", "TROMPO", "PICADO", "100 FICHAS",
        "ALMA", "150 FICHAS", "VELA", "ALEBRIJE", "200 FICHAS", "ORO",
        "DONA", "FORZUDO", "SARAPE", "120 FICHAS", "TALAVERA", "LAGARTIJAS",
        "CEMPASÚCHIL", "MEDIANOCHE", "FLAMAS", "250 FICHAS", "MAROMA", "PANTEÓN"
    };
    return index >= 0 && index < 24 ? names[index] : "";
}
static void passCheck(int x,int y,unsigned color){
    for(int j=0;j<9;j++){
        int yy=y+2-std::abs(j-3);
        ui_quad(x-4+j,yy,x-2+j,yy+2,color);
    }
}
static void passTrackCard(const Account &a, int lane, int level, int x, int y) {
    int index = lane * 12 + level;
    bool selected = a.page == lane + 2 && a.row == level;
    bool claimed = (a.data.claimed[lane] & (1u << level)) != 0;
    bool locked = level >= a.data.tier || (lane && !a.data.gold);
    const int w=level==11?120:94;
    unsigned base=passRarityBase(passRarity(lane,level));
    storeRoundBox(x,y,w,56,claimed?passCream:base,selected?art::yellow:passInk,6);
    art::image(art::prizeArt[index],x+3,y+2,w-6,34,true);
    if(locked) ui_quad(x+2,y+2,x+w-2,y+54,0x77231431u);
    if(!locked && !claimed){
        ui_quad(x+2,y+35,x+w-2,y+54,art::pink);
        passText(x+3,y+36,w-6,"¡RECLAMAR!",art::white,art::Slab,12,true);
    }else passText(x+3,y+36,w-6,passShortName(index),claimed?passInk:art::white,art::Slab,11,true);
    if(claimed){
        storeCircle(x+w-13,y+13,9,art::white);
        storeCircle(x+w-13,y+13,8,0xff17a34fu);
        passCheck(x+w-13,y+13,art::white);
    }else if(locked){
        unsigned ink=lane && !a.data.gold && level<a.data.tier?art::yellow:art::white;
        storeCircle(x+w-13,y+13,9,passInk);
        storeCircle(x+w-13,y+11,4,ink);
        storeCircle(x+w-13,y+11,2,passInk);
        ui_quad(x+w-18,y+12,x+w-8,y+18,ink);
    }
    if(selected) ui_quad(x+8,y,x+w-8,y+4,art::yellow);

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
    ui_quad(0, 339, 640, 480, 0xff120416u);
    ui_quad(0, 339, 54, 480, passPanel);
    passText(4, 346, 46, "GRATIS", art::yellow, art::Slab, 10, true);
    int claimedCount=0;
    for(int i=0;i<12;i++)claimedCount+=(a.data.claimed[0]>>i)&1;
    char count[32]; snprintf(count, sizeof(count), "%d/12",claimedCount);
    passText(4, 361, 46, count, art::white, art::Body, 9, true);
    passText(4, 387, 46, "NV.", art::white, art::Body, 10, true);
    passText(4, 414, 46, "ORO", a.data.gold ? art::yellow : 0xffb9a8bd,
             art::Slab, 10, true);
    passText(4, 429, 46, a.data.gold ? "ACTIVO" : "BLOQ.", art::white,
             art::Body, 8, true);
    int first = std::max(0, std::min(7, a.row - 2));
    for (int lane = 0; lane < 2; ++lane) {
        int y = lane ? 420 : 342;
        for (int column = 0; column < 6; ++column) {
            int level = first + column;
            if (level < 12) passTrackCard(a, lane, level, 64 + column * 102, y);
        }
    }
    ui_quad(64, 408, 640, 413, 0xff6b5a70u);
    for (int column = 0; column < 6; ++column) {
        int level = first + column;
        if (level >= 12) continue;
        int x = 64 + column * 102 + 47;
        if(level==11)x+=13;
        bool current=level+1==a.data.tier;
        if(level<a.data.tier)ui_quad(column?x-90:x-47,408,x,413,art::yellow);
        int half=level==11?26:current?18:14;
        storeRoundBox(x-half,400,half*2,20,level==11?art::yellow:current?art::pink:
                      level<a.data.tier?0xff17a34fu:passMuted,current?art::yellow:art::white,7);
        char n[16]; snprintf(n, sizeof(n), "%d", level + 1);
        passText(x - 9, 403, 18, n, level==11?passInk:art::white, art::Slab, 11, true);
    }

}

static const char *const questNames[8] = {
    "Función del día", "Vuelta por el pase", "Cambio de look",
    "Estrella del cartel", "Cazador de tesoros", "Estilo propio",
    "Rey de la lona", "Noche de panteón"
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
    const int h = 106;
    storeRoundBox(x,y,300,h,passCream,selected ? art::yellow : art::white,10);
    ui_quad(x+2,y+5,x+9,y+h-5,ready?art::pink:0xff0b91deu);
    storeRoundBox(x+18,y+32,40,40,ready?art::pink:passInk,art::white,7);
    shop::image(shop::SH_QUEST_0+q,x+24,y+38,28,28,false,ready?art::white:art::yellow);
    passParagraph(x+70,y+8,102,questNames[q],passInk,art::Slab,14,2);
    passParagraph(x+70,y+41,112,questDescriptions[q],0xff5a4058u,art::Body,11,3);
    char xp[32]; snprintf(xp,sizeof(xp),"+%d XP",prizes[q]);
    passButton(x+226,y+22,60,22,xp,passInk,art::yellow,false);
    const char *action=done?"Hecho":ready?"¡Reclamar!":"+1 Progreso";
    passButton(x+185,y+51,101,30,action,done?passMuted:ready?art::pink:0xff098eda,art::white,true);
    storeRound(x+70,y+85,67,10,passInk,5);
    storeRound(x+72,y+87,63,6,0xffd8c8dc,3);
    float fraction = float(a.data.progress[q]) / goals[q];
    ui_quad(x + 72, y + 87, x + 72 + int(63 * fraction), y + 93,
            0xff17a34fu);
    char progress[32]; snprintf(progress, sizeof(progress), "%d/%d", a.data.progress[q], goals[q]);
    passText(x + 155, y + 82, 38, progress, passInk, art::Body, 12, false);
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
    passText(25, 116, 100, "COMPLETADOS", art::white, art::Body, 12, false);
    char value[32]; snprintf(value, sizeof(value), "%d/8", done);
    passText(25, 132, 100, value, 0xff2ee66bu, art::Slab, 18, false);
    passText(118, 116, 100, "POR RECLAMAR", art::white, art::Body, 12, false);
    snprintf(value, sizeof(value), "%d", ready);
    passText(118, 132, 100, value, art::pink, art::Slab, 18, false);
    passText(211, 116, 150, "XP DISPONIBLE", art::white, art::Body, 12, false);
    if(xp>=1000)snprintf(value,sizeof(value),"+%d,%03d XP",xp/1000,xp%1000);
    else snprintf(value,sizeof(value),"+%d XP",xp);
    passText(211, 132, 150, value, art::yellow, art::Slab, 18, false);
    passButton(454, 117, 157, 36, "+150 XP RÁPIDO", art::pink, art::white, true);

    const int xs[2] = {13, 327};
    for (int column = 0; column < 2; ++column) {
        storeRoundBoxW(xs[column], 180, 300, 56, 0xff210b20, art::white, 13,3);
        int x=xs[column];
        unsigned accent=column?art::pink:art::yellow;
        ui_quad(x+2,185,x+9,229,accent);
        if(column)shop::image(shop::SH_QUEST_0+1,x+19,198,18,18,false,accent);
        else {
            storeCircle(x+28,207,5,art::yellow);
            for(int i=0;i<8;i++){
                int dx=int(9*cosf(i*.78539816f)),dy=int(9*sinf(i*.78539816f));
                ui_quad(x+27+dx,206+dy,x+29+dx,208+dy,art::white);
            }
        }
        passText(x+46,188,155,column?"DESAFÍOS DE":"RETOS DEL",art::white,art::Slab,16);
        passText(x+46,206,155,column?"PANTEÓN":"DÍA",art::white,art::Slab,16);
        storeRound(x+208,192,82,32,column?art::pink:passMuted,6);
        passParagraph(x+215,194,68,column?"TEMPORADA 1":"REINICIO EN 11H",
                      column?art::white:accent,art::Body,11,2);
    }
    // Two visible slots per column, with three daily and five season quests.
    for (int q = 0; q < 8; ++q) {
        int column = q < 3 ? 0 : 1;
        int local = column ? q - 3 : q;
        int selectedLocal = a.row >= 3 ? a.row - 3 : a.row;
        bool selectedColumn = (a.row >= 3) == (column == 1);
        int scroll = selectedColumn ? std::max(0, std::min(column ? 3 : 1, selectedLocal - 1)) : 0;
        int y = 241 + (local - scroll) * 112;
        if (y < 241 || y + 106 > 466) continue;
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
    for (int x = 34; x < 606; x += 143)
        art::image(art::iconBase + 2, x, 86, 143, 12, false);
    const int ids[3] = {23, 18, 22};
    const char *badges[3] = {"NV. 12 · EXCLUSIVO", "NV. 7 · EXCLUSIVO", "NV. 11 · LEYENDA"};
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
        passCheck(x+14,y+12,art::yellow);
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
