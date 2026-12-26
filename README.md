# 🏓 Pong – Player vs Computer

A classic Pong arcade game recreated in **C++ using SFML 3**.

Play against an AI-controlled opponent with four difficulty levels, customizable match lengths, sound effects, visual effects, and a complete menu system.

## 🎮 Features

- Classic Pong gameplay.
- Player vs Computer mode.
- Four AI difficulty levels:
  - Easy
  - Normal
  - Hard
  - Impossible
- Adjustable match length:
  - 5 points
  - 10 points
  - 15 points
- Smooth paddle movement using delta time.
- Ball physics and collision detection.
- Main menu and difficulty selection.
- Pause menu and restart functionality.
- Game Over screen with winner announcement.
- Sound effects for paddle collisions, wall collisions, and victory.
- Ball trail and visual effects.
- Particle effects and paddle glow.

## 🕹️ Controls

| Key | Action |
|---|---|
| W / S | Move player paddle |
| ↑ / ↓ | Move player paddle |
| Enter | Start game / Rematch |
| Escape | Pause / Resume |
| R | Restart match |
| M | Return to main menu |
| Q | Quit game |
| 1–4 | Select difficulty from main menu |

## 🛠️ Technologies Used

- **Language:** C++
- **Graphics and Audio:** SFML 3
- **Build System:** CMake
- **Compiler:** GCC
- **IDE:** Visual Studio Code

## 📁 Project Structure

```text
Pong/
├── CMakeLists.txt
├── README.md
├── .gitignore
├── src/
│   └── main.cpp
├── include/
├── assets/
│   ├── fonts/
│   └── sounds/
│       ├── paddle.wav
│       ├── wall.wav
│       └── game-over.wav
└── build/
```

The `build/` directory contains generated build files and is excluded from version control.

## ⚙️ Requirements

- C++17 compatible compiler.
- CMake 3.28 or newer.
- SFML 3.
- Git.

## 🚀 Installation and Execution

### 1. Clone the repository

```bash
git clone https://github.com/Kunal34321/Pong
cd Pong
```

### 2. Configure the project

```bash
cmake -S . -B build
```

### 3. Build the project

```bash
cmake --build build
```

### 4. Run the game

On Windows:

```powershell
.\build\Pong.exe
```

## 🎯 Objective

Score points by getting the ball past the computer's paddle.

The first player to reach the selected winning score wins the match!

## 📌 Future Improvements

Possible future additions include:

- Two-player local multiplayer.
- Background music.
- Fullscreen mode.
- Settings menu.
- Match statistics and high scores.

## 👨‍💻 Author

Developed as a C++ and SFML game development project.

---

**If you enjoy the project, consider giving the repository a ⭐!**