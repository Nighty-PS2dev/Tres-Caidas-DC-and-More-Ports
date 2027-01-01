// Modular Vestidor composition.  The left side is deliberately left
// transparent: main.cpp draws the animated fighter there over the procedural stage
// before this UI is composited.  Only the native panels and cards are
// painted here, so the portrait cannot cover the 3D scene.

static int vestBackground(int cat, int row) {
    if (cat == 1) {
        static const int ids[7] = {
            shop::SH_TRAJES_DONA, shop::SH_TRAJES_SARAPE, shop::SH_TRAJES_TALAVERA,
            shop::SH_TRAJES_MEDIANOCHE, shop::SH_TRAJES_FLAMAS,
            shop::SH_TRAJES_ALEBRIJE, shop::SH_TRAJES_ORO
        };
        return row >= 2 && row <= 8 ? ids[row - 2] : -1;
    }
    if (cat == 2) {
        static const int ids[4] = {
            shop::SH_FESTEJOS_FORZUDO, shop::SH_FESTEJOS_TROMPO,
            shop::SH_FESTEJOS_LAGARTIJAS, shop::SH_FESTEJOS_MAROMA
        };
        return row >= 2 && row <= 5 ? ids[row - 2] : -1;
    }
    return -1;
}
static int vestModel(int cat, int row) {
    if (cat == 1) {
        static const int ids[7] = {
            shop::SH_MODEL_T_0, shop::SH_MODEL_T_1, shop::SH_MODEL_T_2,
            shop::SH_MODEL_T_3, shop::SH_MODEL_T_4, shop::SH_MODEL_T_5,
            shop::SH_MODEL_T_6
        };
        return row >= 2 && row <= 8 ? ids[row - 2] : -1;
    }
    if (cat == 2) {
        static const int ids[4] = {
            shop::SH_MODEL_F_0, shop::SH_MODEL_F_1,
            shop::SH_MODEL_F_2, shop::SH_MODEL_F_3
        };
        return row >= 2 && row <= 5 ? ids[row - 2] : -1;
    }
    return -1;
}
static void vestArt(const Account &a, int cat, int row, int x, int y, int w, int h) {
    int ch=cat==0?row:a.dressChar;
    int skin=cat==1?row:a.data.skin[ch];
    int pose=cat==2?2+row:cat;
    bool cover=a.dressCat<0;
    if(shop::vestCard(cover?cat:3+row,ch,skin,pose,x,y,w,h,cover?16:0))return;
    int bg = vestBackground(cat, row), model = vestModel(cat, row);
    if (bg >= 0) shop::image(bg, x, y, w, h, true);
    else ui_quad(x, y, x + w, y + h, cat == 0 ? 0xff512b6au : passRarityBase(1));
    if (model >= 0) {
        shop::image(model, x, y, w, h, true);
        return;
    }
    int id = -1;
    if (cat == 0) id = art::portrait(row, a.data.skin[row]);
    else if (cat == 1) {
        id = row >= 0 && row < 18 ? art::featured[row] : -1;
        if (id < 0) id = art::portrait(a.dressChar, row);
    } else {
        id = row >= 0 && row < 6 ? art::featured[11 + row] : -1;
        if (id < 0) id = art::portrait(a.dressChar, a.data.skin[a.dressChar]);
    }
    if (id >= 0) art::image(id, x, y, w, h, true);
}
static void vestDiagonal(int x, int y, int w, int h, unsigned color, int diagonal = 26) {
    for (int j = 0; j < h; ++j) {
        int left = diagonal * (h - 1 - j) / std::max(1, h - 1);
        ui_quad(x + left, y + j, x + w, y + j + 1, color);
    }
}
static void vestPlate(const Account &a, int shelf) {
    int x = shelf ? 55 : 87, w = shelf ? 159 : 184;
    storePlate(x, 410, w, 51, art::ink);
    const char *title=FIGHTER_NAMES[a.dressChar],*subtitle=storeDisplayNicks[a.dressChar];
    char preview[72];
    if(shelf && a.dressCat>0){
        static const int suits[]={0,0,1,1,1,2,2,2,3,2,3},fest[]={0,0,1,1,2,3};
        static const char *const rarity[]={"Común","Raro","Épico","Leyenda"};
        title=a.dressCat==1?SKIN_NAMES[a.row]:FEST_NAMES[a.row];
        snprintf(preview,sizeof(preview),"%s, %s",rarity[a.dressCat==1?suits[a.row]:fest[a.row]],
                 vestOwned(a.data,a.dressCat,a.row)?"Es tuyo":"vista previa");
        subtitle=preview;
    }
    storeTextPx(x+12,415,w-24,title,art::white,art::Slab,20,16,true);
    storeTextPx(x+12,438,w-24,subtitle,art::white,art::Body,13,17,true);
}
static void vestWho(const Account &a) {
    for (int i = 0; i < 3; ++i) {
        int y = 60 + i * 45;
        storeRoundBox(14, y, 68, 36, i == 0 ? art::pink : passMuted,
                      art::white, 8);
        storeTextPx(18, y + 9, 60, i ? i == 1 ? "J2 +" : "J3 +" : "J1",
                    art::white, art::Slab, 17, 16, true);
    }
}
static void vestCategories(const Account &a) {
    vestWho(a);
    vestPlate(a, false);
    const char *titles[3] = {"Luchador", "Trajes", "Festejos"};
    for (int cat = 0; cat < 3; ++cat) {
        int x = 358-(a.row==cat?13:0), y = 74 + cat * 129, h = 120;
        bool selected = a.row == cat;
        vestDiagonal(x, y, 157, h, selected ? art::pink : art::ink,16);
        int current = cat == 0 ? a.dressChar : cat == 1 ? a.data.skin[a.dressChar] : a.data.fest[a.dressChar];
        storeTextPx(x + 26, y + 25, 108, titles[cat], art::white, art::Slab, 20, 16, false);
        const char *name = cat == 0 ? FIGHTER_NAMES[current] : cat == 1 ? SKIN_NAMES[current] : FEST_NAMES[current];
        if(cat)storeCircle(x+31,y+62,5,passCream);
        storeTextPx(x + (cat?42:26), y + 54, cat?94:110, name, art::white, art::Body, 14, 17, false);
        int total = cat == 0 ? 6 : cat == 1 ? 11 : 6;
        int owned = cat == 0 ? 6 : vestOwnedCount(a.data, cat);
        char count[32]; snprintf(count, sizeof(count), "%s %d de %d",
                                 cat == 0 ? "6 luchadores" : cat == 1 ? "Tienes" : "Tienes", owned, total);
        if(cat==0)snprintf(count,sizeof(count),"6 luchadores");
        storeTextPx(x + 26, y + 74, 112, count, 0xffcdbfd0u, art::Body, 13, 17, false);
        vestArt(a, cat, current, x+141, y, 153, h);

    }
    // Keep the shortcut next to the player selectors, clear of the plate.
    storeTextPx(12,198,73,"TRIÁNGULO",art::white,art::Body,11,17,true);
}
static void vestShelf(const Account &a) {
    // The sheet starts at x=230 in the 640 px reference, leaving the animated
    // doll and its plate visible on the left.
    ui_quad(230, 46, 640, 480, art::ink);
    storeCircle(270, 78, 20, 0xff3d2b42u);
    storeTextPx(260, 66, 20, "<", art::white, art::Slab, 20, 16, true);
    const char *titles[3] = {"Luchador", "Trajes", "Festejos"};
    for (int cat = 0; cat < 3; ++cat) {
        int x = 310 + cat * 79;
        storeTextPx(x, 66, 72, titles[cat], cat == a.dressCat ? art::white : 0xffb7a5bbu,
                    art::Slab, 15, 16, false);
        if (cat == a.dressCat) ui_quad(x, 91, x + 72, 93, art::pink);
    }
    int count = a.dressCat == 0 ? 6 : a.dressCat == 1 ? 11 : 6;
    int cardH = a.dressCat == 0 ? 179 : 132;
    int rows = (count + 2) / 3;
    int scroll = a.dressCat == 0 ? 0 : std::max(0, std::min(rows - 2, a.row / 3 - 1));
    for (int i = 0; i < count; ++i) {
        int col = i % 3, line = i / 3;
        int x = 258 + col * 125, y = 101 + (line - scroll) * (cardH + 6);
        if (y < 93 || y+cardH > 480) continue;
        bool selected = i == a.row;
        bool equipped = a.dressCat == 0 ? i == a.dressChar
                           : a.dressCat == 1 ? a.data.skin[a.dressChar] == i
                           : a.data.fest[a.dressChar] == i;
        bool owned = vestOwned(a.data, a.dressCat, i);
        int rarity = a.dressCat == 0 ? 0 : a.dressCat == 1 ? (i < 2 ? 0 : i == 8 || i == 10 ? 3 : i >= 5 ? 2 : 1)
                           : (i < 2 ? 0 : i == 5 ? 3 : i == 4 ? 2 : 1);
        storeRound(x, y, 119, cardH, selected ? art::yellow : art::white, 9);
        storeRound(x + 2, y + 2, 115, cardH - 4,
                   owned ? passRarityBase(rarity) : 0xff3a2740u, 7);
        int artH = a.dressCat == 0 ? 120 : 72;
        vestArt(a, a.dressCat, i, x + 4, y + 4, 111, artH);
        ui_quad(x + 2, y + artH + 4, x + 117, y + cardH - 2,
                equipped ? art::yellow : rarity == 0 ? passCream : selected ? art::pink : passRarityBase(rarity));
        const char *name = a.dressCat == 0 ? FIGHTER_NAMES[i]
                             : a.dressCat == 1 ? SKIN_NAMES[i] : FEST_NAMES[i];
        unsigned textInk = equipped || rarity == 0 ? passInk : art::white;
        storeTextPx(x + 7, y + artH + 10, 105, name, textInk, art::Slab, 13, 16, false);
        char status[48];
        if (equipped) snprintf(status, sizeof(status), "PUESTO");
        else if (owned) snprintf(status, sizeof(status), "ES TUYO");
        else snprintf(status, sizeof(status), "%d FICHAS", a.data.price(a.dressCat == 1 ? i : 11 + i));
        storeTextPx(x + 7, y + artH + 31, 105, status, textInk, art::Body, 12, 17, false);
        if (equipped) ui_quad(x + 5, y + 5, x + 114, y + 7, art::yellow);
    }
    vestWho(a);
    vestPlate(a, true);

}
static void drawVestidorModular(const Account &a) {
    storeTop(a, false);
    if (a.dressCat < 0) vestCategories(a);
    else vestShelf(a);
}
