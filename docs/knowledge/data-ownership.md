# The Warrior data ownership and persistence

Use this guide to trace a definition from authoring to consumption and to identify what survives a
save. The checked-in readers and writers are authoritative for each application. See
[Architecture](architecture.md) for component boundaries and [Game design](game-design.md) for
player-facing behavior. [Project guidance](../../AGENTS.md) · [Constitution](../../.specify/memory/constitution.md)

## Data classification

| Category | Existing examples |
| --- | --- |
| Global game definitions | The item store in Game Data and the separate monster store supply definitions shared across maps. |
| Map-specific content | Tiles, triggers, NPCs, conversation scenarios, merchant inventories, encounter zones, and map resource settings. |
| Externally referenced content | A transition names another map file. Chests and merchant lists refer to item IDs. Encounter zones and scripted fights refer to monster IDs. |
| Mutable runtime state | The active player, current map state, live NPC movement, and the monster instance in a battle. |
| Persisted player state | The saved player, world state, and completed Story IDs. |
| Presentation state | Open screens, messages and dialogue reveal, animation, and rendering handles. |
| Application configuration | Game encounter settings and per-user editor preferences and store lists. |
| External resources | Texture images, audio, fonts, and shaders loaded from the resource tree. Archives hold metadata or references for authored assets. |

## Data ownership matrix

The authoritative source below is scoped to the consumer. A runtime instance can have different
ownership and lifetime from the definition it came from.

| Entity | Scope | Authoritative definition or state | Authoring application | Runtime consumer | Persistence |
| --- | --- | --- | --- | --- | --- |
| Game data, item and spell definitions | Global game content | `GameData` archive embeds the global item and spell stores | Game Data Editor | Game Data Editor and game. Map Editor uses item definitions | `.gdt` |
| Equipment | Global definitions and per-character slots | Weapon and armor definitions in item stores. Equipped values belong to the player | Game Data Editor for definitions in `.gdt`. Player equips in the game | Character UI and combat | Definition archive and embedded values in `.bak` |
| Monsters | Global definitions and per-battle instances | Monster store. Battle makes a mutable copy per encounter | Monster Editor | Encounters and battles | `.mon` definitions. Battle copies are transient |
| Maps | Per map | `GameMap` tile and content definitions | Map Editor | Exploration and transitions | `.map` |
| NPCs and conversations | Per map | NPC definitions and scenarios embedded in NPCs or tile triggers | Map Editor | NPC interaction and conversation actions | `.map` definitions. Active conversations are transient |
| Merchant inventories and encounter zones | Per map | Map-local lists and rules with external item and monster IDs | Map Editor | Shops and encounter selection | `.map` |
| Story progression | Per save, used across maps | Map content supplies Story IDs. The session tracks completed IDs | Map Editor for conditions and actions. Gameplay records completion | Story-based visibility and actions | Authored IDs in `.map`, completed IDs in `.bak` |
| Character statistics and inventory | Per character | `Player` owns mutable values and inventory slots. Displayed combat stats derive from base values and equipment | Gameplay | Exploration, character UI, combat, and trading | `.bak` |
| World state | Per session and save | `WorldState` holds map identity, position, and processed tile actions. NPC positions and facings are rebuilt on map load | Gameplay | Exploration and load | `.bak` snapshot, with map definitions reloaded from `.map` |
| Save game metadata | Per local save catalog | Filename and listing data recorded by the game | Game | Load list, name checks, and retention | `savegames.sqlite` |
| Game and editor configuration | Resource tree or per-user application | `gameplay.json` and each editor's `config.json` | Repository configuration for the game. Editors save user settings | Game session setup and editor startup or preferences | JSON |
| Texture and audio references | Per map, definition store, or fixed game UI | Maps and stores supply authored names and texture metadata. The resource tree supplies the files | Relevant content editor for authored references. Resource files are maintained separately | Game rendering and audio, and editor previews where applicable | References in archives and separate resource files |

[Shared models](../../theWarrior.Models/include/) · [Game content loading](../../theWarrior.UI/src/gameMapMode.cpp) · [Game Data Editor](../../gameDataEditor.Controllers/src/mainController.cpp) · [Map Editor](../../mapEditor.Controllers/src/mainController.cpp) · [Monster Editor](../../monsterEditor.Controllers/src/mainController.cpp)

## Content authoring and consumption

The Game Data Editor loads and saves [gameData.gdt](../../resources/gamedata/gameData.gdt), which contains global item and spell definitions. The spell catalogue is shared across maps and is authored in the Game Data Editor. Spell records include their effect, level, MP cost, and allowed usage context.
If the archive is missing, the editor attempts to seed it from `items/itemstore.itm` in the
resource tree. Seeding requires a separately supplied file and reports an error when it is unavailable.

