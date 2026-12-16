<div align="center">

# ♟️ FCAI Board Games

### A Modular C++ Board Game Collection — Console & Windows GUI

A collection of **11 classic and creative board-game variants**, powered by a reusable object-oriented game framework, with Human, Random, and game-specific Smart AI opponents.

<p>
  <img src="https://img.shields.io/badge/C%2B%2B-17-blue?logo=cplusplus" alt="C++17" />
  <img src="https://img.shields.io/badge/Platform-Windows-0078D6?logo=windows" alt="Windows" />
  <img src="https://img.shields.io/badge/Interface-Console%20%7C%20Win32%20GUI-6A5ACD" alt="Console and Win32 GUI" />
  <img src="https://img.shields.io/badge/AI-Minimax%20%7C%20Alpha--Beta-orange" alt="AI algorithms" />
  <img src="https://img.shields.io/badge/Course-CS213%20%7C%20FCAI%20Cairo%20University-2E8B57" alt="CS213" />
</p>

</div>

---

## 🎮 Overview

**FCAI Board Games** is a C++ board-game suite developed as a team project for **CS213 — Programming II** at the Faculty of Computers and Artificial Intelligence, Cairo University.

Instead of implementing every game as a separate application, the project uses a shared **Board Game Framework** that separates game rules, player behavior, user interaction, and turn management. Each game provides its own rules while reusing the same core engine.

The application can be played through a **console menu** or a **native Windows GUI** built with the Win32 API. Players can compete against another human, a random computer player, or a game-specific Smart AI.

## ✨ Features

- **11 playable board games** in one integrated application.
- **Two interfaces:** Console (CLI) and native Windows GUI.
- **Multiple player modes:** Human vs Human, Human vs Random, and Human vs Smart AI.
- **Game-specific AI opponents** using Minimax-style search, Alpha-Beta pruning, and evaluation strategies where applicable.
- **Reusable game engine** shared by all game implementations.
- **Polymorphic game boards and players** through templated framework interfaces.
- **Move simulation support** through board cloning, valid-move generation, and undo operations for search-based players.
- **Special game mechanics**, including moving pieces, hidden marks, numerical moves, word formation, and disappearing moves.

## 🕹️ Games Collection

| # | Game | Board | Objective / Special Rule |
|---:|---|:---:|---|
| 1 | **SUS** | 3 × 3 | Form `S-U-S` sequences and finish with the highest score. |
| 2 | **Four-in-a-Row** | 6 × 7 | Place marks in the lowest available cell and connect four horizontally, vertically, or diagonally. |
| 3 | **5 × 5 Tic-Tac-Toe** | 5 × 5 | Build as many three-in-a-row sequences as possible; play continues until one cell remains empty. |
| 4 | **Word Tic-Tac-Toe** | 3 × 3 | Place letters and form a valid three-letter English word. Uses `dic.txt` as its word list. |
| 5 | **Misère Tic-Tac-Toe** | 3 × 3 | Avoid completing a line of three; making one causes you to lose. |
| 6 | **Diamond Tic-Tac-Toe** | 5 × 5 | Play on a diamond-shaped board and complete the required lines in different directions. |
| 7 | **4 × 4 Tic-Tac-Toe** | 4 × 4 | Move your four pieces to adjacent empty cells and align three. |
| 8 | **Pyramid Tic-Tac-Toe** | Pyramid (1–3–5) | Align three marks on a pyramid-shaped board. |
| 9 | **Numerical Tic-Tac-Toe** | 3 × 3 | Use odd/even numbers and make a row, column, or diagonal that sums to 15. |
| 10 | **Infinity Tic-Tac-Toe** | 3 × 3 | Older marks disappear as the game progresses, keeping the board dynamic. |
| 11 | **Memory Tic-Tac-Toe** | 3 × 3 | Marks are hidden after placement, so players must remember their positions. |



## 🧠 Smart AI

The game suite includes computer opponents beyond simple random move selection. Each game supplies an AI implementation suited to its own rules and state representation.

- **Minimax search** explores possible future moves and chooses a move according to the resulting game states.
- **Alpha-Beta pruning** cuts off branches that cannot affect the Minimax decision, reducing the search effort.
- **Evaluation functions and depth limits** are used in games with larger search spaces, such as Four-in-a-Row and other board variants.
- **Dictionary-aware search** is used by Word Tic-Tac-Toe to reason about valid three-letter words.
- **Random Player** is provided as a reusable framework player that selects from the board's valid moves.

The AI works with simulated board states rather than handling console input or GUI events. This keeps decision-making separate from presentation.

## 🏗️ Architecture

The central component is `BoardGame_Framework.h`. It defines the shared abstractions used by the individual games.

