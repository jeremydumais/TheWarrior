# Feature Specification: Magic System and Spell Management

**Feature ID** — 002-magic-system  
**Feature Branch** — `version0.7.0`  
**Target Game Version** — 0.7.0  
**Created** — 2026-12-28  
**Last Updated** — 2026-12-28  
**Status** — Clarification complete. Release tuning pending.  
**Input** — Developer brief “Magic System and Spell Management”, including the subsequent confirmed catalogue, future level support, elemental considerations and Protection decisions.

## Feature Overview

**Summary** — Players gain spells automatically as they level up and spend Magic Points (MP) to cast them. The game creator manages spell definitions in the Game Data Editor alongside existing global content.

**Problem** — The battle menu advertises a Spell action that currently displays a placeholder. Character progression offers stronger statistics and equipment but grants no magic abilities.

**Expected Value** — The player can trade a finite resource for damage, healing or temporary defense. The creator can tune existing effects and author more spells without source changes.

**Intended Outcome** — Four authored spells become available at their specified levels and are usable in battle. A player can understand a spell's cost and effect before choosing it. Existing content and progress carry forward.

**Actors** — Player, game creator and developer responsible for approving gameplay and technical decisions.

## Clarifications

### Session 2026-12-28

- Q: How should the four starting spells resolve in battle? → A: Use fixed authored effects. Damage spells automatically target the current enemy. Heal and Protection target the player. Offensive spells always hit a valid target, cannot critically hit, and ignore physical defense. A valid cast spends MP once and uses the player turn. Cancelling, an invalid cast, or Heal at full HP spends neither MP nor a turn.

- Q: How should the player gain maximum MP and recover spent MP? → A: Maximum MP grows by a fixed amount per level. New characters and legacy characters without MP start full at their current level. Level-up preserves current MP up to the new maximum. A successfully completed HP-restoring rest refills MP once, whether paid or free. Starting MP and growth values remain open for tuning.

- Q: What should players be able to do with spells outside battle in version 0.7.0? → A: Show current and maximum MP on the Character screen. Let players browse unlocked spells with descriptions and costs and cast Heal during exploration. Damage spells and Protection remain battle-only.

- Q: How should Protection expire, and what should happen if the player casts it again while it is active? → A: Add the configured defense bonus before the next enemy response. Protection fades after its configured number of completed enemy turns, including misses. Recasting restarts that finite duration without stacking, and ending battle clears the effect.

- Q: When a spell’s required level changes, should a character keep access if they qualified under the old requirement? → A: Derive availability from the character’s current level and the current valid global catalogue. Raised requirements can remove access. Added and restored spells are available to eligible characters. Group newly unlocked spells in one notice during an actual level-up. Loading a save never replays that notice.
- Q: What should the Game Data Editor require when a creator adds or edits a spell? → A: Require a unique ID fixed after creation, a nonblank name unique ignoring case and surrounding spaces, a nonblank description, a positive whole-number required level and MP cost, and one supported effect with positive values. Confirm deletion and allow reuse of an available deleted ID. Offensive and defensive spells are battle-only. Restorative spells default to battle-only and may be authored for both contexts. Heal is usable in both.
- Q: How should the game and editors respond when a global archive contains an invalid spell definition? → A: Report invalid spell definitions and disable the game catalogue until it is corrected. Preserve valid item workflows. The Game Data Editor opens readable records for correction but cannot save while errors remain. Keep support for archives and saves already readable by 0.7.0, reject unreadable or unsupported formats without changing the source, and clamp out-of-range MP in otherwise readable saves. Older binaries do not need to read the new format.
- Q: How should Fireball and Ice Shard communicate their elements in version 0.7.0? → A: Use spell names and descriptions for elemental identity. Reuse existing damage and healing feedback and indicate when Protection starts and fades. Dedicated affinity fields, elemental modifiers or resistance, and new per-spell presentation assets are outside 0.7.0.
- Q: When should the starting MP, per-level MP increase, and the four spells’ costs and effects become release values? → A: Use explicit temporary values to verify mechanics. Before release, playtest all four spells and obtain developer approval of the starting MP, per-level MP increment, spell costs, damage, healing, and Protection bonus and duration.

### Decision Log

- **Global authoring** — Spell definitions are shared across maps and authored in the existing Game Data Editor. `gameData.gdt` remains authoritative. Existing item definitions and workflows are protected. **Affected** — RULE-001, FR-001–FR-006, NFR-001–NFR-003.
- **Progression** — Each spell has a configurable required level and unlocks automatically when the character qualifies. Spell authoring supports future levels above 10. Expanding current playable level progression requires separate approval. **Affected** — RULE-002, RULE-003, FR-003, FR-009.
- **Resource and combat** — Spells use configurable MP costs and integrate with character progression and battle. **Affected** — RULE-004, FR-007–FR-008, FR-010–FR-015.
- **Initial catalogue** — All four spells below are required. Spell names and descriptions communicate elemental identity. **Affected** — RULE-005, FR-005, FR-012–FR-014.

| Spell | Required level | Category | Intended effect |
| --- | ---: | --- | --- |
| Fireball | 3 | Offensive | Direct fire damage |
| Heal | 4 | Restorative | Restore player HP |
| Ice Shard | 7 | Offensive | Direct ice damage |
| Protection | 9 | Defensive | Temporarily increase player defense |

- **Development philosophy** — Reuse applicable Game Data Editor conventions, preserve existing gameplay except where an approved rule changes it, and allow creators to add spells using supported effects without editing source. **Affected** — FR-005, NFR-001, NFR-004.

## Business Objectives

- **BO-001** — Make battle decisions more varied by offering a choice among weapon attacks, finite magic, healing, and defense.
- **BO-002** — Make level milestones grant new abilities and give players a resource to manage across encounters.
- **BO-003** — Let the creator tune and extend the spell catalogue through the existing global authoring workflow.
- **BO-004** — Preserve saved progress, authored content, and the retro battle and menu conventions, with a scope one developer can sustain.

## Existing Behavior

Verified on `version0.7.0` at `65f8404`. This feature builds on 001-item-editor-integration/US-001, 001-item-editor-integration/US-002 and 001-item-editor-integration/US-003. [Previous feature specification](../001-item-editor-integration/spec.md) All three are reported complete by the developer. The earlier spec's baseline and transitional flows are historical. Current source shows both consumers loading global Game Data.

