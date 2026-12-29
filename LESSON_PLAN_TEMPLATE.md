# Lesson Plan Template

Use this template when a project is ready to be turned into a set of lesson
notes. The goal is to explain the project clearly without walking through every
line of code: focus on the big picture, the hardware choices, the signal flow,
and the practical lessons learned.

Each project gets its own `lessons/` directory in the project root:

```text
lessons/
  README.md              # course overview, lesson order, progress checklist
  01-topic.md
  02-topic.md
  ...
```

Keep lessons readable in one sitting. Prefer concrete examples and diagrams from
the actual project over generic textbook explanations. Project lessons are
self-contained lab notes; keep deep general explanations in the separate
workshop library rather than linking project repos back out to it.

## Frontmatter

Each lesson file starts with a lightweight metadata block between `---` lines.
It is not part of the rendered body; it gives notes consistent labels for
searching, progress tracking, and future indexes.

```yaml
---
project: project-name
lesson: 01
title: Lesson Title
topics: [topic-one, topic-two]
status: unread
updated: YYYY-MM-DD
---
```

- `project` — lowercase project identifier.
- `lesson` — two-digit lesson number matching the filename.
- `title` — human-readable lesson title.
- `topics` — kebab-case plain topic labels. These are names, not links; do not
  make project lessons depend on a workshop/library directory.
- `status` — `unread`, `read`, or `verified`.
- `updated` — date of the last meaningful revision.

## Project-level setup

1. Create `lessons/` in the project root.
2. Add `lessons/README.md` containing:
   - One-paragraph project summary
   - Suggested reading order
   - Checklist of lessons
   - Note that lessons are updated if the project changes
3. Create one Markdown file per lesson, numbered in reading order.
4. Link to existing docs/source files instead of duplicating large reference
   tables.
5. Ask the project owner which topics to emphasize before writing.

## Per-lesson template

```markdown
---
project: project-name
lesson: NN
title: Lesson Title
topics: [topic-one, topic-two]
status: unread
updated: YYYY-MM-DD
---

# Lesson NN: Title

## Goal
One or two sentences describing what the reader should understand after this
lesson.

## Big picture
Plain-language explanation. Start with the problem or purpose, then explain the
solution. Keep it short.

## Key terms
- **Term** — short definition.
- **Term** — short definition.

## Diagram
A small ASCII or text diagram showing the relevant flow, wiring, or structure.

## How it works in this project
Explain how the idea is actually used here. Link to the files or docs that show
the implementation. Mention specific pin numbers, components, settings, or
values when they help.

## Why we chose it / tradeoffs
Explain the decisions and alternatives. Include what was rejected and why when
that is useful.

## Common gotchas
Practical mistakes, surprising behavior, or safety notes.

## Check yourself
A few questions the reader should be able to answer, or a short "explain this
back" prompt.

## Optional hands-on
One small observation, test, or experiment if it helps reinforce the lesson.
```

## Writing guidelines

- Explain the purpose before the mechanism.
- Keep code references at the module/function level, not line-by-line.
- Use real project names, pins, and values.
- Call out unresolved issues and things that changed during the build.
- Define jargon the first time it appears.
- Use tables for pin maps and signal flow; use short ASCII diagrams for systems.
- Do not edit generated files to illustrate a lesson; point to the source of
  truth instead.
- Keep project lessons self-contained: link to files within the project, not
  out to a separate workshop/library directory.
- Add frontmatter to every lesson; keep `topics` as plain kebab-case labels
  rather than links.
- Mention safety/power limits explicitly where hardware is involved.
