# SOLID UML Change Log

This log records every change we made to our class diagram after applying the SOLID principles. Each entry records **who** made the change, **what changed** in the diagram, **which SOLID principle(s)** it applies, and how it helped.

To add an entry, copy the block from the [SOLID change entry template](templates/solid-change-template.md) and add it to the end of [Changes](#changes).

## SOLID Principles Reference

| Principle | Short name | In one sentence |
|---|---|---|
| Single Responsibility | SRP | A class should have only one reason to change. |
| Open/Closed | OCP | Classes should be open for extension but closed for modification. |
| Liskov Substitution | LSP | A subclass must be usable anywhere its base class is expected. |
| Interface Segregation | ISP | Clients should not depend on methods they do not use. |
| Dependency Inversion | DIP | Depend on abstractions, not on concrete classes. |

## New Class Diagram

<!-- Upload the new SOLID class diagram image here and add the link to its whiteboard. -->

<New class diagram image>

[New Class UML White Board](<link>)

## Changes

### 1. Separate Player Data from Combat Logic

- **Who:** Nathan Chen (@evolTWM)
- **Class(es):** `Player`, `Battle`
- **What changed:** We updated the Player class to focus on managing player information, including HP, shield, gold, maximum energy, and deck. We removed the current energy management functions from Player because Battle is responsible for tracking energy during combat.
- **SOLID principle(s):** SRP, Player focuses on managing player data while Battle handles combat logic.
- **How it helped:** This change makes each class have a clearer responsibility. It also makes the code easier to maintain and test because changes to combat rules do not always require changes to the Player class.

### 2. Improve Non-Combat Level Design

- **Who:** Nathan Chen (@evolTWM)
- **Class(es):** `Level`, `Shop`, `Rest`, `Event`, `Entertainment`
- **What changed:** We updated the Shop, Rest, Event, and Entertainment classes to match our implementation. Each class implements its own `Enter()` function, while `GetType()` is handled by the Level base class instead of being overridden in every subclass.
- **SOLID principle(s):** OCP, We can add new types of levels by creating new subclasses without changing the existing Level interface.
- **How it helped:** This design allows us to develop different level behaviors independently. It also makes the code easier to extend and test when we add more levels in the future.

### 3. Share Random Number Generation Between Levels

- **Who:** Nathan Chen (@evolTWM)
- **Class(es):** `Event`, `Entertainment`, `Rng`
- **What changed:** We updated the Event and Entertainment classes to receive an `Rng` object through their constructors instead of creating separate random number generators. Event uses it to generate random events, while Entertainment uses it to roll dice.
- **SOLID principle(s):** SRP, Rng handles random number generation, while Event and Entertainment focus on their own gameplay logic.
- **How it helped:** This reduces duplicated code and makes each class easier to maintain. It also makes testing easier because we can use the same random seed to reproduce results.

### 4. Keep Visited-Node Tracking in FloorMap

- **Who:** Ink Wang (@1nkWang)
- **Class(es):** `FloorMap`
- **What changed:** The diagram adds `visited_` and `IsVisited()` to `FloorMap` and specifies that `GetAvailablePaths()` only returns connected, unvisited nodes.
- **SOLID principle(s):** SRP — `FloorMap` owns navigation state and applies the movement rules, while `Level` only stores its own connections.
- **How it helped:** The navigation rules can be tested on their own, including whether a player can return along a two-way path to a node they already visited.

### 5. Keep Map Generation Settings in FloorMap and Inject the Levels

- **Who:** Ink Wang (@1nkWang)
- **Class(es):** `FloorMap`, `Level`, `Rng`
- **What changed:** The diagram lists the generation settings as `static constexpr` constants of `FloorMap`: grid size (`kRows`, `kColumns`), removed nodes (`kRemovedLevels`), minimum nodes per column (`kMinLevelsPerColumn`), and the ranges of extra and vertical paths. `GenerateMap()` now takes a `LevelFactory` and an `Rng&`, so the caller decides which `Level` subclass fills each node and which seed builds the layout.
- **SOLID principle(s):** SRP — the settings live in one place next to the algorithm that uses them. DIP — `FloorMap` creates levels through the `LevelFactory` callback and never names a concrete `Level` subclass.
- **How it helped:** Tests can pass a fixed seed and a simple factory to check the layout, and `Game` can change what each node holds without changing `FloorMap`.

### 6. Represent Connection Types Explicitly

- **Who:** Ink Wang (@1nkWang)
- **Class(es):** `FloorMap`, `Level`
- **What changed:** Destination IDs stay in `Level::connections_`. The diagram adds `extra_paths_` and `vertical_paths_` to `FloorMap`, read through `IsExtraPath()` and `IsVerticalPath()`, so every connection is a base, extra, or vertical path. It also adds `GetLevel()`, `GetColumn()`, `GridId()`, `ColumnOf()` and `RowOf()` for reading the grid.
- **SOLID principle(s):** SRP — connection metadata belongs to the map, while level classes handle gameplay.
- **How it helped:** The map screen can read the connection type directly from `FloorMap` to draw each kind of route, and tests can check each kind separately.

### 7. Make Rng::Shuffle Independent of Card

  - **Who:** ChestnutLUO (@ChestnutLUO)
  - **Class(es):** `Rng`, `Card`, `Deck`, `FloorMap`
  - **What changed:** The diagram changes `Rng::Shuffle(std::vector<Card>& cards)` to the template `Rng::Shuffle(std::vector<T>& items)`. Before, `Rng`
  depended on the `Card` class; after, `Rng` has no dependency on any game class, and `Deck` passes its own draw pile to it.
  - **SOLID principle(s):** DIP – the low-level random utility no longer depends on a concrete game class; game classes depend on `Rng`, not the other way
  around. It also supports OCP, because new element types can be shuffled without modifying `Rng`.
  - **How it helped:** `Rng` can be compiled and tested on its own with plain values, and the same shuffle is reused by `Deck` for cards and by `FloorMap`
  for its map-generation orderings without any change to `Rng`

### 8. Separate Card Data from Effect Behavior

- **Who:** Jingtong Hu (@TNY233)
- **Class(es):** `Card`, `CardEffect`, `DamageEffect`, `HealEffect`, `BlockEffect`
- **What changed:** We added separate classes for damage, healing, and shield effects. Card keeps the card information and its list of effects, while each effect class implements its own Apply() method.
- **SOLID principle(s):** SRP — Card manages card information, while each effect handles its own behavior.
- **How it helped:** Changing how damage works does not require changing the healing or shield effects. We can also test each effect separately.

### 9. Let Card Use the CardEffect Interface

- **Who:** Jingtong Hu (@TNY233)
- **Class(es):** `Card`, `CardEffect`
- **What changed:** We added AddEffect() and a list of CardEffect objects to Card. Card calls the same Apply() interface for every effect, and Clone() allows effects to be copied with the card.
- **SOLID principle(s):** OCP and DIP — Card depends on the CardEffect interface, so new effect classes can be added without changing how Card executes its effects.
- **How it helped:** One card can combine several effects. We can add more effect types without adding special cases to Card.

### 10. Separate Target Selection from Effect Execution

- **Who:** Jingtong Hu (@TNY233)
- **Class(es):** `Card`, `CardEffect`, `EffectContext`, `TargetType`, `Combat`
- **What changed:** We added TargetType to describe which targets an effect needs and EffectContext to pass the caster and targets to it. Each effect receives its own context, so one card can damage an enemy and heal the player.
- **SOLID principle(s):** SRP — Combat selects and checks targets and handles AP, while each effect applies its own behavior.
- **How it helped:** Effects do not need to select targets themselves. This also makes it easier to test cards whose effects act on different targets.

### 10. In empty enemy slots, use EmptyEnemy instead of nullptr.
- **Who:** Eric Qian (@eqian008)
- **Class(es):** `EmptyEnemy`, `Combat`
- **What changed:** In slots with no enemy, instead of using nullptr, I created an enemy type called empty_enemy, which starts dead when constructed.
- **SOLID principle(s):** LSP, EmptyEnemy inherits the same Enemy class as other enemies and uses the same interfaces, so I don't need to make is nullptr checks everytime I read a slot. I simply stuff a dead body into the slot and the combat code would naturally ignore it. If I used nullptr, I would have to tell wether the slot is enmpty every time I use enemy from the slots and I also face the risk of reading null pointers.
- **How it helped:** It reduced the complexity of the code and reduced the risk of reading a empty pointer.

### 11. Split App into Glue, a Safe Screen Swap, and the Terminal Loop

- **Who:** ChestnutLUO (@ChestnutLUO)
- **Class(es):** `App`, `ScreenHost`, `GameStateMachine`, `main()`, `MakeBattleScreen`
- **What changed:** Before, `App` owned the terminal (`ScreenInteractive screen_` and `Run()`), an unimplemented `Game`, and one `Show…()` method per screen. After, `App` takes an `on_exit` callback, owns `GameStateMachine` and the difficulty, and exposes `Root()`; `main()` owns the terminal loop. A new internal `ScreenHost` component swaps the shown screen on the next redraw. `MakeBattleScreen` now reads `const Combat&` instead of the `Battle` class, which does not exist.
- **SOLID principle(s):** SRP – screens only draw and report the player's choices, `GameStateMachine` only decides the next screen, `App` only applies choices and builds that screen, `ScreenHost` only swaps it in, and `main()` only runs the terminal. DIP – `App` depends on an `on_exit` callback instead of the concrete terminal, and game classes such as `Combat` never depend on the UI.
- **How it helped:** `App` can be tested without a terminal: tests click and press keys on `Root()` directly (`test/ui/app_test.cc`). Swapping on redraw removes the risk of a key handler, such as Esc in Settings, destroying its own screen while it is still running. `Combat` stays independent of the UI: its methods run to completion and the next redraw shows the result.

### 12. Separate Encounter Generation from FloorMap

- **Who:** Ink Wang (@1nkWang)
- **Class(es):** `EncounterGenerator`, `EncounterSettings`, `EnemySpec`, `FloorMap`, `Game`
- **What changed:** The diagram adds `EncounterGenerator`, which chooses the enemies of each combat node from the floor, the column and an `EncounterSettings`. It returns `EnemySpec` values (an enemy type and level) that `FloorMap` stores in `encounters_` and reads through `GetEncounter()`. `Game` builds the real `Enemy` objects from them when a battle starts.
- **SOLID principle(s):** SRP — `EncounterGenerator` only chooses enemies, `FloorMap` only stores the result, and `Game` only creates combat objects. OCP — each difficulty passes its own `EncounterSettings`, so encounters change without changing the generator.
- **How it helped:** Encounter rules can be tested with a fixed seed without starting a battle, and difficulty tuning only changes settings.
