# CS-250 Lab 12: Core Relay

## Build

With raylib installed (Windows MSVC/MinGW or Linux) so `find_package(raylib)` works:

```bash
cmake -S . -B build
cmake --build build
```

With a local raylib source tree:

```bash
cmake -S . -B build -DRELAY_RAYLIB_SOURCE_DIR=path/to/raylib
cmake --build build
```

Console programs only (no window or raylib required):

```bash
cmake -S . -B build -DRELAY_BUILD_WINDOW=OFF
cmake --build build
```

## Programs

| Target | Description |
| --- | --- |
| `core_relay` | Full game window |
| `warmup` | Raylib practice grid |
| `task1_bfs` | BFS checks |
| `task2_queues` | Command list and queue checks |
| `task3_tick` | Tick simulation trace |
| `task4_fixed_mission` | Successful, failed, and repaired traces plus 4 extra checks |
| `task5_maze` | Seeded maze checks |
| `task6_generator` | Objective placement, replay, and seed checks |

## Controls (`core_relay`)

- Click a robot, then click tiles to add BFS routes to its plan. Right-click forces a target tile.
- **Wait**, **Undo**, and **Clear Plan** edit the selected robot. Plans lock during a run; **Reset** unlocks them.
- **Run**, **Pause / Resume**, **Step** (one tick), and **Reset** control playback.
- **Fixed Map** loads the 5x5 mission. **Generate** builds a 7x7 mission from the seed box.
- **Sample Plan** / **Winning Plan** fills all three lists. **Broken Plan** removes the Engineer waits.
- **Force reject ON** makes every generated replay fail to test the 100-attempt failure message.
- Each tick is also printed to the console.

## Layout

- `include/`, `src/` — simulation, BFS, planner, maze, generator
- `include/ui/`, `src/ui/` — raylib view, planning input, playback, app
- `warmup/` — raylib warmup program
- `tests/` — console programs for Tasks 1 to 6
- `evidence/` — saved program outputs and screenshots
