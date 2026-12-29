// app_rt.h - the few things the window program needs from inside the runtime, kept behind
// plain functions so that app_main.cpp includes nothing of the runtime but iface.h
// (rt.h brings the translated code's types and macros with it).  app_rt.cpp implements
// them and is compiled with the runtime's flags.
#pragma once
#include "iface.h"

#include <cstdint>
#include <string>

struct Ctx;     // the translated code's registers (rt/recomp.h)

namespace apprt {

// A function of the game called from a call-out that has the translated code's registers (the view's on_view /
// on_drawn): one argument, the registers put back afterwards.
void call_game(Ctx* c, uint32_t address, uint32_t a0);

// What the script (--script, --do) holds on a port right now.
rta::PadState script_pad(unsigned port);

// Script lines "app <text>" arrive here, on the game's thread, at a vertical blank.
void set_command_handler(void (*handler)(const std::string& text, uint64_t frame));
// An "app <text>" line that did not come from a script (the control socket's): it goes the
// way a script's line goes - through whoever chained itself in front of the handler above
// (the network: "online ...", "net ...", net/online.cpp) and then to the handler.
void command(const std::string& text, uint64_t frame);
// Host threads that carry one of the game's threads now, started in all, and ended by the
// game's TerminateThread (rt/runtime.cpp).
void thread_figures(unsigned& now, unsigned& made, unsigned& ended);
// The controller rows of this run are another machine's, replayed (--opt pad-replay=FILE):
// what the application's pad source answers is not what the game is given.
bool replaying();
// Called once when the run ends (script `quit`, --fields, the window closed), before the
// runtime prints its report.
void set_finish_handler(void (*handler)());
// End the run from the game's thread (prints the reports, ends the process).
[[noreturn]] void finish(int code);

// The game's threads started from now on are scheduled as the player's own (host.h).
void interactive_threads();

// The volume of the game's MUSIC alone, 0..1 (sound/drivers.cpp: stream 2 of the stream driver; speech and effects
// stay as they are).  False when the program has no sound library.  Any thread.
bool set_music_volume(double volume);
bool set_volume(double volume);         // 0..1, all sound, while it plays; false where the device has no such control

bool films_linked();            // app/film.cpp is part of this program (the films play)
void films_report();
// The film playing now (app/film.cpp): false when none.  key: the hash of the first 64 KB of its stream since the
// player's last create or reset (0 while fewer were fed); picture: the one handed out last since then (-1 none yet),
// display order; width x height of that picture.  Any thread; presentation only (an enlarged copy shown in its place).
bool film_now(uint64_t& key, int& picture, int& width, int& height);
std::string sound_figures();    // key=value figures of the sound side (empty without tools/recomp/sound)
uint64_t fields();              // vertical blanks since power-on
double machine_seconds();       // the virtual clock

// What a file given as the disc image is: 0 - not a disc image this program can read;
// 1 - a disc image without SLUS_209.73 (another game); 2 - it has the game's executable,
// and `figure` is the figure builds and patches of this game are named by (the exclusive
// or of the executable's words: 0x4028A55F for SLUS-20973 v2.00).
int disc_check(const std::string& image, uint32_t& figure);

// Copies one file out of the disc image (ISO 9660), e.g. "\\SLUS_209.73;1".  False when
// the image or the file cannot be read.
bool extract_from_disc(const std::string& image, const char* path_on_disc, const std::string& to);

}  // namespace apprt
