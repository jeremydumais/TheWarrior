<!--
Sync Impact Report
- Version change: unratified scaffold → 1.0.0 (initial constitution).
- Principles added: I. Player Experience First, II. Simplicity and Maintainability,
  III. Clear Architectural Responsibilities, IV. Data-Driven Game Design,
  V. Editor-Driven Content Creation, VI. Backward Compatibility,
  VII. Cross-Platform Compatibility, VIII. Consistent Game Mechanics,
  IX. Reliability and Testability, X. Performance and Resource Management,
  XI. Incremental and Specification-Driven Development, XII. Sustainable Development.
- Sections added: Core Principles, Applicability, Compliance Review, Governance.
- Sections removed: none. The scaffold placeholders and examples were replaced.
- Template sync: plan already derives its Constitution Check from this file.
  Spec and checklist templates can carry the required review through existing sections.
  Tasks template updated to make test-first sequencing conditional on explicit selection.
- Adoption observations (informational and outside the permanent principles):
  - III and IX: theWarrior.UI/src/glBattleWindow.cpp owns attack and item workflows
    alongside rendering, animation, and audio. Some combat rules depend on a UI context.
  - IV and V: gameDataEditor.Controllers/src/mainController.cpp delegates global item
    deletion to the item store without checking map references. The runtime shop in
    theWarrior.UI/src/glMerchantShop.cpp silently skips unresolved inventory item IDs.
  - VI: theWarrior.Storage/src/gameStateStorage.cpp and the Map Editor controller
    write directly to their target files. The Game Data Editor's QSaveFile path
    is an existing example of committing a replacement only after a successful write.
  - VII: mapEditor.Controllers/src/mainController.cpp uses an unguarded Linux
    /proc/self/exe lookup. .github/workflows/ci.yml builds and runs CTest on Ubuntu only.
- Follow-up TODOs: none.
-->

# The Warrior Constitution

## Core Principles

### I. Player Experience First

- Changes that affect players MUST identify the intended experience and preserve The Warrior's
  retro-inspired, single-player RPG identity. Review affected player flows for enjoyment,
  clarity, balance, progression, and predictable outcomes.
- Gameplay choices MUST have consequences the player can understand from the available cues.
  Actions MUST provide feedback that makes their success, failure, or effect clear in context.
- Designs SHOULD remove repeated interactions that add no meaningful decision or pacing value,
  and test changes to difficulty or progression in representative play.

**Rationale.** The player experiences the game through its choices, pacing, and feedback.
These should guide design decisions from the start.

### II. Simplicity and Maintainability

- Changes MUST justify new dependencies, abstractions, patterns, or deviations from established
  project conventions by identifying the present need and the cost of maintaining the solution.
- Solutions SHOULD favor readable code, established conventions, and the simplest design that
  satisfies the current requirements. Defer optimization and speculative extensibility until
  there is evidence of a need.

**Rationale.** A solution the developer can understand and maintain alone reduces the cost of
future changes and preserves time for gameplay and content.

### III. Clear Architectural Responsibilities

- Changes that cross component boundaries MUST identify who owns the affected behavior and
  state. Content definitions and mutable runtime state MUST have distinct responsibilities.
- Game rules SHOULD be independent of rendering and UI where practical. Keep related behavior
  together, limit dependencies across systems, and reuse existing components when their
  responsibilities fit. Added architectural complexity MUST address a demonstrated need.

**Rationale.** Clear ownership keeps changes local and makes game rules easier to verify
independently of their presentation.

### IV. Data-Driven Game Design

- New or changed content models MUST identify the authoritative definition and its scope,
  including whether it belongs to global game data or to a particular map.
- Content consumed by changed systems MUST be validated before use, including applicable value
  constraints and references to other definitions. An invalid reference MUST have a defined
  outcome that prevents use of invalid data.
- Content SHOULD be configurable without source changes where practical. Keep content values
  separate from engine rules and reuse authoritative definitions wherever their scope permits.

**Rationale.** Content can evolve independently of engine behavior, and a clear source of truth
helps prevent inconsistent definitions and broken references.

### V. Editor-Driven Content Creation

- Every feature that affects authored content MUST assess the relevant tools and identify which
  tool owns each editing responsibility. The editor output MUST meet runtime data expectations.
- Affected editor workflows MUST protect content references and provide actionable validation
  messages that identify the affected entity or field and the problem. They SHOULD prevent
  invalid configurations at authoring time where practical.
- Configurable content SHOULD have editor support when the authoring frequency, validation
  needs, or risk of manual editing justify it.

**Rationale.** The development tools are part of delivering usable content. Authoring-time
validation catches errors while the developer can still see their source.

### VI. Backward Compatibility

- Changes to persisted formats or behavior MUST assess existing saves, maps, game data, and
  editor-generated files. Where older files can omit a new property, review the effect of an
  explicit default and define how the missing property is handled.
- Existing content SHOULD remain usable where practical. Changed read and write paths MUST
  handle unsupported data and failures without silently corrupting or losing existing data.
- Incompatible changes MUST have a documented migration strategy covering affected data,
  supported upgrade paths, and handling of data that cannot be migrated. Intentional breaks
  MUST be documented and explicitly approved by the developer before implementation.

**Rationale.** Player progress and authored content represent time invested in the game and
deserve deliberate protection when formats or interpretations change.

### VII. Cross-Platform Compatibility

