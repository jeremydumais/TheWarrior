# Feature Specification: [FEATURE NAME]

**Feature ID**: [Stable feature identifier]

**Feature Branch**: `[###-feature-name]`

**Target Game Version**: [Known target version]

**Created**: [YYYY-MM-DD]

**Last Updated**: [YYYY-MM-DD]

**Status**: Draft

**Input**: User description: "$ARGUMENTS"

<!--
  GENERATION GUIDANCE
  Read AGENTS.md and .specify/memory/constitution.md. Write in English for the
  developer, with enough detail to implement and accept the feature from this
  spec. Describe the agreed behavior, including rules, decisions and observable
  outcomes. Keep technical design advisory. Omit implementation code, prescribed
  classes, methods, algorithms, patterns and task breakdowns.

  Use the agreed feature ID or the feature directory name as its stable ID.
  Keep the branch field only when there is an associated branch. The feature ID
  and branch name are independent. Omit an unknown target version. Preserve the
  original feature input and update Last Updated when the spec changes.

  Fill Feature Overview, Scope, Business Objectives and the native mandatory
  sections. Keep optional sections and fields when they add useful information,
  and remove irrelevant sections, empty tables, examples and generation comments.
  Scale detail to risk and complexity. Use only as many stories, requirements
  and scenarios as the feature needs. For significant features, include the
  applicable impact analysis and constitutional review.

  Follow the stable IDs in AGENTS.md, plus native SC-### for success criteria.
  Assign each item an ID unique within the feature, keep it through revisions
  and never reuse a retired ID. Qualify cross-feature references with the feature
  ID. Link to canonical requirements and decisions wherever they already exist.

  Label verified current behavior, confirmed requirements, assumptions,
  proposals and unresolved decisions explicitly. Promote proposals to confirmed
  scope or rules only with developer approval. Continue using the native
  requirements-quality checklist outside the spec.
-->

## Feature Overview

**Summary** — [Capability and context in a few sentences]

**Problem** — [Current limitation or unmet need]

**Expected Value** — [Why the change matters to the player or developer]

**Intended Outcome** — [What observable change would address the problem]

**Actors** — [Relevant player, content author or developer roles and their goals]

## Clarifications

<!--
  CONDITIONAL. Keep this section only when recording accepted clarifications
  or confirmed decisions. The native clarify skill can add it when needed.
  Use the exact dated heading and entry format for clarification sessions below.
  Apply accepted answers to the authoritative sections and remove obsolete
  alternatives, answered open questions and their clarification markers.
  For a decision confirmed outside a clarification session, use Decision Log
  below. Keep each decision in one log and link to it when referenced elsewhere.
  If a session answer already contains the decision, add material rationale and
  affected IDs to the same entry when known. Leave the date unstated if unknown
  outside a session.
-->

### Session [YYYY-MM-DD]

- Q: [Accepted question] → A: [Confirmed answer]

### Decision Log

- **Decision** — [Confirmed functional or gameplay decision]. **Rationale** — [Reason]. **Date** — [If known]. **Affected requirements** — [IDs].

## Business Objectives

<!--
  Describe why this change is worth making. Use Success Criteria for the evidence
  that will show whether objectives were met.
-->

- **BO-001** — [Desired outcome and its player or developer value]

## Existing Behavior

<!--
  Include when the change touches or depends on an existing system. Inspect
  relevant source, tests, data or tools and cite repository-relative paths or
  links in the generated spec. Describe the verified behavior, its conditions
  and limitations. Identify uncertain findings and planned capabilities. Refer
  back to this baseline from impact sections when they use the same facts.
-->

[Verified behavior and repository evidence relevant to this feature]

## Scope

- **In scope** — [Included behavior and release boundary]
- **Out of scope** — [Relevant exclusions]
- **Future enhancements** — [Optional deferred proposals outside approved scope]

<!-- Put potential additions in Future enhancements until the developer approves a scope change. -->

## User Scenarios & Testing *(mandatory)*

<!--
  Repeat the native User Story heading for each meaningful increment, using its
  native story number and P1, P2, P3 priority scheme. Include the stable US-###
  identifier in the title slot. Keep IDs stable if stories are reordered. If
  optional task generation is later requested, native task labels such as US1
  map to the numbered headings. Maintain their mapping to the stable IDs.
  Add MoSCoW when useful. Keep deferred work in Scope.

  Describe player or author outcomes. Prefer independent verification and
  record genuine prerequisites without splitting stories by technical layer.
  The Independent Test describes setup, action and observable result. Reuse
  acceptance scenarios by reference if that avoids repeating steps.

  Use feature-wide unique AC IDs and Given/When/Then. Cover success, alternate
  routes and failures when relevant. Include preconditions, resulting state,
  feedback, side effects and persistence where they matter. Do not generate
  test code or imply a required automated test methodology.
-->

### User Story 1 - US-001 — [Descriptive Title] (Priority: P1)

