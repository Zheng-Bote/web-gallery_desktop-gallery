<!-- START doctoc generated TOC please keep comment here to allow auto update -->
<!-- DON'T EDIT THIS SECTION, INSTEAD RE-RUN doctoc TO UPDATE -->
**Table of Contents**

- [SpecDD project specific overrides](#specdd-project-specific-overrides)
  - [Governance with the sdd CLI](#governance-with-the-sdd-cli)
  - [Precedence](#precedence)
  - [Feature workflow](#feature-workflow)
  - [Write authority for sdd features](#write-authority-for-sdd-features)
  - [Existing SpecDD feature specs](#existing-specdd-feature-specs)
  - [Gates](#gates)
  - [Human decisions](#human-decisions)
  - [Repository workflow](#repository-workflow)

<!-- END doctoc generated TOC please keep comment here to allow auto update -->

# SpecDD project specific overrides

## Governance with the sdd CLI

- The project is governed by the `sdd` CLI (Spec-Driven Development, SDD Studio), configured in `sdd.config.yaml`.
- GitHub Spec Kit is no longer used. New features do not get a Spec Kit spec or a new `.sdd` feature spec.
- `desktop-gallery.sdd` stays the SpecDD root spec and is the `sdd` constitution: the highest-ranking artifact for every change.
- `AGENTS.md` carries the short form of these rules for all agents.

## Precedence

On a contradiction, the higher artifact wins:

```text
desktop-gallery.sdd (constitution) -> ADR (docs/adr) -> Tech Spec (docs/design) -> PRD (docs/prd) -> Plan (docs/plans)
```

- Path-based `.sdd` specs below the root (see [Existing SpecDD feature specs](#existing-specdd-feature-specs)) keep their inherited `Must not` and `Forbids` constraints. No `sdd` artifact may weaken them.
- A change that would contradict the constitution needs an ADR first; the human decides it.

## Feature workflow

```text
Idea -> PRD -> Tech Spec -> Plan -> tests per acceptance criterion -> implementation -> sdd gate pre-merge -> merge -> release -> archive
```

- Start a feature with `sdd new --feature <slug>`. It creates the PRD in `docs/prd/`, the Tech Spec in `docs/design/` and the Plan in `docs/plans/`.
- Every acceptance criterion has an id (`AC-1`, `AC-2`, ...) and at least one test that names it in a comment line, e.g. `// <slug> AC-1: <what the test checks>`.
- Architecturally significant decisions (new dependency, service, storage layer, protocol, security or deployment model) get an ADR in `docs/adr/` before implementation.
- After the release, `sdd archive --feature <slug>` moves the feature artifacts to `docs/archive/`.

## Write authority for sdd features

- `desktop-gallery.sdd` owns `./**`; it is the owning spec for every non-`.sdd` artifact that no lower spec owns.
- For an `sdd` feature, the modification scope is the set of paths in the `touches:` field of its PRD and the files named in its Tech Spec and Plan. Changes outside this scope need an updated Tech Spec or an explicit request from the Operator.
- `sdd.config.yaml`, `.sdd/baseline.json` and `.sdd/adr-lock.json` are not in any feature scope (see [Human decisions](#human-decisions)).

## Existing SpecDD feature specs

- The specs under `specs/features/*/` were written before the switch to `sdd`. They are not migrated.
- They stay binding for the paths they own and keep their `Must`, `Must not` and `Forbids` constraints.
- They get no new feature work. Extend an old feature with an `sdd` PRD, which references the old spec as context.

## Gates

- `sdd lint` checks constitution, catalog and artifacts.
- `sdd gate pre-implementation` runs before implementation starts.
- `sdd gate pre-merge` runs before a pull request is opened; the CI workflow `.github/workflows/sdd.yml` runs it on every pull request.
- `sdd gate pre-release` runs on `release/**` branches.
- Report success only when the gate output proves it.

## Human decisions

Only the human Operator decides, and confirms each execution individually:

- the baseline (`sdd baseline`, `.sdd/baseline.json`) and the ADR lockfile (`.sdd/adr-lock.json`),
- accepting an ADR,
- changes to `sdd.config.yaml`,
- `sdd adopt --apply`,
- merging a pull request.

## Repository workflow

- Every change goes issue -> feature branch -> pull request with `Closes #<n>`. Nobody commits directly to `main`.
- The remote has a branch named `docs`, so branch names starting with `docs/` are rejected; use `docs-<slug>`, `feature/<slug>`, `fix/<slug>` or `chore/<slug>`.
- Markdown files with YAML frontmatter (all `sdd` artifacts) must not get a doctoc table of contents above the frontmatter.
