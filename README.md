# Campus Chaos: NUST Edition

A 2D top-down survival game about first semester at NUST, written in C++ with SFML. You walk the campus and keep your **sanity** above zero while pushing your **GPA** as high as you can before the semester ends.

<p align="center">
  <img src="resources/menu_background.png" width="48%" alt="Main menu" />
  <img src="resources/nust_map.png" width="48%" alt="Campus map" />
</p>

## Gameplay

- **Roam the campus** on a tile map with animated 4-direction sprites and NPCs.
- **Visit buildings.** The Library, Cafe, SEECS, S3H, Khaapa and the HBL ground each trade money, sanity and GPA differently.
- **Minigames.** A C++ quiz, a reflex test, a button-mash challenge and quick-time events.
- **Random events.** Surprise quizzes and "brainrot" moments interrupt you. Dynamic weather (rain and storms) doubles your sanity drain.
- **Inventory and economy.** Buy items that restore sanity or boost GPA. If sanity drops below 30, your GPA is capped at 2.0.
- **Persistent high score.** Your best GPA is saved to disk.

## Engineering notes

- **Finite state machine.** A single `GameState` enum drives 19 states: menus, roaming, buildings, minigames and endings.
- **Sprite-sheet animation** with frame timing, plus floating-text particles for feedback.
- **Audio** (music and SFX) through `SFML/Audio`, and file I/O for save data.
- Every sprite, background and UI element was generated with AI image tools.

## Build and run

Requirements: a C++17 compiler and SFML 2.5+ (`brew install sfml@2` on macOS, `sudo apt install libsfml-dev` on Ubuntu).

```bash
g++ -std=c++17 src/main.cpp -o campus-chaos \
    -lsfml-graphics -lsfml-window -lsfml-system -lsfml-audio
./campus-chaos   # run from the repo root so resources/ resolves
```

On macOS with Homebrew, add `-I$(brew --prefix sfml@2)/include -L$(brew --prefix sfml@2)/lib`.

---

Built for *Fundamentals of Computer Programming*, Semester 1, BSCS @ NUST SEECS.
