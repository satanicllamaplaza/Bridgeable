# Musician Hearing Loss & the Octave-Down Monitoring Pedal

A research brief covering the hearing-loss mechanisms relevant to musicians, and an assessment of a proposed effects-pedal device that transposes a played fundamental down an octave when it enters a frequency band the player struggles to hear.

---

## Part 1 — Research findings

### Two distinct mechanisms

People conflate these, but they behave differently and matter differently to the device design.

**1. Cochlear damage (ear level) — a localized hole in the frequency map**

The cochlea is tonotopic: the basilar membrane is a mechanical frequency analyser, high frequencies at the base near the oval window, low frequencies at the apex. Damage is therefore spatially localized and appears on an audiogram as a *notch* — thresholds drop sharply across a narrow band (classically 3–6 kHz) and recover at 8 kHz.

Musical consequences, per Brian Moore's work on music perception:
- Weak high-frequency sounds (e.g. high piccolo notes) simply are not detected.
- Harmonics carrying the "bite" of violin or flute vanish, so timbre goes muffled/dull.
- Reduced frequency selectivity degrades pitch perception and temporal fine structure.

**2. Dead regions (more severe, same level)**

A stretch of cochlea where inner hair cells or neurons are gone entirely. Tones in that band are not heard as quiet notes — they are perceived as distorted, noise-like, often with no clear pitch. The audiogram *understates* the loss because loud tones in a dead band are detected by neighbouring intact regions ("off-frequency" or "off-place" listening), so the patient responds at threshold while receiving no real pitch information. Moore notes dead regions are probably uncommon in classical musicians but plausible in rock musicians and regular concert-goers. Diagnosis requires the TEN(HL) test, not routine audiometry.

**3. Diplacusis**

The same note perceived at two different pitches — typically one ear correct, the other shifted sharp or flat. Trained musicians detect shifts smaller than a semitone, making this disabling in a way it is not for a casual listener.

**4. Acquired amusia (brain level)**

Pitch or melody perception lost with an intact ear. Amusia occurs in roughly 35–69% of unselected stroke patients. Pitch and rhythm deficits dissociate: pitch amusia maps to posterior temporal damage, rhythm amusia to anterior temporal. A documented case (62-year-old musician, right MCA infarct) showed impaired melody discrimination and musical memory *with normal pitch discrimination and spectral resolution thresholds*.

### The musician-specific pattern

Musician hearing loss differs systematically from generic industrial noise-induced loss:

- The notch tends to sit at **6 kHz** rather than the classic 4 kHz. Zepidou et al. argue this is the signature of *music-induced* rather than noise-induced loss.
- It is **asymmetric, worse in the left ear**. In 162 Royal College of Music students (mean age 23.7, 86F/76M), the significant notch was at 6 kHz in the left ear only. Trumpet and trombone players showed the same left-ear trend as violinists, so it is not purely instrument geometry.
- Among 241 Dutch orchestral musicians, most had broadly normal hearing yet notched audiograms at 6 kHz; 51% reported tinnitus, 79% some degree of hyperacusis. Tinnitus was usually high-frequency and localised far left, not attributable to instrument.
- Highest exposure doses: brass players, and those seated in front of them.
- In pop/rock/jazz, amplification and stage monitors push daily levels to 95–110 dB(A). In an Israeli cohort, weekly playing hours predicted hearing loss better than years of playing.

### Standard hearing aids fail at music

This is the gap the device targets. From the University of Iowa musician-hearing protocol:
- Wide dynamic range compression (WDRC) may cause pitch distortion.
- Feedback cancellation and noise reduction may cause pitch distortion.
- Phase cancellation may cut out higher frequencies.
- Musicians report difficulty hearing themselves above certain notes, especially flute and piccolo.
- Automatic gain control may cut out volume suddenly, producing drops and missing chunks of music.

From Chasin: for music it is often better to simply *reduce* amplification in a damaged frequency region than to attempt pitch modification. Frequency transposition works well for speech but music is made of notes and harmonics that must occur at exact frequencies — a shift of half a semitone is enough to destroy musicality.

### Compensation strategies musicians already use

- Absolute or relative pitch lets a player "hear" music internally from the score.
- Kinesthetic memory and finger placement substitute for auditory feedback.
- Music theory and ear-training fill in missing intervals.
- Visual cues measurably aid melodic processing in amusia rehabilitation.

---

## Part 2 — Assessment of the proposed device

**Device concept:** instrument input → analysis → user sets a "struggle frequency" → when the played frequency approaches it, the signal is pitched down one octave and delivered through headphones.

### Verdict

Real need, partial solution. The need is documented; the mechanism is defensible; but the addressable case is narrower than the concept suggests.

### Why the mechanism is sound

- **An octave is an exact 2:1 ratio.** It preserves every harmonic ratio exactly, and halving preserves pitch class — a transposed C is still a C. This is a genuine advantage over the nonlinear frequency compression in hearing aids, which squishes high harmonics non-proportionally and produces dissonance.
- It matches the dead-region literature: if a band is unusable, shifting content out of it is the right *kind* of move.

### Where the design does and does not fit

