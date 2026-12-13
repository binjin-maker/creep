# GLOAM

A 3D real-time strategy game where the enemy is a fluid. Dark gloam wells up out of vents and floods across smooth terraced worlds. You fly the **Lantern**, a mobile city, from world to world. Build a packet network out from it, power your weapons and seal every vent before the tide swallows you.

## Download

1. Download **[release/Gloam.ex_](https://github.com/binjin-maker/creep/raw/main/release/Gloam.ex_)**.
2. Rename it from `Gloam.ex_` to `Gloam.exe`.
3. Run it. Windows SmartScreen may warn about an unknown publisher. Click **More info**, then **Run anyway**.

The game updates itself. Each time it starts it checks this repo, downloads any newer build, swaps itself in and restarts. The soundtrack (about 30 MB of calm ambient tracks) downloads in the background the first time you play. Saves, settings and music live in a `GloamData` folder next to the exe.

## What's in it

- **14-world campaign** with a story, plus **skirmish** on generated worlds (size, terrain, look, vent count and strength, spires, hives, objectives, seed)
- Smooth terraced 3D terrain and a flowing fluid sim: gloam pools in low ground, climbs as it deepens, pours over cliffs and is cancelled out by **lumen**
- **Packet network**: energy packets fly from the Lantern along Links and Masts to build structures and refill ammo
- The Lantern can lift off and fly to new ground, and weapons can be picked up and relocated
- Structures:
  - **Network and power:** Link, Mast, Dynamo, Accumulator, Drill (ore), Forge (ore → lumen)
  - **Weapons:** Lancer (beam), Lobber (artillery), Mister (lumen spray), Skeet (anti-air), Bulwark (field)
  - **Special:** Shaper (terraforming), Severer (destroys vents and nests), Colossus (siege cannon), Aerie + Hawk bomber, Uplink (orbital lance)
- **Enemies:** vents of four strengths, spires that launch spores, hives that breed crawlers
- **Objectives:** seal vents, light ancient Beacons, destroy nests, hold out, recover caches
- Saves (5 slots plus quick save), settings, credits, music playlist, sound effects
- Dev code: type `2323` in game

## Controls

| | |
|---|---|
| WASD / arrows | pan |
| Q / E, R / F | rotate, tilt |
| Wheel | zoom |
| Right-drag or middle-drag | orbit |
| Left-click | select / place |
| Drag | box-select weapons |
| Right-click | move selected weapons, set Aerie/Colossus target, fire Uplink, cancel |
| 1–6 | Link, Mast, Dynamo, Accumulator, Drill, Forge |
| Z X C V B N | Lancer, Lobber, Mister, Skeet, Bulwark, Shaper |
| F G H J | Severer, Colossus, Aerie, Uplink |
| M | move or fly the selected unit |
| O | turn the selected unit on or off |
| Delete | destroy the selected unit |
| T | terraform brush (`[` `]` set height, Alt+click samples, right-drag erases) |
| P / - / = / Tab | pause, slower, faster, toggle 1x and 3x |
| F5 / F9 | quick save / load |
| F1 | help |
| F11 | fullscreen |

## Building from source

Needs `mingw-w64` (for Windows) or `gcc` with X11 and GL dev packages (for Linux), plus Python 3. Run `./build.sh` (it fetches raylib 5.5). To publish an update, bump `GAME_VERSION` in `src/gloam.h`, build, run `python3 tools/make_release.py` and push. Installed copies update themselves.

## Credits

See [CREDITS.md](CREDITS.md). GLOAM is an original game: its code, models, effects, names and story are its own.
