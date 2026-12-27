# Project
C++20 raylib puzzle roguelike on Windows: place polyomino pieces on a small board.

- Compile ONLY `main.cpp`; it includes the other .cpp files. No .hpp files.
  `g++ -std=c++20 main.cpp -o game -IC:/raylib/raylib/src -LC:/raylib/raylib/src -lraylib -lopengl32 -lgdi32 -lwinmm`
- Lay out everything with `SCREEN_W` / `SCREEN_H`, never the window size.
- Screens are `Scene` subclasses on the stack in `scene.cpp`.
- Game logic (scoring, deck, combat) has no drawing or input code.

# Files
- `piece.cpp` shape, rotate, flip, dragging, drawing
- `board.cpp` grid, placement, canvas size
- `game.cpp` run state: deck, addons, board
- `decks.h` shape data
- `scene.cpp` scene stack, buttons
- `board_scene.cpp` main screen; `lab_scene.cpp` upgrades
- `main.cpp` window and canvas scaling

# How to work
- Read the files a task needs before editing. Make small changes.
- Don't refactor or add features that weren't asked for.
- Compile after each step and fix warnings.
- Explain changes briefly; the owner wants to understand the code.