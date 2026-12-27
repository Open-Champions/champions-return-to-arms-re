# Contributing

Everyone is welcome, whatever your experience. This is a large job and it only gets done
if many people can add small, trustworthy pieces.

## What may not be committed

Nothing that comes from the game:

- the executable, the disc image, or anything unpacked from it (models, textures, audio,
  level files, compiled scripts);
- full disassembly or raw decompiler output;
- game text such as dialogue.

What is fine: addresses, names you chose, struct layouts, descriptions in your own words,
pseudo-code you wrote yourself, and short identifiers the game exposes (class names, script
command names, file names). The `.gitignore` is a whitelist to make mistakes hard; do not
weaken it.

Independently authored C++ reconstructions belong in the dedicated
[Return to Arms source repository](https://github.com/Open-Champions/champions-return-to-arms).
The hand-written native C++/Godot rebuild for both games belongs in
[open-champions-godot](https://github.com/Open-Champions/open-champions-godot).
Keep research, symbol maps, original-file analysis tools, the translated native game and
its Godot host here. Every gameplay change follows the rules in
[docs/DIRECTION.md](docs/DIRECTION.md): lockstep-safe, a room option all copies agree on,
tested in multi-copy rooms, byte-identical to the original with the mode off. See
[the repository map](docs/REPOSITORIES.md) before starting work.

## The one rule about claims

Say how you know. Every statement in `FINDINGS.md` and the area documents is one of:

- **Observed** — you read it in the bytes at the address you give.
- **Inferred** — it follows from observations, but you did not see it directly.
- **Unknown** — not established; say what would settle it.

Two more words are used for things that were run, not read:

- **Executed** — one function at a time was run in `tools/ee_emu.py` on state a test
  built; name the test.
- **Ran** — it was seen on the running game; say on what: the Play! emulator
  (mostly the two-machine rig of `docs/issues/live-rig.md`), the native program or its
  Godot host. Do not write
  "Ran" for PCSX2 or a console unless it ran there.

A wrong name costs more than a missing one, because people build on it. If you are not
sure what a function is, leave it unnamed or name only what you can prove
(`creature_setField2fc` beats `creature_applySlow` until you have seen who reads the
field). Nothing counts as confirmed on a running game unless someone ran it and says so.

## What to work on

The open items as of 2026-12-27, checked against the documents named, which were last
updated on 2026-10-27. [docs/PROGRESS.md](docs/PROGRESS.md) has the state of every part.
Several of these are being worked on; open an issue or look at the document's status
line before you start.

What needs a person or a machine the project is short of:

- **A person playing.** Almost every test drove the game by script. Play Classic or
  Remastered for an evening and report what looks, sounds or feels wrong, with the level
  and what you were doing. How to get it: [docs/DOWNLOADS.md](docs/DOWNLOADS.md); what is
  already known: [docs/issues/playtest-classic.md](docs/issues/playtest-classic.md) and
  [docs/issues/playtest-remastered.md](docs/issues/playtest-remastered.md).
- **Real Windows PCs.** The runs recorded here were in a virtual machine; the first
  results from a physical PC are in
  [pull request 3](https://github.com/Open-Champions/champions-return-to-arms-re/pull/3).
  Wanted: AMD and Intel graphics, a real controller and its vibration, the sound, a long
  session, the setup from a fresh download
  ([docs/issues/native-windows.md](docs/issues/native-windows.md), "Test plan for a
  person with a Windows PC").
- **A real Linux desktop.** So far only a container: a graphics driver, Wayland, a
  controller, a sound device
  ([docs/issues/native-linux.md](docs/issues/native-linux.md), "Not run").
- **People playing online.** Two and three copies have stayed in step across two networks,
  driven by script. Wanted: a person at the controls on each side, and four players
  across networks ([docs/issues/native-rendezvous.md](docs/issues/native-rendezvous.md),
  "Two networks").
- **PCSX2 or a PlayStation 2.** Nothing has run on either: the DNS override, the sign-in
  step, two clients meeting, the patch file, staying in sync
  ([docs/online-setup.md](docs/online-setup.md), "Not checked";
  [docs/VALIDATION.md](docs/VALIDATION.md) is the procedure).

What can be done with the tools here:

- **Cases the soaks never reached** in a game of several copies: a skill or stat point
  spent, unequipping, the workshop beyond two entries
  ([docs/issues/native-soak.md](docs/issues/native-soak.md)).
- **Rooms of five to eight**: a Hardcore room that mixes the Godot host and the window
  program goes out of step
  ([docs/issues/native-8-players.md](docs/issues/native-8-players.md), "C.11 Open").
- **Lobby protocol**: the open questions of
  [docs/lobby-protocol.md](docs/lobby-protocol.md) section 13.
- **Formats**: a stand-alone reader for `.cut` files. The key types are described in
  [docs/engine.md](docs/engine.md), "Key types"; header flags 2 and 4 and what object key
  types 3 and 4 do in each class are still open.
- **Tools**: the gaps of `tools/ee_emu.py` listed in
  [docs/spec/creature-tick.md](docs/spec/creature-tick.md) section 17; the writers
  `tools/ghostreach.py` misses
  ([docs/issues/field-claims-audit.md](docs/issues/field-claims-audit.md) section 6.3);
  the false function starts `tools/ps2elf.py` makes
  ([docs/issues/vtable-labels.md](docs/issues/vtable-labels.md)).
- **A small first task**: `rtti_classes.txt` holds six strings that are not class names
  and lacks six classes that `vtables.txt` has
  ([docs/issues/vtable-labels.md](docs/issues/vtable-labels.md) names them).
- **Names**: pick an area from [docs/STATUS.md](docs/STATUS.md). `netlib` has the most
  left, with 400 of 2,066 functions named.

The browser build is paused; what was left is in
[docs/issues/browser-build.md](docs/issues/browser-build.md), "Left to do".

## Adding symbols

Symbols are tab-separated: address in hex without `0x`, name, optional note.

```
001b9cb8	Player_usePotion	guarded against the prediction copy; menu path differs for the local player
```

- Put them in `symbols/<area>.tsv`, where the area is one from `docs/STATUS.md`.
  `names.tsv` is the original core list; fix mistakes there but add new work under
  `symbols/`.
- Functions: `Class_method` for members, `subsystem_verbNoun` otherwise. Globals: `g_name`.
- The note should carry the evidence or the caveat.
- Run `python3 tools/symtab.py check` (no conflicts, no malformed lines) and
  `python3 tools/coverage.py --write` before you open a pull request.

## Writing an area document

`docs/<area>.md` should let the next person skip the work you did: what the subsystem does,
its data structures as offset tables, the functions that matter, and what is still open.
Mark anything that reads per-machine state (camera, audio position, the local player slot,
menus, hardware timers, what was drawn) while changing shared game state — those are the
places online play breaks. `docs/OVERVIEW.md` explains the distinction.

## Testing on a running game

For PCSX2 and consoles this is still the biggest gap. The project's own rig joins two
copies of the game in the Play! emulator and compares them tick by tick
(`docs/issues/live-rig.md`, `tools/rig/`), and the playable Mac build is the same
emulator (`docs/play-online.md`). Nothing has been run in PCSX2 or on a PlayStation 2.
If you can run two copies of the game against each other in
PCSX2, you can settle questions that reading cannot. Patches go in `patches/` as PCSX2
`.pnach` files: one change per patch, a description of what it does and what it costs, and
whether you tested it. Report results in an issue with what you did, on which frame or
scene, and what each screen showed.

Use the [two-client validation protocol](docs/VALIDATION.md) to compare a repeatable
baseline with one patch at a time. A run without a reproduced baseline is inconclusive
about whether a fix works.

## Working together

- Open an issue before starting a big area so two people do not map the same code.
- Small pull requests are easier to check than big ones.
- Disagreements about a name are settled by evidence: point at the address.
