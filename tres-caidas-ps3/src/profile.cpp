#include "profile.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
using namespace std;

const int goals[] = {1, 1, 1, 3, 2, 2, 1, 1}, prizes[] = {150, 100, 120, 300, 240, 200, 280, 320};
const char *const rewards[24] = {"50 FICHAS",
                                 "APRENDIZ DE OFRENDA",
                                 "75 FICHAS",
                                 "TROMPO",
                                 "PAPEL PICADO",
                                 "100 FICHAS",
                                 "ALMA CEMPASUCHIL",
                                 "150 FICHAS",
                                 "LUZ DE VELA",
                                 "ALEBRIJE",
                                 "200 FICHAS",
                                 "ORO MACIZO",
                                 "DONA",
                                 "FORZUDO",
                                 "SARAPE",
                                 "120 FICHAS",
                                 "TALAVERA",
                                 "LAGARTIJAS",
                                 "CEMPASUCHIL",
                                 "MEDIANOCHE",
                                 "FLAMAS",
                                 "250 FICHAS",
                                 "MAROMA",
                                 "PANTEON REAL"};
// The grant encoding is shared by claiming and by the equip action on an
// already claimed reward. Negative values identify a suit (-1..-10) or a
// celebration (-11..-16), just as the native catalog does.
static const int grant[24] = {50, 0, 75, -14, 0, 100, 0, 150, 0, -7, 200, -8,
                              -2, -13, -3, 120, -4, -15, -9, -5, -6, 250, -16, -10};
int rewardItemId(int index) {
    if(index<0 || index>=24)return -1;
    int g=grant[index];
    if(g>=0)return -1;
    return g<=-11?11+(-g-11):-g;
}
bool rewardTitleId(int index) { return index==1 || index==6; }
bool rewardFrameId(int index) { return index==4 || index==8; }
void Profile::reset() {
    *this = Profile{};
    version = 103;
    coins = 200;
    level = 1;
    suits = parties = 3;
    tier = 3;
    passXP = 180;
    claimed[0] = 1;
    progress[1] = 1;
}
void Profile::bump(int q) {
    if (!(done & (1u << q)))
        progress[q] = min(goals[q], progress[q] + 1);
}
void Profile::addXP(int amount) {
    passXP += amount;
    while (passXP >= 300 && tier < 12) {
        passXP -= 300;
        ++tier;
    }
    if (tier == 12)
        passXP = 300;
}
int Profile::finish(int winner, int knockouts, double seconds, bool panteon) {
    int gain = knockouts || seconds > 20 ? min(160, 40 + 10 * knockouts) : 0;
    if (winner >= 0)
        ++crowns[winner];
    xp += gain;
    coins += gain;
    while (xp >= 100 + 50 * level) {
        xp -= 100 + 50 * level;
        ++level;
        coins += 100;
    }
    // bpOnMatch: play, completed matches, a win, and the Panteón map are
    // independent events. Keep them here so every match path gets the same
    // quest updates before the pass XP is awarded.
    bump(0);
    bump(3);
    if (winner >= 0)
        bump(6);
    if (panteon)
        bump(7);
    addXP(max(40, (5 * gain + 2) / 4));
    return gain;
}
bool Profile::owned(int item) const {
    if (item == 17)
        return owned(7) && owned(3) && owned(14);
    return item < 11 ? suits & (1u << item) : parties & (1u << (item - 11));
}
int Profile::price(int item) const {
    const int costs[] = {0, 0, 150, 200, 250, 300, 400, 500, 900, 0, 0, 0, 0, 120, 200, 280, 400};
    if (owned(item))
        return 0;
    return item == 17 ? ((price(7) + price(3) + price(14)) * 78 + 500) / 1000 * 10 : costs[item];
}
bool Profile::buy(int item) {
    if (item < 0 || item > 17)
        return false;
    int cost = price(item);
    if (!cost || cost > coins)
        return false;
    coins -= cost;
    if (item == 17) {
        suits |= (1 << 7) | (1 << 3);
        parties |= 1 << 3;
    } else if (item < 11)
        suits |= 1 << item;
    else
        parties |= 1 << (item - 11);
    return true;
}
void Profile::equip(int ch, int suit, int party) {
    if (owned(suit) && skin[ch] != suit) {
        skin[ch] = suit;
        bump(5);
    }
    if (owned(11 + party) && fest[ch] != party) {
        fest[ch] = party;
        bump(5);
    }
}
bool Profile::upgrade(bool premium) {
    int cost = premium ? 500 : 120;
    if (coins < cost || (premium ? gold : tier == 12))
        return false;
    coins -= cost;
    if (premium)
        gold = 1;
    else if (++tier == 12)
        passXP = 300;
    return true;
}
bool Profile::claim(int i) {
    if (i < 0 || i >= 24 || i % 12 >= tier || (i >= 12 && !gold))
        return false;
    unsigned bit = 1u << (i % 12);
    int lane = i / 12;
    // bpCanClaim rejects an already claimed reward. Equipping is a separate
    // action (Profile::equipReward), not a second claim/toggle.
    if (claimed[lane] & bit)
        return false;
    claimed[lane] |= bit;
    bump(4); // q_claim, once for each newly claimed reward
    int g = grant[i];
    if (g > 0)
        coins += g;
    else if (g <= -11)
        parties |= 1 << (-g - 11);
    else if (g < 0)
        suits |= 1 << (-g);
    else if (rewardTitleId(i)) {
        if (!title)
            title = i;
    } else if (rewardFrameId(i) && !frame)
        frame = i;
    return true;
}
bool Profile::equipItem(int ch, int item) {
    if (ch < 0 || ch >= 6 || item < 0 || item >= 17 || !owned(item))
        return false;
    if (item < 11)
        skin[ch] = item;
    else
        fest[ch] = item - 11;
    // progress.Cm emits q_equip for an owned item, including a repeated click.
    bump(5);
    return true;
}
bool Profile::equipReward(int index, int ch) {
    if (index < 0 || index >= 24 || ch < 0 || ch >= 6)
        return false;
    unsigned bit = 1u << (index % 12);
    if (!(claimed[index / 12] & bit))
        return false;
    if (rewardTitleId(index) || rewardFrameId(index)) {
        bool titleReward = rewardTitleId(index);
        int &active = titleReward ? title : frame;
        active = active == index ? 0 : index;
        bump(2); // d_equip: title/frame use the daily equipment event
        return true;
    }
    int item = rewardItemId(index);
    if (item < 0 || !owned(item))
        return false;
    return equipItem(ch, item);
}
// bpClaimAll walks tiers first. Already collected badges must never toggle.
int Profile::collect(bool apply) {
    int count = 0;
    for (int j = 0; j < tier; ++j)
        for (int lane = 0; lane <= (gold ? 1 : 0); ++lane)
            if (!(claimed[lane] & (1u << j)) && (!apply || claim(j + 12 * lane)))
                ++count;
    return count;
}
bool Profile::tryGold() {
    if (gold || coins >= 500)
        return false;
    gold = 1;
    return true;
}
bool Profile::mission(int q) {
    if (progress[q] < goals[q] || (done & (1u << q)))
        return false;
    done |= 1u << q;
    addXP(prizes[q]);
    return true;
}

