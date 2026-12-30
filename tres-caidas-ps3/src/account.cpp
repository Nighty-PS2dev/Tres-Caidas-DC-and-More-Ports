#include "account.h"
#include "fighter.h"
#include "ui.h"
#include <cstdio>

static const int stock[] = {17, 2, 3, 4, 5, 6, 7, 8, 13, 14, 15, 16};
static const int rows[] = {0, 12, 12, 12, 8, 2};
static const char *const tabs[] = {"", "TIENDA", "PASE LIBRE", "PASE ORO", "MISIONES", "SUBIR NIVEL"};
static const char *const tasks[] = {
    "JUGAR UNA LUCHA",  "VISITAR EL PASE",         "EQUIPAR TITULO O MARCO", "JUGAR TRES LUCHAS",
    "RECLAMAR PREMIOS", "EQUIPAR TRAJE O FESTEJO", "GANAR UNA LUCHA",        "LUCHAR EN EL PANTEON"};
void Account::move(int tab, int delta) {
    if (tab) {
        page = 1 + (page - 1 + tab + 5) % 5;
        row = 0;
    }
    row = (row + delta + rows[page]) % rows[page];
    if (page == 2)
        data.bump(1);
}
bool Account::accept() {
    bool changed = false;
    if (page == 1)
        changed = data.buy(stock[row]);
    if (page == 2 || page == 3)
        changed = data.claim((page - 2) * 12 + row);
    if (page == 4)
        changed = data.mission(row);
    if (page == 5)
        changed = data.upgrade(row == 1);
    if (changed)
        save();
    return changed;
}
void Account::draw(int ch) const {
    char buf[96];
    if (!page) {
        ui_quad(0, 445, 640, 480, 0xee1d0b1f);
        snprintf(buf, sizeof(buf), "[] TIENDA   Tr PASE    NV %d    %d FICHAS", data.level, data.coins);
        ui_text(25, 450, UI_SEL, buf);
        if (data.title || data.frame) {
            ui_panel(172, 58, 296, 33, UI_PANEL,
                     data.frame == 4   ? UI_TI
                     : data.frame == 8 ? UI_SEL
                                       : UI_BOR);
            ui_text(186, 63, UI_TXT, data.title ? rewards[data.title] : FIGHTER_NAMES[ch]);
        }
    } else {
        ui_panel(36, 24, 568, 420, 0xfa1d0b1f, UI_SEL);
        snprintf(buf, sizeof(buf), "< %s >     %d FICHAS", tabs[page], data.coins);
        ui_text(60, 40, UI_SEL, buf);
        snprintf(buf, sizeof(buf), "NV %d  %d/%d XP    PASE %d  %d/300", data.level, data.xp,
                 100 + data.level * 50, data.tier, data.passXP);
        ui_text(60, 73, UI_TXT, buf);
        ui_bar(60, 102, 516, 10, data.passXP / 300.f, UI_YU, UI_BOR_DIM);
        int start = row / 6 * 6;
        for (int j = start; j < start + 6 && j < rows[page]; j++) {
            int y = 127 + 40 * (j - start);
            unsigned color = j == row ? UI_SEL : UI_TXT;
            if (j == row)
                ui_panel(54, y - 3, 530, 34, UI_PANEL2, UI_SEL);
            const char *name = nullptr;
            if (page == 1) {
                int k = stock[j];
                name = k == 17 ? "PAQUETE FERIA" : k < 11 ? SKIN_NAMES[k] : FEST_NAMES[k - 11];
                if (data.owned(k))
                    snprintf(buf, sizeof(buf), "TUYO");
                else
                    snprintf(buf, sizeof(buf), "%d FICHAS", data.price(k));
            } else if (page <= 3) {
                int i = (page - 2) * 12 + j;
                name = rewards[i];
                bool got = data.claimed[page - 2] & (1u << j);
                const char *status = got ? ((data.title == i && i) || (data.frame == i && i) ? "ACTIVO"
                                            : i == 1 || i == 6 || i == 4 || i == 8           ? "EQUIPAR"
                                                                                             : "TUYO")
                                     : j >= data.tier          ? "BLOQUEADO"
                                     : page == 3 && !data.gold ? "SIN ORO"
                                                               : "RECLAMAR";
                snprintf(buf, sizeof(buf), "%02d  %s", j + 1, status);
            } else if (page == 4) {
                name = tasks[j];
                if (data.done & (1u << j))
                    snprintf(buf, sizeof(buf), "COBRADA");
                else
                    snprintf(buf, sizeof(buf), "%d/%d  %d XP", data.progress[j], goals[j], prizes[j]);
            } else {
                name = j ? "ACTIVAR ORO" : "SUBIR UN NIVEL";
                snprintf(buf, sizeof(buf), "%s",
                         j ? (data.gold ? "ACTIVO" : "500 FICHAS")
                           : (data.tier == 12 ? "MAXIMO" : "120 FICHAS"));
            }
            ui_text(66, y, color, name);
            ui_text(407, y, color, buf);
        }
        snprintf(buf, sizeof(buf), "%d/%d    %s   %d CORONAS", row + 1, rows[page], FIGHTER_NAMES[ch],
                 data.crowns[ch]);
        ui_text(58, 373, UI_TI, buf);
        ui_text(58, 405, UI_TXT, "<> SECCION   X ACEPTAR   O VOLVER");
    }
    if (failed)
        ui_text(128, 5, UI_AT, "ERROR AL GUARDAR EL PERFIL");
}
