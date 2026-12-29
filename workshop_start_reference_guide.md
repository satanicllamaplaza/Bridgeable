# Workshop Start Reference Guide

This document captures the agreed plan for the **workshop** ecosystem so a new
session can pick it up without re-deriving the architecture.

It was written while finishing the BridgeAble project. Move this file into the
`workshop/` directory when setting up the separate workshop repo.

## Purpose

The workshop connects projects, learning material, available parts, and future
ideas in one local workspace:

```text
Inventory → Cookbook idea → Project → Lessons
                    ↕                     ↕
                Library ◄────────────────┘
```

- **Inventory** records parts on hand.
- **Cookbook** stores project ideas before they become projects.
- **Laboratory** holds the actual project repositories.
- **Library** holds deep, general reference notes on concepts, protocols,
  components, and techniques used across projects.
- **Project lessons** (`<project>/lessons/`) are short, concrete lab notes about
  what happened in a specific project.

## Directory layout

```text
workshop/
├── README.md
├── .gitignore                  # ignores laboratory/
├── cookbook/
│   ├── README.md               # ideas by status
│   ├── ideas/
│   │   └── <idea-slug>.md
│   └── templates/
│       └── idea.md
├── inventory/
│   ├── README.md
│   ├── boards.md
│   ├── displays.md
│   ├── power.md
│   └── parts.md
├── laboratory/                 # gitignored; project repos live here
│   └── BridgeAble/
├── library/
│   ├── README.md               # index of categories and notes
│   ├── electronics/
│   │   ├── protocols/          # i2s.md, spi.md, i2c.md, uart.md
│   │   ├── components/         # sgtl5000.md, ili9341.md, rotary-encoder.md
│   │   └── power/              # common-ground.md, decoupling.md, regulators.md
│   ├── audio/                  # gain-smoothing.md, octave-divider.md, etc.
│   └── software/               # interrupts.md, debouncing.md, lvgl.md, etc.
└── templates/
    ├── LESSON_PLAN_TEMPLATE.md
    ├── CONCEPT_NOTE_TEMPLATE.md
    └── PROJECT_IDEA_TEMPLATE.md
```

The workshop starts as its own git repository. `laboratory/` is listed in
`.gitignore` because every project inside it is its own repository.

## Linking rules

1. **Workshop links to laboratory, never the reverse.**
   - Workshop library/cookbook notes may link to project lessons under
     `laboratory/<Project>/lessons/...`.
   - Project repos and project lessons must not link out to `workshop/`. They
     stay self-contained so cloning or moving a project never breaks its links.
2. **Use local relative paths.**
   - This workspace is primarily for local use on the owner's machine.
   - GitHub rendering does not need working cross-repo links; when the workshop
     is cloned elsewhere, clone project repos into `laboratory/` and the local
     links resolve again.
3. **Project lesson frontmatter uses plain topic labels, not links.**
   - Example: `topics: [i2s, audio-graph, gain-smoothing]`
   - These are searchable names; they do not create dependencies on the
     workshop directory.

Example link from `workshop/library/electronics/protocols/i2s.md` to BridgeAble:

```markdown
## Used in

- [BridgeAble 04 — Audio Path and Codec](../../../laboratory/BridgeAble/lessons/04-audio-path-and-codec.md)
```

## Frontmatter convention

Frontmatter is a YAML metadata block at the top of a Markdown file, between `---`
lines. It stays out of the body text and gives notes consistent metadata for
searching, indexing, and future scripts.

### Project lesson / lab note

```markdown
---
project: bridgeable
lesson: 04
title: Audio Path and Codec
topics: [i2s, audio-graph, gain-smoothing, sgtl5000]
status: unread
updated: 2026-12-29
---
```

- `status`: `unread`, `read`, or `verified` (owner actually read/checked it).
- `topics`: kebab-case plain labels; not links.

### Library concept note

```markdown
---
title: I2S (Inter-IC Sound)
area: electronics/protocols
status: sourced
related: [sgtl5000, audio-graph]
sources: [NXP I2S spec, SGTL5000 datasheet]
---
```

- `status`: `draft`, `sourced`, or `verified`.
- `area` mirrors the folder path for easy indexing.
- `related` lists other concept slugs.

