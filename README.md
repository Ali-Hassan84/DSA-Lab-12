CS-250 Lab 12 Core Relay

Build (Windows, MSVC or MinGW, or Linux), with raylib installed so find_package(raylib) works:

    cmake -S . -B build
    cmake --build build

Build with a raylib source tree instead:

    cmake -S . -B build -DRELAY_RAYLIB_SOURCE_DIR=path/to/raylib
    cmake --build build

Build only the console programs, no window or raylib needed:

    cmake -S . -B build -DRELAY_BUILD_WINDOW=OFF
    cmake --build build

Programs
    core_relay          the full game window
    warmup              raylib practice grid
    task1_bfs           BFS checks
    task2_queues        command list and queue checks
    task3_tick          tick simulation trace
    task4_fixed_mission successful, failed and repaired traces plus 4 extra checks
    task5_maze          seeded maze checks
    task6_generator     objective placement, replay and seed checks

Controls (core_relay)
    Click a robot, then click tiles to add BFS routes to its plan. Right click forces a target tile.
    Wait, Undo, Clear Plan edit the selected robot. Plans lock during a run, Reset unlocks them.
    Run, Pause or Resume, Step (one tick), Reset.
    Fixed Map loads the 5x5 mission. Generate builds a 7x7 mission from the seed box.
    Sample Plan or Winning Plan fills all three lists. Broken Plan removes the Engineer waits.
    Force reject ON makes every generated replay fail to test the 100 attempt failure message.
    Each tick is also printed to the console.

Layout
    include/, src/        simulation, BFS, planner, maze, generator
    include/ui, src/ui    raylib view, planning input, playback, app
    tests/                console programs for Tasks 1 to 6
    evidence/             saved output of those programs and screenshots