The game and Map Editor load `.gdt` from the resource tree. The game consumes spell definitions from the global spell store. The Map Editor uses item definitions for merchant
item choices and chest reward browsing. Picker previews use the archive's texture metadata and
images from the resource tree. Maps continue to store item IDs and merchant price overrides.

The Map Editor writes whole map archives, including embedded NPCs, scenarios, and merchant lists.
The Monster Editor writes monster store archives. The game reads map files and the fixed
`monsters/monsterstore.mon` path directly from the runtime resource tree. CMake copies the resource tree into
the build output. Resource copying and archive import are separate operations.

```mermaid
flowchart LR
    Items["Legacy itemstore.itm if supplied"]
    Editor["Game Data Editor"]
    Archive["Game-data archive gameData.gdt"]
    MapEditor["Map Editor"]
    Maps["Map archives"]
    MonsterEditor["Monster Editor"]
    Monsters["Monster stores"]
    Game["The Warrior"]

    Items -->|seed when archive is absent| Editor
    Editor -->|reads and writes| Archive
    Archive -->|runtime item definitions| Game
    Archive -->|authoring item definitions| MapEditor
    MapEditor -->|reads and writes| Maps
    Maps -->|loaded directly| Game
    MonsterEditor -->|reads and writes| Monsters
    Monsters -->|when configured| MapEditor
    Monsters -->|runtime monster store| Game
```

[Editor archive import and save](../../gameDataEditor.Controllers/src/mainController.cpp) · [Import tests](../../gameDataEditor.Controllers/test/mainController_unittest.cpp) · [Map Editor archive loader](../../mapEditor.Controllers/src/mainController.cpp) · [Map Editor startup](../../mapEditor/src/mainForm.cpp) · [Resource staging](../../theWarrior/CMakeLists.txt)

## File formats and persistence

| File | Purpose | Producer → consumer | Mechanism and versioning |
| --- | --- | --- | --- |
| `.gdt` | Global Game Data item and spell definitions | Game Data Editor → game, Map Editor, and Game Data Editor | Boost binary archive of versioned `GameData`, item, and spell types |
| `.itm` | Legacy standalone item definitions | Separately supplied seed → Game Data Editor archive seeding | Boost binary archive of `ItemStore` with polymorphic item types |
| `.mon` | Standalone monster definitions | Monster Editor → game and configured Map Editor | Boost binary archive of `MonsterStore` with versioned monster records |
| `.map` | Authored map and embedded content | Map Editor → Map Editor and game | Boost binary archive with map and nested model versions |
| `.bak` | Player save payload | Game → game | Boost binary archive of versioned `GameState` and nested models |
| `savegames.sqlite` | Save catalog | Game → game | SQLite table and transactional metadata changes. The repository initializes the schema if absent |
| `gameplay.json`, editor `config.json` | Game settings, editor preferences, and configured store lists | Repository or corresponding editor → game or editor | Boost Property Tree JSON, with defaults at read sites where provided |
| Images, audio, fonts, shaders | Standalone assets | Resource tree → game and applicable previews | Asset-specific loaders. Content archives version the stored metadata and references |

[Binary archive mechanism](../../theWarrior.Storage/include/binaryFileStream.hpp) · [JSON I/O](../../theWarrior.Storage/src/jsonFileStream.cpp) · [SQLite catalog](../../theWarrior.Storage/src/sqliteGameStateRepository.cpp)

## Runtime state and save ownership

A session holds the player, world state, and completed Story IDs. `GameState` groups these for
serialization. Inventory slots archive complete item objects, including weapons, armor, and stats
items. Equipment archives weapon and armor values. Loading preserves carried item properties.
It refreshes equipped attack and defense bonuses when the ID and type match a current definition
and keeps the saved bonuses when a matching definition is unavailable. Item textures are resolved
separately from the current item store.

On load, the game reads current map and store files and rebuilds NPC positions and facing from the
map defaults, even though `WorldState` archives those NPC fields. The encounter cooldown, active
battle and conversation, and presentation state reset.

The map mode controller coordinates saving a payload and updating the catalog, then removes obsolete
payload files. The load menu uses metadata to find a payload by filename. The game window reads the
payload and starts a game session from it. SQLite transactions cover catalog changes. Payload writes
and deletion use separate file operations, so failures can leave catalog and files out of step.
Payload filenames use the character name and a timestamp with one-second precision. The catalog
allows repeated filenames, so separate entries for the same name and second can point to the same payload.

