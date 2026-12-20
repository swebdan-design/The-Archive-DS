# The Archive — game concept

*A Synth Centric game for Nintendo DS. Concept and direction: Dan Schwebel.*

![All fourteen rooms](mockups/all_rooms.png)

## One line

A teenager inherits Grandad's box of strange objects. Each object opens a room from the real history of music technology, from the first electronic instruments to code and controllers. Each room teaches one thing a modern DAW does, records a track onto your mixtape, and adds a block to a DAW window that grows as you play.

## The world

In the near future everyone says music is better than ever. An AI called ARIA writes a fresh song for you every morning. Nobody hums anything any more.

Your grandad has just died and left you a box in the attic. It has fourteen objects in it, each with a tag in his handwriting. Each object opens a room. In the room you meet the people and the machines behind that moment, then you get your hands on the machine.

## Structure (Retro Game Challenge style)

Each room follows the same loop:

1. **Object**: tap it in the box (bottom screen grid).
2. **Grandad's notes**: 3–4 short cards with his portrait, covering the real history (people, dates, machines).
3. **Play**: a playable, faithful interface on the touch screen. Three goals appear on the top screen.
4. **Record**: press START to record your track to the mixtape.
5. **DAW moment**: a new block lights up in the Archive DAW window, named after the DAW skill you just learned.
6. **Noise Floor**: an issue of Grandad's zine unlocks (2 pages each, 14 issues).
7. **Archive Index**: dates and names are logged in the index, a quiet reference book.

## The fourteen rooms

| # | Room | Object | DAW skill | The machine you play |
|---|------|--------|-----------|----------------------|
| 0 | Signals | A museum ticket | Pitch + notes as data | Theremin field and a punched player-piano roll |
| 1 | Tape | A reel of tape | Clips + loops | Reel-to-reel: cut, reverse, change speed (Schaeffer, Delia Derbyshire) |
| 2 | Listening | A field recorder | Recording | DS-mic field recorder; R. Murray Schafer's soundscapes |
| 3 | Patch | A patch cable | Synthesis | Modular: VCO > VCF > VCA, envelope, 8-step sequencer (Moog, Buchla) |
| 4 | Sound System | A dub plate | Mixer + sends | Dub desk: mutes, echo, spring reverb, crossfade to a break (King Tubby, Kool Herc) |
| 5 | Rhythm Machines | A step card | Step sequencing | 16-step drum machine plus a 3-voice chip synth (808, NES/Game Boy) |
| 6 | MIDI | A MIDI cable | Piano roll + tracks | Piano roll; DX7 / FM; Atari ST |
| 7 | Sampler | A floppy of breaks | Sampling | 16 pads, chop, swing, pitch (Fairlight, SP-1200, MPC) |
| 8 | Tracker | An Amiga disk | Patterns as text | 3-channel tracker with hex rows (Amiga, demoscene) |
| 9 | Generative | A cassette of loops | Rules + probability | Three phasing loops, chance and drift (Eno, Reich) |
| 10 | Studio | A CD-R | Mixer + automation | Timeline, faders, EQ / compressor / Auto-Tune inserts |
| 11 | Software | A USB stick | Clips + scenes | Clip launcher and a rack you patch from the back (Ableton, Reason) |
| 12 | Touch | A tablet | Controllers + code | Touch blooms and live-coding numbers (iPad apps, Sonic Pi) |
| 13 | The Lab | The shed key | Everything, live | Grandad's unfinished prototype: crank, rings, pads, drone |

Room screen mockups (top screen = the scene, bottom screen = the device): see [`mockups/`](mockups/).

## Visual rules

- Game Boy-level pixel art at 128×96, drawn at 2× on the DS.
- **Four colours per room**, taken from that era: sepia for Signals, Bakelite brown for Tape, 80s blue and pink for MIDI, Amiga blue for Tracker, and so on.
- Every device interface should look and behave like the real machine: spinning reels, a hex spreadsheet for the tracker, a horizontal timeline for the studio, cables you actually drag.
- Silkscreen pixel font (OFL) throughout.

## Extra features

- **Mixtape**: replays every recorded track from your own settings.
- **Archive DAW**: a top-screen DAW window that fills up room by room, with tracks named after the skills.
- **Field Notebook** (unlocked after Listening): use the DS mic to record four sounds from your own street, then layer them into a looping soundscape. There's a prompt for each page, based on Schafer's soundscape exercises.
- **Noise Floor**: Grandad's zine, one issue per room, with a blank last page you draw on yourself.
- **Archive Index**: hidden dates and names, browsable by room.
- **Live set**: after the Lab, play a 45-second set to a crowd.

## Story beats

- **Opening**: ARIA, the attic, the box: "Start at the beginning."
- **Middle**: each room's notes slowly reveal that Grandad was there for a lot of this, and kept making music his whole life.
- **The Lab**: a prototype on the workbench, labelled **SYNTH CENTRIC**. Grandad is Dan.
- **Grandad's lesson** (voice memo): *Anyone can prompt a hit record now. That's fine; that was never the point. The point is the listening, thinking about why a sound makes you feel something, and the joy of making it yourself. Savour that. Nobody can do it for you.*
- **Ending**: the live set, the credits, then the blank last page of Noise Floor: draw whatever you want to remember about making music.

## Status

- v0.1 ROM: all 14 rooms, the mixtape, DAW view, zines, index, field notebook, live set, ending and save system are in.
- History text is a **draft pending fact-check**.
- To come: manuals, extra content, a sound design pass, and hardware testing.
