# Dragon and the Knight
Authors: [InkWang](https://github.com/1nkWang), [Lizi Luo](https://github.com/ChestnutLUO), [Jingtong Hu](https://github.com/TNY233), [Eric Qian](https://github.com/eqian008),[Nathan Chen](https://github.com/evolTWM).

## Project Description

Dragon and the Knight is a 2D adventure role-playing game developed in C++. Player is a knight who explores different areas, using his skill cards to fight monsters, gains experience, and becomes stronger throughout the adventure.
The game takes place in a fantasy world. The player can travel through different maps, defeat enemies, collect useful items, and follow a storyline. The player can gain coins from beat monsters. After a few rounds that player kills monsters there will have chance to open shop, then player can buy new cards to improve their attack skills. The game will also include hidden areas and secret levels that players can discover by exploring the map or completing certain challenges.
The main goal is to follow the storyline, become stronger, and defeat the final boss, a dragon.
Your project description should summarize the project you are proposing. Be sure to include:

* Why is it important or interesting to you?

  * It is a game, and I have never made a game before.
  * Compared to other types of projects, we find RPG games more interesting and think we would have more fun developing one. Since I have never designed or developed a game before, I am very interested in this project.
* What languages/tools/technologies do you plan to use? (This list may change over the course of the project)
  - languages C++
  - TUI Framwork: [FTXUI](https://github.com/ArthurSonzogni/FTXUI) (FTXUI is a modern C++ library for building interactive terminals.)
* What will be the input/output of your project?

  * User's click and type will be the input, output will be shown in the terminal.
* What are the features that the project provides?

    - Turn-Bsaed Card Combat:Players can use different cards to attack enemies, defend themselves, or restore health during battles.

    - Card Collections and Deck Building: Players can collect new cards by defeating enemies or purchasing them from shops. They can replace existing cards to improve their decks.

    - Randomized Levels: Players can explore different levels and choose between paths that lead to battles, shops, or special events.

    - Enemy and Boss Battles: Players will encounter different enemies and challenging bosses as they progress through the game.

    - Shop System: Players can use in-game currency to purchase cards, upgrades, and other useful items.


## User Interface Specification- (Navigation Diagram&Screen Layouts)
<img width="7987" height="3908" alt="shapes at 26-10-26 19 09 37" src="https://github.com/user-attachments/assets/4d1c8ee3-f42e-47b9-8e4c-a7034d4b34f2" />


Please check online version by following URL ⬇️


[Team UI Sketch Board](https://www.tldraw.com/p/O_-2-Nw9QFSGrI7shEAze)

## Class Diagram

<img width="17261" height="11714" alt="Class UML_under_10MB" src="https://github.com/user-attachments/assets/3a8c0c1a-0573-4037-bd0e-350749e50fe9" />

[Class UML White Board](https://www.tldraw.com/p/SBypERcPwHj0Lrw89Z-Dw)

### Class Diagram Description

The Game class controls the main game process including starting the game, running the game, moving to the next floor, and ending the game. The FloorMap class manages the map and the paths that players can choose. The Level class is an abstract base class, and Combat, Shop, Rest, Event, and Entertainment inherit from it. Each level has different functions. For example, players can fight monsters in Combat, buy cards in Shop, and recover HP in Rest.

The Player class stores the player's information including HP, maximum HP, block, energy, gold, and deck. It has functions like TakeDamage(), Heal(), AddShield(), GainGold(), and SpendGold(). It also has getter functions that allow other classes to access the player's information.

The Card class stores information about each card including its name, type, cost, rarity, and effect value. The Deck class manages the player's cards including drawing, shuffling, and discarding cards. The Battle class controls the turn based combat system. It manages player turns, enemy turns, playing cards, and checking whether the battle has ended.

The Enemy class represents the monsters that players fight during the game. Different enemies can have different abilities.

Our class diagram also shows different relationships between classes, including inheritance, composition, and association. These relationships help us connect different parts of the game.

## Releases

Download the archive for your platform from [GitHub Releases](https://github.com/DragonandtheKnight/Dragon-and-the-Knight/releases). Extract it and run `dragon_and_the_knight` (or `dragon_and_the_knight.exe` on Windows) in a terminal. Tags such as `v1.0.0-rc.1` create prereleases.

To publish, tag the commit you want to release and push the tag to GitHub:

```sh
git tag -a v1.0.0 -m "Release v1.0.0"
git push origin refs/tags/v1.0.0
```

## Screenshots

<p align="center">
  <img src="docs/screenshots/battle_demo.gif" width="720" alt="Battle demo">
</p>
<table>
  <tr>
    <td><img src="docs/screenshots/01_menu.png" width="560" alt="Main menu"></td>
    <td><img src="docs/screenshots/02_map.png" width="560" alt="Floor map"></td>
    <td><img src="docs/screenshots/03_battle_dragon.png" width="560" alt="Boss battle: Dragon"></td>
    <td><img src="docs/screenshots/03_battle_king.png" width="560" alt="Final boss: Dragon King"></td>
    <td><img src="docs/screenshots/04_reward.png" width="560" alt="Battle rewards"></td>
    <td><img src="docs/screenshots/05_exchange.png" width="560" alt="Random event"></td>
    <td><img src="docs/screenshots/06_shop.png" width="560" alt="Shop"></td>
    <td><img src="docs/screenshots/07_boss_reward.png" width="560" alt="Boss rewards"></td>
    <td><img src="docs/screenshots/08_floor_clear.png" width="560" alt="Floor cleared"></td>
    <td><img src="docs/screenshots/09_ending.png" width="560" alt="Ending"></td>
  </tr>
  <tr>
    <td align="center">&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;Main&nbsp;menu&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;</td>
    <td align="center">&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;Floor&nbsp;map&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;</td>
    <td align="center">&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;Boss&nbsp;battle:&nbsp;Dragon&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;</td>
    <td align="center">&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;Final&nbsp;boss:&nbsp;Dragon&nbsp;King&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;</td>
    <td align="center">&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;Battle&nbsp;rewards&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;</td>
    <td align="center">&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;Random&nbsp;event&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;</td>
    <td align="center">&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;Shop&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;</td>
    <td align="center">&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;Boss&nbsp;rewards&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;</td>
    <td align="center">&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;Floor&nbsp;cleared&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;</td>
    <td align="center">&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;Ending&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;</td>
  </tr>
</table>

## Installation and Usage

### 1. System Requirements

Dragon and the Knight is a terminal-based RPG developed in C++.
The game supports Windows x64, macOS, and Linux x64

### 2. Download and Run the Game

To play the game, just download a pre-built
version from our [GitHub Releases](https://github.com/DragonandtheKnight/Dragon-and-the-Knight/releases/latest).

1. Download the archive that matches your operating system.
2. Extract the downloaded archive.
3. Open a terminal in the extracted folder.
4. Run the game using command below.

#### macOS and Linux

```bash
./dragon_and_the_knight
```

If the executable does not have permission to run:

```bash
chmod +x dragon_and_the_knight
./dragon_and_the_knight
```

#### Windows (PowerShell)

```powershell
.\dragon_and_the_knight.exe
```

### 3. Build from Source

#### Dependencies

- Git
- CMake 3.24 or later
- A C++ compiler supporting C++17
- FTXUI
- GoogleTest

FTXUI and GoogleTest are included as Git submodules and can
be downloaded automatically when cloning the repository.

#### Build Instructions

Clone the repository with its dependencies:

```bash
git clone --recurse-submodules https://github.com/DragonandtheKnight/Dragon-and-the-Knight.git
cd Dragon-and-the-Knight
```

Configure and build the project:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
```

Run the game on macOS or Linux:

```bash
./build/dragon_and_the_knight
```

On Windows:

```powershell
.\build\Release\dragon_and_the_knight.exe
```

### 4. How to Play

1. Launch the game and enter the main menu.
2. Open Settings to select Simple, Normal, or Hard difficulty.
3. Select New Game and press Start.
4. Explore the map and choose a connected path.
5. Use cards to attack enemies, gain shield, and restore HP
   during battles.
6. Collect rewards and improve your deck after winning battles.
7. Visit shops to purchase cards or healing.
8. Visit campfires to recover HP, participate in random
   events, or enter dice game rooms to earn rewards.
9. Complete all three floors and defeat the dragon bosses
   to win the game.

### 5. Game Controls

| Key | Action |
| --- | --- |
| Arrow keys | Navigate menus and select options |
| Enter | Confirm a selection or play a card |
| Esc | Go back or cancel a selection where available |
| 1-9 | Select an available path on the map |
| B | Open the backpack or deck |
| E | End the current combat turn |
| Page Up / Page Down | Scroll through the combat log |
| Mouse (left click) | Select buttons, cards, paths, and menu options |


## SOLID UML Change Log

We revised our class diagram to apply the SOLID principles. The new class diagram and an explanation of each change (which principle we applied, how we applied it, and how it improved our code) are in the change log:

**[SOLID UML Change Log](docs/solid-uml-changelog.md)**

To record a new change, use the [SOLID change entry template](docs/templates/solid-change-template.md).


## Standup Meetings

We hold regular standup meetings to share progress, plan the next tasks, and discuss blockers. Notes from every meeting are kept in a separate repository:

**[Standup Meetings](https://github.com/DragonandtheKnight/Standup-Meetings)**

## Testing

We follow **Test-Driven Development (TDD)** for this project. All test code is located in the `/test` directory.

Prof. Watkinson allows the use of AI **only for TDD-related testing** (in Oct 20 Tue), not for implementing any project's source code.

To ensure transparency, here is repository to record all AI usage:

**[AI-TDD Transparency Reports](https://github.com/DragonandtheKnight/AI-TDD-Transparency)**

The reports follow the same directory structure as our source code and record AI inputs, outputs, tools used, and responsible contributors.

### Memory checking

Every pull request and every push to `main` runs two memory checks in the [tests workflow](.github/workflows/tests.yml):

- **Sanitizers:** all tests run in a build with AddressSanitizer and LeakSanitizer.
- **Valgrind Memcheck:** a plain Debug build runs each test executable once under Valgrind. The job fails on any memory error or definite/indirect leak. Its summary table is on the workflow run page, and the full report of each executable is in the `valgrind_report` artifact.

To produce the report on Linux (or WSL):

```sh
sudo apt-get install -y valgrind
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel
bash scripts/valgrind_memcheck.sh build valgrind_report
```
