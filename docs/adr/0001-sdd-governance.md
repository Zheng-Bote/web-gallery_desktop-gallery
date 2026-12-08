---
status: accepted
date: 2026-12-08
supersedes: []
references: [desktop-gallery.sdd, sdd.config.yaml, .specdd/bootstrap.project.md]
---
<!-- DOCTOC SKIP -->

# ADR 0001 — sdd CLI governance with the SpecDD constitution

## Kontext

Desktop-Gallery has been governed by SpecDD since v1.2.0: the root spec `desktop-gallery.sdd` holds the architecture, security and standards rules, and 17 feature specs live under `specs/features/*/`. Feature intent was meant to come from GitHub Spec Kit, as described in the SpecDD/Spec Kit integration documents.

In practice:

- Spec Kit was not used; feature specs were written directly as `.sdd` files.
- Nothing checks the specs automatically. Whether a change respects the constitution, has acceptance criteria and tests for them, depends on the agent or reviewer reading the rules.
- The constitution referenced six integration and how-to documents, which describe a workflow the project no longer follows.

The `sdd` CLI (SDD Studio) checks specs deterministically: a constitution, ADRs, PRD, Tech Spec and Plan per feature, acceptance-criterion ids with test references, and gates (`pre-implementation`, `pre-merge`, `pre-release`) that run locally and in CI. It is already used in other projects of the same owner.

## Entscheidung

1. The project is governed by the `sdd` CLI, configured in `sdd.config.yaml` (profile `standard`). The CI workflow `.github/workflows/sdd.yml` runs `sdd gate pre-merge` on every pull request and `sdd gate pre-release` on `release/**`.
2. `desktop-gallery.sdd` stays the SpecDD root spec and becomes the `sdd` constitution. Its SpecDD grammar is declared in `sdd.config.yaml` as `constitution_sections: [Purpose, Platform, Owns, Can modify, Must, Must not, Forbids, References]`. With that, the file has no findings, and the baseline is empty.
3. GitHub Spec Kit is retired. `.github/spec-kit/` and the SpecDD/Spec Kit integration, AI workflow and SDD how-to documents are removed. The constitution's `References` now point to `.specdd/bootstrap.project.md` and `sdd.config.yaml`.
4. New features follow the sdd workflow: `sdd new --feature <slug>` creates PRD (`docs/prd/`), Tech Spec (`docs/design/`) and Plan (`docs/plans/`); significant decisions get an ADR in `docs/adr/`. Precedence on contradictions: constitution → ADR → Tech Spec → PRD → Plan.
5. The existing feature specs under `specs/features/*/` are not migrated. They stay binding for the paths they own, and get no new feature work.
6. `.specdd/bootstrap.md` (the SpecDD framework file) stays unchanged; the project-specific rules for the sdd workflow live in `.specdd/bootstrap.project.md`.
7. The doctoc action only updates tracked `README*.md` files, because a table of contents above the YAML frontmatter breaks sdd artifacts.

## Konsequenzen

Positive:

- Constitution rules, acceptance criteria and their tests are checked on every pull request instead of relying on reading discipline.
- One workflow for humans and agents, documented in `AGENTS.md` and `.specdd/bootstrap.project.md`.
- The constitution has no dangling references.

Negative:

- Two spec formats coexist: legacy `.sdd` feature specs and sdd Markdown artifacts. Agents must know both, until the legacy specs are archived.
- Every content change to `desktop-gallery.sdd` now needs an ADR in the same pull request (SDD-010).
- Tables of contents outside README files are no longer updated automatically.
- CI depends on the `Zheng-Bote/sdd_studio` action.

Constitution rules: no `Must` or `Must not` rule changes. Only the `References` section of `desktop-gallery.sdd` changes.
