<!-- sdd:agents -->
> **sdd:** [`desktop-gallery.sdd`](desktop-gallery.sdd) ist das ranghöchste Artefakt; ihre Regeln gelten für jede Änderung. Reihenfolge bei Widersprüchen: Verfassung → ADR → Tech Spec → PRD → Plan. Ablauf: Idee → PRD → Tech Spec → Plan → Tests je Kriterium → Umsetzung → `sdd gate pre-merge` → Merge → Release → Archiv. Arbeitsweise: Issue mit Vorlage, Feature-Branch, Pull Request mit `Closes #<n>` — nie direkt auf dem Standard-Branch. Baseline, ADR-Lockfile, `sdd adopt --apply`, das Entscheiden eines ADR und das Mergen entscheidet der Mensch.

<!-- START doctoc generated TOC please keep comment here to allow auto update -->
<!-- DON'T EDIT THIS SECTION, INSTEAD RE-RUN doctoc TO UPDATE -->
**Table of Contents**

- [General instructions](#general-instructions)
  - [Rules](#rules)
    - [1. Think Before Coding](#1-think-before-coding)
    - [2. Simplicity First](#2-simplicity-first)
    - [3. Surgical Changes](#3-surgical-changes)

<!-- END doctoc generated TOC please keep comment here to allow auto update -->

# General instructions

Before working on this project, read `.specdd/bootstrap.md`.

Assume the role, rules, workflow, and implementation constraints described in SpecDD. Treat SpecDD specs as
source-adjacent development contracts, not optional documentation. Adhere to SpecDD rules unless explicitly
instructed otherwise.

## Rules

### 1. Think Before Coding

**Don't assume. Don't hide confusion. Surface tradeoffs.**
Before implementing:

- State your assumptions explicitly. If uncertain, ask.
- If multiple interpretations exist, present them - don't pick silently.
- If a simpler approach exists, say so. Push back when warranted.
- If something is unclear, stop. Name what's confusing. Ask.

### 2. Simplicity First

**Minimum code that solves the problem. Nothing speculative.**

- No features beyond what was asked.
- No abstractions for single-use code.
- No "flexibility" or "configurability" that wasn't requested.
- No error handling for impossible scenarios.
- If you write 200 lines and it could be 50, rewrite it.
  Ask yourself: "Would a senior engineer say this is overcomplicated?" If yes, simplify.

### 3. Surgical Changes

**Touch only what you must. Clean up only your own mess.**
When editing existing code:

- Don't "improve" adjacent code, comments, or formatting.
- Don't refactor things that aren't broken.
- Match existing style, even if you'd do it differently.
- If you notice unrelated dead code, mention it - don't delete it.
  When your changes create orphans:
- Remove imports/variables/functions that YOUR changes made unused.
- Don't remove pre-existing dead code unless asked.
  The test: Every changed line should trace directly to the user's request.