**As a** [actor],\
**I want** [capability],\
**So that** [value].

**Why this priority** — [Value and urgency relative to other work]

**MoSCoW** — [Optional classification for the target release]

**Related requirements** — [BR, FR or NFR IDs]

**Related business rules** — [RULE IDs when applicable]

**Dependencies** — [Genuine prerequisite stories, capabilities, data or DEP IDs when applicable]

**Independent Test** — [Setup, action and observable result. Name any required prerequisite or fixture.]

**Acceptance Scenarios**:

1. **AC-001** — [Scenario title]. **Given** [preconditions], **When** [action or trigger], **Then** [observable result and relevant state changes].

### Edge Cases

<!--
  Include when applicable. Consider boundaries, invalid actions, cancellation,
  conflicting or simultaneous effects, state transitions, persistence,
  interruptions and unexpected player behavior. Reference an existing AC rather
  than duplicating its scenario. For unresolved behavior, name the status and
  link the Q ID. Remove unused fields.
-->

- **EC-001** — [Scenario]. **Trigger** — [Condition or action]. **Expected behavior** — [Outcome or AC reference]. **Related** — [Requirement or rule IDs]. **Status** — [If unresolved, link Q ID].

## Requirements *(mandatory)*

<!--
  Each requirement should be atomic, clear, consistent, necessary, feasible,
  testable and traceable. Use MUST for binding requirements in the agreed scope.
  Specify the state, trigger, result and side effects where needed. Keep the
  authoritative logic in Business Rules and reference it from capabilities
  and scenarios. Use direct ID links for simple features. Remove optional
  subsections when they add no distinct requirements.
-->

### Business Requirements

- **BR-001** — [Player, developer or content-author need that the feature must satisfy]. **Supports** — [BO IDs].

### Business Rules

<!--
  Record restrictions, calculations, limits, conditions, state transition rules,
  effect ordering and invariants. For example, specify whether a blocked player
  action can consume an item or advance a turn. Treat an unapproved balance value
  as a proposal or an open decision and reference it here when relevant.
-->

- **RULE-001** — [Gameplay or content rule, including its conditions]. **Supports** — [BO or BR IDs].

### Functional Requirements

- **FR-001** — [Actor or system] MUST [observable capability or response under a specified condition]. **Supports** — [BR or BO IDs and applicable RULE IDs].

### Non-Functional Requirements

<!--
  Include applicable quality attributes such as performance, reliability,
  usability, accessibility, compatibility and maintainability. State verification
  conditions and expected evidence. Use established targets or measured
  baselines. Treat an unconfirmed threshold as an open decision.
-->

- **NFR-001** — [Verifiable quality requirement and conditions]. **Supports** — [BO or BR IDs].

### Key Entities *(include if feature involves data)*

<!--
  Describe conceptual responsibilities, relationships, meaningful attributes,
  identity and lifecycle. Distinguish authoritative global data definitions,
  map-specific definitions, transient runtime state and persisted player state.
  Cover only the data categories involved. Keep storage and migration outcomes
  in Data and Backward Compatibility.
-->

- **[Entity]** — [Purpose, important attributes and relationships]. **Scope and ownership** — [Data category and authoritative owner]. **Lifecycle** — [When established, changed or persisted, if relevant].

## Gameplay and Balancing Considerations

<!--
  CONDITIONAL. Consider meaningful choices and player feedback, progression,
  difficulty, combat strategy, economy, resource use and risk versus reward.
  Check for unintended interactions, repetitive play, exploits and duplicate
  rewards. Treat balancing values as proposals until the developer confirms them.
  State the reason, trade-offs and how to evaluate proposed values in play.
-->

[Gameplay effects and balancing proposals, with linked rules or questions]

## Existing System Impact Analysis

<!--
  CONDITIONAL. List only affected systems. Use the verified baseline above,
  then explain cross-system effects and plausible regressions. Name an impact
  level that helps prioritize review. Keep editor and persisted data details
  in their own sections when those sections apply.
-->

| System | Current behavior or baseline reference | Expected impact | Impact level | Regression considerations |
| --- | --- | --- | --- | --- |
| [System] | [Evidence or reference] | [Change] | [Low, medium or high] | [What to verify] |

## Editor Impact Analysis

<!--
  Include when authored content is affected. Verify which tools are present
  and relevant. Consider the Map Editor, Monster Editor, Item Editor where
  applicable, Game Data Editor and other relevant tools. Include the decision
  and rationale if relevant content needs no editor change. Cover new or changed
  editing behavior, authoritative ownership, dependencies across tools and
  consistency with runtime expectations. Define validation and reference
  integrity outcomes, including what the author is told for invalid values or
  broken references.
-->

| Tool and responsibility | Authoring change | Validation and reference integrity | Ownership and editor dependencies |
| --- | --- | --- | --- |
| [Affected tool] | [New or changed capability] | [Prevention or diagnostic] | [Owner and dependencies] |

