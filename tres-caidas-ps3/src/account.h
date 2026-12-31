#pragma once
#include "profile.h"
struct Account {
    Profile data;
    int page, row, gain;
    bool failed, modal;
    int collected, available;
    int badge() const;
    void navigate(int dx,int dy);
    int preview() const;
    void open(int section);
    bool collect();
    void save() { failed = !data.save(); }
    void move(int tab, int delta);
    bool accept();
    void draw(int ch) const;
};
