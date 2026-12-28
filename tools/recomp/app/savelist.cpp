// savelist.cpp - see savelist.h.  Compiled with the runtime's flags; supplies fn_0022233c (tools/recomp/hle.txt).
//
// memcard_slotList 0x21c3a4 keeps, for each save it lists (at most ten, newest first; made by 0x21e948):
//   0x8e1200 + 0x70 * n   the first 0x70 bytes of the file
//   0x88d040 + 0x40 * n   the card's directory entry; the file's name is at +0x20
// and asks save_levelDisplayName 0x22233c for the text of a row with the address of the first.  A character's name is
// further into the file (docs/audio-save.md, "Save format"), which the game does not read for the list: it is read here,
// from the host's file.  Nothing is written to the card.  The game's other caller (the HUD's level title) passes an
// address of its own and gets the original's answer.
#include "savelist.h"

#include "rt.h"
#include "funcs.h"

#include <cstdio>
#include <cstring>
#include <filesystem>
#include <string>

namespace {

const u32 HEADERS = 0x8E1200, HEADER_SIZE = 0x70, ENTRIES = 0x88D040, ENTRY_SIZE = 0x40, ENTRY_NAME = 0x20, SAVES = 10;
const u32 BLOCKS = 0x320, BLOCK_SIZE = 0x4C3E, RECORD = 0x0E, RECORD_SIZE = 0x4C30, NAME_SIZE = 0x20;
const u32 G_TEXT_FONT = 0x7D35BC;       // the font of the open text batch
// text_lookup 0x173c84 answers a missing key from sixteen strings of 40 bytes here, used in turn.  The row is drawn
// before anything else asks for a text, so the whole of it serves for one row.
const u32 SCRATCH = 0x7CAEA0, SCRATCH_CHARS = 16 * 40 / 2;
const int ROOM = 255;                   // from the row's text (x 100) to its date (x 365), less a gap

bool g_names = true;

struct Kept { u8 header[HEADER_SIZE], entry[ENTRY_SIZE]; bool known = false; std::string names; } g_kept[SAVES];

std::string read_names(const u8* header, const u8* entry) {
    char file_name[ENTRY_SIZE - ENTRY_NAME + 1] = {};
    memcpy(file_name, entry + ENTRY_NAME, ENTRY_SIZE - ENTRY_NAME);
    if (strncmp(file_name, "BASLUS-20973_slot", 17) || strpbrk(file_name, "/\\:")) return "";
    for (const char* card : {"mc0", "mc1"}) {
        std::filesystem::path path = std::filesystem::path(iop_card_root()) / card / "BASLUS-20973" / file_name;
#ifdef _WIN32
        FILE* f = _wfopen(path.c_str(), L"rb");
#else
        FILE* f = fopen(path.c_str(), "rb");
#endif
        if (!f) continue;
        u8 head[HEADER_SIZE];
        std::string names;
        // the two cards may hold files of one name: the one listed is the one that starts as the game read it
        if (fread(head, 1, sizeof head, f) == sizeof head && !memcmp(head, header, sizeof head)) {
            u32 record = head[0x68] | head[0x69] << 8, players = head[0x6A] | head[0x6B] << 8;
            for (u32 i = 0; record == RECORD_SIZE && i < players && i < 4; i++) {
                char name[NAME_SIZE + 1] = {};
                if (fseek(f, (long)(BLOCKS + i * BLOCK_SIZE + RECORD), SEEK_SET) || fread(name, 1, NAME_SIZE, f) != NAME_SIZE) break;
                if (name[0]) names += (names.empty() ? "" : ", ") + std::string(name);
            }
        }
        fclose(f);
        if (!names.empty()) return names;
    }
    return "";
}

int width(Ctx* c, u32 text) {
    Ctx in = *c;
    u32 font;
    memcpy(&font, g_ram + G_TEXT_FONT, 4);
    c->r[4] = (u64)(s64)(s32)font;
    c->r[5] = text;
    c->r[6] = 1000000;
    fn_001806f0(c);                     // font_measureWide (font, text, most characters)
    int w = (int)(s32)c->r[2];
    s64 budget = c->budget;
    *c = in;
    c->budget = budget;
    return w;
}

}  // namespace

namespace savelist {
void set_names(bool on) { g_names = on; }
}  // namespace savelist

// save_levelDisplayName (the file's first bytes) -> wide string
void fn_0022233c(Ctx* c) {
    const u32 asked = (u32)c->r[4] & (RAM_SIZE - 1), at = asked - HEADERS;
    orig_0022233c(c);
    if (!g_names || asked < HEADERS || at % HEADER_SIZE || at / HEADER_SIZE >= SAVES) return;
    const u32 n = at / HEADER_SIZE;
    const u8 *header = g_ram + asked, *entry = g_ram + ENTRIES + n * ENTRY_SIZE;
    Kept& kept = g_kept[n];
    if (!kept.known || memcmp(kept.header, header, HEADER_SIZE) || memcmp(kept.entry, entry, ENTRY_SIZE)) {
        memcpy(kept.header, header, HEADER_SIZE);
        memcpy(kept.entry, entry, ENTRY_SIZE);
        kept.names = read_names(header, entry);
        kept.known = true;
    }
    if (kept.names.empty()) return;

    const u32 place = (u32)c->r[2] & (RAM_SIZE - 1);
    u16 row[SCRATCH_CHARS];
    u32 count = 0;
    for (char ch : kept.names + " - ") if (count < 160) row[count++] = (u8)ch;
    const u32 names_end = count;
    for (u32 a = place; count < SCRATCH_CHARS - 5 && a + 2 <= RAM_SIZE; a += 2) {
        u16 ch;
        memcpy(&ch, g_ram + a, 2);
        if (!ch) break;
        row[count++] = ch;
    }
    // a row too long for the room before the date ends in dots: the place first, then the names
    bool cut = false;
    for (;;) {
        u32 end = count;
        if (cut) for (int k = 0; k < 3; k++) row[end++] = '.';
        row[end] = 0;
        memcpy(g_ram + SCRATCH, row, (end + 1) * 2);
        if (count <= 1 || width(c, SCRATCH) <= ROOM) break;
        cut = true;
        count -= count == names_end ? 4 : 1;            // nothing left of the place: its " - " goes too
    }
    c->r[2] = SCRATCH;
}