## Data and Backward Compatibility

<!--
  Include when affected. Assess existing saves, game data, maps, monster and
  item definitions, editor-generated content and resource references as relevant.
  Describe old data handling, defaults for missing properties, required
  migrations and behavior for unsupported data or failed writes. Identify
  affected files or formats and representative artifacts to verify. Record any
  potential break and obtain explicit developer approval before implementing it.
  Consider Linux and Windows paths, case sensitivity and resource loading when
  affected. Reference requirement IDs for behavior already defined elsewhere.
-->

| Data or reference | Compatibility expectation and defaults | Migration or break | Verification |
| --- | --- | --- | --- |
| [Affected data] | [Expected behavior with existing data] | [Strategy, failure handling or decision] | [Representative check] |

## Architectural Considerations

<!--
  CONDITIONAL. Record advisory observations about responsibility boundaries,
  authoritative data ownership, coupling, existing constraints and technical
  risks. Discuss resource ownership, loading scope, lifetime and cleanup if
  changed. Identify decisions for technical design and any constraints that
  matter to both supported platforms. Keep accepted observable requirements in
  Requirements. Leave implementation choices with the developer.
-->

[High-level observations, trade-offs and decisions to address during design]

## Dependencies and Risks

<!--
  CONDITIONAL. Include material dependencies and risks only. Distinguish an
  actual prerequisite from the risk that it will be delayed or fail. State how
  to assess risk likelihood and impact when that helps prioritize mitigation.
-->

- **DEP-001** — [Prerequisite and what it enables]. **Related** — [Affected IDs].
- **RISK-001** — [Risk and consequence]. **Likelihood** — [Estimate and basis]. **Impact** — [Affected behavior or scope]. **Proposed mitigation** — [Action].

## Success Criteria *(mandatory)*

### Measurable Outcomes

<!--
  Define outcomes that can be judged through observation, manual acceptance,
  playtesting or appropriate measurements. Where relevant, say what to measure,
  under which conditions and what passes. Use supported thresholds only and
  avoid assuming analytics infrastructure. Link to AC or requirement IDs instead
  of repeating detailed test steps. An example outcome is that an older save
  retains the player's inventory after loading, saving again and reloading.
-->

- **SC-001** — [Objectively verifiable outcome and how to judge it]. **Supports** — [BO or requirement IDs].

## Assumptions

<!--
  CONDITIONAL. Record provisional assumptions separately from established
  constraints. Flag assumptions needing confirmation and link material questions
  to Open Questions. Use constraints for confirmed limits such as supported
  platforms or an existing content format. Rely on established project
  conventions when justified.
-->

- **Assumption** — [Provisional premise and confirmation needed, if any]
- **Constraint** — [Established limit and source or rationale]

## Requirements Traceability

<!--
  OPTIONAL MATRIX. Use for complex features when direct references would be
  hard to audit. Otherwise remove this section and use the links in the stories
  and requirements. Identify gaps or orphaned requirements and resolve them or
  record a follow-up by ID. Check that each requirement serves an objective and
  each story is supported by requirements and observable acceptance criteria.
-->

| Business objectives | Business requirements | Business rules | Functional and non-functional requirements | User stories | Acceptance criteria |
| --- | --- | --- | --- | --- | --- |
| [BO IDs] | [BR IDs] | [RULE IDs] | [FR and NFR IDs] | [US IDs] | [AC IDs] |

## Open Questions

<!--
  CONDITIONAL. Prioritize decisions that materially affect scope, gameplay,
  compatibility or validation. Use the native marker
  [NEEDS CLARIFICATION: specific question] only for a critical ambiguity with
  competing interpretations and no reasonable default. Respect the native
  maximum of three markers for specify. Place a marker at the unresolved
  statement or here, once per issue. Link related sections with the Q ID and
  avoid repeating the text. After confirmation, integrate the answer and retire
  the open entry using Clarifications guidance.
-->

- **Q-001** — [Question]. **Why it matters** — [Decision affected]. **Alternatives** — [When useful]. **Recommendation** — [When appropriate]. **Impact if unresolved** — [Consequence]. **Related** — [Affected IDs].

## Constitutional Compliance

<!--
  Include a concise review for significant features as defined in the
  constitution. Cite applicable principle numbers, affected areas, planned
  verification and unresolved concerns. A pending exception is an unresolved
  concern. Record an approved exception only after explicit developer approval,
  with scope, rationale, risks and any follow-up or expiry. Record breaking
  compatibility approval separately where applicable. Revisit the relevant
  review if the design changes the assessed behavior or risks.
-->

| Applicable principles | Affected areas | Planned verification | Unresolved concerns |
| --- | --- | --- | --- |
| [Principle numbers] | [Behavior, data, tooling or boundary] | [Relevant evidence or AC and SC IDs] | [Concern or decision reference, if any] |

**Approved exceptions** — [Optional reference to developer approval, rationale, scope, risks and applicable follow-up]
