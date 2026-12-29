// displaymenu.h - "Display...", a page of the program's own settings in the game's pause menu.
//
// The row stands under "Use Gate Scroll" and the page is drawn, moved through and left by the game's own list code,
// so it looks, sounds and answers as "Options..." does.  The rows' texts and the page's table are in guest memory the
// game leaves alone (MENU_BASE, guestmap.h) and are read only by the pause menu, a menu of this machine alone: nothing
// the simulation reads is written, and in a room of players nobody else's game sees it.
#pragma once
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace displaymenu {

constexpr uint32_t MENU_BASE = 0xE3000, MENU_SIZE = 0x400;
constexpr int MOST_ROWS = 14;                           // as many as the game's own options list has

struct Row {
    std::string name;
    std::function<std::string()> value;                 // the row reads "name: value", asked for at every displayed frame
    std::function<void(int step)> change;               // -1: left; 1: right or the confirm button
};

// Before the game runs; the callbacks are called on the game's thread.  Without rows the pause menu is the game's own.
void set_rows(std::vector<Row> rows);

}  // namespace displaymenu
