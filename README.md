# TYRANT — City Hustle
An original top-down delivery, driving and business game written in C++17 with raylib. Start with $150, run deliveries, trade goods, buy shops and grow.
This is an early playable version (0.1).

## Screenshots (captured from the running game, Linux)
![Menu](docs/screenshots/menu.png)
![City](docs/screenshots/city.png)
![Driving](docs/screenshots/driving.png)
![Delivery jobs](docs/screenshots/jobs.png)
![Business](docs/screenshots/business.png)

## Controls
WASD/arrows move and drive · Shift run · Space brake · F enter/leave vehicle · E interact · Tab accounts · M map · mouse wheel zoom · Esc menu

## Build
Needs CMake 3.16+ and a C++17 compiler. The first configure downloads raylib 5.0; the built game runs offline.

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release
    ctest --test-dir build -C Release

Linux also needs the OpenGL and X11 development packages.

## Structure
`src/main.cpp` world, driving, NPCs, UI · `src/Economy.cpp` money, goods, businesses, goals, saving · `tests/` · `assets/` · `scripts/make_sounds.py`

## What works
Loading screen, 8 named districts, walking and running, 3 vehicles with their own handling and cargo, fuel, damage, traffic, pedestrians,
5 delivery jobs with time limits and bonus, 4 products, 4 businesses with stock, workers, upgrades and daily income, 10 goals,
3 save slots, volume and fullscreen settings, minimap.

## Known limitations and roadmap
- Districts differ by name only; map layout repeats. No building interiors, ambience or brake sound.
- 3 of the 7 planned vehicles; one worker type; no price setting or renaming.
- No key rebinding, difficulty, resolution or other graphics options; no story missions or achievements.
- `main.cpp` should be split into modules. Jobs and prices are tables in C++, not data files.
- Controls and gameplay have not been play-tested by hand; automated tests cover the economy and saving only.
- The Windows build is cross-compiled and has not been run on Windows.

## Credits
See docs/ASSET_CREDITS.md.