[Save aggregate](../../theWarrior.Models/include/gameState.hpp) · [Inventory](../../theWarrior.Models/include/inventory.hpp) · [Equipment](../../theWarrior.Models/include/playerEquipment.hpp) · [World state](../../theWarrior.Models/include/worldState.hpp) · [Save coordination](../../theWarrior.UI.Controllers/src/gameMapModeController.cpp) · [Load coordination](../../theWarrior.UI/src/gameWindow.cpp)

## Reference integrity

| Reference | Establishment and current limits |
| --- | --- |
| Items | The game resolves authored item IDs against Game Data. Buy lists skip unresolved IDs, and item chests remain unclaimed if delivery fails. Before deleting an item, the Game Data Editor checks map files directly under `resources/maps/` for merchant entries and overrides, item chests, and conversation rewards. Saved items are outside that scan. |
| Map Editor item references | Merchant authoring displays an unresolved item ID even when its preview is unavailable. The chest reward form also accepts an item ID entered as text and saves it without a Game Data lookup. |
| Monsters | The Monster Editor removes definitions without scanning maps. Scripted fights reject missing monster IDs. Random battle setup throws on a missing monster. |
| Merchant inventories and scenario nodes | The Map Editor blocks rename or deletion of inventories it finds referenced by conversations. The runtime resolves shop actions by name on the current map. A missing inventory or buy list with no resolvable items ends the conversation. Scenario traversal checks node IDs and rejects missing targets. |
| Maps and processed tile actions | Transitions carry a filename and destination coordinates. Processed rewards are indexed by map name and tile index. Facing-tile interactions supply the target tile. Stepping and directional input use index 0 for chest rewards because those paths omit the tile position. A rename or change to tile layout can change which saved keys resolve. |
| Story IDs | Authored conditions and actions share string IDs. The saved completion set supplies visibility checks. Scenario selection has the runtime limitation described in [Game design](game-design.md#storyline-and-world-progression). |
| Texture and audio references | Authored texture names resolve to archive-local metadata and image filenames. Map and monster music resolve by filename under resources. Missing NPC textures generate a load error, while missing battle-specific music falls back to regular battle music. |

[Item deletion](../../gameDataEditor.Controllers/src/mainController.cpp) · [Merchant authoring](../../mapEditor/src/editMerchantInventoryForm.cpp) · [Chest authoring](../../mapEditor/src/editTileActionOpenChestPropertiesForm.cpp) · [Merchant editor guard](../../mapEditor/src/components/merchantInventoryListComponent.cpp) · [Conversation validation](../../theWarrior.UI.Controllers/src/conversationController.cpp) · [Map and resource resolution](../../theWarrior.UI/src/gameMapMode.cpp) · [Trigger dispatch defaults](../../theWarrior.UI/include/gameMapMode.hpp) · [Monster deletion](../../monsterEditor.Controllers/src/manageMonsterController.cpp) · [Shop lookup](../../theWarrior.UI/src/glMerchantShop.cpp)

## Backward compatibility

- **Versioned reads** — Model-level archive versions gate fields introduced later. Examples include
  default item prices for older definitions, absent story IDs in older saves, and conversion of legacy
  NPC dialogue lines into a scenario. Older trigger actions are kept in a compatible representation.
- **Defaults depend on the load path** — The runtime and Map Editor can load into an existing map
  object. The older-map branch omits merchant inventories without clearing that collection, so a
  reused object can retain inventories from the preceding map. Archive reads report failures for
  unreadable data. The Game Data Editor reports a corrupt existing archive without reimporting.
- **Write protection differs by producer** — Normal Game Data Editor saves commit through `QSaveFile`.
  Initial archive creation, Map Editor saves, and the common binary stream write directly to their
  targets. These paths have different behavior if a write fails.

[Item versions](../../theWarrior.Models/include/item.hpp) · [NPC migration](../../theWarrior.Models/include/npc.hpp) · [Trigger versions](../../theWarrior.Models/include/mapTileTrigger.hpp) · [Map versions](../../theWarrior.Models/include/gameMap.hpp) · [Game-data writes](../../gameDataEditor.Controllers/src/mainController.cpp) · [Map writes](../../mapEditor.Controllers/src/mainController.cpp)

## Feature analysis checklist

- Is the data a definition, a mutable instance, or presentation state? Is its scope global, map-local, or per save?
- Which file is authoritative for each consumer? Which application authors it, and how does it reach the runtime?
- Which values persist, which are rebuilt, and what happens to saved copies when a definition changes?
- What references are introduced, who validates them, and what happens after rename, deletion, or a missing file?
- What will an older save or content file load? Are defaults, migration, or approval for a compatibility break needed?
- Can failure during a write or cleanup leave partial data, stale references, or catalog entries without payloads?
