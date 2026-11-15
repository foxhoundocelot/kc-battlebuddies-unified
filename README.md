# Khaos Battle Buddies — Unified Firmware

One codebase for every Battle Buddy. Marlin-style: you **configure** a creature, you don't rewrite firmware.

## Flash a creature

1. Open this folder in VS Code (PlatformIO).
2. In the bottom bar, pick the environment: `env:gamma_game`, `env:lil_boom` or `env:my_buddy`.
3. Press **Upload**.

The only file most people edit is `src/Configuration.h` (owner name, firewall on/off).

## How it's organised

| Folder | What lives there |
|---|---|
| `Configuration.h` / `Configuration_adv.h` | Global settings, timings, fair-play budget |
| `profiles/` | One file per creature. A profile only **picks** things: stats, 5 moves, faces, idle list, sounds, reactions, board, modules |
| `master/` | The **master lists** every creature shares: `moves.h`, `expressions.h`, `sound_ids.h` + `sounds.h`, `idles.h`, `reactions.h`, `flavor_text.h`, `arcade_quips.h` |
| `boards/` | Pin maps. Each lists what's fitted (`HAS_TAPTIC`, `HAS_MIC`, `SD_INTERFACE`...) |
| `core/` | Battle brain, radio packets, console, save format, `SanityCheck.h` |
| `hal/` | Buzzer, haptics (coin + taptic), SD card + USB drive mode, I2S amp + mic |
| `ui/` | Face modules: `face_st7920` (Gamma), `face_dual_oled` (Lil Boom / DAZI), `face_none` |
| `features/` | Optional extras: `boombox` (MP3, radio/cassette/VU screens, mic wake) |
| `games/` | The 5 arcade carts (`FEATURE_ARCADE`) |

## Make a new creature

1. Copy `profiles/_TEMPLATE_new_buddy.h` to `profiles/my_buddy.h` (a starter copy is already there).
2. Fill it in: name, owner, element, stats, 5 move IDs from `master/moves.h`, faces from `master/expressions.h`, a board from `boards/`.
3. Build `env:my_buddy`.

More than one custom creature? Give each an ID in `Configuration.h`, a line in `profiles/profiles.h` and an `[env:...]` in `platformio.ini`.

**Any creature can use any expression.** If its screen can't draw one exactly, the face module shows the closest one it has (`faceResolve()`).

**Fair play is enforced at compile time.** `core/SanityCheck.h` refuses to build if:
- HP+ATK+DEF+SPD is over `200 + level×30`;
- the starting level is above 5;
- a name is too long;
- a pin is on GPIO 26–37, which is wired to flash/PSRAM on the N16R8.

The same budget is checked over the air by the Khaos Firewall.

## Add to a master list

- **Move:** add an ID to `MoveID` and a row in `MASTER_MOVES` at the same position (power 0–250).
- **Expression:** add it before `EYE_COUNT`, add its name to `EXPR_NAMES`, then teach the face modules to draw it (or let them fall back).
- **Sound:** add an ID + name in `sound_ids.h`, a function and a `playSfx` case in `sounds.h`.

## Serial Monitor (115200)

Type `help` to see every command. Commands that help when building creatures:

| Command | What it does |
|---|---|
| `profile` | Shows this creature's stats, budget and moves |
| `moves`, `faces`, `sfx` | Print the master lists |
| `face smug`, `sfx modem`, `say hello` | Try out a face, a sound or a speech line live |
| `t`, `coin`, `combo` | Test the haptics |

## Compatibility

- Radio packets are byte-for-byte the same as the old per-buddy firmware, so existing handhelds and un-updated buddies still battle.
- `/save.dat` uses the same layout, so existing saves load.
- If the SD card holds a save from a *different* creature, it's kept as `/save_<name>.dat` and this creature starts fresh.
