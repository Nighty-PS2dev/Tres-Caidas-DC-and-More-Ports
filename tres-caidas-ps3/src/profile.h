#pragma once
struct Profile {
    unsigned version, serial;
    int coins, xp, level, crowns[6], skin[6], fest[6];
    unsigned suits, parties, claimed[2], done;
    int tier, passXP, gold, progress[8], title, frame;
    unsigned checksum;
    void reset();
    bool load();
    bool save();
    void bump(int q);
    void addXP(int amount);
    int finish(int winner, int knockouts, double seconds);
    int price(int item) const;
    bool buy(int item);
    bool owned(int item) const;
    bool claim(int index);
    int collect(bool apply);
    bool tryGold();
    bool mission(int q);
    bool upgrade(bool premium);
    void equip(int ch, int suit, int party);
};
extern const int goals[8], prizes[8];
extern const char *const rewards[24];