// Two generations. A failed write leaves the previous generation intact.
#ifdef __PS3__
#define PROFILE_ROOT "/dev_hdd0/game/TCPS30001/USRDIR/"
#else
#define PROFILE_ROOT "build/"
#endif
static const char *paths[] = {PROFILE_ROOT "perfil-a.dat", PROFILE_ROOT "perfil-b.dat"};
static unsigned check(const Profile &p) {
    unsigned h = 2166136261u;
    auto bytes = reinterpret_cast<const unsigned char *>(&p);
    for (unsigned i = 0; i < sizeof(p) - 4; i++)
        h = (h ^ bytes[i]) * 16777619u;
    return h;
}
static bool readSlot(int slot, Profile &out) {
    FILE *f = fopen(paths[slot], "rb");
    if (!f)
        return false;
    bool ok = fread(&out, sizeof(out), 1, f) == 1 && fgetc(f) == EOF;
    fclose(f);
    if (!ok || out.version != 103 || out.checksum != check(out) || out.tier < 1 || out.tier > 12 ||
        out.level < 1 || out.coins < 0 || unsigned(out.title) > 11 || unsigned(out.frame) > 11)
        return false;
    for (int i = 0; i < 6; i++)
        if (unsigned(out.skin[i]) >= 11 || unsigned(out.fest[i]) >= 6)
            return false;
    return true;
}
bool Profile::load() {
    reset();
    Profile tmp;
    for (int i = 0; i < 2; i++)
        if (readSlot(i, tmp) && tmp.serial > serial)
            *this = tmp;
    return serial != 0;
}
bool Profile::save() {
    Profile copy = *this;
    int slot = ++copy.serial & 1;
    copy.checksum = check(copy);
    FILE *f = fopen(paths[slot], "wb");
    if (!f)
        return false;
    bool ok = fwrite(&copy, sizeof(copy), 1, f) == 1;
    if (fclose(f) || !ok)
        return false;
    Profile verify;
    if (!readSlot(slot, verify) || memcmp(&copy, &verify, sizeof(copy)))
        return false;
    *this = copy;
    return true;
}
