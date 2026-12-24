---
name: "warrior-sync-docs"
description: "Review or update The Warrior's architecture, game design, and data ownership knowledge against verified implementation. Use only when explicitly invoked as $warrior-sync-docs."
---

# Synchronize The Warrior's knowledge documents

Run only on explicit invocation. Maintain a lightweight account of implemented behavior as the
developer evolves the game and its tools.

## Select the scope

| Arguments after `$warrior-sync-docs` | Analysis scope | Write mode |
| --- | --- | --- |
| None | Staged, unstaged, and relevant untracked changes against `HEAD` | Update affected sections |
| `since <git-reference>` | Changes from a validated commit, tag, or branch through the working tree, including local changes | Update affected sections |
| `full` | Review all three documents against the current implementation using targeted investigation | Update affected sections |
| `check` | Default scope against `HEAD` | Read only |
| `full check` or `since <git-reference> check` | Matching full or reference-based scope | Read only |

Accept `check` before or after the scope selector. It always takes precedence over writes. Examples
include `since HEAD~5 check` and `since v0.6.0 check`. Ask for clarification before editing if
arguments conflict, are ambiguous, or leave the scope unclear.

## Establish the baseline and file scope

1. Work from the repository root. Read [AGENTS.md](../../../AGENTS.md) and the
   [constitution](../../../.specify/memory/constitution.md). Capture initial Git status with optional
   locking disabled, including staged, unstaged, and non-ignored untracked paths. Note existing
   changes to the authorized documents and preserve their starting contents.
2. In the default scope, resolve `HEAD` to its commit. In `since` scope, verify the supplied reference
   resolves to a commit, including tags that peel to one. Use `git rev-parse --verify --end-of-options`
   with the ref plus `^{commit}` as one literal argument. Pass ref text as data using safe argument
   handling. Use the resulting commit ID for comparison and never evaluate ref text as shell code
   or Git options. If resolution fails, report it with no documentation edits. Keep the requested
   baseline even if the diff is empty. For `full`, report a working-tree review with no Git baseline.
3. Identify added, modified, deleted, and renamed paths. In diff modes, compare the resolved commit
   directly to the current tracked working tree. Include staged, unstaged, and relevant untracked
   paths in the candidate set. Inspect index and worktree deltas separately as needed. Base claims
   on current working-tree behavior, including when local edits cancel a staged change. Use read-only
   Git commands with external diff and text conversion disabled. Follow old and new paths for renames.
4. Focus on source, build, configuration, tests, and content with a plausible effect on the knowledge
   documents. Skip ignored files, secrets, credentials, and unrelated local files. In `full`, start
   from documented claims, repository links, and current entry points. In diff modes, report when
   the requested scope contains no relevant implementation changes.

## Review the documents and implementation

Read all three knowledge documents. These are the only authorized write targets.

| Document | Material changes to check |
| --- | --- |
| [Architecture](../../../docs/knowledge/architecture.md) | Application and component responsibilities, boundaries, dependencies, relationships, technology stack, investigation entry points, and constraints |
| [Game design](../../../docs/knowledge/game-design.md) | Player-facing rules, progression, combat, exploration, inventory, equipment, economy, merchants, conversations, story, gameplay relationships, and terminology |
| [Data ownership](../../../docs/knowledge/data-ownership.md) | Definition scope and ownership, producers and consumers, saved state, file formats, serialization, reference integrity, and compatibility |

Follow affected dependencies and call sites. Check source, configuration, and relevant tests for
reachable behavior and report what remains unverified. Treat declarations, partial implementations,
and unused data formats as limited evidence.

AGENTS.md governs AI behavior. The constitution governs permanent principles. Source code and
configuration establish implementation, and the knowledge documents summarize it. Relevant
approved specifications establish intent. Where available, inspect them and report divergences
separately with the spec path, affected requirement IDs, and implementation evidence. Document
verified behavior where appropriate and leave resolution to the developer. Azure DevOps holds
backlog and sprint information. This skill uses repository evidence.

New gameplay systems, editors, dependency boundaries, persistent data contracts, and changes to
established rules can justify updates. Routine refactors, formatting, individual asset and balance
changes, and bug fixes that restore documented behavior generally leave the docs current. Repair
navigation links when a rename makes them obsolete.

## Classify findings

Classify each material finding before updating documentation.

### Documentation discrepancy

The documentation is outdated, incomplete, or inconsistent
with established implementation behavior.

Update the relevant knowledge document.

### Potential software defect

The implementation exhibits unexpected behavior,
inconsistent outcomes, unintended data loss, or behavior
that appears contrary to established gameplay expectations.

Report the finding separately.

Do not present suspected defects as intended design rules.

Document the current limitation only when necessary to
prevent misleading documentation or future analysis.

### Missing or incomplete functionality

A capability appears partially implemented or disconnected
from its intended consumer.

Describe the verified current capability and its limitations.

Do not assume the intended final implementation.

### Architectural concern

A design characteristic may introduce maintenance,
compatibility, reliability, or extensibility risks.

Document stable architectural constraints when relevant.

Report improvement opportunities separately.

### Developer decision required

The intended behavior cannot be determined from available
evidence or multiple interpretations are reasonable.

Report the question and its implications.

Do not silently establish a new business rule.

## Potential backlog items

When significant defects or improvement opportunities
are discovered, include a separate section in the report
containing:

- Suggested work item title
- Classification
- Affected component
- Observed behavior
- Potential consequence
- Supporting evidence
- Suggested priority

Do not create Azure DevOps work items automatically.

Do not implement fixes.

## Apply and validate changes

- In check mode, report recommended edits without writing files. Otherwise edit only affected
  passages in the authorized documents. Preserve accurate content, organization, and developer
  edits. Reread targets before writing. Report an overlapping edit that cannot be preserved and
  leave that section untouched.
- Keep concise English Markdown. Remove verified obsolete information, update tables and Mermaid
  relationships, and repair repository-relative links. Avoid duplication, incidental reformatting,
  low-value implementation detail, and changelog entries. Keep speculative recommendations in
  the report. A second synchronization against identical repository content produces no further edits.
- Treat application code, tests, assets, data, build files, specifications, AGENTS.md, the
  constitution, other skills, and all other repository files as read-only. Preserve developer
  changes, the index, and the current branch. Never create or switch branches, stage, commit,
  push, stash, discard, or perform destructive Git operations.
- Check edited links, Markdown, Mermaid relationships, agreement among the documents, and evidence
  for each change. Compare the result with starting file contents and Git status to verify scope.
  Disclose any limits on verification. When there are no material discrepancies, leave the documents
  untouched and say they are current within the inspected scope.

## Report

State the analysis mode, write policy, and baseline, including the supplied reference and resolved
commit when relevant. Summarize relevant implementation changes. Include one row per document.

| Document | Status | Summary |
| --- | --- | --- |
| Document name | Applicable status | Material change, supporting evidence, or blocker |

Use only **Updated**, **Already current**, **Update recommended**, **Requires clarification**, or
**Unable to verify**. Then report any approved-spec discrepancies with requirement IDs, significant
architectural observations, outstanding developer decisions, and validation results.
