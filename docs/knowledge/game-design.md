# The Warrior game design knowledge

## Game identity

**Documented identity** — The Warrior is a retro-inspired, single-player RPG built from scratch.
The README describes classic RPG mechanics, turn-based combat, persistent progress, and a growing
world. The constitution anchors design in meaningful choices, understandable feedback, and consistent
rules. [README](../../README.md) · [Project guidance](../../AGENTS.md) · [Constitution](../../.specify/memory/constitution.md)

**Observed play** — A single character explores tile maps, interacts with NPCs and objects, and
fights one monster at a time in a separate battle view. Equipment, consumables, experience, and gold
affect the options available during later exploration. This guide describes the checked-in gameplay.
Use [Architecture](architecture.md) for technical entry points.

## Core gameplay loop

Exploration is the hub. Moving can start a random encounter, while NPCs and map triggers open authored
interactions. Rewards feed character progression and inventory. Trade and rest let players spend gold
between encounters, and conversation actions can record story progress.

```mermaid
flowchart LR
    Explore["Explore tile maps"]
    Interact["Interact with NPCs or objects"]
    Fight["Fight a monster"]
    Rewards["Gain gold, items, or experience"]
    Prepare["Use items, equip gear, or recover"]
    Story["Record story progress"]

    Explore --> Interact
    Explore -->|random encounter| Fight
    Interact -->|scripted encounter| Fight
    Interact -->|chest| Rewards
    Interact -->|shop or inn| Prepare
    Interact -->|story action| Story
    Fight -->|victory| Rewards
    Fight -->|escape from random battle| Explore
    Rewards --> Prepare
    Prepare --> Explore
```

## Character management and progression

| Mechanic | Current behavior |
| --- | --- |
| Attributes | The player has a level, experience, gold, current and maximum health, strength, and agility. Strength contributes to attack and agility contributes to defense. |
| Progression | Experience from victories can raise the level up to a cap. A level increase updates strength, agility, and maximum health, and restores health to full. |
| Equipment effects | Equipped weapons add attack. Armor and a secondary-hand armor piece add defense. The Character window shows the resulting statistics and equipped gear. |
| Recovery | Vitality items restore health up to the maximum. A paid rest can restore full health when authored to do so. |
| Defeat | Reaching zero health in combat ends the session. The player confirms after the defeat sequence and returns to the main menu, where they can load a save or start again. |

[Player model](../../theWarrior.Models/src/player.cpp) · [Player tests](../../theWarrior.Models/test/player_unittest.cpp) · [Character window](../../theWarrior.UI/src/glCharacterWindow.cpp) · [Defeat tests](../../theWarrior.UI/test/glBattleWindow_unittest.cpp)

## Exploration and world navigation

| Mechanic | Current behavior |
| --- | --- |
| Movement and collision | Movement completes one tile at a time in four directions. Map bounds, non-walkable tiles, and visible NPCs restrict movement. Facing determines the target of an action. |
| Map transitions and objects | Authored triggers can react to stepping on a tile, directional input, or interacting with a facing tile. Triggers can move the player to another map or another location, open a chest, or start a conversation. |
| Treasure chests | Interacting with a chest directly in front of the player updates its appearance and can award an item or gold. The game saves its record of processed chest rewards. |
| Encounter zones | A tile's encounter zone, or a single zone configured for the entire map, supplies the pool for random encounters. Stepping onto a tile with a step trigger runs that trigger instead of the encounter check. |
| Encounter cooldown | The configured minimum counts completed moves, including moves outside encounter zones and onto trigger tiles. Blocked movement and menu or dialogue actions add no steps. Battles and map loads restart the count, including a same-map teleport or loading a save. The movement count is session-only. |

Current limitations from source review.

