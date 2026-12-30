#pragma once
#include "profile.h"
struct Account {
    Profile data;
    int page, row, gain;
    bool failed;
    void save() { failed = !data.save(); }
    void move(int tab, int delta);
    bool accept();
    void draw(int ch) const;
};