| Damaged pattern | What the musician loses | Does octave-down help? |
|---|---|---|
| 3–6 kHz notch | Upper harmonics → brightness, "bite", bow/breath noise | No — the fundamental was already audible; moving it lower adds nothing |
| High register played *into* the notch (piccolo, flute, violin high positions, piccolo trumpet) | Actual fundamentals | Yes — this is the case the device fits |
| Cochlear dead region | Pitch itself; tones sound noise-like | The right mechanism, but the audiogram understates it; TEN testing needed to confirm the region |
| Diplacusis / asymmetric loss | Same note heard at two pitches, or one ear worse | Shifting one ear risks worsening the binaural mismatch |

**Key structural point:** what a musician calls their "struggle frequency" is usually a band of *harmonics*, not a band of fundamental notes. A cello's fundamentals run roughly 65 Hz–1 kHz with harmonics climbing above that. A cellist with a 6 kHz notch has a harmonic problem; their struggle frequency is essentially never where a fundamental note lies.

Since the device targets **fundamentals**, the addressable population is players whose *played register* enters the damaged band: piccolo, flute top register, violin/viola high positions and harmonics, piccolo trumpet, and singing. Not cello in the common case.

### Two constraints on the music itself

1. **Tinnitus and hyperacusis are untouched.** In the Dutch orchestral cohort, 51% had tinnitus and 79% some hyperacusis. Transposition addresses neither.
2. **It is a monitoring aid, not a treatment.** It changes what the player hears, not the ear.

---

## Part 3 — Practical engineering notes

### Trigger behaviour

A frequency-triggered switch engages and disengages mid-phrase as the player crosses the threshold, producing a step discontinuity in pitch. Musically rough even when the note is correct.

Two options:
- **Hysteresis + short crossfade** around the threshold — keeps it automatic but smooths the transition.
- **Footswitch** — the player engages octave-down deliberately when heading into the register. Simpler to build, probably plays better.

### Pitch detection

"Near that frequency" requires tracking the fundamental. Harmonic-rich instruments are the classic failure case for pitch detection: autocorrelation and its relatives routinely return **octave errors** (reporting the 2nd harmonic as the fundamental, or half of it). In this device an octave error would misfire the shift.

### Latency budget

This is the tightest constraint. Acoustic self-monitoring is the least forgiving case in the literature.

| Source | Figure |
|---|---|
| Perceptual threshold, general self-monitoring | ~10 ms |
| Recommended for digital musical instruments (Wessel & Wright 2002) | under 10 ms |
| In-ear monitor guidance (Shure) | 5 ms or below |
| Lester & Boley, measured tolerance live | 1.4 ms to 42 ms, instrument- and monitoring-dependent |
| "Good" rating thresholds in that study | ~18 ms electric bass, ~30 ms keyboard |
| Self-monitoring via network/ADC path | becomes unnatural above ~2 ms |

Note the mitigation confusion: a cellist playing acoustically still hears the instrument via bone conduction and air while the headphones arrive late, producing a doubled, comb-filtered result. Headphones-only monitoring does not remove this.

**The core conflict:** pitch shifting is a windowed operation, and the window needed for a clean shift is exactly the latency budget you do not have.

---

## Part 4 — Open questions to research next

1. Does the target band contain fundamentals or only harmonics, for the specific instrument and register? (Determines whether the project is viable at all.)
2. What is the minimum analysis window for reliable fundamental detection at the target register, and what does that force the latency to be?
3. How would the device handle a dead region — is TEN(HL) testing or some proxy needed to distinguish "quiet note" from "no pitch at all"?
4. Behaviour in an ensemble: the player still hears the acoustic instrument alongside the delayed/transposed headphone signal.
5. Whether a deliberate footswitch or automatic hysteresis is the better interaction model.

---

## Sources

- Moore, B. C. J. — *Effects of Sound-Induced Hearing Loss and Hearing Aids on the Perception of Music* (Cambridge repository)
- Moore, B. C. J. — *Dead Regions in the Cochlea: Diagnosis, Perceptual Consequences, and Implications for the Fitting of Hearing Aids* (2001)
- Chasin, M. — *The Problem with Frequency Transposition and Music*, Hearing Health & Technology Matters / The Hearing Review (2020)
- Iowa Head and Neck Protocols — *Musicians with Hearing Aids* (University of Iowa)
- Royal College of Music research online — *Evidence of noise-induced hearing loss among orchestral musicians*
- *Noise induced hearing loss and other hearing complaints among musicians of symphony orchestras* — Int. Arch. Occup. Environ. Health
- Zepidou, Dance & Hassan — longitudinal study of hearing loss amongst classical musicians (IOA)
- *Harmonic Frequency Lowering: Effects on the Perception of Music Detail and Sound Quality* — PMC4737978
- *Diplacusis — The Strange World of People with Double Hearing* — Hearing Loss Help
- *Acquired amusia after a right middle cerebral artery infarction — a case study* (2024)
- *Neural Basis of Acquired Amusia and Its Recovery after Stroke* — PMC6601900
- Lester, M. & Boley, J. — *The Effects of Latency on Live Sound Monitoring* (AES Convention Paper 7198)
- McPherson et al. — NIME 2016 (embedded platform latency figures)
- Sound Latency Test / Sonarworks / zZounds — latency perception summaries (secondary)
