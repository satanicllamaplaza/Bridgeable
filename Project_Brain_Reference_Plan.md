# Project Brain — Reference Plan

**Status:** draft, not yet implemented
**Started from:** BridgeAble (`lessons/`, `LESSON_PLAN_TEMPLATE.md`)
**Purpose:** a readable second brain built out of my own projects — where a concept can be read properly (textbook depth), then followed into the project lessons where I actually used it.

---

## 1. The core idea

Two kinds of document, with different jobs. Neither duplicates the other.

| | Concept note | Project lesson ("lab note") |
|---|---|---|
| Lives in | `brain/concepts/` | `<project>/lessons/` |
| Job | Teach the subject generally, in depth | Record what happened in *this* project |
| Style | Textbook / reference | Lab notebook |
| Length | Long, thorough, sourced | Short, concrete |
| Changes when | I learn more about the subject | The project changes |
| Author | AI draft + my verification | AI, from the actual repo |

**The rename that matters:** project lessons are **lab notes**, not lessons. They are not the teaching material. They are the *evidence* — what was wired, what broke, what the numbers were. The teaching happens in the concept notes. This keeps lab notes short (a good thing) and stops them pretending to be a tutorial.

A lab note is allowed to be terse and slightly ugly. A concept note is not.

### The reading loop this is built for

1. Open a concept note: `concepts/i2s.md`
2. Read a solid, sourced explanation of I2S
3. Follow "Where I used it" links into the exact lab notes and code where it was applied
4. (Later) come back to those links as worked examples when the concept fades

The links are the product. The notes are the payload.

---

## 2. Directory layout

```
brain/                          # the aggregator repo
├── README.md                   # how the brain works, reading order
├── concepts/
│   ├── README.md               # generated index, grouped by area
│   ├── i2s.md
│   ├── audio-graph.md
│   ├── gain-smoothing.md
│   ├── rotary-encoder.md
│   └── ...
├── maps/                       # Maps of Content: curated reading paths
│   └── embedded-audio.md       # "if you want to understand the pedal, read these in order"
└── templates/
    ├── concept-note.md
    └── lab-note.md
```

Projects stay where they are (separate repos, e.g. `Bridgeable/`). The brain links *into* them; it does not copy. Relative links across repos only work if they're siblings on disk, so either:

- keep all project repos as siblings of `brain/` and use `../../Bridgeable/lessons/...`, or
- link to the GitHub URL with a pin (commit hash or `blob/main`) for stability.

Mention the local-vs-GitHub choice once in the README; pick one, don't mix.

### Per-project addition

```
<project>/
├── lessons/                    # lab notes (renamed conceptually, directory name optional)
│   ├── README.md               # reading order, progress checklist, project snapshot
│   ├── 01-....md               # each with concept frontmatter
│   └── ...
└── LESSON_PLAN_TEMPLATE.md     # the template for lab notes
```

Lesson files keep numbered names for reading order. Keep headings stable — they become link anchors (`#codec-setup`).

---

## 3. Frontmatter: the link edge

Every lab note declares the concepts it touches. This is the single piece of metadata the whole aggregator is generated from.

```yaml
---
lesson: 04
title: Audio Path and Codec
project: bridgeable
concepts: [i2s, audio-graph, gain-smoothing, sgtl5000]
status: read          # unread | read | verified
updated: 2026-12-29
---
```

Rules:

- `concepts` slugs are kebab-case, one per concept note, and **must match a real file** in `brain/concepts/` (or be created by the next pipeline run).
- `status` is per lab note: did I actually read it. `verified` means I checked it against the hardware/behaviour.
- Concept notes carry their own status (see §5) — the two are independent.

Concept notes do **not** store the reverse list in frontmatter. "Where I used it" is generated from lab-note frontmatter, so it can never go stale.

---

## 4. Concept note template

```markdown
---
concept: i2s
area: embedded-audio          # grouping for the index
status: draft                 # draft | sourced | verified
sources: [NXP I2S spec, SGTL5000 datasheet §2.4, PJRC audio docs]
---
# I2S (Inter-IC Sound)

> One-paragraph plain-language definition.

## What it is / why it exists
## The lines
## Frame structure and alignment modes
## Clock arithmetic
## The codec side
## What the Teensy Audio Library adds        <- library-specific layer
## Failure signatures                        <- how it breaks, and how to tell
## Gotchas
## Sources
## Where I used it                           <- generated; do not hand-edit
```

### Depth target for a concept note

"Solid read" means it should stand alone for someone who has never touched the subject. For I2S, that concretely means covering:

