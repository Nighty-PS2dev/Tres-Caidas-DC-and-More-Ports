#pragma once
#include "profile.h"
struct Account {
    Profile data;
    int page, row, gain;
    bool failed, modal;
    int collected, available;
    // Modular shop navigation.  row remains the flat catalog index used by
    // the profile and by the original session tests; shelf is only a view.
    int shelf, detailPart, detailChar;
    bool detail;
    int badge() const;
    void navigate(int dx,int dy);
    int preview() const;
    int selectedItem() const;
    void open(int section);
    bool collect();
    void save() { failed = !data.save(); }
    void move(int tab, int delta);
    bool accept();
    void draw(int ch) const;
    void drawStore(int ch) const;
    int shelfCount() const;
    int shelfPosition() const;
    void selectShelfItem(int position);
    void cycleShelf(int delta);
    void openDetail();
    void closeDetail();
};