- New and changed behavior MUST maintain Linux and Windows support. Changes that touch file
  access or resource loading MUST consider path handling, case sensitivity, and platform
  filesystem differences. Relevant platform risks and how they will be verified MUST be recorded.
- Gameplay rules and outcomes MUST be consistent across both platforms under equivalent
  conditions. Changes SHOULD favor portable practices and dependencies. Unavoidable
  platform-specific behavior MUST be isolated behind a clear boundary.

**Rationale.** The same content and player actions should have equivalent behavior on either
supported platform, with platform differences contained where they arise.

### VIII. Consistent Game Mechanics

- New or changed mechanics MUST be checked against the existing systems they affect. Define
  valid state transitions, boundary cases, invalid actions, and precedence where effects can
  conflict or occur together.
- Changes that affect resources or rewards MUST prevent unintended duplication. Displayed
  values and outcomes MUST agree with authoritative game state.

**Rationale.** Predictable interactions let players plan and make choices they can trust,
especially when several systems affect the same outcome.

### IX. Reliability and Testability

- Significant functionality MUST have observable acceptance criteria and a validation approach
  that addresses relevant regression risks, critical calculations, and state transitions.
- Affected runtime paths MUST handle invalid game data through a safe fallback or a controlled
  failure with a useful diagnostic and protect the invariants needed for valid game state.
- Automated tests SHOULD cover critical logic that can be verified independently, when
  proportionate to the risk. Support manual playtesting for gameplay feel and visual behavior.
  Select the validation method and test sequencing based on the change.

**Rationale.** Observable behavior supports reliable verification while leaving room for
playtesting and validation methods suited to the work.

### X. Performance and Resource Management

- Changes that introduce or alter resource use MUST identify ownership, loading scope,
  lifetime, and cleanup, including applicable failure paths.
- Changes to frequently executed paths MUST consider the effect on memory use, frame work,
  and input responsiveness. Significant optimizations MUST respond to an observed bottleneck
  or a measured performance requirement.
- Changes SHOULD reuse loaded resources where ownership and lifetime allow it and avoid
  redundant loading, duplication, and work in the game loop.

**Rationale.** Predictable resource lifetimes and evidence-led optimization protect
responsiveness while keeping the code maintainable.

### XI. Incremental and Specification-Driven Development

- Before implementation, significant features MUST have a defined objective, scope, expected
  behavior, applicable business rules, dependencies, and edge cases. Requirements MUST be
  traceable to relevant user stories and observable acceptance criteria.
- Specifications MUST distinguish the essential scope from future enhancements. Work SHOULD
  be delivered in independently usable increments where practical.
- Analysis and documentation MUST be proportional to the behavior, risk, and complexity of the
  change. A focused description and verification are sufficient for a trivial change or minor fix.

**Rationale.** Defining the intended outcome early reduces rework, and usable increments give
the developer earlier feedback on whether a feature delivers its intended value.

### XII. Sustainable Development

- Decisions that add recurring maintenance or process work MUST weigh that effort against
  player value, project reliability, or the developer's learning goals.
- The developer SHOULD retain room for creative work, programming enjoyment, and technical
  experimentation. Scope experiments so they can be evaluated before accepting lasting
  maintenance obligations. Keep process and architecture within what one developer can sustain.

**Rationale.** The Warrior is a personal passion project. Long-term enjoyment and learning are
part of what makes continued development worthwhile.

## Applicability

**MUST** marks a binding obligation when applicable. **SHOULD** marks the preferred practice.
A different approach is acceptable when the circumstances warrant it.

Apply the principles progressively to new functionality and to the responsibilities and risks
affected by a change. Existing code and content may predate this constitution. Pre-existing
gaps can remain until relevant work addresses them, and uncovered risks should inform the scope
of that work. The principles guide decisions about architecture and validation while leaving
the choice of design pattern, component structure, and test methodology to the work at hand.
[AGENTS.md](../../AGENTS.md) governs how AI assistance is authorized and conducted.

## Compliance Review

A feature is significant when it materially changes player-facing rules or progression,
persisted data, content authoring, cross-platform behavior, or ownership across systems.
Before accepting a significant feature specification, the developer MUST review the applicable
principles and record the affected areas, planned verification, unresolved decisions, and any
exception in the specification or its review notes. A short entry is sufficient when the impacts
are straightforward. If a design or an authorized implementation materially changes the reviewed
behavior or its risks, revisit the affected principles and verify the relevant acceptance criteria.

## Governance

- **Authority** — The developer owns and approves project governance. The constitution guides
  feature specifications, architectural decisions, and authorized implementation.
- **Exceptions** — Before departing from an applicable MUST, obtain developer approval and record
  the principle, scope, rationale, risks, and follow-up or expiry when relevant in the existing
  work record. An exception does not amend the constitution or replace approval for an intentional
  compatibility break.
- **Amendments** — Record the proposed change, rationale, affected practices or Spec Kit documents,
  and any transition needed. The developer MUST approve the amendment before adoption. Preserve
  the original adoption date and update the amendment date on approval.
- **Versioning** — Use MAJOR for backward-incompatible governance changes or removal or
  redefinition of obligations, MINOR for new principles or materially expanded guidance
  compatible with existing obligations, and PATCH for clarifications and editorial corrections
  that leave obligations unchanged. Constitution versions are independent of game releases.

**Version**: 1.0.0 | **Ratified**: 2026-12-24 | **Last Amended**: 2026-12-24