```text
                   ┌──────────────────────┐
                   │      GameEngine      │
                   │  turns & game flow   │
                   └──────────┬───────────┘
                              │
              ┌───────────────┼────────────────┐
              │               │                │
       ┌──────▼──────┐ ┌──────▼──────┐  ┌──────▼──────┐
       │    Board    │ │   Player    │  │     UI      │
       │ game rules  │ │ move choice │  │ interaction │
       └──────┬──────┘ └──────┬──────┘  └──────┬──────┘
              │               │                │
       ┌──────▼──────┐  ┌─────▼────────┐  ┌─────▼─────────┐
       │ Game Boards │  │ Human /      │  │ Console UI /  │
       │ per variant │  │ Random / AI  │  │ Windows GUI   │
       └─────────────┘  └──────────────┘  └───────────────┘
```


## 🖥️ User Interfaces

### Console Interface

The console build starts with a numbered menu containing all 11 games. After choosing a game, the corresponding console UI handles player setup, move input, board display, and game messages.

### Windows GUI

The Windows GUI is implemented with the **Win32 API**. It provides a graphical game-selection menu, player-name and player-type setup, clickable board cells, and game controls such as restart and return to the menu.

The GUI does not implement a separate set of game rules: it sends player actions to the same `GameEngine` and board implementations used by the console version.

## 🧰 Technologies

- **C++17** — application logic and framework.
- **STL** — containers, algorithms, utilities, and random-number support.
- **Object-Oriented Programming** — abstraction, inheritance, encapsulation, and polymorphism.
- **Minimax & Alpha-Beta Pruning** — game-playing search strategies.
- **Win32 API** — native Windows graphical interface.
- **Git & GitHub** — version control and team collaboration.

## ⚙️ Build & Run

### Requirements

- Windows.
- A C++17-compatible compiler. The commands below use **MinGW-w64 g++**.
- A terminal opened in the project directory.

> `dic.txt` must remain in the working directory when running Word Tic-Tac-Toe, because the game loads its dictionary from that file.


### 1. Build the Console Version

Run these commands from PowerShell or a MinGW-w64 terminal opened in the project directory:

```bash
/c/msys64/ucrt64/bin/g++ -std=c++17 -O2 \
  "main.cpp" "SUS Game.cpp" "FourInRow Game.cpp" "fiveXO.cpp" \
  "WordXO.cpp" "MisereXO.cpp" "DiamondXO.cpp" "FourByFourGame.cpp" \
  "PyramidGame.cpp" "NumericalXO.cpp" "InfinityXO.cpp" "MemoryXO.cpp" \
  -o "BoardGames-Console.exe"
```

Then launch it:

```bash
./BoardGames-Console.exe
```

### 3. Build the Windows GUI Version

The GUI uses the Win32 API, so compile it on Windows with MinGW-w64. Use `gui_entry.cpp` and `gui_main.cpp` instead of `main.cpp`:

```bash
/c/msys64/ucrt64/bin/g++ -std=c++17 -O2 -mwindows \
  "gui_entry.cpp" "gui_main.cpp" "SUS Game.cpp" "FourInRow Game.cpp" \
  "fiveXO.cpp" "WordXO.cpp" "MisereXO.cpp" "DiamondXO.cpp" \
  "FourByFourGame.cpp" "PyramidGame.cpp" "NumericalXO.cpp" \
  "InfinityXO.cpp" "MemoryXO.cpp" \
  -lgdi32 -luser32 -o "BoardGames-GUI.exe"

```

Then launch it:

```bash
./BoardGames-GUI.exe
```


## 👥 Team

Developed by our CS213 project team:

| Member | GitHub |
|---|---|
| **Bavly Boules** | [@bavlybbb12](https://github.com/bavlybbb12) |
| **Bemwa Bakhet** | [@Boggos009](https://github.com/Boggos009) |
| **Carol Ebied** | [@CarolEbied](https://github.com/CarolEbied) |
| **Youssef Romany** | [@youssefromany443-web](https://github.com/youssefromany443-web) |


## 📸 Screenshots

### Main Menu
![Main Menu](snapshots/menu.png)

### Player Types & Game Setup
![Player Types](snapshots/types.png)

### Misere Tic-Tac-Toe
![Misere Tic-Tac-Toe](snapshots/misere.png)

### SUS Game
![SUS Game](snapshots/sus.png)


## 📚 Course Context

This project was developed for **CS213 — Programming II**, Faculty of Computing and Artificial Intelligence, Cairo University, during the **2026–2027 academic year**.

The project focuses on applying object-oriented design, STL, templates, polymorphism, reusable software architecture, and game-search algorithms in a multi-game application.

---

<div align="center">

**Built with C++ · Designed around reusable game logic · Made as a team :)**

</div>
