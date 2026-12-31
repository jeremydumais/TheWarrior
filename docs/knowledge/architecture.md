# The Warrior architecture

## Project overview

The Warrior is a retro-inspired, single-player RPG with a desktop runtime and separate content editors.
The project favors readable C++, maintainable boundaries, and data-driven content that can be authored
with the project's own tools. Linux and Windows are the project targets. See the platform notes below
for the evidence available in this checkout.

Use this guide to identify an entry point for feature analysis. Source code and the application call sites
are authoritative for implemented behavior. The README describes the project and its tooling. AGENTS.md
and the constitution set the project principles and the scope of architectural advisory work.

[README](../../README.md) · [AGENTS.md](../../AGENTS.md) · [Constitution](../../.specify/memory/constitution.md) · [Root CMake configuration](../../CMakeLists.txt)

## Technology stack

| Technology | Responsibility |
| --- | --- |
| C++20 | Game, editors, and shared libraries |
| SDL2 and SDL_mixer | Game window, events, input, and audio playback |
| OpenGL, GLSL, GLEW, and GLM | Game rendering and the Map Editor viewport |
| Qt Widgets and Qt OpenGL | Editor forms, interaction, and the Map Editor's graphics widget |
| FreeType and stb_image | Game font rasterization and texture image decoding |
| Boost | Binary serialization, game signals, and supporting utilities |
| SQLite | Save metadata and the index used to list available saves |
| CMake and Conan | Build targets and dependency configuration |
| GoogleTest and CTest | Unit tests and test discovery alongside components |

[CMake configuration](../../CMakeLists.txt) · [Conan dependencies](../../conanfile.txt) · [Game UI build](../../theWarrior.UI/CMakeLists.txt) · [Map Editor build](../../mapEditor/CMakeLists.txt)

## Application landscape

| Executable | Responsibility and content boundary | Entry directory |
| --- | --- | --- |
| `TheWarrior` | Runs the game, reads maps, Game Data and the monster store, and manages independent player saves. | [theWarrior/src](../../theWarrior/src/) |
| `MapEditor` | Authors maps with tiles, triggers, encounter zones, NPC conversations, and merchant inventories. Reads Game Data for item selection and configured monster stores for encounter authoring. | [mapEditor/src](../../mapEditor/src/) |
| `MonsterEditor` | Edits monster definitions and their texture metadata in monster stores. | [monsterEditor/src](../../monsterEditor/src/) |
| `GameDataEditor` | Edits item and spell definitions, prices, and texture metadata in the game-data archive. Its legacy seeding path requires a separately supplied standalone item store. | [gameDataEditor/src](../../gameDataEditor/src/) |

Each executable starts its own application. The exchanges below occur through files, and the component
diagram shows direct linkage to shared libraries. Current item editing lives within the Game Data Editor.

```mermaid
flowchart LR
    Runtime["TheWarrior"]
    MapEditor["MapEditor"]
    MonsterEditor["MonsterEditor"]
    DataEditor["GameDataEditor"]
    Maps["Map files"]
    Items["Legacy itemstore.itm if supplied"]
    Monsters["Monster stores"]
    GameData["Game-data archive"]
    Saves["Save files and metadata database"]

    MapEditor -.->|reads and writes| Maps
    MapEditor -.->|reads| GameData
    MapEditor -.->|reads configured| Monsters
    MonsterEditor -.->|reads and writes| Monsters
    DataEditor -.->|reads when seeding| Items
    DataEditor -.->|reads and writes| GameData
    Runtime -.->|reads| Maps
    Runtime -.->|reads| GameData
    Runtime -.->|reads| Monsters
    Runtime -.->|reads and writes| Saves
```

