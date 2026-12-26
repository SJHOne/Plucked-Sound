# Plucked Sound: VST3 instrument

**Status:** steps 1 to 6 built, 2026-12-26, and the manual and Help of step 8; version 0.3.0, installed for Cubase. Stephen on 0.1.0: "sounds great, proceed"; on 0.2.0: "Sounds great". The manual is made by `manual/build.py`, and is packed in the plugin. On GitHub since 2026-12-26: private repository `SJHOne/Plucked-Sound`, draft release v0.3.0; Stephen publishes. Left: the Studio (7). The drone waits.

**Settled while building steps 5 and 6:** a store keeps a whole sound with its key, not a stroke: the sound is all in the settings. A click keeps on an empty card, and brings back and plays a full one. The graphics went straight into the plugin, with no mock-up first. **About** says "Inspired by the plucked strings of Delia Derbyshire and Dick Mills"; ask whether he wants a dedication or a quotation.

**Artwork:** `art/bench.py` (Blender, about a minute), then `art/pack.py`. The knobs are the ones made for Piano Scrape.

**To build and check:** `sh build/full.sh`. `trial/against.py` compares the engine with the approved trials; `tests/check.sh` runs every check at once.

**Changed while building:** the ring modulator is always before the filter: it works on each note, and after the filter it would need one filter for every note. Turning over needs no preparing: each harmonic is run backwards. There is no buzz in any trial or preset; it is an extra control.

## Aim
A plucked wire, box or rubber band, played as the Radiophonic Workshop would have: one pluck, copied at a different speed for each note, and treated. Named by Stephen. He asked for all three kinds of pluck and a variety of processing, including ring modulation.

