// savelist.h - the characters' names in the game's list of saves (save and load screens).
// The game lists a save by its place, date and time only.  With names on, a row reads "name - place".
#pragma once

namespace savelist {
void set_names(bool on);                // before the game runs; on unless told otherwise
}  // namespace savelist
