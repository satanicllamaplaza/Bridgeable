# BridgeAble product definition

## Problem

Musicians with high-frequency hearing loss (for example, a cellist who can no
longer hear upper-register notes clearly) need help hearing the notes they play
without changing what the audience hears.

## Target use

- Monophonic instruments (one note at a time, e.g. cello).
- Live performance: the performer gets a processed monitor output; the house
  output remains a clean copy of the input.

## Behavior

1. The player sets a **threshold frequency** where their hearing begins to roll
   off.
2. The player selects a **transition curve** — soft, medium, or hard — controlling
   how subtly or dramatically the support signal comes in.
3. The pedal analyzes the played note's fundamental frequency.
4. The input is pitched **down one octave**.
5. As the played note reaches the threshold, the octave-down copy is mixed into
   the performer's monitor output at a level shaped by the selected curve.
6. The house output stays clean and unprocessed.

## Design constraints

- Low latency monitor path so the support voice stays tight with the dry
  instrument.
- Safe output levels (limiting/headroom) for hearing-impaired users.
- Simple, legible pedal workflow: threshold, curve, blend/levels.
- Offline, deterministic behavior; settings persist across power cycles.