## What is known about the original (1963)
- **What was plucked.** Dick Mills, several times: one steel wire tightened along a 19-inch rack panel or a length of metal channel, plucked with Delia Derbyshire's thumb [1][2]. Others say a string over a wooden box, or a string and a rubber band [3]. The accounts conflict, so all three are offered.
- **Dick Mills's account to Ray White, with a sketch [4],** the best evidence so far. The steel wire ran along the length of a standard 19-inch blanking plate from a jackfield bay. The sketch shows the plate as a **shallow open tray**: a flat bottom, two long sides turned up, and a turned-up end with a hole that the wire passes through. The wire is held clear of the bottom, at its ends only.
- **One recording, made into a loop,** then re-recorded at different speeds into a library of tuned notes. Mills says this changed the timbre of each note. He says echo, feedback or filtering would have changed it further "if" applied, so he does not say that they were.
- **Brian Hodgson [4]:** Delia Derbyshire "was fond of a bass made from a tea chest and broomstick", but Hodgson does not know whether it was used here. So the box is a **tea-chest bass**.
- **Every pluck differs,** in its first sound and in how its harmonics die away (Ray White's remark [4]).
- **What was done.** The pluck was copied faster and slower for each note, then cut to measure and joined [1].
- **A second sound under it.** A short upward swoop from a square-wave oscillator at the front of the notes, which Mills called a "nyeep" [2]. Without it, a pluck alone will not sound right.
- **One measured note [1]:** E, 83 c/s, with the 2nd, 4th and 8th harmonics strong, the 8th nearly as loud as the 1st, and two strong partials between 1200 and 1500. The author's own rack panel did not reproduce it.
- **Not known:** the speed of the first recording, how fast it dies away, and what filtering was used. Stephen's sample answers most of this.

## The sample
Put it in `E:\Claude\Plucked Sound`. WAV or FLAC is best, and an MP3 will do. Best of all is a stretch with several different notes, because partials that move with the pitch belong to the tape copy, and partials that stay put belong to a filter. **For measuring only: never in git, never in the plugin.**

## Measured from Stephen's sample (`01 - Bassline.mp3`, 2026-12-25: measuring only)
- **Two sounds:** a low drone and a pluck. **Stephen: only the pluck, for now.** So the swoop oscillator below is put off, not dropped.
- The drone starts about 75 ms before the pluck, near 72 c/s, and climbs to the note at 82. It is cut dead about 70 ms after the third pluck, and leaves that pluck ringing alone for a quarter of a second: the best stretch to measure.
- **The pluck,** at 81.7 c/s: the 4th harmonic is the loudest, then the 8th, 1st and 2nd, 8 to 9 dB down. Even harmonics up to the 20th are far stronger than their odd neighbours. A guess at why: a wire tugs its ends twice in each vibration, and the plate sounds the tugs. The high ones die at about 40 dB a second, the low ones hardly at all.
- **Copies:** the same place in the pattern has the same recording, bar after bar (match 1.000). Different places have different ones, and G is not simply E speeded up: its 5th harmonic is the loudest. So there were several plucks or treatments, not one.
- **Pitches:** E 81.7, G 97.1, D 72.7, all about 15 cents flat of today's. A bar is 0.856 s, in triplets of 0.143.

## Sound
| Pluck | String | Body | Character |
|---|---|---|---|
| **Steel wire on a plate** | Stiff, bright, long | Folded steel tray, 19 inches long, which rings and buzzes | The jackfield plate |
| **Tea-chest bass** | Twine, soft and short. Leaning on the broomstick changes the pitch, so notes can slide | Thin plywood chest, with a few broad low resonances | Deep and woody |
| **Rubber band** | Slack; the pitch falls as it settles | Small tin or box | Twang, comic or menacing |

- **Pluck controls:** place along the string, strength, thumb to plectrum, tightness, ring, body amount, buzz against the panel.
- **Two ways to play:** *Tape*, one pluck copied at the speed for each key, so that low notes are longer and darker (the authentic one, and how it starts); or *Played*, each key plucked at its own pitch. In Tape, a knob sets which note was recorded.
- **Swoop:** the square-wave oscillator under the note: how loud, how far below it starts, how fast it rises.
- **Slide** between notes held together, and pitch bend.
- **Vary,** as in Piano Scrape: in Played, each pluck differs in place, strength and tension. In Tape every note is a copy of the same pluck, as the original's were. At 0, exports are identical.

## Treatments, each with a switch
1. **Ring modulator:** its own oscillator, or one that follows the key; how much. Diodes for a rough one, or a clean multiplier. The Studio's is reused.
2. **Filter:** low, high, and a peak to lift the harmonics that the original has strong.
3. **Tape:** recorded too loud, for warmth and bite.
4. **Wobble:** the slow unsteadiness of a tape machine.
5. **Chop:** cuts each note to a length, in time with the song, with a clean tape cut.
6. **Turn over:** backwards, for keys and WAV files.
7. **Echo:** tape echo, free or in time with the song.
8. **Plate.**

The order is fixed at first, except that the ring modulator can go before or after the filter.

## Window
A bench seen from above, with the chosen object on it: the folded plate with its wire, as in Mills's sketch but drawn afresh; the tea chest and broomstick; or the rubber band. **Pluck it with the mouse:** press on the string, pull, and let go. Where you hold it and how far you pull are the sound. It shakes and blurs as in Piano Scrape. Below it, the treatments as a row of small units. Eight stores, Play again, Drag as WAV, Help and About, all reused.

## Steps
Each is finished and checked before the next.
1. **Measure and try.** The trials can begin before the sample arrives, from the one published measurement and the sketch, and be corrected when it does. Analyse the sample: partials, how each dies away, the swoop, how notes of different pitch compare. Then trial WAVs: each of the three plucks, dry; a line of our own on the steel wire with the swoop; the same treated. *Done when:* Stephen likes them.
2. **Engine** in C++, matching the trials, with tests. Under 5% of a core for eight notes.
3. **Playable plugin, plain drawing:** keys, plucking by mouse, both ways to play. *Done when:* Stephen likes the feel in Cubase.
4. **Treatments,** including the ring modulator; presets.
5. **Stores, WAV, automation.** *Done when:* a song reopens and exports the same twice.
6. **Graphics:** a still picture for approval, then the build.
7. **With the Studio:** in a slot, and as WAVs on the shelf.
8. **Manual, Help, About, release.**

Checks at every step: engine tests, host tests, window tests, pluginval at strictness 10, processor cost measured.

## Settled unless Stephen says otherwise
- JUCE 9, C++17, VST3 and a program that runs alone, 64-bit Windows; GNU AGPL 3; local git until he asks for GitHub.
- An instrument only. Several notes at once, with a switch for one at a time.
- Presets and demonstrations are our own tunes. The bassline itself is Ron Grainer's music, so it is not included.
- No BBC names in the plugin; not made or endorsed by the BBC.

## Risks
- **The original's sound may owe as much to its treatment as to the pluck.** Step 1 finds out before anything is built.
- **A sample taken from the finished theme** carries other layers and echo with it, which limits what can be measured.

- **Dick Mills doubts that it can be matched with modern equipment [4].** The aim is a convincing instrument of the same kind, not a perfect copy.

## A real one
Ray White suggests simply stretching a wire along a panel and plucking it [4]. If Stephen has a 1U or 2U steel blanking plate with folded edges, a guitar string or piano wire tightened along it would give clean plucks to measure, with nothing else mixed in, and ones that may be bundled because they are his own. Optional: the plan does not depend on it.

## Sources
1. https://www.effectrode.com/knowledge-base/whos-on-first-bass-making-of-the-the-doctor-who-bass-line (read)
2. https://wikidelia.net/wiki/Doctor_Who (read)
3. https://www.theregister.com/2013/11/19/doctor_who_theme_elements_examined/?page=3 (search summary only: the page would not open)
4. https://whitefiles.org/rwz/2023_dr_who_bassline.pdf (Ray White, 2023, quoting Brian Hodgson and Dick Mills; read, found by Stephen). The sketch and text are in copyright: not to be copied into the plugin or manual.
