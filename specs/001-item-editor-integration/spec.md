# Feature Specification: Integrate existing Item Editor into Game Data Editor

**Feature ID** — 001-item-editor-integration  
**Feature Branch** — `version0.7.0`  
**Target Game Version** — 0.7.0  
**Created** — 2026-12-24  
**Last Updated** — 2026-12-24  
**Status** — Functional clarification complete. Implementation is partial.

**Input** — Developer feature brief with the original active Azure DevOps story, approved archive decisions and the three-story delivery scope.

## Feature Overview

**Problem** — Item authoring has moved into the Game Data Editor. The game still reads a standalone item store, and the Map Editor can load several configured stores. An item edited in Game Data can therefore differ from the item shown by the map tools or used in play.

**Expected value** — A game creator maintains one set of global item definitions. A map creator references the same definitions the player encounters. Existing maps and saves remain usable through the transition.

**Actors** — Game creator, map creator, player, and developer responsible for migration and release verification.

## Clarifications

### Session 2026-12-24

- Q: When is legacy item data migrated and how does startup recover a missing archive? (Q-001) → A: Perform one development migration, validate the result and maintain it in source control. Normal startup requires a valid global archive. Recovery is deliberate and uses trusted data.
- Q: What texture authoring capability must the editor provide? (Q-002) → A: Restore independent management of multiple texture sheets, item sheet and tile selection, and icon previews. Block deletion or edits that would invalidate existing associations.
- Q: Which references must be checked before item deletion? (Q-003) → A: Check relevant authored project maps, including merchants, chests and other implemented item references. Block referenced deletions and identify the affected maps and entities. The game handles player save compatibility.
- Q: Which definitions govern items already in a saved game? (Q-004) → A: Resolve every owned or equipped item against current global definitions at load. Preserve player-specific ownership, slots and progression. Recalculate equipment-derived stats once from valid equipment.
- Q: What happens when an owned item definition is missing? (Q-004.1) → A: Keep a recoverable unavailable placeholder with the original ID and quantity. Load and resave ownership, suppress use and equipment bonuses, and resolve the item on a later load when the original definition returns.
- Q: Where must the Map Editor read global item definitions? (Q-005) → A: Use the fixed relative resource path `resources/gamedata/gameData.gdt`. Remove standalone item store selection and configuration. Preserve unrelated settings, monster tooling and existing map data.
- Q: How does Save behave after an external archive change? (Q-006) → A: The last successful save wins. A valid initialized session can overwrite an external change or recreate a deleted archive. Failed initialization cannot authorize a write. A failed save protects prior valid data and pending edits.
- Q: When is the legacy item store retired? (Q-007) → A: Freeze it after development migration. Keep it through independent consumer cutovers without fallback. Retire it from distributed resources after all three stories, parity, regression and legacy-free release checks pass.
- Q: How should creators avoid reusing item IDs that may still appear in existing player saves? (Q-013) → A: Retired-ID reservation and automatic restoration are deferred. The creator is responsible for choosing IDs that have not been used before and may remain in save data.
- Q: Which maps must the Game Data Editor successfully check before allowing an item deletion? (Q-008) → A: Check every `.map` file under `resources/maps/`, including historical copies. Block deletion if any check fails.
- Q: Which of an existing item’s fields should the Game Data Editor let you change after creation: its ID, its category, or neither? (Q-009) → A: Keep both the ID and category fixed after creation. Other supported fields remain editable.
- Q: What should players be able to do with an unavailable item while its definition is missing? (Q-010) → A: A player can discard a carried placeholder or move an equipped placeholder into a free inventory slot. The player cannot sell it.
- Q: Should an item chest remain claimable if the game fails to give the player its reward? (Q-012) → A: Keep it claimable if the definition is missing or the inventory is full. Mark it collected only when the player receives the item.
- Q: Should the Map Editor let you save an unrelated edit when the map already contains an item ID that no longer resolves? (Q-012) → A: Allow an otherwise valid unrelated save with a warning when the pre-existing unresolved reference remains unchanged. Reject new or changed unresolved references.
- Q: If Game Data is missing or invalid, should the Map Editor let you save edits that do not depend on item definitions? (Q-013) → A: Existing maps can be opened for inspection only. Valid Game Data is required to edit or save any map.

### Decision Log

| Confirmed decision | Rationale | Affected requirements |
| --- | --- | --- |
| Game Data Editor owns item and equipment authoring in the single `gameData.gdt` archive. The game and Map Editor consume the item definitions directly. | Each item has one authoritative definition across tools and play. | BR-001, BR-003, RULE-001, FR-001, FR-009, FR-013 |
| Load automatically and use File > Save. Independent New, Open, Save As, manual standalone import, and standalone export are superseded. | One global archive replaces independent item file management. Recurring export or synchronization is outside scope. | BR-001, FR-001, FR-006 |
| Retire the separate Item Editor after parity and regression verification. Decide legacy file retirement separately. | Executable removal and elimination of data dependencies have different evidence and gates. | FR-008, FR-019 |
| Keep monsters in their existing stores and tool. Reserve future global categories for separate features. | Limit the change to item definitions and their verified consumers. | RULE-006, FR-017 |
| Retain exactly three primary stories. US-001 is the active Azure DevOps story. US-002 and US-003 are proposed, each depending on the US-001 archive contract. | The two consumers can be delivered and validated independently. | DEP-001, DEP-002 |

## Business Objectives

- **BO-001** — Maintain all required item authoring workflows from one editor.
- **BO-002** — Keep authored items, maps, and player progress usable through the migration.
- **BO-003** — Give the game and Map Editor the same item definitions and retire duplicate active sources.

## Existing Behavior

### Evidence baseline

Read-only source, existing test, build, resource-path, and Git history inspection informed this baseline. Evidence labels below describe what is wired or asserted by tests. No applications, test suites, archive comparisons, or cross-platform builds were run.

