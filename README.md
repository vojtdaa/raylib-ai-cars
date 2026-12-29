# Autonomous 2D Cars (C + Raylib)

A 2D autonomous driving simulation built from scratch in **pure C** using [Raylib](https://www.raylib.com/). A population of a set number cars navigates a pixel-masked track using raycast distance sensors, kinematic bicycle-model steering, and a custom feedforward neural network (`8 → 6 → 2`).

> **Status:** Active development — neural network inference, raycasting, checkpoint fitness scoring, and binary brain serialization are complete. Evolutionary training (selection, crossover, mutation) is next on the roadmap.

## Key Features

- **Custom 2D Scene Graph & Basis Transforms (`Transform2D`):** Objects store local basis vectors (`x`, `y`) and `position` with parent/child hierarchy support (`firstChild` / `nextSibling`).
- **Kinematic Bicycle Model Physics:** Realistic speed-dependent turning radius based on wheelbase and steering lock angle, plus acceleration, braking, reverse, and friction.
- **7-Ray Pixel-Mask Sensors:** Each car casts 7 rays (`-90°` to `+90°` in `30°` increments) against the track's pixel mask in RAM.
- **Pure C Neural Network (`Brain`):** Feedforward network (`8` inputs: 7 normalized rays + normalized speed → `6` hidden `tanh` neurons → `2` outputs: steering & throttle/brake) with zero ML dependencies.
- **Checkpoint & Fitness System:** Tracks lap progress, rewards faster checkpoint splits, and eliminates stalled cars via frame timeout.
- **Binary Serialization:** Saves and loads entire population weights (`resources/brains.bin`) directly with `fwrite` / `fread` and population-size validation.

## Controls

| Input | Action |
| :--- | :--- |
| **Left Mouse Click** | Pause / resume simulation |
| **Right Mouse Click** | Print current fitness scores of all cars to console |
| **`Q`** | Load saved population weights from `resources/brains.bin` |
| **`ESC`** | Exit |

## Project Structure

```text
.
├── game/
│   └── src/
│       └── main.c          # Simulation, physics, sensors, neural network, I/O
├── resources/
│   ├── car_yellow.png      # Top-down car sprite
│   ├── track_01.png        # Track texture & collision mask (1400x1000)
│   └── brains.bin          # Optional saved binary weights
├── Makefile
├── LICENSE
└── README.md
```

## How to Build & Run

Requires **GCC** (C17/C23) and **Raylib** installed.

### Windows (MinGW / w64devkit)
```bash
gcc -std=c23 -Wall -Wextra -O2 game/src/main.c -o game.exe -IC:/raylib/raylib/src C:/raylib/raylib/src/libraylib.a -lopengl32 -lgdi32 -lwinmm
./game.exe
```
Or simply run `make` (adjust `RAYLIB_PATH` in `Makefile` if Raylib is installed elsewhere).

### Linux
```bash
gcc -std=c17 -Wall -Wextra -O2 game/src/main.c -o game -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
./game
```

## Roadmap

- [x] Custom 2D basis-vector `GameObject` hierarchy
- [x] Bicycle-model car physics & rotated bounding-box pixel collision
- [x] 7-ray sensor system & feedforward neural network (`8 → 6 → 2`)
- [x] Checkpoint progression & speed-weighted fitness scoring
- [x] Binary brain save/load
- [ ] Genetic algorithm (elitism, crossover, weight mutation, automatic generation reset)
- [ ] Simulation fast-forward mode & HUD stats (generation, best fitness, alive count)
- [ ] Refactor into modular `.c` / `.h` components (`gameobject`, `car`, `brain`, `track`)

## License

This project is licensed under the [MIT License](LICENSE).