- The runtime selects the first trigger matching the event and ignores authored conditions.
- Chests triggered by stepping or directional input can share a reward record and skip the opened
  appearance update. See [processed tile actions](data-ownership.md#reference-integrity) for the saved key.
- If the inventory is full or the item ID fails to resolve, the item chest remains unclaimed.
  Both failures take the inventory-full message path.

[Map gameplay](../../theWarrior.UI/src/gameMapMode.cpp) · [Trigger lookup](../../theWarrior.Models/src/mapTile.cpp) · [World state tests](../../theWarrior.Models/test/worldState_unittest.cpp) · [Encounter configuration](../../resources/gameplay.json) · [Cooldown tests](../../theWarrior.UI.Models/test/encounterCooldown_unittest.cpp)

## Combat

| Mechanic | Current behavior |
| --- | --- |
| Encounter start | A random encounter or a conversation fight starts a battle between the player and one regular monster or boss. The player acts first. |
| Player and enemy turns | The working player actions are Attack, Item, and Run. A surviving monster answers with an attack after a player attack, a completed item use, or a failed escape. The Spell entry displays a placeholder. |
| Hits and damage | Attack and defense influence whether an attack connects and how much health it removes. Attacks can miss or land critical hits. Weaker attackers still have a chance to deal limited damage. |
| Item use | Only Vitality items can be used during combat. A valid use consumes one item and uses the turn. Canceling selection, or selecting an item that cannot be used, leaves the turn available. |
| Victory | Defeating the monster grants gold and experience. The player acknowledges the result and any level-up notice. Random battles return to exploration. Conversation battles advance the active conversation. |
| Escape | The chance to escape a regular monster depends on the player's attack and the monster's defense. A boss always prevents escape, and a failed attempt gives the monster a turn. Escaping a random battle returns to exploration without victory rewards. |
| Defeat | A fresh keyboard or controller input after the defeat sequence returns the player to the main menu. |

A successful escape from a **scripted regular-monster fight** also resumes the conversation through the
same continuation used on victory. Its next node can therefore run even though the monster survived.

[Battle rules](../../theWarrior.UI/src/glBattleWindow.cpp) · [Battle tests](../../theWarrior.UI/test/glBattleWindow_unittest.cpp) · [Battle completion and conversation](../../theWarrior.UI/src/gameMapMode.cpp)

## Inventory and equipment

The inventory holds one item per slot and has a fixed capacity. Players can move items between slots,
swap occupied slots, or confirm dropping an item. Equipping an item uses its assigned slot. The
secondary hand accepts a designated off-hand weapon or armor such as a shield. Equipment changes
are made through inventory. The Character window displays equipment.

Carried items remain usable according to their type after their definition is removed. The
inventory, Character window, and merchant sell screen show a question mark when the item's
texture name has no matching entry in the current item textures. A removed item can still show
its original icon if it shares an available texture sheet.

Replacing equipped gear returns the old piece, with its equipped values, to the inventory slot
that held the new piece. This works even when the inventory is full or the old piece's definition
has been removed from Game Data. Equipping into an empty equipment slot frees the inventory slot.
If the inventory update fails, the previous equipment stays in place.

| Category | Player-facing actions outside battle |
| --- | --- |
| Ordinary item | Move or drop from the inventory. |
| Weapon or armor | Equip in its designated hand or body slot, move, or drop. |
| Stats item | Use, move, or drop. Vitality is the implemented effect. The exploration Use action removes the selected stats item even when it has an unsupported effect. |

[Inventory UI](../../theWarrior.UI/src/glInventory.cpp) · [Slot behavior tests](../../theWarrior.Models/test/inventory_unittest.cpp) · [Equipment tests](../../theWarrior.Models/test/playerEquipment_unittest.cpp) · [Item categories](../../theWarrior.Models/include/itemType.hpp)

## Merchants and economy

- **Currency** — Gold comes from battle rewards, treasure chests, and sales. Purchases and paid rests spend it.
- **Buying** — Merchant inventories are authored on the map as weapons and armor or stats items.
  The shop lists items that resolve in the runtime item store. The player confirms a purchase and
  needs sufficient gold and a free inventory slot. Buying leaves the item available in the shop.
  The weapons and armor shop previews attack and defense with the selected gear equipped. The stats
  item shop shows how many copies of the selected item the player carries.
- **Selling** — When a conversation offers selling, the player selects an occupied inventory slot and
  confirms. The sale path accepts carried items even if their ID is absent from the merchant's
  purchase list or the runtime item store. Equipped items sit outside that selection.
- **Pricing** — The current definition supplies the default buy price. The carried item supplies
  the default sell price. A merchant inventory can override either price by item ID.

[Purchase behavior](../../theWarrior.UI/src/glMerchantShop.cpp) · [Sale behavior](../../theWarrior.UI/src/glSellItems.cpp) · [Merchant inventory tests](../../theWarrior.Models/test/merchantInventory_unittest.cpp) · [Example authored inn](../../resources/maps/krikruVillage-Inn.map)

## NPCs and conversations

- **Interaction and movement** — Visible NPCs may be stationary or wander in an authored zone.
  Interact while facing the NPC, including across a tile that explicitly allows interaction through it.
  The NPC pauses wandering, faces the player, and resumes its default behavior after dialogue.
- **Scenarios** — NPCs and tile triggers can start authored sequences of dialogue, choices, and actions.
  Dialogue reveals text in pages. Confirm reveals the rest of the current page or advances it.
  Movement is blocked during dialogue. A choice can designate which option Cancel selects.
- **Actions** — A scenario can open purchase or sale windows, request a paid rest with a branch for
  insufficient gold, start a monster fight, or record a story event. Shops, rests, and battles pause the
  conversation until the interaction concludes. The general conversation reward action is declared
  in the model, and the runtime currently rejects it.

[NPC behavior](../../theWarrior.UI/src/glNPC.cpp) · [Conversation actions](../../theWarrior.UI/src/gameMapMode.cpp) · [Conversation traversal tests](../../theWarrior.UI.Controllers/test/conversationController_unittest.cpp) · [Dialogue paging tests](../../theWarrior.UI.Models/test/npcDialogueMessage_unittest.cpp)

## Storyline and world progression

A **Story ID** names a completed event. Completed IDs persist in a save. NPC visibility rules can show
an NPC when any of their configured IDs are complete or while none are complete. In-play completion
reevaluates story-based visibility. Processed chest rewards are tracked separately from story events.

Two release-note claims have narrower support in the checked-in runtime. NPC interaction starts the
first configured scenario without evaluating its story condition. The story action records the ID,
but the conversation does not advance past that action and is terminated by its safety limit.
Visibility effects can therefore occur even when the rest of that conversation is interrupted.

[Release notes](../../CHANGELOG.md) · [Runtime interaction](../../theWarrior.UI/src/gameMapMode.cpp) · [Scenario model](../../theWarrior.Models/include/conversationScenario.hpp) · [Visibility tests](../../theWarrior.UI/test/glNPC_unittest.cpp) · [Story completion test](../../theWarrior.UI.Controllers/test/gameMapModeController_unittest.cpp)

## Save and load behavior

| Player action | Current behavior |
| --- | --- |
| New Game | Enter a name to start a fresh character at the game's starting location. An existing saved name prompts for confirmation and warns that newer saves will gradually replace older ones. |
| Save | Choose Save in the exploration menu. The game reports success or failure and keeps a limited number of recent saves per character name. Returning to the main menu and battle defeat do not save progress. |
| Load Game | Select an existing entry identified by character name, level, and date. Loading restores the character's health, progression, gold, inventory, equipment, map position, processed chest rewards, and completed story IDs. |
| Session reset | Loading starts in exploration. Map loading reconstructs NPC positions and facings from map defaults and restarts the encounter cooldown. A fight or conversation in progress cannot be resumed from a save. |

[New Game screen](../../theWarrior.UI/src/screens/newGamePlayerNameScreen.cpp) · [Load screen](../../theWarrior.UI/src/screens/loadGameScreen.cpp) · [Game start and load](../../theWarrior.UI/src/gameWindow.cpp) · [Saved state](../../theWarrior.Models/include/gameState.hpp) · [Save lookup and retention](../../theWarrior.Storage/src/sqliteGameStateRepository.cpp)

## Gameplay relationships

| Relationship | Effect relevant to feature analysis |
| --- | --- |
| Equipment and character statistics | Swapping gear updates the combat values shown in the Character window. |
| Combat and inventory | Healing can trade an item and a turn for immediate recovery. |
| Combat and progression | Victory experience can raise the level and fully restore health before exploration resumes. |
| Conversations and storyline | Completing a Story ID can change the visibility of NPCs on the active map. |
| Exploration and encounters | Trigger tiles add to the cooldown count while their step triggers take precedence over random battle checks. |
| Merchants and inventory | Buying depends on a free slot and sufficient gold. Selling frees the selected slot and increases gold. |
| World state and saves | Position and collected chest rewards persist. Wanderer positions and encounter timing reset on map load. |

## Domain glossary

| Term | Meaning in The Warrior |
| --- | --- |
| Stats item / Vitality | A consumable category and its currently implemented healing effect. |
| Encounter zone | An authored area or map-wide setting that defines eligible random monsters and encounter behavior. |
| Tile trigger | An authored response to stepping on, facing and interacting with, or pressing a direction on a tile. |
| Merchant inventory | A named, map-local shop list with item references and optional price overrides. |
| Conversation scenario | An authored sequence of dialogue, choice, and action nodes, started by NPC interaction or a tile trigger. |
| Story ID | An identifier recorded as complete and available to story-based NPC visibility rules. |
| Processed tile action | A record tied to a map and tile that prevents a chest reward from being collected again. |