| Area | Verified behavior and limits | Evidence |
| --- | --- | --- |
| Standalone Item Editor | The current root build includes Game Data Editor and has no standalone Item Editor target. Historical baseline is commit `5d4aebff570bbce96759bbed7e547447886e20c6`, immediately before rename `963ae55`. Its main form handled item CRUD, category grids, recent stores and Open/Save/Save As. There is no wired New action in that baseline. | [Current build](../../CMakeLists.txt). Historical `itemEditor/src/mainForm.cpp`, `mainForm.ui`, `manageTexturesForm.cpp` and `itemEditor.Controllers/src/manageItemController.cpp` at the pinned commit. |
| Editor startup and saves | Resource-relative paths are exactly `gamedata/gameData.gdt` and `items/itemstore.itm`. The editor loads an existing global archive, imports the legacy store and writes immediately when the global archive is absent, or writes an empty archive if both are absent. Therefore absence after deletion can also trigger import. Corrupt existing data takes the error path. The form reports a startup error and continues UI setup, so safe editing after a failure requires verification. Explicit Save has replacement-file protection, dirty tracking, and Save/Discard/Cancel on close. Initial creation uses a separate direct write path. | [Editor controller](../../gameDataEditor.Controllers/src/mainController.cpp) · [Editor form](../../gameDataEditor/src/mainForm.cpp) · [Persistence tests](../../gameDataEditor.Controllers/test/mainController_unittest.cpp) · [Close workflow tests](../../gameDataEditor/test/mainForm_unittest.cpp) |
| Data and identity | Both archives are tracked. The global model embeds the item store, which holds polymorphic item definitions and texture metadata. Current ID checks apply within the store. Edits can replace an ID and deletion operates on the store without checking external references. | [Global model](../../theWarrior.Models/include/gameData.hpp) · [Item store](../../theWarrior.Models/include/itemStore.hpp) · [Legacy storage](../../theWarrior.Storage/src/itemStoreStorage.cpp) · [Archive storage](../../theWarrior.Storage/src/gameDataStorage.cpp) · [Editor validation](../../gameDataEditor.Controllers/src/manageItemController.cpp) |
| Game | Runtime loads `items/itemstore.itm`. Merchant buy lists and chest rewards resolve IDs there. Selling reads the carried item and applies a merchant override where configured. Equipment swaps look up the old gear by ID in the current store. Explore and battle item use operate on carried definitions and currently implement Vitality healing. Inventory saves contain item objects and equipment saves contain values. Loading can retain old stats and prices while an equipment swap can substitute the current definition for returned gear. Texture previews can still depend on current resource metadata. | [Map mode](../../theWarrior.UI/src/gameMapMode.cpp) · [Shops](../../theWarrior.UI/src/glMerchantShop.cpp) · [Sales](../../theWarrior.UI/src/glSellItems.cpp) · [Inventory and equipment swaps](../../theWarrior.UI/src/glInventory.cpp) · [Battle item use](../../theWarrior.UI/src/glBattleWindow.cpp) · [Inventory archive](../../theWarrior.Models/include/inventory.hpp) · [Equipment archive](../../theWarrior.Models/include/playerEquipment.hpp) |
| Map Editor | Configured standalone stores supply merchant item selection and icon lookup. Open Chest accepts a typed item ID without an item-store lookup in that dialog. Merchant conversations name map-local inventories. Reward nodes and MustHaveItem conditions appear in the model or forms, but no reachable reward-item or item-gated runtime workflow was verified. | [Store loading](../../mapEditor.Controllers/src/mainController.cpp) · [Merchant selection](../../mapEditor/src/editMerchantInventoryForm.cpp) · [Icons](../../mapEditor.Controllers/src/itemIconProvider.cpp) · [Chest form](../../mapEditor/src/editTileActionOpenChestPropertiesForm.cpp) · [Conversation action form](../../mapEditor/src/editConversationActionForm.cpp) · [Trigger model](../../theWarrior.Models/include/mapTileTrigger.hpp) |
| Distribution | The game and both affected editors copy the repository resource tree to build output. The checked-in copies and the archives used by an installed or running application can differ. Ubuntu CI exists. The current startup code uses Linux-specific resource directory discovery. | [Game build](../../theWarrior/CMakeLists.txt) · [Game Data Editor build](../../gameDataEditor/CMakeLists.txt) · [Map Editor build](../../mapEditor/CMakeLists.txt) · [Architecture guide](../../docs/knowledge/architecture.md#architectural-considerations) |

Other context used in this assessment includes the [game design guide](../../docs/knowledge/game-design.md), [data ownership guide](../../docs/knowledge/data-ownership.md), [project instructions](../../AGENTS.md), and [constitution](../../.specify/memory/constitution.md).

### Functional parity assessment

Historical references use the pinned commit above. Status reflects inspection rather than an acceptance result.

| Capability | Former Item Editor | Current Game Data Editor | Expected behavior | Status | Evidence and remaining work |
| --- | --- | --- | --- | --- | --- |
| Create, select, edit | Add chooser, category grid, selected item edit | Equivalent entry points and category display | Manage ordinary items, weapons, armor and stats items | Implemented | Historical `mainForm.cpp`. [Current form](../../gameDataEditor/src/mainForm.cpp). Run AC-004 for all four types. |
| IDs, names, descriptions and prices | Available through item forms and category grids | Store-level duplicate checks, same core data fields and prices | Preserve fields, enforce uniqueness among current items, and keep ID and category fixed after creation. Creators avoid reusing IDs that may remain in player saves. | Partially implemented | [Item model](../../theWarrior.Models/include/item.hpp) · [Edit controller](../../gameDataEditor.Controllers/src/manageItemController.cpp). |
| Equipment and stats attributes | Slots, attack, defense, stat effect, gain, single-effect limit and duration | Corresponding forms and list fields | Retain values and their existing meaning. Additional gameplay effects require separate scope. | Implemented | [Current category mapping](../../gameDataEditor.Controllers/src/mainController.cpp) · [Stats validation](../../gameDataEditor.Controllers/src/manageStatsItemController.cpp). Verify save/reopen. |
| Delete and cancel | Yes/No/Cancel confirmation | Confirmation and shared store removal | Delete permitted items and preserve data on cancel | Partially implemented | Historical `mainForm.cpp`. [Current form](../../gameDataEditor/src/mainForm.cpp). Add the deletion guard for every `.map` file under `resources/maps/`. |
| Duplicate item or manage category definitions | No separate duplication or independent category-authoring workflow found | Categories derive from supported types present in the archive | Keep type selection and browsing. No additional category or duplication requirement. | Unverified as historical capabilities | Historical and current item-form routing. No delivery requirement inferred. |
| Per-item tile selection and icon preview | Texture picker and grid icons | Item texture picker and icon generation still present | Retain item texture name, tile index and rendered tile | Implemented | [Picker](../../gameDataEditor/src/texturePickerForm.cpp) · [Icon tests](../../gameDataEditor.Controllers/test/mainController_unittest.cpp). Validate real resources. |
| Texture metadata and multiple sheets | Manage Textures could add, edit and remove distinct entries | Manage texture adds the first record or replaces the first existing entry. The archive and picker can retain multiple entries. Replacement can change the texture name without rewriting item references. | Restore full multi-sheet authoring and protect existing associations. | Partially implemented | Historical `manageTexturesForm.cpp`. [Current texture handling](../../gameDataEditor.Controllers/src/mainController.cpp). AC-007 and AC-025. |
| Input validation | Type-specific forms applied existing model and input constraints | Similar forms and duplicate checks. Full validation of imported data and cross-file references is unverified. | Report invalid fields and protect existing item and archive data | Partially implemented | [Current controllers](../../gameDataEditor.Controllers/src/) · [Controller tests](../../gameDataEditor.Controllers/test/). AC-003, AC-005. |
| Independent files and recent stores | Open, recent stores, Save and Save As. No working New path found. | Automatic global path and File > Save | Use the approved single-file workflow | Intentionally retired | Historical `mainForm.ui`. [Current menu](../../gameDataEditor/src/mainForm.ui). OAC-004. |
| Global migration and establishment | No global archive workflow | Automatic import and direct initial write, including when absence follows deletion | Run one development migration and require the version-controlled archive at startup | Partially implemented | [Startup and import](../../gameDataEditor.Controllers/src/mainController.cpp). Separate migration from startup. Verify AC-002, AC-003 and AC-010. |
| Dirty state, save failure and close | File selection and explicit save. No equivalent dirty/close guard found in the historical form. | Dirty state and Save/Discard/Cancel. Tests cover failed save on close. | Persist accepted edits and keep recoverable changes on failure or cancellation | Implemented | [Unsaved changes tests](../../gameDataEditor/test/mainForm_unittest.cpp). Retain and revalidate. |

## Scope

- **In scope** — Item authoring parity, initial migration, global archive lifecycle, direct runtime and Map Editor consumption, compatible map and save interpretation, reference validation at affected boundaries, and retirement criteria.
- **Out of scope** — Independent item file workflows, recurring synchronization or export, content publishing pipelines, monster integration, unrelated save redesign, new gameplay mechanics or item types, magic, spells, status effects, quests, and unrelated tool redesign or defects.
- **Release boundary** — All three stories and release gates must pass for 0.7.0 to claim unified item authoring and consumption. Temporary development states are covered below.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - US-001 — Integrate existing Item Editor into Game Data Editor (Priority: P1)

**As a** game creator,  
**I want** to manage items and equipment within the Game Data Editor,  
**So that** I can maintain global item definitions from a single application.

**Why this priority** — Authoring and migration establish the contract needed by both consumers. **MoSCoW** — Must Have. **Azure DevOps** — Active, as supplied by the developer.

**Related requirements** — BR-001, BR-002, FR-001–FR-008, FR-018–FR-020, NFR-001–NFR-003. **Related rules** — RULE-001–RULE-004, RULE-007–RULE-008. **Dependencies** — DEP-001, DEP-003.

**Independent Test** — Validate the development migration against a preserved legacy fixture, then run the editor against the resulting global archive. Exercise item and texture management, deletion against authored-map fixtures, Save, and close behavior without either consumer cutover.

**Acceptance Scenarios**

1. **AC-001** — Existing archive wins. **Given** a valid global archive and a contradictory legacy store, **When** the editor starts, **Then** it displays the global definitions and later legacy edits do not change them. The menu offers the global Save workflow.
2. **AC-002** — Development migration preserves data. **Given** the supported legacy source and a baseline covering all four types and multiple sheets, **When** the developer runs the one-time migration and validates the result, **Then** the reopened global archive preserves IDs, categories, attributes, relationships, texture metadata, tile associations and meaning. The validated archive is maintained in source control and the legacy input is unchanged.
3. **AC-003** — Invalid archive diagnostics. **Given** unusable legacy input during the development migration or an unreadable, corrupt, unsupported or invalid global archive during startup, **When** the relevant load fails, **Then** the diagnostic identifies the resource and available cause. Files remain untouched and a session that failed initialization cannot save an empty or partial replacement.
4. **AC-004** — Item management parity. **Given** a valid loaded archive, **When** the creator lists, creates and edits each supported type, removes a permitted item, and saves and reopens, **Then** those changes persist with the expected fields, prices, effects, equipment slots and item icons. Cancelled changes are absent.
5. **AC-005** — Invalid edits. **Given** a duplicate ID, invalid typed value, or missing or invalid texture association required by the edited definition, **When** the creator submits it, **Then** the editor identifies the item and field and preserves the last accepted data. An existing item’s ID and category remain fixed when editing and after saving and reopening. Other supported fields can still be edited and saved.
6. **AC-006** — Save and close. **Given** a valid initialized session with edits, **When** the creator saves explicitly or on close, **Then** success persists the edits and clears the dirty state. A failed replacement preserves any prior valid archive and keeps pending edits available to retry. Discard closes without writing. Cancel keeps the session and pending changes. A clean session closes without a dirty prompt.
7. **AC-007** — Manage several texture sheets. **Given** a migrated archive with multiple sheets, **When** the creator adds and edits sheets independently, removes an unreferenced sheet, selects a sheet and tile for an item, previews its icon, then saves and reopens, **Then** the selected icon and all unchanged associations remain correct and permitted metadata changes persist.
25. **AC-025** — Protect referenced textures. **Given** one or more items using a texture sheet, **When** the creator tries to delete the sheet or edit it in a way that invalidates an existing item association, **Then** the editor rejects the change, identifies the affected item and texture references, and preserves the existing definitions and associations.
8. **AC-008** — Standalone editor retirement. **Given** the former workflow baseline, **When** release parity and regression evidence is reviewed, **Then** every retained historical capability has a passing result or an explicitly approved exception. The absence of the old executable and the retirement of the legacy file are assessed separately.
9. **AC-009** — Block deletion of map-referenced items. **Given** authored project maps with merchant entries or chests that reference an item, **When** the creator attempts to delete it, **Then** the item remains and the message identifies each affected map and referencing entity found. **Given** every `.map` file under `resources/maps/`, including historical copies, **When** the creator attempts deletion, **Then** deletion proceeds only if all checks succeed and no implemented reference exists. If a map cannot be checked, deletion is blocked and the diagnostic identifies the failed path and available cause. Player save data is not scanned, so creators are responsible for avoiding reuse of IDs that may still appear in existing saves.
10. **AC-010** — Mandatory archive at startup. **Given** the global archive is missing after migration, **When** the editor starts with or without a legacy file, **Then** it identifies the missing global archive, neither imports the legacy file nor creates an empty archive, and preserves existing files. After the developer deliberately restores valid trusted data, startup loads it normally.
23. **AC-023** — Last successful save wins. **Given** a session successfully loaded valid game data and the archive is then externally modified or deleted, **When** the creator saves valid in-memory data, **Then** successful Save writes that data without a conflict prompt and recreates the file if needed. A failed write preserves pending edits and the previous valid archive if one exists. AC-003 governs sessions that failed initialization.

### User Story 2 - US-002 — Load global item definitions from Game Data in the game runtime (Priority: P1)

**As a** game creator,  
**I want** the game to consume item definitions directly from Game Data,  
**So that** authored changes take effect in play from the approved source.

**Why this priority** — Item identity and values affect purchases, rewards, equipment and saved progress. **MoSCoW** — Must Have. **Azure DevOps** — Proposed.

**Related requirements** — BR-002, BR-003, FR-009–FR-012, FR-018–FR-019, FR-021, NFR-002–NFR-003. **Related rules** — RULE-001, RULE-002, RULE-004–RULE-007, RULE-009. **Dependencies** — DEP-002, DEP-003. US-003 is independent.

**Independent Test** — Use a valid global fixture with a different item price or stat from the legacy copy. Start a fresh game session, buy or collect the item and load a representative pre-cutover save. Repeat without the legacy file and with the invalid-archive fixtures. Load a save containing an unavailable item, save it again, and verify that restoring the original definition resolves it on a later load.

**Acceptance Scenarios**

11. **AC-011** — Global definitions drive play. **Given** matching IDs with deliberately different values in both stores, **When** a fresh session loads a map containing an authored merchant and item chest, **Then** merchant selections and newly granted items use the global definition, including the expected icon and price. The same results apply when the legacy store is absent. Existing merchant overrides still take precedence.
12. **AC-012** — Resolve existing saves from current Game Data. **Given** a compatible pre-cutover save with carried and equipped IDs whose definitions changed, **When** the player loads, **Then** the item properties used in inventory, equipment, effects, prices and appearance come from current definitions. Ownership, quantities, equipped references and slots, and permanent progression remain intact. Attack and defense reflect current valid gear exactly once across repeat load and save/load cycles. Map-specific price overrides still apply.
13. **AC-013** — Missing or invalid global source. **Given** a missing or invalid global archive in a fully migrated distribution, **When** the game initializes item-dependent play, **Then** it reports the resource failure and prevents use of invalid definitions. It does not load the legacy store as a substitute.
14. **AC-014** — Unavailable item and retryable chest reward. **Given** a merchant item whose ID does not resolve, **When** the player attempts to buy it, **Then** the game provides a diagnostic or player feedback and charges no gold. **Given** an unclaimed item chest with a missing definition or a full inventory, **When** delivery fails, **Then** the game gives no item or success message and the chest remains unclaimed, including after saving and loading. **When** the player retries with the original definition available and inventory space, **Then** the game grants the item and marks the chest collected. Further attempts grant no additional item.
15. **AC-015** — Valid item regression. **Given** equivalent standalone and global fixtures with supported items, **When** the same purchase, sale, chest, equip, inventory-use and battle-use scenarios are performed, **Then** prices, rewards, equipment changes and supported effects match the prior valid behavior. Monster encounters still use their separate monster store.
24. **AC-024** — Missing items survive and recover. **Given** a compatible save with missing carried and equipped item IDs, **When** the player loads, **Then** the game opens and visibly identifies unavailable items, preserves original IDs, quantities and equipped references, prevents normal use and applies no equipment bonuses for missing entries. **When** the player saves again and later reloads after the original definitions have been restored, **Then** the preserved IDs resolve to those definitions with ownership and quantities intact. **Given** unavailable holdings, **When** the player discards a carried placeholder, **Then** it leaves inventory and does not return on reload. Moving an equipped placeholder into a free inventory slot clears the equipment slot and preserves the ID and quantity. With no free slot, the placeholder stays equipped. An attempted sale leaves the placeholder and gold unchanged.

### User Story 3 - US-003 — Load global item definitions from Game Data in the Map Editor (Priority: P1)

**As a** map creator,  
**I want** the Map Editor to consume the global item definitions used by the game,  
**So that** I can author maps with item references that work in play.

**Why this priority** — A selectable legacy-only item can otherwise produce a broken map after the runtime cutover. **MoSCoW** — Must Have. **Azure DevOps** — Proposed.

**Related requirements** — BR-002, BR-003, FR-013–FR-019, NFR-002–NFR-003. **Related rules** — RULE-001, RULE-004, RULE-006–RULE-007. **Dependencies** — DEP-002, DEP-003. US-002 is independent.

**Independent Test** — Open a representative map with a merchant and chest using global IDs and keep an old configured store that disagrees. Edit, save and reopen the map, then repeat with the global archive unavailable and test recovery of an unresolved ID.

**Acceptance Scenarios**

16. **AC-016** — Merchant authoring. **Given** a readable global archive and a configured legacy store with conflicting content, **When** the creator selects a merchant item, **Then** choices and previews come from the global archive. Existing type restrictions and per-map price overrides persist through saving and reopening.
17. **AC-017** — Chest authoring. **Given** a chest with an item reward, **When** the creator enters or chooses its identifier, **Then** a valid global ID can be saved and reopened. An unresolved new or changed ID is rejected with the affected chest and ID identified. Gold and empty reward types require no item lookup.
18. **AC-018** — Existing maps and unresolved links. **Given** a pre-cutover map with valid IDs and a second map with a missing item, **When** the creator opens and reviews their merchant and chest references, **Then** valid IDs and overrides retain meaning, while the unresolved ID remains visible and repairable. **When** the creator saves an otherwise valid unrelated edit with the global archive loaded and leaves the unresolved reference unchanged, **Then** the editor warns about the reference and saves it unchanged. On reopening, the unrelated edit and original reference remain present. If the creator adds or changes an item reference to an unresolved ID, the editor rejects that change with a diagnostic. Existing conversation and trigger data round-trip without new semantics.
19. **AC-019** — Inspection without valid Game Data. **Given** the global archive is missing or invalid, **When** the creator opens a readable existing map, **Then** the editor reports the archive problem, allows inspection, and blocks all map editing and saving, including unrelated edits. The map file and its item references are preserved. **When** the creator restores a valid archive and opens the map with it loaded, **Then** normal editing and saving are available subject to applicable validation.
20. **AC-020** — Configuration transition. **Given** an old Map Editor profile with standalone item stores and unrelated preferences, **When** the editor starts, **Then** it resolves items automatically from the fixed `resources/gamedata/gameData.gdt` path and offers no standalone item-store configuration or alternate global archive selector. Unrelated preferences and monster-store configuration still work.

**Shared feature-level acceptance scenarios (US-001–US-003)**

21. **AC-021** — Cross-platform release gate. **Given** the validated migration result and candidate resource trees on Linux and Windows, **When** each application exercises its representative startup and item workflow without `itemstore.itm`, **Then** each uses the intended archive and textures and produces equivalent item outcomes across platforms. Final retirement also requires successful migration, parity, runtime and Map Editor regression checks for all three stories and confirmation that distributed resources have no legacy dependency.
22. **AC-022** — Consumer agreement. **Given** that a map and game session use the same global archive, **When** a map creator verifies a preview and a player encounters the corresponding item or loads an owned copy, **Then** identity, appearance and definition properties agree. Map-local price overrides still govern transactions where authored.

### Edge Cases

| ID | Trigger | Expected behavior or evidence | Requirements and rules | Story | Status |
| --- | --- | --- | --- | --- | --- |
| EC-001 | Missing global archive at normal startup | Diagnose the missing archive. Use deliberate recovery from trusted data without legacy reimport or empty creation. AC-010. | FR-001, FR-003, RULE-002 | US-001 | Confirmed |
| EC-002 | Valid empty global archive beside populated legacy data | Treat the valid empty archive as authoritative. Keep item lists empty and identify unresolved references as encountered. AC-001, AC-014, AC-018. | FR-001, FR-012, FR-015, RULE-002 | US-001, US-002, US-003 | Confirmed invariant |
| EC-003 | Repeated startup after import or changed legacy input | Preserve the valid global definitions. AC-001. | FR-001, FR-002, RULE-002 | US-001 | Confirmed |
| EC-004 | Corrupt, unreadable or unsupported archive, duplicate IDs or invalid imported fields | Protect existing files and report the validation or load failure. AC-003, AC-013, AC-019. Validate both sources with damaged fixtures. | FR-003, FR-010, FR-016, RULE-004 | All three | Defined for validation |
| EC-005 | Missing image, invalid tile or destructive texture edit | Diagnose the resource or item. Block edits that break an existing association. Keep independent valid sheets. AC-005, AC-007, AC-025. | FR-004, FR-005, RULE-003, RULE-004 | US-001 | Confirmed |
| EC-006 | Item deletion affects a map, or ID/category changes could redirect a link | Block deletion when any `.map` file under `resources/maps/` references the item or cannot be checked. Reject reassignment of retired IDs and preserve the ID and category of existing items. AC-005, AC-009, AC-018. | FR-004, FR-015, FR-020, RULE-003, RULE-004 | US-001, US-003 | Defined for validation |
| EC-007 | Permission failure or interrupted write | Keep the prior valid archive where present and preserve pending edits in a running session. An incomplete migration cannot become the validated source-controlled archive. AC-003, AC-006. | FR-002, FR-006, NFR-001, RULE-007 | US-001 | Confirmed |
| EC-008 | Cancel edit, close or deletion | Retain the last accepted data or pending session edits as applicable. AC-004, AC-006, AC-009. | FR-004, FR-007, RULE-003, RULE-007 | US-001 | Defined for validation |
| EC-009 | Existing save contains a changed or missing item definition | Resolve valid IDs against current Game Data and recalculate stats without duplicate bonuses. Retain missing ownership and equipped references in placeholders unless the player discards a carried placeholder or moves an equipped one into a free inventory slot. If the inventory is full, unequipping leaves the equipped placeholder in place. AC-012, AC-024. | FR-011, FR-021, RULE-005, RULE-009 | US-002 | Defined for current equipment effects. Q-011 is deferred. |
| EC-010 | Existing map has a dangling ID or obsolete item-store configuration | Warn when preserving an unchanged unresolved ID in an otherwise valid unrelated save. Reject new or changed unresolved references. Use the fixed global path after cutover. AC-018, AC-020. | FR-015, FR-017, RULE-004, RULE-006 | US-003 | Defined for validation. AC-019 covers inspection when the archive is unavailable. |
| EC-011 | External write or deletion during a valid initialized editor session | The next successful Save writes the session state and can overwrite the external change or recreate the archive. Failed saves preserve pending edits. AC-023. | FR-006, NFR-001, RULE-007–RULE-008 | US-001 | Confirmed |
| EC-012 | An item chest has a missing definition or the player’s inventory is full | Give no item and leave the chest unclaimed through save and load. A successful retry after repair or freeing inventory space grants the item once. AC-014. | FR-012, RULE-004 | US-002 | Confirmed |

## Requirements *(mandatory)*

### Business Requirements

| ID | Requirement | Supports |
| --- | --- | --- |
| BR-001 | The creator must be able to manage retained item and equipment capabilities in the Game Data Editor using the global archive workflow. | BO-001 |
| BR-002 | Existing item data, compatible maps and playable saves must remain usable through migration. | BO-002 |
| BR-003 | The game and Map Editor must obtain global item definitions directly from the same authoritative archive. | BO-003 |

### Business Rules

| ID | Rule | Supports |
| --- | --- | --- |
| RULE-001 | Game Data Editor owns global item definitions. The game and Map Editor consume them. Map-specific lists, prices and reward references belong to their map. | BR-001, BR-003 |
| RULE-002 | Run one validated development migration. Maintain the resulting global archive in source control and freeze the legacy source. A valid global archive, including an empty one, is authoritative. Migrated applications require it and never reimport, generate an empty replacement or fall back on startup. | BR-002, BR-003 |
| RULE-003 | Each global item ID must be unique. The ID and category are fixed after creation. Migration preserves identity and meaning. A retired item ID remains reserved for its original item and may be used to restore that item. The editor blocks item deletion when any `.map` file under `resources/maps/`, including a historical copy, references the item or cannot be checked and blocks any texture edit or deletion that would invalidate existing item-to-texture associations. | BR-001, BR-002 |
| RULE-004 | Affected workflows must validate definitions and references before use. Existing references must not silently resolve to a different item. An item chest is marked collected only after successful delivery. | BR-002, BR-003 |
| RULE-005 | Current global definitions govern the properties of all owned and newly acquired items. Saves preserve player ownership, quantities, equipped references and slots, and permanent progression. Approved map-local price overrides still apply. | BR-002 |
| RULE-006 | Monster authoring, encounter definitions and monster stores remain separate from global item data. | BR-003 |
| RULE-007 | Failed or cancelled changes must protect the last valid stored data. The editor must report a write failure and keep accepted unsaved changes available while the session remains open. | BR-001, BR-002 |
| RULE-008 | The last successful editor Save wins. A valid initialized session may overwrite changes made externally after load or recreate an externally deleted archive. Failed initialization cannot authorize a Save. | BR-001, BR-002 |
| RULE-009 | Missing saved definitions remain recoverable holdings identified by their original ID and quantity. Unavailable holdings grant no item use or equipment bonuses and cannot be sold. Players may discard carried placeholders or move equipped placeholders into a free inventory slot. A retained placeholder may resolve only to the original item when that definition returns. | BR-002 |

### Functional Requirements

Requirements below describe the agreed outcomes and safeguards derived from the constitution. Proposed details and acceptance branches explicitly identified as pending require developer confirmation.

| ID | Requirement | Supports |
| --- | --- | --- |
| FR-001 | The Game Data Editor MUST open the mandatory global archive automatically on startup. A missing archive MUST be reported and MUST NOT trigger import or empty archive creation. | BR-001, BR-003, RULE-001, RULE-002 |
| FR-002 | Before cutover, the developer MUST perform one legacy migration preserving IDs, categories, attributes, relationships, textures, tile associations and meaning, validate the result, maintain the archive in source control, and retain the unchanged legacy input through transition. | BR-002, RULE-002, RULE-003, RULE-007 |
| FR-003 | Failed startup or migration MUST identify an unavailable, unreadable, corrupt, unsupported or invalid archive with an actionable diagnostic. Failed initialization MUST prevent persistence from that session. The developer recovers deliberately using trusted data. | BR-001, BR-002, RULE-004, RULE-007 |
| FR-004 | The creator MUST be able to browse by supported type, select, create, edit and delete permitted items. The editor MUST keep an existing item’s ID and category fixed. Forms allow changes to other supported fields, identify invalid input and reject duplicate IDs or assignment of retired IDs to different items. The editor permits restoration of the original item under its reserved ID. FR-020 governs deletion. | BR-001, BR-002, RULE-003, RULE-004 |
| FR-005 | The editor MUST support adding, editing and independently managing multiple texture sheets, removing unreferenced sheets, selecting a sheet and tile for each item, and previewing the icon. It MUST block deletion or edits that would invalidate an existing association and identify the affected references. | BR-001, BR-002, RULE-003, RULE-004 |
| FR-006 | File > Save MUST write the current valid in-memory data from a successfully initialized session. It can overwrite external changes or recreate an externally deleted archive under RULE-008. On failure the editor MUST report the error, protect the previous valid archive where present and retain pending changes. | BR-001, BR-002, RULE-001, RULE-007, RULE-008 |
| FR-007 | The editor MUST distinguish clean and dirty state and offer Save, Discard and Cancel on dirty close. A failed save on close MUST leave the session available for correction or retry. | BR-001, RULE-007 |
| FR-008 | The release MUST verify all retained standalone Item Editor capabilities against the historical baseline before considering application retirement complete. Superseded operations are excluded from parity. | BR-001, BR-002 |
| FR-009 | The migrated game MUST use current global definitions for every owned, equipped and newly acquired item, including name, description, category, attack, defense, equipment attributes, item effects, appearance and default prices. | BR-003, RULE-001, RULE-005 |
| FR-010 | When the required archive fails to load or validate, the migrated game MUST provide a controlled diagnostic and prevent use of invalid definitions. The migrated game has no legacy fallback during transition or after release. | BR-002, BR-003, RULE-002, RULE-004 |
| FR-011 | The game MUST load compatible existing saves by resolving saved item IDs through the current global archive and preserving ownership, quantities, equipped references and slots, progression and other legitimate player-specific state. At load, it MUST recalculate PlayerStats from permanent player values and current valid equipment, counting bonuses once and excluding invalid or missing definitions. Repeated save/load cycles MUST yield the same derived stats given the same valid equipment and player state. | BR-002, RULE-005, RULE-009 |
| FR-012 | The game MUST preserve valid item-backed interactions and prevent invalid item references from producing invalid rewards or transactions. Existing map-specific overrides MUST still apply. An item chest MUST remain claimable if its definition is unavailable or the inventory is full. The game MUST record the claim only after the player receives the item and MUST prevent repeat collection after that success. | BR-002, BR-003, RULE-004, RULE-005 |
| FR-013 | The Map Editor MUST read global definitions directly for item-backed authoring and previews, including merchant selection. | BR-003, RULE-001 |
| FR-014 | The Map Editor MUST validate created or changed chest item IDs against the global store and identify an unresolved ID before accepting the edit. Existing Gold and Nothing choices remain available. | BR-002, BR-003, RULE-004 |
| FR-015 | Opening and saving compatible existing maps MUST preserve item IDs, price overrides and serialized conversation and trigger data. With the global archive loaded, the Map Editor MUST warn about an unchanged pre-existing unresolved item reference and allow an otherwise valid unrelated edit to be saved with that reference preserved. It MUST reject new or changed item references that do not resolve. | BR-002, RULE-004 |
| FR-016 | When the global archive is unavailable or invalid, the Map Editor MUST report the failure and allow readable existing maps to be opened for inspection only. It MUST block all map editing and saving until valid Game Data is loaded and preserve the existing map files and item references. | BR-002, BR-003, RULE-004 |
| FR-017 | The migrated Map Editor MUST automatically load `resources/gamedata/gameData.gdt` from the standard relative resource location. Remove standalone item-store selection and configuration. No independent item archive selector or configurable item-store path is required. Preserve unrelated editor settings and monster-store functionality. | BR-002, BR-003, RULE-001, RULE-006 |
| FR-018 | For a map and game session using the same archive snapshot, authoring and play MUST resolve the same global definitions for the same IDs. Preserve map-local price overrides and player-specific state. | BR-003, RULE-001, RULE-005 |
| FR-019 | Freeze the legacy item store after migration and retain it through transition. Migrated consumers MUST use the global archive exclusively. After validation of all three stories, migration, parity, consumer regressions and a distribution without the legacy file, retire the distributed file, obsolete migration logic and old consumer dependencies. Retain shared archive functionality and preserve the legacy history in Git. | BR-002, BR-003, RULE-002 |
| FR-020 | Before deleting an item, the Game Data Editor MUST check every `.map` file recursively under `resources/maps/`, including historical copies, for implemented item references such as merchant entries and item chests. It MUST block deletion if any reference exists or if map discovery or any map check fails. Diagnostics MUST identify affected maps and referencing entities or the path and available cause of a failed check. Deletion can proceed when the complete check succeeds and finds no references. Player saves are excluded. | BR-002, RULE-003, RULE-004 |
| FR-021 | When a compatible save contains an unresolved ID, the game MUST load it with an identifiable unavailable placeholder preserving the original ID, owned quantity and equipped reference where applicable. It MUST prevent normal use and equipment bonuses, persist unresolved ownership on a subsequent save and resolve the same item on a later load when its original definition returns. The game MUST allow discarding a carried placeholder and moving an equipped placeholder into a free inventory slot without losing its ID or quantity. If no slot is free, the equipped placeholder remains in place. Unavailable items cannot be sold. | BR-002, RULE-005, RULE-009 |

### Non-Functional Requirements

| ID | Requirement | Supports |
| --- | --- | --- |
| NFR-001 | Following an induced save failure, the previous valid archive, when present, must reopen with its prior definitions and pending changes must remain in the running session. A failed development migration must not be accepted as the validated archive. Under last-successful-save behavior, external change detection, locking and concurrent editing protection are outside scope. | BR-001, BR-002, RULE-007, RULE-008 |
| NFR-002 | Given equivalent resource trees, affected workflows must resolve the intended case-sensitive filenames and deliver equivalent item outcomes on Linux and Windows. | BR-002, BR-003 |
| NFR-003 | Diagnostics at changed loading and authoring boundaries must identify the affected archive or item/reference and the cause when available so a creator can locate the problem. | BR-001–BR-003, RULE-004 |

### Key Entities *(include if feature involves data)*

| Entity | Scope, owner and lifecycle |
| --- | --- |
| Global game data archive | Authoritative persisted definitions owned by Game Data Editor. Consumers read the corresponding resource snapshot. |
| Item definition | Stable global identity, type, name, description, prices, appearance and type-specific fields. Weapon and armor definitions include slot and stat changes. Stats items include effect metadata. |
| Legacy item store | Frozen development migration input after the validated archive is produced. During transition only pre-cutover consumers may still read it. Retire the distributed copy after the release gates. |
| Texture metadata and image | Metadata records image filename, identity and layout. Images are separate resources. A definition links to a texture and tile. Map-specific images remain scoped to their map. |
| Map item reference | Map-owned ID for a merchant entry or chest, optionally accompanied by map-local pricing. A conversation can reference the merchant list by name. |
| Carried and equipped items | Player-owned IDs, quantities and slot assignments. Compatible save payloads may include old item attributes. On load, the game uses the IDs to resolve current definitions and retains unresolved ownership as unavailable placeholders. |

## Gameplay and Balancing Considerations

Game Data changes to properties, prices, effects and equipment bonuses apply to existing holdings when a save loads. Valid equipped items contribute current attack and defense bonuses once. Permanent progression and map-local price overrides continue to govern their own values. An unavailable item cannot be used and missing equipment supplies no bonuses.

[PlayerStats](../../theWarrior.Models/src/player.cpp) currently derives attack and defense by adding equipped bonuses to stored base values. It reports current and maximum health from player state, and equipment provides no maximum-health modifier in the verified model. No health adjustment is implied by current attack and defense recalculation. Q-011 is deferred to a future feature that changes a resource maximum.

## Existing System Impact Analysis

| System | Current behavior or baseline reference | Expected impact | Impact level | Regression considerations |
| --- | --- | --- | --- | --- |
| Inventory, equipment, combat and character display | Carried and equipped objects are stored. Swap and appearance can consult current definitions. | New and existing holdings use current definitions. Missing definitions preserve unavailable holdings and contribute no equipment bonuses. Players can discard carried placeholders or move equipped placeholders into a free inventory slot. | High | Compare stats, healing, turn behavior, equipped references, quantities and icons after changes, removed definitions and repeated saves. AC-012, AC-015, AC-024. |
| Merchants and economy | Maps hold item IDs, overrides and shop names. Buy lookup uses the live store. Sale prices may come from carried items. | Resolved owned items use current default values and map overrides remain effective. Unavailable placeholders cannot be sold. | High | Buy and sell resolved items with defaults and explicit overrides. Test insufficient gold and full inventory on valid paths. AC-011, AC-012, AC-014, AC-015. |
| Chests and map interaction | An item reward resolves an ID. Existing handling can mark a chest collected after a failed grant. | Record an item chest as collected only after successful delivery. | High | Test valid item and gold chests. Retry an item chest after restoring a missing definition or freeing inventory space and verify one grant, including when saving and loading between attempts. AC-014. |
| NPC conversation and triggers | Merchant conversations use map-local names. Reward-item and MustHaveItem execution were not verified. | Preserve serialized data and existing merchant paths. | Medium | Round-trip existing maps containing these records. No new reward effect or trigger evaluation is in scope. |
| Save and load | Save payload embeds carried and equipped values alongside world state. | Legacy payloads provide item IDs and player-specific state for current definition resolution. Unknown holdings remain recoverable after a resave. | High | Load and resave a pre-cutover fixture with changed and removed definitions, then restore original definitions and reload. Verify player and world progression. AC-012, AC-024. |
| Encounters and monster content | Separate store and map-local monster references. | Separate ownership continues. | Low | Exercise Map Editor monster selection and an existing encounter during cross-application regression. |

## Editor Impact Analysis

| Tool and responsibility | Authoring change | Validation and reference integrity | Ownership and editor dependencies |
| --- | --- | --- | --- |
| Game Data Editor | Load the mandatory archive, author multiple texture sheets, manage items and save valid session data. Development migration is a separate one-time activity. | Validate IDs, fields and texture links. Check relevant authored project maps before item deletion and block it when references exist. | Global author and writer. Player save files are outside editor validation. |
| Map Editor | Automatically use `resources/gamedata/gameData.gdt` for merchant selection, previews and chest ID validation. Remove standalone store selection and configuration. | Validate new or changed IDs. When the archive fails to load or validate, preserve existing maps and allow inspection only. Type filters and price overrides stay map-local. | Read-only definition consumer and map author. Monster stores and unrelated settings retain their existing configuration. |
| Monster Editor | Keep existing workflow. | Existing checks remain within the monster tool and its consumers. | Continues to own monster-store authoring. |
| Former Item Editor | Already absent from current build. Confirm functional retirement by parity evidence. | Replay historical kept workflows on the successor. | Historical baseline only. |

### Reference integrity assessment

- **Within the archive** — Validate item IDs, types, entered values, texture names and tile bounds. Reject texture deletion or modifications that would leave an existing item without its valid sheet or tile. Identify the affected references.
- **Authored project maps** — Item deletion checks every `.map` file under `resources/maps/`, including historical copies, for implemented references such as merchant entries and chest item rewards. A failed scan or map check blocks deletion and identifies the failure. A merchant conversation uses a map-local list name. Preserve model-only fields but do not infer new runtime behavior. An otherwise valid unrelated edit can be saved with a warning while an unchanged pre-existing unresolved item reference remains in the map.
- **Player saves** — The game retains ownership through placeholders and resolves definitions at load. The editor does not inspect player saves before deletion. Retired IDs stay reserved so an unavailable holding resolves only when its original definition returns.

## Data and Backward Compatibility

| Data or reference | Compatibility expectation and defaults | Migration or break | Verification |
| --- | --- | --- | --- |
| `resources/items/itemstore.itm` | Preserve supported types, IDs, attributes, textures and meaning. Older item versions use an empty description and zero prices for fields absent from their format. | One development migration, then frozen through consumer transition. Invalid input produces a diagnostic and stays untouched. | Supported older archive, all four item types with multiple textures, and corrupt, unsupported and duplicate-ID fixtures. AC-002, AC-003. |
| `resources/gamedata/gameData.gdt` | Maintain the validated result under source control and require the exact resource path and case. A valid empty archive stays authoritative. | Normal startup does not import or create an empty replacement. Recovery from missing or invalid data uses trusted data restored deliberately. | Conflicting legacy input, absent and corrupt global archives, external deletion during an initialized session, and trusted recovery. AC-001–AC-003, AC-010, AC-023. |
| Textures | Preserve names, filenames, layout, tile indices and links. Manage all sheets independently and block removal or edits that would invalidate existing item associations. | Images remain external resources. | Legacy fixture with two sheets and distinct tiles. Validate add, edit, safe removal, linked removal rejection and icon previews. AC-007, AC-025. |
| Maps and item associations | Chest and merchant IDs and price overrides survive. Map-local shop names and existing scripted data retain their meaning. | No map format migration is required by this feature. A legacy-only ID needs an explicit content decision and repair before release. | Representative old shop and item/gold chests. Include unresolved ID and map with conversation or trigger data. |
| Existing player saves | Retain ownership, quantities, slots, equipped IDs, progression and other player state. Extract IDs from embedded legacy Inventory item objects and PlayerEquipment values. Use current definitions for item properties and recalculate valid bonuses. Unresolved IDs must survive resaving and recover when the original definition returns. | Existing archive readers must keep compatible payloads usable. The required migration maps embedded legacy IDs to the new load semantics. Persistence design may retain compatible representations or add an approved versioned migration. This brief prescribes no new save format. | Legacy saves with changed attributes or missing definitions, exact bonuses across repeated saves and loads, and recovery after definition restoration. [Player archive](../../theWarrior.Models/include/player.hpp) · [Inventory archive](../../theWarrior.Models/include/inventory.hpp) · [Equipment archive](../../theWarrior.Models/include/playerEquipment.hpp) · [Game state](../../theWarrior.Models/include/gameState.hpp) |
| Editor configuration | Resolve `resources/gamedata/gameData.gdt` automatically. Preserve unrelated settings and configured monster stores. | Retire the standalone item-store selection and configuration behavior after cutover. | Old config with conflicting stores and a valid monster store. Missing or invalid archive fixtures allow map inspection only and preserve map files and item references. AC-019, AC-020. |
| Distribution | Ship the global archive and its referenced images. Retain the frozen legacy input while pre-cutover consumers still need it. | Neither migrated consumer falls back. Remove the legacy file and obsolete migration and consumption paths after all three stories and release gates pass. | Linux and Windows distribution checks and regression runs without the legacy file. AC-021, AC-022. |

### Retirement gates

1. **Standalone application** — Verify historical parity and regressions for US-001 with approved file-workflow exclusions and any explicit texture exception. Repository build removal has already occurred.
2. **Runtime dependency** — Pass US-002 with a valid global archive and absent legacy store. Verify a controlled failure if the global archive is unavailable.
3. **Map Editor dependency** — Pass US-003 with absent legacy store and outdated legacy configuration. Verify merchant and chest editing plus monster-store continuity.
4. **Distributed legacy file and old loading paths** — Require all three stories accepted, validated initial migration, retained capability parity, successful runtime and Map Editor regressions, verification with the legacy file absent, and confirmation that distribution has no remaining dependency. Retire obsolete migration logic and standalone consumption paths at that gate. Preserve shared serialization used by Game Data and historical inputs in Git.

## Architectural Considerations

### Current data flow

```mermaid
flowchart LR
    Legacy["Standalone item stores"]
    GDE["Game Data Editor"]
    Global["gameData.gdt"]
    Game["Game"]
    Maps["Map Editor"]
    Legacy -->|itemstore.itm seeds missing archive| GDE
    GDE -->|reads and writes| Global
    Legacy -->|itemstore.itm| Game
    Legacy -->|configured stores| Maps
```

### Approved target data flow

```mermaid
flowchart LR
    Legacy["Legacy itemstore.itm"]
    GDE["Game Data Editor"]
    Global["gameData.gdt"]
    MapEditor["Map Editor"]
    Game["Game"]
    Maps["Map files with item IDs"]
    Saves["Saved player item state"]
    Legacy -.->|one-time development migration| Global
    GDE -->|writes definitions| Global
    Global -->|loads for editing| GDE
    Global -->|global item definitions| Game
    Global -->|global item definitions| MapEditor
    MapEditor -->|authors map references| Maps
    Maps -->|references and overrides| Game
    Game -->|persists inventory and equipment| Saves
    Saves -->|restores ownership and item IDs| Game
```

The shared model and storage already represent items within the global archive. The integration risk is at the application boundaries that select, validate, and publish in-session content. Keep an explicit lifetime for the loaded definition snapshot and separate it from player state and image resources. Startup verification should confirm that all applications resolve the intended staged resources and handle case and permissions consistently across Linux and Windows. Fresh sessions are the assumed verification boundary. Hot reload and a new content pipeline are outside scope.

### Transitional implementation states

| State | Viability | Restrictions and release implications |
| --- | --- | --- |
| 1. Game Data Editor migrated, both consumers legacy | Viable for independent US-001 verification. | Global edits can exist without appearing in either consumer. Keep an equivalent fixture for cross-application tests and retain legacy resources. This state cannot demonstrate unified release behavior. |
| 2. Editor and runtime migrated, Map Editor legacy | Viable for independent US-002 validation. | Old map-tool selections can reference items absent from Game Data. Pair the archive and map fixtures and avoid publishing maps with new or changed IDs from a mismatched store. |
| 3. Editor and Map Editor migrated, runtime legacy | Viable for independent US-003 validation. | Maps can reference global-only IDs the runtime cannot resolve yet. Use common-ID fixtures for play regression and avoid shipping newly divergent definitions or maps. |
| 4. All applications migrated | Release candidate once parity, compatibility, diagnostics and platform checks pass. | Verify one snapshot across the three applications. Retain the legacy file until its distinct distribution gate passes. |

**Delivery sequence** — Complete and validate the one-time migration, then freeze the legacy item store. All subsequent item authoring uses Game Data Editor. Each migrated consumer reads only the global archive, and US-002 and US-003 can be validated independently against the same archive contract. During intermediate development states, use fixtures with intentionally matched IDs and values for cross-application regression. Run end-to-end parity and distribution checks after both cutovers.

## Dependencies and Risks

| ID | Description | Related |
| --- | --- | --- |
| DEP-001 | Existing Game Data Editor shell and legacy baseline are available for independent parity assessment. | US-001, FR-004–FR-008 |
| DEP-002 | US-001 establishes the readable archive, identity rules and migration outcomes. Each consumer can use the contract independently. | US-002, US-003, FR-009, FR-013 |
| DEP-003 | Representative legal project fixtures, including versioned archives, maps, saves and external textures, must be available for acceptance on both platforms. | All stories, NFR-001–NFR-003 |
| RISK-001 | **Likely during development, high impact.** The frozen legacy store and current Game Data can diverge during transition. Use separate transition fixtures and verify a single source in the final integrated run. | FR-018, FR-019 |
| RISK-002 | **Possible, high impact.** An incomplete or stale archive can misdirect recovery. Validate the migration output before treating it as authoritative. Startup reports failures and requires deliberate restoration from trusted data. | FR-001–FR-003, NFR-001 |
| RISK-003 | **Possible, high impact.** Item or texture edits can invalidate maps. Guard referenced deletions and texture edits, verify retired ID reservations, and exercise mixed-version saves. | FR-004, FR-005, FR-011, FR-015, FR-020–FR-021 |
| RISK-004 | **Possible, high impact.** Linux-specific lookup, case mismatches, stale resource copies or permissions can load the wrong archive or block startup. Validate the fixed resource path in distributed trees on both platforms. | NFR-002, FR-017–FR-018 |
| RISK-005 | **Accepted single-developer risk.** The last successful Save may overwrite an external change. Successful initialization is required and save failure protection remains in force. | FR-006, NFR-001, RULE-008, AC-023 |

### Potential backlog outside this feature

| Candidate | Classification and priority suggestion | Evidence and consequence |
| --- | --- | --- |
| Use the correct chest tile key for non-interaction triggers | Existing exploration defect, medium | [Chest handling](../../theWarrior.UI/src/gameMapMode.cpp) defaults non-interaction calls to the origin. Failed item delivery and claim retry are already covered by FR-012. |
| Complete independently requested conversation reward and item-condition semantics | Existing incomplete gameplay, priority subject to design | [Conversation and trigger runtime](../../theWarrior.UI/src/gameMapMode.cpp) does not establish executable item reward or item-gating behavior. No additional story is proposed here. |
| Improve portability of executable discovery across all applications | Existing platform concern, medium | [Architecture platform note](../../docs/knowledge/architecture.md#architectural-considerations). This specification requires equivalent item workflows on both platforms. Broader resource-discovery refactoring remains separate. |

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001** — All four supported item types pass create, edit, save and reopen on representative fixtures. Every retained historical capability has passing evidence or a developer-approved exception. **Supports** — BO-001, FR-004–FR-008, AC-004–AC-008.
- **SC-002** — Every ID, type-specific field, price and texture association in the agreed migration fixture matches after reopening, and a conflicting legacy copy produces zero changes to an existing valid global archive. **Supports** — BO-002, FR-001–FR-003, AC-001–AC-003.
- **SC-003** — Each agreed pre-cutover map and save opens while preserving authored references and ownership. Current definitions determine loaded item properties and equipment-derived stats. Missing IDs remain recoverable through save and reload, and repeating a load with equivalent data gives identical derived stats. **Supports** — BO-002, FR-011, FR-015, FR-021, AC-012, AC-018, AC-024.
- **SC-004** — Both consumers pass valid item workflows with the legacy file absent. A matching archive and map produce matching item definitions and previews across tools and the game. Map-local price overrides are retained. **Supports** — BO-003, FR-009, FR-013, FR-018, FR-019, AC-011, AC-016, AC-020–AC-022.
- **SC-005** — Missing, invalid and failed-save fixtures produce the specified feedback and zero silent loss of previously valid item data in the affected workflows on the two supported platforms. **Supports** — BO-002, NFR-001–NFR-003, AC-003, AC-006, AC-013–AC-014, AC-019, AC-021.

## Assumptions

- **Verification scope** — Controlled resource trees and fresh sessions are used to show archive precedence and consumer agreement. An archive updated after session start is outside the assumed refresh boundary.
- **Constraints** — Project targets Linux and Windows. File case is significant in validation. The 0.7.0 architecture, existing game mechanics, and three story boundary come from the supplied decisions. No exception or intentional data-format break has been approved.
- **Historical evidence limit** — The pinned pre-rename revision is the available parity baseline. The original work item and status are supplied by the developer. The OAC identifiers are local traceability labels, not Azure DevOps IDs.

## Requirements Traceability

| Business objectives | Business requirements | Business rules | Functional and non-functional requirements | User stories | Acceptance criteria |
| --- | --- | --- | --- | --- | --- |
| BO-001, BO-002 | BR-001, BR-002 | RULE-001–RULE-004, RULE-007 | FR-001–FR-003, NFR-001, NFR-003 | US-001 | AC-001–AC-003, AC-010 |
| BO-001, BO-002 | BR-001, BR-002 | RULE-003, RULE-004, RULE-007 | FR-004–FR-008, NFR-001, NFR-003 | US-001 | AC-004–AC-009 |
| BO-002, BO-003 | BR-002, BR-003 | RULE-001, RULE-002, RULE-004–RULE-006 | FR-009–FR-012, NFR-003 | US-002 | AC-011–AC-015 |
| BO-002, BO-003 | BR-002, BR-003 | RULE-001, RULE-004, RULE-006 | FR-013–FR-017, NFR-003 | US-003 | AC-016, AC-017, AC-018, AC-019, AC-020 |
| BO-002, BO-003 | BR-002, BR-003 | RULE-001, RULE-002, RULE-005, RULE-006 | FR-018–FR-019, NFR-002 | US-001, US-002, US-003 | AC-008, AC-011, AC-020–AC-022 |
| BO-001, BO-002 | BR-001, BR-002 | RULE-003, RULE-004, RULE-007, RULE-008 | FR-004–FR-006, FR-020, NFR-001 | US-001 | AC-007, AC-009, AC-023, AC-025 |
| BO-002, BO-003 | BR-002, BR-003 | RULE-005, RULE-009 | FR-009, FR-011, FR-021 | US-002 | AC-012, AC-024 |

### Original acceptance criteria reconciliation

| Original criterion | Original intent | Disposition | Rationale | Replacement requirements | User stories | Acceptance criteria |
| --- | --- | --- | --- | --- | --- | --- |
| OAC-001 | Keep all existing Item Editor capabilities | Refined | Keep functional authoring parity within the single archive workflow. | FR-004–FR-008, FR-020 | US-001 | AC-004–AC-009, AC-023, AC-025 |
| OAC-002 | Open and save existing item files without data or meaning loss | Refined | Preserve data and semantics through migration and global reopening. Independent legacy file editing is superseded. | FR-001–FR-003, FR-005–FR-006 | US-001 | AC-001–AC-003, AC-006–AC-007, AC-010 |
| OAC-003 | Create and edit all supported types as before | Retained | Item and type-specific authoring remains part of parity. An existing item’s ID and category are fixed by the approved identity policy. | FR-004–FR-005 | US-001 | AC-004–AC-005, AC-007 |
| OAC-004 | Preserve independent New/Open/Save/Save As | Superseded | Automatic load and global File > Save replace independent file management. | FR-001, FR-002, FR-006–FR-007 | US-001 | AC-001–AC-002, AC-006 |
| OAC-005 | Keep runtime item loading compatible | Refined and redistributed | Migrate to current definitions while preserving ownership, progression and recoverable missing holdings. | FR-009–FR-012, FR-018–FR-019, FR-021 | US-002 | AC-011–AC-015, AC-021–AC-022, AC-024 |
| OAC-006 | Retire standalone editor after parity and regression | Retained and refined | Require parity evidence for application retirement. Assess legacy file removal separately. | FR-008, FR-019, NFR-002 | US-001, US-002, US-003 | AC-008, AC-011, AC-020–AC-021 |

## Open Questions

All in-scope functional questions are resolved in the clarification log.

- **Q-011 — Deferred.** Current equipment changes attack and defense. An adjustment policy for current resource values becomes relevant when a feature causes equipment to change a resource maximum. This decision is outside the current feature's acceptance scope. **Related** — FR-011, AC-012, US-002.


## Constitutional Compliance

| Applicable principles | Affected areas | Planned verification | Unresolved concerns |
| --- | --- | --- | --- |
| I, VIII | Item updates apply to existing holdings, availability feedback, current equipment stats and shop overrides | AC-011–AC-015, AC-024 with mixed-version saves and repeated stat recalculation | Q-011 is outside the current feature scope. |
| II, III, IV, V, XII | One writer, one archive, complete validation of project maps under `resources/maps/`, multi-texture reference protection and single-developer save semantics | AC-004–AC-009, AC-016–AC-023 and AC-025 | External overwrites are an accepted risk under RULE-008. |
| VI, IX | Development migration, mandatory startup, legacy-save resolution and recoverable missing holdings | AC-001–AC-003, AC-006, AC-010–AC-014, AC-018–AC-021, AC-023–AC-024. Compare archived identities, player values and repeated load results. | Save format choice awaits technical design. |
| VII, X | Fixed resource path, consistent definition snapshots, texture lifetime and target platform equivalence | AC-019–AC-022 on Linux and Windows with exact resource names | RISK-004. Windows startup behavior remains unverified. |
| XI | Three independently verifiable increments, release gates and acceptance traceability | Story-specific independent tests, shared release acceptance and complete OAC and requirements mapping | Q-011 is deferred until equipment can change a resource maximum. |

No constitutional exception or data compatibility break has been approved.