| Area | Verified current behavior and source |
| --- | --- |
| Global data and validation | GameData version 1 serializes the item store. Runtime loads it during session setup and handles a read failure as a failed initialization. The Map Editor publishes its loaded Game Data after a successful read. These paths establish archive readability. The current format has no spell records or spell semantic validation. [GameData](../../theWarrior.Models/include/gameData.hpp) · [Storage](../../theWarrior.Storage/src/gameDataStorage.cpp) · [Runtime initialization](../../theWarrior.UI/src/gameMapMode.cpp) · [Map Editor controller](../../mapEditor.Controllers/src/mainController.cpp) |
| Authoring | The Game Data Editor lists and edits items, previews tiles from external texture sheets and tracks unsaved state against the last serialized snapshot. Normal save commits a replacement only on success. Item deletion scans project maps for references and protects retired IDs. Startup retains a legacy seed path when the archive is absent and legacy input is supplied. [Controller](../../gameDataEditor.Controllers/src/mainController.cpp) · [Editor form](../../gameDataEditor/src/mainForm.cpp) · [Item store](../../theWarrior.Models/src/itemStore.cpp) |
| Player progression | New characters start at level 1 with 15 HP. The player level, max level, strength, agility and HP are stored. A level increase updates base attributes and fully restores HP. An experience award attempts at most one level increment and the current cap is 10. PlayerStats exposes health, maximum health, attack, defense and experience. Attack and defense are derived from base attributes and equipped bonuses. [Player model](../../theWarrior.Models/include/player.hpp) · [Player progression and stats](../../theWarrior.Models/src/player.cpp) · [Stats view](../../theWarrior.Models/include/playerStats.hpp) |
| Combat | Attack, Item and Run have working paths. Spell only logs a placeholder. Spell action names in the battle state and the monster-turn comment are placeholders. The fight has one enemy. Physical attacks roll hit and critical chances and apply defense to damage. A surviving monster attacks after a committed action. Physical lethal hits currently award gold and XP inside the attack workflow and route normal or boss victory. [Battle window](../../theWarrior.UI/src/glBattleWindow.cpp) · [Attack rules](../../theWarrior.UI/include/battleAttackCalculation.hpp) |
| Exploration and recovery | The exploration menu offers Inventory, Character, Back, Save and Exit Game. Character displays level and current combat/progression statistics. Vitality consumables restore HP in exploration and battle. Battle consumption requires an eligible item and uses a turn, including at full HP. Merchant transactions use gold and authored item reference/price data. A conversation rest action checks gold, charges on success and optionally restores HP. Current rest applies HP at acceptance and repeats restoration during the fade, a harmless duplicate with capped HP that matters if MP recovery has separate side effects. [Character](../../theWarrior.UI/src/glCharacterWindow.cpp) · [Map menu and conversation actions](../../theWarrior.UI/src/gameMapMode.cpp) · [Inventory](../../theWarrior.UI/src/glInventory.cpp) · [Merchant](../../theWarrior.UI/src/glMerchantShop.cpp) |
| Saves and world state | Exploration saves carry player, world state and completed storyline IDs. GameState version 1 gates the storyline field, while Player is version 0. The save catalog lists payloads separately. Inventory and equipment hold saved item records and runtime refreshes properties from current definitions where available. Loading resumes exploration. Existing save files carry neither MP nor battle selection or effects. [GameState](../../theWarrior.Models/include/gameState.hpp) · [Player](../../theWarrior.Models/include/player.hpp) · [Save controller](../../theWarrior.UI.Controllers/src/gameMapModeController.cpp) · [Save storage](../../theWarrior.Storage/src/gameStateStorage.cpp) · [Data ownership notes](../../docs/knowledge/data-ownership.md#runtime-state-and-save-ownership) |
| Resources and tests | Editor previews read external images and runtime uploads textures from the resource tree. Battle owns loaded sounds and transient animation state. Existing tests cover player progression, physical battle calculations, health-item battle behavior, editor dirty state and item archive round trips. Save storage tests largely use stream stubs. Repository inspection found no spell or MP workflow beyond the battle placeholders. [Texture service](../../theWarrior.UI/src/glTextureService.cpp) · [Battle tests](../../theWarrior.UI/test/glBattleWindow_unittest.cpp) · [Player tests](../../theWarrior.Models/test/player_unittest.cpp) · [Editor tests](../../gameDataEditor/test/mainForm_unittest.cpp) · [Archive tests](../../theWarrior.Storage/test/gameDataStorage_unittest.cpp) · [Save tests](../../theWarrior.Storage/test/gameStateStorage_unittest.cpp) |

**Documentation discrepancy** — The adopted constitution's historical observations say the editor deletes items without checking maps. The current controller now checks project maps and blocks the deletion on a reference or scan failure. Use this verified behavior when comparing spell and item identity rules. [Constitution](../../.specify/memory/constitution.md) · [Current deletion checks](../../gameDataEditor.Controllers/src/mainController.cpp)

## Scope

- **Must Have** — Author and persist global spells, load them for runtime use, unlock them from character level, introduce MP and MP spending, cast all four catalogue spells in combat, restore MP through qualifying rests, and browse unlocked spells and cast Heal during exploration. Preserve compatibility with supported item-only archives, maps and legacy player saves.
- **Outside the confirmed release scope** — Dedicated affinity metadata, elemental modifiers, and custom spell icons, sounds, or animations are deferred. The confirmed combat and exploration flows use existing feedback with readable spell outcomes.
- **Future enhancements** — Elemental resistance and damage modifiers, comprehensive timed effects, status removal, monster abilities, equipment effects, and quest-based or merchant-based acquisition can build on later requirements. Spell books, purchases, upgrades, skill trees, classes, parties, summoning and generic scripting are excluded from the initial baseline. Unrelated combat, progression, editor and persistence redesign are outside this feature.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - US-001 — Publish global spell definitions (Priority: P1)

**As a** game creator,  
**I want** to author spells and see the validated definitions used in the game,  
**So that** I can extend the catalogue without source changes.

**MoSCoW** — Must Have. **Related** — BR-001, BR-004, RULE-001, RULE-003, RULE-005, RULE-006, FR-001–FR-006, NFR-001–NFR-004. **Dependencies** — DEP-001, DEP-003.

**Independent Test** — The creator authors a spell with an existing effect, saves the archive, reopens it, then sees its authored definition in fresh sessions on different maps. Use a level-eligible fixture if player-facing casting is still under development.

1. **AC-001 — Global authoring.** Given an item-only archive, when the creator opens the editor, then the spell list is empty and the existing item list is usable. When the creator adds, selects, edits, saves and reopens a spell, then its saved values and existing item data are present.
2. **AC-002 — Invalid records.** Given a missing ID, blank name or description, duplicate ID or equivalent display name, nonpositive or fractional level or MP cost, unsupported effect, invalid effect value, or incompatible usage context, when accepting the edit, then the editor rejects the record and identifies the affected spell or field. Given a new HP-restoration spell, the creator can enable exploration use and the default is battle-only.
3. **AC-003 — Save safety.** Given an unsaved spell change, when the creator cancels closing or a save fails, then the edit stays recoverable and the last saved archive remains usable. When the creator discards the change, then reopening shows only saved values. Cancelling a spell edit leaves the pre-edit definition intact.
4. **AC-004 — Consume authored definitions.** Given the four saved catalogue spells and an added valid spell using an existing effect, when eligible players enter fresh sessions on different maps with the same archive, then they see the same authored spell definitions and the additional spell can be used through the supported effect without source changes.
5. **AC-005 — Future levels.** Given the current gameplay cap, when the creator saves a spell with a valid future threshold such as level 11, then the threshold survives reopening and a level-10 character cannot cast it.
6. **AC-006 — Invalid and unsupported content.** Given a readable archive with valid items and a semantically invalid spell, when it loads, then the game reports the spell error and disables all spells, the Map Editor retains item workflows, and the Game Data Editor allows correction but blocks saving until all errors are resolved. Given an unreadable or unsupported archive, each affected application reports the failure and leaves the source file intact.
7. **AC-007 — Delete and reuse an ID.** Given an existing spell, when editing it, then its ID remains fixed. Cancelling deletion preserves it. Confirming and saving removes it from future sessions. When the creator reuses the available ID and saves a valid record, eligible characters see the current definition in a fresh session.

### User Story 2 - US-003 — Carry Magic Points with the character (Priority: P1)

**As a** player,  
**I want** to see my MP and retain it when I return to the game,  
**So that** I can plan how much magic I can use.

**MoSCoW** — Must Have. **Related** — BR-002, BR-004, RULE-004, FR-007–FR-008, FR-016, NFR-001–NFR-002. **Dependencies** — DEP-002, DEP-003.

**Independent Test** — Start a new character or load a legacy character, inspect current and maximum MP, and save and reload a fixture with partial MP.

8. **AC-008 — Start and display.** Given a new character or a valid legacy save without MP, when gameplay starts, then current MP equals that character's level-based maximum MP and the player can see both values. The legacy character's level, XP, HP, gold, inventory, equipped items, position and completed story and chest state are retained.
9. **AC-009 — Preserve spent MP.** Given a character with valid partial MP, when the player saves in exploration and reloads under the same progression policy, then the same current and maximum MP are shown. Repeat at zero and full MP.
10. **AC-010 — Progression and invalid values.** Given a valid character with spent MP, when their level increases, then maximum MP increases by the configured increment per level gained and current MP is preserved. When an applicable maximum decreases, current MP is capped at the resulting maximum. Repeated recalculation or a reward at the level cap does not refill MP. When an otherwise readable save contains out-of-range MP, load it with current MP clamped to zero or maximum as appropriate. An unreadable or unsupported save is rejected with a diagnostic and its source stays intact.

### User Story 3 - US-004 — Earn spells at level milestones (Priority: P1)

**As a** player,  
**I want** spells to become available when I meet their level requirements,  
**So that** gaining levels gives me new abilities.

**MoSCoW** — Must Have. **Related** — BR-002, RULE-002–RULE-003, RULE-005, FR-009. **Dependencies** — US-001 or an equivalent validated fixture, DEP-002.

**Independent Test** — Compare available spells immediately below and at each catalogue threshold without making a purchase or selection.

11. **AC-011 — Thresholds and simultaneous unlocks.** Given valid definitions at various levels, including two at the same threshold, when a character starts, loads, or reaches a qualifying level, then each qualifying spell is available without another acquisition step and spells above the current level cannot be cast. Check the four catalogue boundaries, a level-1 character with no spells, a level-1 fixture spell, and a character at the current cap. If a future progression path crosses multiple thresholds, evaluate all crossed thresholds using the resultant level.
12. **AC-012 — Changed catalogue and messages.** Given an existing save and an added or restored spell or a lowered requirement, when an eligible character loads the save in a fresh session, then the spell is available. A deleted spell or a spell whose new requirement exceeds the character's level is unavailable. Loading produces no unlock notice. Given an actual level-up that grants one or more spells, when the reward flow runs, then one notice identifies every newly available spell.

### User Story 4 - US-005 — Cast spells in combat (Priority: P1)

**As a** player,  
**I want** to cast offensive, restorative and defensive spells during my turn,  
**So that** I can choose how to fight and survive.

**MoSCoW** — Must Have. **Related** — BR-002–BR-004, RULE-002, RULE-004–RULE-005, FR-010–FR-015. **Dependencies** — US-001, US-003, US-004, DEP-002.

**Independent Test** — In controlled fights cast each of the four spells, observe its cost and effect, and exercise invalid, cancelled, surviving-enemy and lethal outcomes.

13. **AC-013 — Inspect and cancel.** Given the player's turn, when the player opens Spell, then they can identify available spells, their descriptions and MP costs, current MP, and which entries are blocked. Cancelling returns to battle actions with no MP, HP, effect or turn change. When no spell is unlocked, the player receives an empty-state explanation and can return.
14. **AC-014 — Cost boundaries and failed execution.** Given exact MP equal to the cost and a valid cast, when it resolves, then the configured cost is charged once, leaving zero MP. Given insufficient MP, invalid target, departed encounter or a defeated player, when casting is requested or pending, then the game explains why the cast cannot resolve and applies no effect, MP charge or turn consumption. Repeating confirm during one cast cannot apply its effect or charge twice.
15. **AC-015 — Offensive execution and rewards.** Given a valid enemy and enough MP, when Fireball or Ice Shard resolves, then the current enemy takes the configured damage without a hit, critical or physical-defense adjustment, and the battle reports the damage. A surviving foe receives its normal response opportunity. A lethal cast routes through the normal or boss victory outcome, grants the normal gold and XP once, processes any level-up/unlock, and gives the defeated foe no further turn.
16. **AC-016 — Heal.** Given a living, injured player with enough MP, when Heal resolves, then current HP rises by the configured amount up to maximum HP and the player sees the actual recovery. At full HP, the game explains why Heal is blocked and preserves MP and the turn. A defeated character cannot use Heal to resume combat.
17. **AC-017 — Protection lifecycle.** Given an equipped player, when Protection resolves, then the configured bonus is added to base and equipped defense before the imminent enemy response. The player sees that Protection is active. After the configured number of completed enemy turns, including misses, the bonus expires and the battle reports the fade. A recast applies one bonus and restarts its configured duration. Stat recalculation preserves only one active bonus. Victory, escape or defeat clears the effect, so it is absent in a later fight or load.
18. **AC-018 — Feedback and regression.** Given a cast succeeds or is blocked, then the existing damage or healing feedback and displayed stats communicate the effect or reason. Protection shows activation and expiry. Spell text identifies Fireball as fire and Ice Shard as ice. Existing Attack, Item, Run and defeat routes continue to work. With the starting catalogue and an added authored spell, the menus accept the next valid input without waiting for spell resources.

### User Story 5 - US-007 — Recover spent Magic Points (Priority: P1)

**Status** — Required for the initial combat casting release.

**As a** player,  
**I want** a way to recover spent MP,  
**So that** I can use magic again during the adventure.

**MoSCoW** — Must Have. **Related** — BR-002, RULE-004, FR-017. **Dependencies** — US-003, DEP-002.

**Independent Test** — Compare MP before and after a completed paid rest, a completed free rest and a failed payment.

19. **AC-019 — Recovery outcomes.** Given zero, partial or full MP, when the player completes an existing HP-restoring rest, paid or free, then current MP is set to maximum once and the player sees the resulting value. A completed rest without HP restoration leaves MP as it was. Cancelling before payment or failing payment preserves MP and gold.

### User Story 6 - US-006 — Review spells and cast Heal during exploration (Priority: P1)

**As a** player,  
**I want** to review my spells and heal myself between fights,  
**So that** I can decide how to use my HP, MP and healing items during exploration.

**MoSCoW** — Must Have. **Related** — BR-002, FR-008, FR-018–FR-019. **Dependencies** — US-003, US-004 and Heal from US-005. Validate the resource trade-off with US-007.

**Independent Test** — With an injured player and Heal unlocked, open the exploration spell list, inspect the displayed costs and cast Heal. Verify HP, MP and position, and exercise cancellation and blocked casts.

20. **AC-020 — Exploration browsing.** Given a character with unlocked spells, when the player opens the spell list during exploration, then it shows the unlocked spells with names, descriptions and MP costs, and identifies which are battle-only. Given no unlocked spells, the view explains the empty state. Closing the view preserves resources and position.
21. **AC-021 — Exploration casting.** Given a living, injured player with an exploration-enabled restorative spell unlocked and sufficient MP, when the player confirms the spell in exploration, then player HP increases by the configured amount up to its maximum, the cost is charged once, and the player sees the result. The player stays in exploration at the same position. Cancellation, insufficient MP, full HP and attempts to cast a battle-only spell preserve HP and MP and give a reason when a cast is blocked.

**Story disposition and sequence** — US-002 is retained as a retired candidate identifier. Runtime loading and validation are part of US-001's end-to-end authoring outcome. Verify US-001 with a catalogue fixture, then US-003 and US-004 independently with saved characters and threshold fixtures. Verify US-005 once MP and eligibility are available. US-007 can be verified against MP fixtures in parallel with combat acceptance. Verify US-006 once Heal is available and assess exploration balance alongside US-007 before release.

### Edge Cases

- **EC-001** — Valid empty catalogue, no spells at starting level, several spells at one milestone, current cap and future authored thresholds. AC-001, AC-005, AC-011.
- **EC-002** — Definitions change between sessions, including reduced or raised thresholds and deleted or restored IDs. AC-007, AC-012.
- **EC-003** — Zero MP, exact cost, excessive serialized MP, changed maximum and repeated load. AC-009, AC-010, AC-014.
- **EC-004** — Cancellation, invalid target, queued action after encounter ends, repeated confirm, full HP and defeated caster. AC-013–AC-016.
- **EC-005** — Spell kills a boss, unlock occurs during reward handling, Protection is active on exit, or MP is recovered after victory or rest. AC-012, AC-015, AC-017, AC-019.
- **EC-006** — Incompatible effect data, failed save or unsupported format. AC-002, AC-003, AC-006, AC-022.

## Requirements *(mandatory)*

Mechanic acceptance uses explicit fixture values. The developer approves final numerical settings after playtesting under SC-005.

### Business Requirements

- **BR-001** — The creator can maintain a single reusable spell catalogue. **Supports** — BO-003, BO-004.
- **BR-002** — The player gains magic through progression and can make informed MP spending decisions. **Supports** — BO-001, BO-002.
- **BR-003** — The initial catalogue provides damage, healing and temporary defense in the existing battle experience. **Supports** — BO-001.
- **BR-004** — Magic integrates with existing saves, tools and content without loss of established state or functionality. **Supports** — BO-004.

### Business Rules

- **RULE-001** — The global archive is the single authority for spell definitions across maps. The Game Data Editor owns authoring. **Supports** — BR-001.
- **RULE-002** — An otherwise valid spell unlocks automatically when the player's current level meets its configured threshold. **Supports** — BR-002.
- **RULE-003** — A required level is a positive whole number. The current runtime progression cap does not set the authoring limit. **Supports** — BR-001, BR-002.
- **RULE-004** — A completed cast spends the configured MP cost exactly once. Current MP stays between zero and its maximum. MP cost is a positive whole number. A valid battle cast uses the player turn. Cancellation, invalid execution and Heal at full HP do not spend MP or use the turn. FR-007 defines initialization and level-up behavior. FR-017 defines recovery. **Supports** — BR-002, BR-003.
- **RULE-005** — Each spell MUST have one supported effect with a positive, representable magnitude. Temporary defense also requires a positive whole-number duration in enemy turns. Offensive and defensive effects are battle-only. HP-restoration spells default to battle-only and may be enabled for exploration. The four catalogue spells use their confirmed effects and contexts. **Supports** — BR-001, BR-003.
- **RULE-006** — Spell IDs are unique within the catalogue. Names are unique ignoring case and surrounding spaces. Invalid definitions cannot be cast. **Supports** — BR-001, BR-004.
- **RULE-007** — Magic must preserve the existing item and progression systems except where a developer-approved rule changes behavior. **Supports** — BR-004.

### Functional Requirements

- **FR-001** — The Game Data Editor MUST list and allow selection of global spell definitions, including an empty catalogue. **Supports** — BR-001, RULE-001.
- **FR-002** — The creator MUST be able to create, edit and delete spell definitions. IDs MUST remain fixed after creation. The editor MUST ask for deletion confirmation and permit reuse of an available deleted ID. **Supports** — BR-001, RULE-001, RULE-006.
- **FR-003** — The editor MUST reject missing IDs, blank names or descriptions, duplicate IDs or equivalent names, invalid levels or costs, and effects or configurations that violate RULE-005. Diagnostics MUST identify the affected spell or field. **Supports** — BR-001, RULE-003–RULE-006.
- **FR-004** — Accepted spell edits MUST persist through the existing global archive save workflow and be present on reopening. **Supports** — BR-001, RULE-001.
- **FR-005** — The initial catalogue MUST be supplied as authored definitions. The creator MUST be able to add spells using supported effects without source changes. **Supports** — BR-001, BR-003, RULE-005.
- **FR-006** — Runtime MUST consume the authoritative spell catalogue only when all its spell definitions are valid. A readable archive with invalid spells MUST produce a diagnostic and disable the runtime catalogue while retaining usable items. The Game Data Editor MUST allow correction and block Save while spell errors remain. All affected applications MUST report unreadable or unsupported archives and preserve the source. **Supports** — BR-001, BR-004, RULE-001, RULE-006.
- **FR-007** — A character MUST have current and maximum MP within RULE-004. Maximum MP equals the starting maximum plus a fixed increment for each level above the starting level. New or migrated characters without MP start full. A level-up preserves current MP, and recalculation caps it if the maximum falls. Use explicit fixture values in acceptance and approve release values under SC-005. **Supports** — BR-002.
- **FR-008** — The player MUST be able to see current and maximum MP in battle and on the exploration Character screen. **Supports** — BR-002, RULE-004.
- **FR-009** — The game MUST derive spell availability from the character's current level and the valid global catalogue on a new game, after loading and after an actual level increase. When gaining a level makes spells available, one notice MUST name all newly available spells. Loading MUST NOT emit this notice. Saves do not carry learned spell identifiers. **Supports** — BR-002, RULE-002.
- **FR-010** — The battle Spell action MUST let players review available spells, descriptions and costs, recognize why a spell cannot be cast, and return to battle actions from spell selection. **Supports** — BR-002, BR-003, RULE-002, RULE-004.
- **FR-011** — A spell MUST resolve at most once per committed action for an eligible living caster, valid target and sufficient MP. Damage spells automatically target the current enemy. Heal and Protection automatically target the player. Apply RULE-004 to successful and blocked attempts. **Supports** — BR-002, BR-003, RULE-004.
- **FR-012** — Offensive spells MUST deal their configured direct damage without hit, critical or physical-defense adjustments. A spell kill MUST follow existing victory and reward outcomes once per enemy. **Supports** — BR-003, BR-004, RULE-005, RULE-007.
- **FR-013** — Heal MUST restore the living player's HP up to maximum HP according to its approved effect. Block Heal at full HP under RULE-004. **Supports** — BR-003, RULE-005.
- **FR-014** — Protection MUST add its configured bonus to normal player defense immediately. It MUST expire after its configured number of completed enemy turns, counting the imminent response and misses. A recast resets the duration without stacking. Battle exit clears the bonus. **Supports** — BR-003, RULE-005.
- **FR-015** — The battle MUST communicate spell outcomes or the reason for rejection and reflect the affected stats before the next player decision. Reuse established damage and healing feedback, and show Protection activation and expiry. Spell names and descriptions MUST convey fire and ice identity. **Supports** — BR-002, BR-003, RULE-004–RULE-005.
- **FR-016** — The game MUST restore valid saved MP and clamp out-of-range MP in otherwise readable saves to the valid bounds. It MUST initialize pre-magic saves to the level-based maximum, preserve prior player and world state, and reject unreadable or unsupported saves without modifying the source. **Supports** — BR-002, BR-004, RULE-004, RULE-007.
- **FR-017** — Successfully completing an existing conversation rest configured for HP restoration MUST restore MP to maximum once and show the outcome, regardless of price. Rests without HP restoration leave MP as it was. **Supports** — BR-002, RULE-004.
- **FR-018** — The player MUST be able to browse unlocked spell names, descriptions and costs during exploration and see which spells are battle-only. **Supports** — BR-002, RULE-002.
- **FR-019** — During exploration a living, injured player MUST be able to cast an unlocked, exploration-enabled HP-restoration spell, including Heal, with sufficient MP. Healing and MP spend follow FR-013 and RULE-004. Damage and temporary defense are battle-only. **Supports** — BR-002, RULE-004–RULE-005.
- **FR-020** — Archives supported before magic MUST remain usable and expose an empty spell catalogue if they lack spell definitions. Existing item workflows MUST remain available with supported item-only and spell-bearing archives, including readable archives with valid items and invalid spell records. **Supports** — BR-004, RULE-001, RULE-007.

### Non-Functional Requirements

- **NFR-001** — A failed editor save MUST preserve the last valid archive and the pending edits for retry. An unsupported input MUST produce a useful failure while preserving the source. **Supports** — BR-001, BR-004.
- **NFR-002** — The same catalogue, saves and player actions MUST give equivalent gameplay, editor and compatibility outcomes on Linux and Windows using representative released resource trees. **Supports** — BR-004.
- **NFR-003** — A spell that cannot be cast MUST be distinguishable by text or equivalent non-color feedback where shown. **Supports** — BR-002, BR-003.
- **NFR-004** — With the four-spell catalogue plus one authored test spell, the spell and battle menus MUST accept the next valid input without a resource-load interruption. Verify on both supported platforms using the usual battle controls. **Supports** — BR-003, BR-004, AC-018.

### Key Entities *(include if feature involves data)*

- **Spell definition** — Global ID, name, description, required level, MP cost and authored effect parameters.
- **Character magic state** — The player's current and maximum MP and level-based spell eligibility. The data ownership matrix defines confirmed and proposed persistence boundaries.
- **Cast and temporary defense** — An encounter-local action and defense bonus with a finite enemy-turn duration. Neither creates a permanent equipment or progression change.
- **Spell selection** — The current menu selection and reason an action is unavailable. Its lifecycle ends on cancellation, commitment, or departure from its context.

## Gameplay and Balancing Considerations

| Choice | Recommendation for developer review | How to evaluate |
| --- | --- | --- |
| Weapon versus magic | Fixed damage makes MP spending predictable. Check whether reliable, armor-independent damage makes spells disproportionately strong against high-defense enemies. See SC-005. | Compare damage and turns to win with and without appropriate weapons against encounters around levels 3 and 7 and a boss. Look for a reason to save MP and to keep upgrading weapons. Compare strength/equipment and enemy defense as well as effective turn cost. |
| Healing opportunity cost | Compare Heal against Vitality items, which spend inventory stock and a battle turn. Heal is blocked at full HP. Between-battle Heal can convert spare MP into HP, so evaluate its cost alongside access to paid and free rest. | Compare encounters survived, gold spent, and item consumption at level 4 with the same starting stocks. Check healing loops around free rest. |
| Protection | Protection adds one bonus to equipped and base defense for a finite number of enemy turns. Because current defense affects both hit chance and damage, the bonus can reduce how often the player is hit and how much damage a hit deals. See SC-005. | At level 9 compare incoming hit and damage with the same equipment, including a missed turn, recast, item turn, boss fight and equipment/stat refresh. Compare turns saved against the opportunity cost of casting. |
| Progression and MP economy | Maximum MP grows by a fixed amount per level independent of equipment. New and migrated characters start full. Level-up preserves current MP and qualifying rests refill it. The starting maximum and increment remain tuning decisions. See SC-005. | Play routes between rest points with typical equipment and existing monster HP ranges. Compare MP at encounter start and route end. Check whether the projected Heal cost leaves a damage or defense option. Test both paid and free HP-restoring rests. |
| Catalogue pacing | Use the confirmed four spells as the initial balancing set. Fireball and Ice Shard should differ in a plausible cost/effect trade-off even before resistance exists. A choice reduced to “use the newest spell” provides little value after level 7. See SC-005. | Compare damage per MP, turns to win, effective HP gained and enemy turns under Protection. Record overkill, wasted healing, protection uptime, and cases where one spell replaces every option. Compare early, mid and late fixtures before setting values. |

The level thresholds come from developer decisions. Current XP requirements for levels 3, 4, 7 and 9 are 120, 250, 1,200 and 3,200, so availability gaps are uneven. Monster HP and rewards are ranges in the monster model. Representative distribution playtests should exercise weak, high-defense and boss encounters using authored content. No source-derived damage benchmark or release balance values are assumed. [Player XP thresholds](../../theWarrior.Models/src/player.cpp) · [Monster fields](../../theWarrior.Models/include/monster.hpp)

## Existing System Impact Analysis

| System | Current behavior or baseline reference | Expected impact | Impact level | Regression considerations |
| --- | --- | --- | --- | --- |
| Player, equipment, progression | Level cap 10, HP refilled on level increase, equipped defense derived on read | Expose MP and reconcile eligibility at actual level changes. Apply Protection separately from equipment bonuses. | High | XP awards at cap, no duplicated bonuses or rewards, existing equipment refresh, repeated loads. |
| Battle, monsters and encounters | Single enemy, existing action input and victory workflows | Populate Spell selection. Use existing turn and outcome conventions with a battle-local defense effect. Monster definitions and encounters remain usable. | High | Strong and weak enemies, boss flow, cancelled selectors, lost targets, repeated inputs, attack and item use, return from battle. |
| Inventory, items and shops | Vitality heals HP; shops exchange gold for item definitions | Magic competes economically with items. MP comes from existing qualifying rests. | Medium | Healing at full HP, item quantities, equipment, shop overrides and gold deductions. |
| NPCs, conversation, story and maps | Authored rest can restore HP after payment. Exploration persists world and story state. | Qualifying rest recovers MP on completion. Map movement, transitions, story triggers and encounters must retain existing behavior. | Medium | Unaffordable/cancelled rest, existing rest flags, duplicated restoration, transitions and old map dialogue. |
| UI, rendering, input and audio | Existing character and menu views, battle log, sounds and animations | Make cost, outcomes, blocked actions and active Protection legible. Exploration browsing and Heal are in scope. Spell feedback uses existing assets. | Medium | Keyboard/controller confirm and cancel, empty lists, release/held input, non-color feedback, absent assets and next fight cleanup. |
| Save/load | Payload references player, world and story state | Version-aware MP load and legacy defaults. No battle resume required. | High | Legacy saves resave and reload, partial MP, corrupt input, restored world metadata, no active Protection after load. |

## Editor Impact Analysis

| Tool and responsibility | Authoring change | Validation and reference integrity | Ownership and editor dependencies |
| --- | --- | --- | --- |
| Game Data Editor | Add spell list, selection, create/edit/delete and validation in the established global Save and unsaved-changes workflow. | Required values and effect constraints apply before save. Actionable field/reference diagnostics for rejected edits. See AC-001–AC-003 and | Sole spell writer. Current items remain editable inside this application. |
| Map Editor | Continue item and monster map authoring against supported archives with or without spells. | Verify chest and merchant references, previews and prices. Spell IDs need no map reference scans in the proposed initial design. | Independent consumer of the same global archive through its shared reader. |
| Monster Editor | Continue monster authoring. | Verify existing stores and combat stats with magic encounters. | Monster spell casting and resistances are future features. |

| Candidate fields | Initial recommendation | Validation or deferral |
| --- | --- | --- |
| Identifier, name, description, required level, MP cost | Required. IDs remain fixed after creation. | Unique ID. Unique name ignoring case and surrounding spaces. Nonblank name and description. Positive whole-number level and cost. |
| Effect and magnitude | One effect: direct damage, HP restoration or temporary defense. Duration applies only to temporary defense. | Positive, representable magnitude. Positive whole-number duration in completed enemy turns for temporary defense. |
| Category, target and usage context | Effect determines category and target. Offensive and defensive spells are battle-only. The creator can enable exploration for HP restoration. | HP-restoration spells default to battle-only. Heal is authored for both contexts. |
| Element | Communicate fire and ice through spell text. | Dedicated affinity data and elemental modifiers are outside the release. |
| Texture, tile, icon, sound and animation | Use existing damage and healing feedback with text and stat changes. | The initial catalogue has no per-spell asset references. |

**Identity and deletion** — Spell IDs have no map or save references in this release. The creator confirms deletion and can reuse an available deleted ID. Existing item-reference and retirement rules continue to apply to items.

## Data and Backward Compatibility

| Data or reference | Compatibility expectation and defaults | Migration or break | Verification |
| --- | --- | --- | --- |
| GameData version 1, item-only | Previously supported item-only archives open with zero spells and full item functionality. A spell-bearing archive retains items, prices, textures and retired IDs. | The new readers support older archives. Compatibility with older application binaries opening the new archive is outside this release. | AC-001, AC-003, AC-006, AC-022. Load pre-feature archives and reopen spell-bearing archives in all three applications on both platforms. |
| Player version 0, GameState version 1 and other previously supported inputs | Existing state is retained. Missing MP initializes to maximum and out-of-range MP in readable payloads is clamped. | Upgrade on read and preserve the source on a rejected load. Older application binaries are outside the forward-compatibility requirement. | AC-008–AC-012 with supported old payloads, resave and reload, and partial, zero, full and invalid MP fixtures. |
| Maps, monsters, items and prior editor output | Existing merchant references and local overrides, chest IDs, item prices and textures, equipment bonuses, rest behavior, story conditions and encounter definitions keep their existing meaning. | No new spell references in old map, monster or item documents are proposed. A distinct map format change would require approval if future authoring adds new rest flags or cast contexts. | AC-022 with old maps, all item types, representative merchants, chests, monster encounters and rest dialogue. |
| Unsupported archive, invalid spell, deleted definitions and missing assets | Reject unreadable and unsupported data with a diagnostic. On a spell-only error, disable the runtime catalogue and preserve valid items. The editor permits repair of readable records and blocks Save while they are invalid. Deleted spells disappear on fresh load. | Preserve the original file on failure. | AC-006, AC-007, AC-012, AC-018, AC-022. |

**AC-022 — Cross-application compatibility.** Given supported legacy, valid spell-bearing and readable but spell-invalid archives with representative items, maps and monster definitions, when opened by the relevant tools and runtime on Linux and Windows, then valid item editing, merchant and treasure authoring, transactions with overrides, equipment and encounters remain usable. An unsupported or unreadable archive produces a diagnostic and is left intact.

| State or resource | Authority | Persistence and lifecycle |
| --- | --- | --- |
| Global spell records and effect parameters | Game Data Editor and global Game Data | Saved in the authoritative archive. Consumers use a validated session catalogue. |
| Character level and XP | Player progression | Existing save data. Actual resulting level determines threshold eligibility. |
| Spell availability | Level and global definitions | Derived from the current valid catalogue and level on new game, load, and actual level changes. Availability does not enter saves. |
| Current MP | Player magic state | Save current value and initialize for old saves. Update through casts and approved recovery. |
| Maximum MP | Player level and the fixed growth rule | Derived from the player level. Recalculation and bounds follow FR-007. |
| Cast state, Protection and selection | Current battle or menu | Discard at encounter/menu boundary as applicable. Temporary stats and menu selection do not enter saves. |
| Existing feedback assets | Existing UI and resource tree | Reused by spell presentation. No new persisted spell resource references. |

```mermaid
flowchart LR
    Creator["Game Data Editor"]
    Archive["gameData.gdt"]
    Level["Player level"]
    MP["Current and maximum MP"]
    Save["Player save"]
    Catalogue["Validated session spell definitions"]
    Available["Runtime spell availability"]
    Battle["Battle spell selection"]
    Items["Map Editor item workflows"]
    Creator -->|authors and saves spells| Archive
    Archive --> Catalogue
    Archive -->|supplies items| Items
    Save -->|restores progression| Level
    Save -->|restores current MP| MP
    Level -.->|sets maximum MP| MP
    Catalogue --> Available
    Level --> Available
    Available --> Battle
    MP -->|constrains casting| Battle
```

## Architectural Considerations

- **Availability ownership.** Player progression and global spell definitions determine access, so changed requirements take effect in a fresh session and older saves need no learned-ID migration. The reward flow groups names granted by an actual level increase. Future exclusive quest or merchant grants would need a separate acquisition decision.
- **Battle responsibility.** Presently the window coordinates input, timers, attack rules, damage, outcomes, rewards and presentation. Adding spell effects directly in the window is a smaller local change but increases duplication and makes validation harder. Recommend keeping eligibility, spend, effect and expiry decisions testable independently of display where practical, while reusing existing turn and victory ownership. Restrict any extraction to boundaries touched by the feature. Avoid a broad combat rewrite and a generic effect engine.
- **Content validation.** Share the same spell validation contract between editor and runtime. Keep readable item workflows available if only the spell catalogue is invalid. Runtime disables all spells and reports the cause. The Game Data Editor enables correction of readable records and requires a valid catalogue before saving.
- **Texture and audio boundaries.** Reuse existing feedback resources and lifecycle. Spell definitions do not introduce separate resource references or asset ownership.
- **Persistence boundary.** Use saved state for mutable current MP and the global archive for definitions. Derive maximum MP from the persisted character level and the fixed growth rule. PlayerStats can expose MP for presentation without making a second authority. Existing save writes go directly to the payload path. Verify failure handling for the affected migration and avoid unrelated storage redesign.
- **Future interactions.** Element modifiers can later consume authored affinities. Buffs, debuffs, and status effects can generalize temporary defense when their stacking and timing rules exist. Monster casting would add a caster/target policy and AI. Quests or merchants could add independent acquisition records. Equipment-related MP would introduce maximum reconciliation and defense interaction. None is a prerequisite for the recommended battle-local Protection behavior.

## Dependencies and Risks

| ID | Dependency or risk | Consequence and response |
| --- | --- | --- |
| DEP-001 | Completed item integration and shared Game Data consumers | Establish the compatibility baseline using 001-item-editor-integration/US-001, 001-item-editor-integration/US-002 and 001-item-editor-integration/US-003. |
| DEP-002 | Explicit numerical fixtures and approved release tuning | Mechanics can be verified with temporary values. SC-005 requires final approved values before release. |
| DEP-003 | Representative archives, saves, authored maps, battles and resource trees on both platforms | Required for migration and regression acceptance. Source inspection is evidence of existing behavior. |
| RISK-001 | Existing victory is tied to physical attack. Likely coupling, high impact. | A spell kill could omit or duplicate rewards, presentation, or level changes. Validate the normal and boss routes once each. AC-015. |
| RISK-002 | Current defense affects both hit chance and damage. Likely balancing impact. | Protection can trivialize low-attack enemies or trigger rounding surprises. Validate expiry, recast and equipment composition. AC-017. |
| RISK-003 | Global archive evolution and legacy save upgrade. Possible, high impact. | Item tools could refuse the new archive, old saves could lose progress, or failed writes could overwrite good content. AC-003, AC-006, AC-008–AC-010, AC-022. |
| RISK-004 | Catalogues change after a player saves. Expected over time, medium impact. | Spells may appear or disappear unexpectedly. Verify the catalogue-dependent lifecycle and distinguish the actual level-up message from loading. AC-007, AC-012. |
| RISK-005 | Cheap Heal, free rest or persistent Protection can erase resource trade-offs. Possible, high gameplay impact. | Evaluate exploration endurance and boss fights before approving costs, contexts and recovery rules. AC-017, AC-019, AC-021. |
| RISK-006 | Existing feedback must make spells legible on both platforms. Possible, medium impact. | Verify text, stat changes, and Protection activation and expiry on both platforms. AC-018, AC-022. |

**Existing limitations for separate consideration** — One XP award advances at most one level. The current cap and level tables are limited to 10 in normal play. Restoring HP twice in a rest flow and directly writing save payloads are existing behaviors. This feature's acceptance addresses actual resultant levels, one MP recovery outcome and safe handling of MP-related compatibility. Broader progression, rest and save changes require an independent scope decision. [Player progression](../../theWarrior.Models/src/player.cpp) · [Rest workflow](../../theWarrior.UI/src/gameMapMode.cpp) · [Save storage](../../theWarrior.Storage/src/gameStateStorage.cpp)

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001** — All four catalogue spells and one additional authored test spell reopen with their saved properties. Every invalid editor fixture is rejected with a field or record diagnostic, and the failed-save fixture loses zero previously valid definitions. BO-003, AC-001–AC-007.
- **SC-002** — All four required level boundaries pass immediately below and at the threshold, and representative supported old and new saves reopen with all existing progression and item state and the approved MP outcome. BO-002, BO-004, AC-008–AC-012.
- **SC-003** — Each catalogue spell produces the approved effect and exactly one MP charge in qualified use. The normal and boss lethal fixtures each award XP and gold once. Every cancelled fixture preserves MP and the player turn. BO-001, BO-002, AC-013–AC-018.
- **SC-004** — Across both platforms, every supported legacy and spell-bearing fixture retains existing item authoring and consumption outcomes, and unsupported inputs are handled without data loss. BO-003, BO-004, AC-022.
- **SC-005 — Release tuning and playtest.** Before release, playtest the four spells at representative encounters around levels 3, 4, 7 and 9 and in at least one boss fight. Record one observed situation each for conserving MP, casting for damage, casting Heal, and casting Protection. Include exploration Heal and a zero-MP route back to recovery. Record the developer-approved starting MP, per-level increase, four MP costs, damage values, healing amount, and Protection bonus and duration. **Supports** — BO-001, BO-002, FR-005, FR-007, FR-012–FR-014, AC-013–AC-021.

## Assumptions

- **Verification premise** — Fresh sessions use one validated archive snapshot for the tests of changed definitions. Hot reload is outside the proposed baseline. The existing battle has one enemy and player-selectable party targeting is outside scope.
- **Compatibility premise** — Supported pre-release fixtures and equivalent Linux/Windows resource trees are acceptance inputs. Exact paths and asset case matter. Numerical tuning remains open.
- **Decision status** — Use documented temporary values for mechanic acceptance fixtures. Final numerical tuning and developer approval are release gates under SC-005.

## Requirements Traceability

| Business objectives | Business requirements | Business rules | Functional and non-functional requirements | User stories | Acceptance criteria |
| --- | --- | --- | --- | --- | --- |
| BO-003, BO-004 | BR-001, BR-004 | RULE-001, RULE-003, RULE-005–RULE-007 | FR-001–FR-006, FR-020, NFR-001–NFR-002 | US-001 | AC-001–AC-007, AC-022 |
| BO-002, BO-004 | BR-002, BR-004 | RULE-004, RULE-007 | FR-007–FR-008, FR-016, NFR-001–NFR-002 | US-003 | AC-008–AC-010, AC-013, AC-022 |
| BO-002 | BR-002 | RULE-002–RULE-003, RULE-005 | FR-009 | US-004 | AC-005, AC-007, AC-011–AC-012 |
| BO-001, BO-002, BO-004 | BR-002–BR-004 | RULE-002, RULE-004–RULE-005, RULE-007 | FR-010–FR-015, NFR-002–NFR-004 | US-005 | AC-013–AC-018 |
| BO-002 | BR-002 | RULE-004 | FR-017 | US-007 | AC-019 |
| BO-002 | BR-002 | RULE-002, RULE-004 | FR-018–FR-019 | US-006 | AC-020–AC-021 |

## Open Questions

All clarification questions are resolved. Final numerical tuning is a release gate under SC-005.

## Constitutional Compliance

| Applicable principles | Affected areas | Planned verification | Unresolved concerns |
| --- | --- | --- | --- |
| I, VIII | Readable spell choice, resource and turn semantics, progression, single rewards, temporary defense | AC-011–AC-019 and representative playtests under SC-005 | Playtest and approve final values under SC-005. |
| II, III, XII | One source of definitions, constrained Protection, present-case validation, battle/menu ownership | AC-004, AC-012, AC-017 and developer review of state boundaries | Review ownership boundaries during design. |
| IV, V | Global authoring, validation and reference integrity, actionable feedback | AC-001–AC-007, AC-022 | Verify established feedback for spell outcomes. |
| VI, IX | Legacy state, archive safety, corrupted or invalid input, bounded MP | AC-003, AC-006, AC-008–AC-010, AC-022 | Verify the approved legacy fixtures on both platforms. |
| VII, X | Target platform parity, resource ownership, loading and cleanup | AC-018, AC-022 and menu responsiveness observation | Windows runtime and resource behavior require fixture verification. |
| XI | Independently verifiable increments with confirmed scope traceable | Story-specific acceptance and SC-001–SC-005 | Developer approval of release tuning is required before release. |

**Exception status** — No constitutional exception or data compatibility break is approved.