- what the bus replaces (analog vs. SPI/PCM, why a continuous clocked stream is needed)
- the lines: SCK/BCLK, WS/LRCLK, SD, MCLK — and who drives each; master/slave is the thing that trips everyone
- frame structure: 32-bit slots, WS low = left, the one-bit delay that makes Philips I2S *not* left-justified, plus right-justified
- clock arithmetic: `BCLK = fs × bits × channels`; MCLK typically 256×fs for SGTL5000
- codec registers: format, data alignment, sample rate; why a wrong MCLK ratio shows up as pitch
- the Teensy Audio Library layer: 128-sample blocks, 44.1 kHz, `AudioMemory` as a block queue, `i2s1` in / `i2s2` out
- failure signatures: silence (WS polarity/format), noise (alignment), pitch error (MCLK) — and how to distinguish them with a scope or meter
- sources: NXP I2S spec, SGTL5000 datasheet section, PJRC audio docs

A note that is shorter than that is not finished. A note that is longer than that is probably wandering.

### Verification status

An AI-written concept note reads beautifully and is occasionally wrong about bit alignment or register defaults. So:

- `draft` — written, no sources checked
- `sourced` — claims traced to datasheet/spec, cited in §Sources
- `verified` — confirmed against real hardware in a project (this is where lab notes earn their keep)

A `verified` concept note must have at least one "Where I used it" link to a lab note marked `verified`.

---

## 5. "Where I used it" section (generated)

```markdown
## Where I used it

- [Bridgeable 04 — Audio Path and Codec](../../Bridgeable/lessons/04-audio-path-and-codec.md#codec-setup)
  — SGTL5000 line-in, 256×fs MCLK, `AudioMemory(80)` block queue
- [Project N 0x — ...](#)
  — different codec, same clock math
```

Each entry: link to the lab note (with section anchor when useful) + one line on *what this project did with the concept*. Not a copy of the lesson.

Generation rule: walk every lab note's frontmatter, group by concept slug, emit this section. Hand-edits get overwritten — the one-line descriptions come from the lab note itself (a `concept_notes:` map in frontmatter, or the note's "Key terms" table).

---

## 6. The two-pass pipeline

**Pass A — lab notes (per project, when the project is done).**
Existing flow. Prompt tightened: be terse, be concrete, don't teach — record. Emit frontmatter with `concepts`. Update `lessons/README.md` with reading order and snapshot.

**Pass B — concept notes (after a project's lab notes exist).**
1. Collect all `concepts` slugs from the project's lab notes.
2. For each slug:
   - **not in `brain/concepts/`** → create it from `templates/concept-note.md`, write the textbook section, set `status: sourced`, and add the "Where I used it" entry.
   - **already exists** → append/refresh the "Where I used it" entry; if the project taught something new (a failure signature, a register quirk), add it to the relevant section and bump status.
3. Regenerate `concepts/README.md` index.

Rule: **thorough writing happens once per concept, not once per project.** Pass B is the only place long prose gets written.

---

## 7. What I'd need to build

- [ ] `brain/templates/concept-note.md` and `lab-note.md`
- [ ] Concept slug list convention (kebab-case, flat namespace in `concepts/`)
- [ ] Update `LESSON_PLAN_TEMPLATE.md` → lab-note template: add frontmatter block, drop "teaching" framing
- [ ] Rename/annotate `lessons/` as lab notes in the README (directory name can stay `lessons/`)
- [ ] Pass B prompt: read frontmatter → create/update concept notes
- [ ] Index generator: `concepts/README.md` from `area:` in concept frontmatter
- [ ] Backfill BridgeAble: tag its 8 lessons, create `i2s` and 2–3 others as the first real concept notes
- [ ] Decide local relative links vs. GitHub URLs

---

## 8. Open questions

- **Anchor stability:** `#codec-setup` works on GitHub and most renderers; headings that get renamed break links silently. Do I keep a `sections:` list in frontmatter, or just accept it?
- **Flat `concepts/` or folders?** Flat + `area:` frontmatter is simpler to generate; folders mean the path carries meaning. Start flat.
- **Do maps/ earn their place?** A reading path ("understand the pedal, in order") is worth writing by hand once there are 5+ concept notes; skip until then.
- **Scope creep guard:** if a concept note starts describing one project's quirks in detail, that belongs in the lab note, linked from here.
- **Naming:** "lab notes" vs. the existing `lessons/` directory — keep the directory and fix the word in prose, or rename the directory too? (Leaning: keep `lessons/`, call them lab notes in prose — avoids breaking existing links.)
