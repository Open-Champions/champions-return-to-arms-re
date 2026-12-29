// displaymenu.cpp - see displaymenu.h.  Compiled with the runtime's flags; supplies fn_0018e334 and fn_001a01d0
// (tools/recomp/hle.txt).
//
// A list of the game's (pauseMenu_task 0x18cc08, menuList_draw 0x1a07c4) is records of four words, {name, type,
// pointer, flags}, ended by a record without a name that keeps the selection.  A name that does not start with "menu_"
// is drawn as it is.  Type 1 makes left and right count the word at `pointer` down and up, with the game's sound.
// pauseMenu_task does nothing for a chosen name it does not know, nor for a confirm in a state above 4, and the cancel
// button in such a state goes back to the pause menu's first list.
#include "displaymenu.h"
#include "guestmap.h"

#include "rt.h"
#include "funcs.h"

#include <cstring>

namespace {

using namespace displaymenu;

const u32 PAUSE_TABLE = 0x44F3B8, PAUSE_ROWS = 9;       // g_pauseMenuTable
const u32 PAUSE_LIST = 0x44FA70, PAUSE_STATE = 0x44FA6C;        // the list shown; 0 the first list, 1..5 and 0x33 its others
const u32 STATE_OURS = 6;
const u32 NAME_RECALL = 0x534510, NAME_LOAD = 0x534520, NAME_WARP = 0x534530, NAME_VARS = 0x534540;
const u32 CONFIRM_MASK = 0x41BFBC, PAD_PRESSED = 0x0C;
const u32 RECORD = 16, LABEL_SIZE = 40;
const u32 TABLE = MENU_BASE, CELLS = MENU_BASE + 0x100, LABELS = MENU_BASE + 0x140, OUR_NAME = MENU_BASE + 0x380;
static_assert(RECORD * (MOST_ROWS + 1) <= 0x100 && 4 * MOST_ROWS <= 0x40 && 0x140 + LABEL_SIZE * MOST_ROWS <= 0x380 && OUR_NAME + 16 <= MENU_BASE + MENU_SIZE);
static_assert(guestmap::at(MENU_BASE).hi == MENU_BASE + MENU_SIZE, "displaymenu.h: the block is not that of guestmap.h");

std::vector<Row> g_rows;

u32 rd(u32 a) { u32 v; memcpy(&v, g_ram + (a & (RAM_SIZE - 1)), 4); return v; }
void wr(u32 a, u32 v) { memcpy(g_ram + a, &v, 4); }

void write_label(size_t k) {
    char text[LABEL_SIZE] = {};
    std::string row = g_rows[k].name + ": " + g_rows[k].value();
    memcpy(text, row.data(), row.size() < LABEL_SIZE ? row.size() : LABEL_SIZE - 1);
    memcpy(g_ram + LABELS + k * LABEL_SIZE, text, LABEL_SIZE);
}

// Our row takes the third place.  The two rows after it move down over "Vars...", which the game never shows; every
// row is known to the game by its name alone.
void place_row() {
    static const u32 before[] = {NAME_RECALL, NAME_LOAD, NAME_WARP, NAME_VARS}, after[] = {NAME_RECALL, OUR_NAME, NAME_LOAD, NAME_WARP};
    for (u32 k = 0; k < 4; k++) if (rd(PAUSE_TABLE + (k + 1) * RECORD) != before[k]) return;       // placed already, or not the table we know
    memcpy(g_ram + OUR_NAME, "Display...", 11);
    for (u32 k = 0; k < 4; k++) {
        const u32 at = PAUSE_TABLE + (k + 1) * RECORD;
        wr(at, after[k]);
        wr(at + 4, 0); wr(at + 8, 0); wr(at + 12, 0);   // types and flags are set by name at every frame
    }
}

void open_page() {
    for (size_t k = 0; k < g_rows.size(); k++) {
        const u32 at = TABLE + (u32)k * RECORD, cell = CELLS + (u32)k * 4;
        wr(cell, 0);
        write_label(k);
        wr(at, LABELS + (u32)k * LABEL_SIZE); wr(at + 4, 1); wr(at + 8, cell); wr(at + 12, 0);
    }
    const u32 end = TABLE + (u32)g_rows.size() * RECORD;
    wr(end, 0); wr(end + 4, 0); wr(end + 8, 0); wr(end + 12, 0);
    wr(PAUSE_LIST, TABLE);
    wr(PAUSE_STATE, STATE_OURS);
}

}  // namespace

namespace displaymenu {
void set_rows(std::vector<Row> rows) {
    if (rows.size() > (size_t)MOST_ROWS) rows.resize(MOST_ROWS);
    g_rows = std::move(rows);
}
}  // namespace displaymenu

// pauseMenu_open (pad)
void fn_0018e334(Ctx* c) {
    if (!g_rows.empty()) place_row();
    orig_0018e334(c);
}

// menuList_handleInput (entries, pad record, ...) -> the selection
void fn_001a01d0(Ctx* c) {
    const u32 list = (u32)c->r[4] & (RAM_SIZE - 1), pad = (u32)c->r[5];
    orig_001a01d0(c);
    if (g_rows.empty() || (list != PAUSE_TABLE && list != TABLE)) return;
    const u32 selected = (u32)c->r[2];
    const bool confirm = pad && (rd(pad + PAD_PRESSED) & rd(CONFIRM_MASK));
    if (list == PAUSE_TABLE) {
        if (confirm && selected < PAUSE_ROWS && rd(PAUSE_STATE) == 0 && rd(PAUSE_TABLE + selected * RECORD) == OUR_NAME) open_page();
        return;
    }
    for (size_t k = 0; k < g_rows.size(); k++) {
        const u32 cell = CELLS + (u32)k * 4;
        s32 step = (s32)rd(cell);
        if (step) wr(cell, 0);
        else if (confirm && k == selected) step = 1;
        if (step) g_rows[k].change(step < 0 ? -1 : 1);
        write_label(k);
    }
}