### Cookbook idea

```markdown
---
title: Portable Spectrum Visualizer
status: seed
created: 2026-12-29
parts: [raspberry-pi, display]
library: [spi, power-rails]
project:
---
```

Status values: `seed`, `cooking`, `active`, `paused`, `done`.

## Document roles and templates

### Project lessons (`<project>/lessons/`)

Short, concrete lab notes. They record the build decisions, pin choices,
failures, and gotchas for that project. They are **not** meant to teach a concept
from scratch; deep explanation belongs in the library.

Use `templates/LESSON_PLAN_TEMPLATE.md`. Each project has its own copy of the
template/lessons structure. The project `lessons/README.md` holds reading order,
progress checklist, current-state snapshot, and internal links.

### Library concept notes (`library/`)

Deep, general reference notes. Each note should stand alone for someone who has
never seen the topic. Suggested sections:

```markdown
---
title:
area:
status: draft
related: []
sources: []
---
# Title

## Plain-language definition
## What it is / why it exists
## How it works
## Key details / values / failure signatures
## Related concepts
## Sources
## Used in
- [Project lesson link]
```

- Write thorough explanations once per concept, not once per project.
- Link to project lessons where the concept was actually used.
- Avoid burying project-specific quirks here; put those in the project lesson
  and reference it.

### Cookbook ideas (`cookbook/ideas/`)

One file per idea, using the idea template. Record what the project would do,
parts needed (link inventory entries), library topics to learn/use, rough
steps, and next action. When an idea starts, set `status: active` and fill
`project` with the path under `laboratory/`.

### Inventory (`inventory/`)

Start with category tables rather than over-engineering. Useful columns:
`item`, `qty`, `status`, `location`, `notes`, and optional `library` link.

Seed categories for the existing parts; split further only when needed.

## Workflow

1. **Add parts** to `inventory/` categories as they are acquired.
2. **Capture ideas** in `cookbook/ideas/` using the idea template.
3. **Pick an idea** and create its project repo under `laboratory/<Project>/`.
4. **During the build**, keep the project's own docs current (README, docs,
   lessons notes as needed).
5. **Start/update library notes** for concepts used in the project. Seed with
   what is already known; expand as the project teaches new details.
6. **When a milestone/project is done**, write or refresh project lessons and
   add links in library concept notes back to the relevant lessons.

## Seed plan from BridgeAble

Initial library concepts worth creating from the BridgeAble work:

- `electronics/protocols/i2s.md`
- `electronics/protocols/spi.md`
- `electronics/protocols/i2c.md`
- `electronics/power/common-ground.md`
- `electronics/components/sgtl5000.md`
- `audio/gain-smoothing.md`
- `audio/octave-divider.md`

BridgeAble's eight lessons already have frontmatter with `topics` labels. The
workshop library notes can link back to the relevant BridgeAble lessons under
`laboratory/BridgeAble/lessons/`.

## Immediate next steps for the workshop repo

1. Move this guide into `workshop/` as reference documentation.
2. Add `.gitignore` containing `laboratory/`.
3. Add `README.md` explaining the workshop layout and linking rules.
4. Add missing templates: `CONCEPT_NOTE_TEMPLATE.md` and
   `PROJECT_IDEA_TEMPLATE.md`; keep `LESSON_PLAN_TEMPLATE.md` in sync with the
   project template.
5. Create `inventory/README.md` and category tables.
6. Create `cookbook/README.md`, `cookbook/ideas/`, and idea template.
7. Create `library/` category folders and `library/README.md`.
8. Seed the first BridgeAble-derived concept notes and link them to BridgeAble
   lessons.

## Decisions already made

- Ecosystem root is named **workshop**.
- Workshop is its own git repo.
- Project repos live under `workshop/laboratory/` and are gitignored there.
- Links are one-way: workshop → laboratory. Project repos do not link back.
- Links use local relative paths; GitHub cross-repo links need not work.
- Keep project directory name `lessons/`; refer to the documents as project
  lessons or lab notes in prose.
- Library notes use nested topic folders and are linked manually for now;
  automation/index generation can be added later if it becomes useful.
- Frontmatter on lessons/concepts/ideas is lightweight metadata; project lesson
  `topics` are plain labels, not links.