The game and Map Editor load the global item store from `resources/gamedata/gameData.gdt`, which
the Game Data Editor writes. A load failure prevents game session initialization. The Map Editor
reports the failure and disables Merchant Inventory and tile trigger controls. Other map editing
and saving stay available.
[Item and save ownership](data-ownership.md#runtime-state-and-save-ownership)

[Runtime content loading](../../theWarrior.UI/src/gameMapMode.cpp) · [Game-data editor controller](../../gameDataEditor.Controllers/src/mainController.cpp) · [Map editor store loading](../../mapEditor.Controllers/src/mainController.cpp) · [Monster editor store loading](../../monsterEditor.Controllers/src/mainController.cpp)

## Component responsibilities

| CMake library | Primary responsibility | Responsibility boundary | Representative directory |
| --- | --- | --- | --- |
| `theWarrior.Models` | Content definitions and mutable domain state for players, maps, inventories, monsters, and conversations. | Shared by the game and editors. Defines domain behavior and participates in archive serialization. | [theWarrior.Models/src](../../theWarrior.Models/src/) |
| `theWarrior.Storage` | Binary content and save archives, SQLite save metadata, and configuration I/O. | Implements file and database access. Runtime and editor callers choose paths and orchestrate use. | [theWarrior.Storage/src](../../theWarrior.Storage/src/) |
| `theWarrior.UI` | SDL game shell, runtime modes, OpenGL components, input, and sound. | Owns presentation and coordinates game interactions. Some gameplay decisions execute in this library. | [theWarrior.UI/src](../../theWarrior.UI/src/) |
| `theWarrior.UI.Controllers` | Game setup, load menu queries, exploration support, conversation traversal, and save coordination. | Connects game UI to models and storage. The game modes and windows still execute some actions directly. | [theWarrior.UI.Controllers/src](../../theWarrior.UI.Controllers/src/) |
| `theWarrior.UI.Models` | Runtime messages, dialogue presentation state, and encounter cooldown tracking. | Contains state and helpers consumed by game UI and controllers. | [theWarrior.UI.Models/include](../../theWarrior.UI.Models/include/) |
| `theWarrior.Utils` | Shared helpers for platform folders, random generation, and numeric operations. | General-purpose routines used by higher-level components. | [theWarrior.Utils/src](../../theWarrior.Utils/src/) |
| `commonEditor.UI` | Shared Qt editor helpers, texture editing, pixmap loading, and texture conversions. | Operates on shared texture models and editor data. Individual editors own their content workflows. | [commonEditor.UI/src](../../commonEditor.UI/src/) |
| `MapEditor.Controllers` | Map editing state, selection, editing history, and content changes. | Connects Qt forms and the viewport to map models, configured stores, and editor settings. | [mapEditor.Controllers/src](../../mapEditor.Controllers/src/) |
| `MonsterEditor.Controllers` | Monster editing workflows, store access, and texture selection. | Connects monster forms to the shared monster store and storage types. | [monsterEditor.Controllers/src](../../monsterEditor.Controllers/src/) |
| `GameDataEditor.Controllers` | Item and spell editing, game-data archive lifecycle, and change tracking. | Connects editor forms to `GameData` and its definition stores. Uses Qt to commit archive changes. | [gameDataEditor.Controllers/src](../../gameDataEditor.Controllers/src/) |

## Architectural organization

- **Domain models and game state** — `GameMap`, item stores, and monster stores describe authored
  content. The session carries a player, world state, and completed story IDs. `GameState` groups those
  objects by reference for serialization. UI messages and encounter timing also have session state.
  [Map model](../../theWarrior.Models/include/gameMap.hpp) · [Save state model](../../theWarrior.Models/include/gameState.hpp) · [UI state](../../theWarrior.UI.Models/include/)
- **Game logic and orchestration** — `GameWindow` owns the game window and dispatches work to menu or
  game modes. `GameMapMode` coordinates exploration and runtime interactions. Domain models implement
  operations such as inventory and player changes. Controllers handle additional workflows, including
  conversation traversal. The map mode executes the actions produced by conversations.
  [Window](../../theWarrior.UI/src/gameWindow.cpp) · [Map mode](../../theWarrior.UI/src/gameMapMode.cpp) · [Conversation controller](../../theWarrior.UI.Controllers/src/conversationController.cpp)
- **Presentation and resources** — The game renders through OpenGL screen, popup, and tile components.
  Texture and text helpers handle image uploads and glyph rendering. The owning modes and widgets also
  load and release their resources. Runtime assets live under the resource tree, which CMake copies
  into the build output.
  [Texture service](../../theWarrior.UI/src/glTextureService.cpp) · [Text service](../../theWarrior.UI/src/glTextService.cpp) · [Game build](../../theWarrior/CMakeLists.txt) · [Resources](../../resources/)
- **Persistence** — Boost archives carry content and save payloads. SQLite indexes saves by metadata,
  including the payload filename. Several archive versions are defined on model types themselves.
  Investigate both the storage adapter and the serialized model when a format changes.
  [Binary stream](../../theWarrior.Storage/include/binaryFileStream.hpp) · [Save metadata repository](../../theWarrior.Storage/src/sqliteGameStateRepository.cpp) · [Map serialization](../../theWarrior.Models/include/gameMap.hpp)
- **Editor functionality** — Qt forms delegate editing operations to editor-specific controllers and
  reuse shared models and tooling. The Map Editor has its own OpenGL viewport and links selected game
  UI helpers. Follow the editor's actual read and write paths for format and validation questions.
  [Map form](../../mapEditor/src/mainForm.cpp) · [Map viewport](../../mapEditor/src/mapOpenGLWidget.cpp) · [Editor helpers](../../commonEditor.UI/src/)

## Major component relationships

Solid arrows show selected CMake link relationships, pointing from a consumer to its dependency.
The editor nodes aggregate corresponding components across the three tools. The Map Editor also
links `theWarrior.UI` for graphics helper reuse.

```mermaid
flowchart LR
    Game["TheWarrior"]
    GameUI["theWarrior.UI"]
    GameControllers["theWarrior.UI.Controllers"]
    UIModels["theWarrior.UI.Models"]
    Models["theWarrior.Models"]
    Storage["theWarrior.Storage"]
    Utils["theWarrior.Utils"]
    Editors["Qt editor executables"]
    EditorControllers["Editor controller libraries"]
    SharedEditor["commonEditor.UI"]

    Game --> GameUI
    GameUI --> GameControllers
    GameUI --> Models
    GameControllers --> UIModels
    GameControllers --> Storage
    GameControllers --> Models
    Storage --> Models
    Storage --> Utils
    Editors --> EditorControllers
    Editors --> SharedEditor
    Editors -->|MapEditor only| GameUI
    EditorControllers --> Models
    EditorControllers --> Storage
    EditorControllers --> SharedEditor
    SharedEditor --> Models
```

The shared model is the main boundary for data used by both runtime and editors. The game UI and
editor controllers are separate consumers of those models. File formats connect their processes,
so a change to a shared definition can affect existing files as well as both application families.

## Feature impact navigation

Start with the entry points below, then follow the relevant headers, callers, and tests. Component
test directories are useful for checking existing expectations before evaluating a change.

| Area | Where to start |
| --- | --- |
| Character management and progression | [Player model](../../theWarrior.Models/src/player.cpp) for character state and progression, [character window](../../theWarrior.UI/src/glCharacterWindow.cpp) for displayed statistics. |
| Combat | [Battle window](../../theWarrior.UI/src/glBattleWindow.cpp) for turns and combat interactions, [map mode](../../theWarrior.UI/src/gameMapMode.cpp) for encounters and returning to exploration. |
| Inventory and equipment | [Inventory](../../theWarrior.Models/src/inventory.cpp), [equipment](../../theWarrior.Models/src/playerEquipment.cpp), and [inventory UI](../../theWarrior.UI/src/glInventory.cpp). |
| Monsters and encounter zones | [Monster models](../../theWarrior.Models/src/), [monster store I/O](../../theWarrior.Storage/src/monsterStoreStorage.cpp), [map editor controllers](../../mapEditor.Controllers/src/), and [encounter orchestration](../../theWarrior.UI/src/gameMapMode.cpp). |
| NPCs, conversations, and story | [NPC model](../../theWarrior.Models/src/npc.cpp), [conversation controller](../../theWarrior.UI.Controllers/src/conversationController.cpp), [map mode](../../theWarrior.UI/src/gameMapMode.cpp), and [map editor controllers](../../mapEditor.Controllers/src/). |
| Merchants | [Merchant inventory](../../theWarrior.Models/src/merchantInventory.cpp), [buy UI](../../theWarrior.UI/src/glMerchantShop.cpp), [sell UI](../../theWarrior.UI/src/glSellItems.cpp), and [authoring controller](../../mapEditor.Controllers/src/editMerchantInventoryFormController.cpp). |
| Maps and transitions | [Map model](../../theWarrior.Models/src/gameMap.cpp), [map storage](../../theWarrior.Storage/src/gameMapStorage.cpp), [map mode](../../theWarrior.UI/src/gameMapMode.cpp), and [viewport controller](../../mapEditor.Controllers/src/glComponentController.cpp). |
| Save and load | [State archive](../../theWarrior.Storage/src/gameStateStorage.cpp), [metadata repository](../../theWarrior.Storage/src/sqliteGameStateRepository.cpp), [save orchestration](../../theWarrior.UI.Controllers/src/gameMapModeController.cpp), and [load entry point](../../theWarrior.UI/src/gameWindow.cpp). |
| UI, input, and rendering | [Game window](../../theWarrior.UI/src/gameWindow.cpp), [input state](../../theWarrior.UI/src/inputDevicesState.cpp), [screens](../../theWarrior.UI/src/screens/), and [UI components](../../theWarrior.UI/src/components/). |
| Audio | [Game window setup](../../theWarrior.UI/src/gameWindow.cpp), [menu audio](../../theWarrior.UI/src/mainMenuMode.cpp), [map audio](../../theWarrior.UI/src/gameMapMode.cpp), and [battle audio](../../theWarrior.UI/src/glBattleWindow.cpp). |
| Game data and settings | [Game data model](../../theWarrior.Models/include/gameData.hpp), [content storage](../../theWarrior.Storage/src/), [resource tree](../../resources/), and [encounter configuration](../../resources/gameplay.json). |
| Development tools | Start with the relevant form and controller pair in the tables above. Use [shared editor helpers](../../commonEditor.UI/src/) when changes involve textures or editor UI reused by multiple tools. |

## Architectural considerations

These observations identify boundaries to check during impact analysis.

- **Runtime logic crosses presentation boundaries.** `GLPlayer` and `GLNPC` extend shared domain
  types. The battle window combines combat workflow with presentation and sound. Plan investigation
  across the domain, controllers, and UI for changes to game rules.
  [Player UI type](../../theWarrior.UI/include/glPlayer.hpp) · [NPC UI type](../../theWarrior.UI/include/glNPC.hpp) · [Battle window](../../theWarrior.UI/src/glBattleWindow.cpp)
- **Save metadata and payload have separate failure paths.** Save creation and cleanup coordinate file
  I/O with SQLite operations. Assess both when changing save creation, discovery, or retention.
  [Save orchestration](../../theWarrior.UI.Controllers/src/gameMapModeController.cpp) · [Metadata repository](../../theWarrior.Storage/src/sqliteGameStateRepository.cpp)
- **Authoring and runtime reference checks span files.** Maps refer to records from the item and
  monster stores, and the Map Editor can select monsters from configured stores. Check which
  identifiers and stores the released game resolves before evaluating a content rename, deletion,
  or format change.
  [Map editor store loading](../../mapEditor.Controllers/src/mainController.cpp) · [Runtime store loading](../../theWarrior.UI/src/gameMapMode.cpp) · [Merchant lookup](../../theWarrior.UI/src/glMerchantShop.cpp)
- **Platform support needs source-level checks.** User data folders have platform branches. The
  game and all three editors use Linux-specific `/proc/self/exe` lookup to locate their default
  resource directories. The checked-in CI runs on Ubuntu. Treat Windows as a target and verify
  platform-sensitive changes explicitly.
  [Special folders](../../theWarrior.Utils/src/specialFolders.cpp) · [Game resource path](../../theWarrior.UI.Controllers/src/gameWindowController.cpp) · [Map Editor resource path](../../mapEditor.Controllers/src/mainController.cpp) · [Monster Editor resource path](../../monsterEditor/src/mainForm.cpp) · [Game Data Editor resource path](../../gameDataEditor/src/mainForm.cpp) · [CI](../../.github/workflows/ci.yml)
