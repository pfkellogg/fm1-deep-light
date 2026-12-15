# BIG SCREEN DEEP LIGHT

**The light displays of 19 sea creatures on the M-VAVE FM-1, one on each key, as glowing lights and deep-sea music.**
Each display is a *light score* made from published research (Edith Widder and the other researchers below): which of
24 lights round a ring glows, when, in what colour, how bright, and how fast it rises, holds and fades. The FM-1 draws
the ring with the creature at its centre, the whole picture pulsing with the creature's glow, writes the light down as
letters, and plays it: every flash a glassy bell (brighter is louder, bluer is higher, round the ring is up the D minor
pentatonic), in a reef, the twilight zone, the midnight zone or the abyss.

By Patrick Kellogg, [aikellogg.com](https://aikellogg.com). Built on [fm1-base](https://github.com/charlesvestal/fm1-base)
by Charles Vestal, and on BIG SCREEN BIRDS OF THE WORLD. Not released yet: flashing it waits for Patrick's OK.
Custom firmware is at your own risk; you can always go back to the FM-1's own firmware.

![The FM-1's screen: the Humboldt squid](docs/img/screen-playing.png)

## Play it

| Control | What it does |
|---|---|
| Keys 1-19 | The creatures (below): its display, its song |
| Keys 20-27 | Free, for new creatures ("room for a new creature") |
| OCT- / OCT+ | The creature before / after, and its display |
| PRESETS | Look through the creatures without a sound |
| SELECT (turn) | Its pages: the light, what the light means, where it lives, how we know (MEASURED / PARTLY MEASURED / ESTIMATED), the source, its names, the light letters. Each page is read aloud by a screen reader; a page left alone 40 s goes back to the light |
| SEL | Reads everything about the creature aloud (screen reader) |
| ALGORITHM | The place: REEF, TWILIGHT ZONE, MIDNIGHT ZONE (a far echo), ABYSS (very long and dark) |
| KNOB 1 | Speed ×1, ×½, ×¼: the lights and the notes slower, **the pitch the same** |
| KNOB 2 | One or two octaves down |
| KNOB 3 / KNOB 4 | How much of the place / tone (soft, glassy, bright) |
| FX | Loop |
| REC | The display again |
| PLAY | DEEP SEA: creatures glowing and singing at random around you, up to three at once, slowly; the ring shows all their lights, the screen follows the newest |
| GLO | WHO IS GLOWING? A display without its name or picture: press the creature's key (three tries) |
| HOME | The list of creatures, then the credits |
| EDIT | The screen's pulse on / off |
| LFO | Key lights on / off: the keys light with the ring (light 1 on key 1 ... light 24 on key 24; bright when strong, half when faint) |
| SAVE | Keeps the settings |
| MIDI in | A note plays the creature of that key (note 53 = key 1, folded onto the 27); channels 2-4 play more creatures at once |

**The light letters** (as `deep-light/decoder.py` writes them from a camera): **i** a blink (under 0.2 s), **a** a flash
(under 0.45 s), **O** a long glow (under 3 s), **U** a steady glow, **X** a burst of 3 or more lights at once; a space after
0.6 s without a new light, **/** after 1.5 s (a phrase ends). They appear at the foot, big, as the display plays.

**The screen's pulse:** fm1-base has no backlight dimming (the backlight pin is on or off), so the *picture* pulses, as
`deep-light/screen_pulse.py` does with our Big Screen builds' brightness message: the sea's colour and the creature's
brightness follow its glow (the brightest light, plus a little of the rest). The text stays full brightness. EDIT turns
it off.

FM-1 Big Screen shows it big (mirror on), with the key lights. USB name **DEEP LIGHT FM-1**, identity **FM-1_436**
(432 is taken on The Firmware Hub, 434 is Classical, 435 Birds).

## The creatures

| Key | Creature | How we know | Source |
|---|---|---|---|
| 1 | Glowing plankton, *Pyrocystis fusiformis* | measured | Widder EA, Case JF (1981) J Comp Physiol 143:43-52 |
| 2 | Copepod, *Pleuromamma xiphias* | measured | Latz MI, Frank TM, Bowlby MR, Widder EA, Case JF (1987) Biol Bull 173:489-503 |
| 3 | Sea firefly, *Photeros annecohenae* | partly measured | Gerrish G et al. (2025) Ecology and Evolution, doi:10.1002/ece3.72227; Morin JG, Cohen AC (2010) J Crustacean Biol 30(1) |
| 4 | Sea firefly, northern reefs | partly measured | Gerrish G et al. (2025) |
| 5 | Crystal jelly, *Aequorea victoria* | partly measured | Shimomura O, Nobel lecture 2008; the GFP literature |
| 6 | Atolla jelly, *Atolla wyvillei* | partly measured | Herring PJ, Widder EA (2004) Marine Biology 146:39-51 |
| 7 | Helmet jelly, *Periphylla periphylla* | estimated | Herring PJ, Widder EA (2004) |
| 8 | Hatchetfish, *Argyropelecus* | estimated | Widder EA, Latz MI, Case JF (1983) Biol Bull 165:791-810 |
| 9 | Anglerfish (ceratioids) | estimated | general literature |
| 10 | Glowing-sucker octopus, *Stauroteuthis syrtensis* | measured | Johnsen S, Balser EJ, Widder EA (1999) Nature 398:113-114 |
| 11 | Hawaiian bobtail squid, *Euprymna scolopes* | partly measured | Jones BW, Nishiguchi MK (2004) Marine Biology 144:1151-1155 |
| 12 | Firefly squid, *Watasenia scintillans* | partly measured | Tsuji FI (1985, 1990) |
| 13 | Humboldt squid, *Dosidicus gigas* | partly measured | Burford BP, Robison BH (2020) PNAS 117:8524-8531 |
| 14 | Cock-eyed squid, *Histioteuthis heteropsis* | estimated | Thomas KN, Robison BH, Johnsen S (2017) Phil Trans R Soc B 372:20160069 |
| 15 | Octopus squid, *Octopoteuthis deletron* | estimated | Bush SL, Robison BH, Caldwell RL (2009) Biol Bull 216:7-22; Bush SL (2012) MEPS 458:133-140 |
| 16 | Dana octopus squid, *Taningia danae* | partly measured | Kubodera T, Koyama Y, Mori K (2007) Proc R Soc B 274:1029-1034 |
| 17 | Vampire squid, *Vampyroteuthis infernalis* | estimated | Robison BH, Reisenbichler KR, Hunt JC, Haddock SHD (2003) Biol Bull 205:102-109 |
| 18 | Giant squid, *Architeuthis dux* (no lights of its own: its song is the lure, the dark, then the far-red camera light) | partly measured | Widder EA (2007) Oceanography 20(4):46-51; NOAA Ocean Exploration log, 20 June 2019 |
| 19 | Widder's e-jelly lure (Eye-in-the-Sea / Medusa) | partly measured | Widder EA (2007) Oceanography 20(4):46-51; NOAA Medusa exploration notes |

The squids are together (11-18), then the lure that called the giant squid. *How we know* is said on the creature's
page: what was measured, and what in the score is our estimate (many millisecond timings were never published).

## How it is made

`~/claude-apps/deep-light` (Patrick's Deep Light project) turns the published numbers into the light scores and the
music rules (`score.py` -> `out/scores.json`; sources and what is measured or estimated in `research.md`).
`tools/make_scores.py` packs them with `tools/creatures.json` (the order on the keys, the pages' words) into
`app/scores.c` (about 36 KB): each flash (time, light, colour, level, rise / hold / decay), each note (with the light it
belongs to, for its place left to right), and the light letters with the time each appears (`tools/letters.py`).

- `app/light.c`, the engine (its audio path in RAM): up to four *players* keep their score's clock in the audio
  interrupt and ring the notes they reach, so the lights the screen draws (from the player's clock) and the notes are
  together. Each note is one of 16 bells: a soft FM tone and a short glass partial (3.98 x), panned to where its
  light is on the ring; long glows ring on while held. A stolen voice fades within a control step. The place is BIRDS'
  reverb (eight delay lines through a Hadamard matrix, pre-delay, echo), tuned from a 1.8 s reef to a 9.5 s abyss.
- `app/app.c`, the screen and the panel: the head (the creature's number in its colour, its name), the sea (240 x 168:
  the creature drawn simply in its colour, the ring of 24 lights with their halos, drawn only when the light changes and
  at most every 33 ms), the foot (the letters, the settings); the pages, the list, the credits, the deep sea, the quiz,
  the key lights, the screen reader (app_say, ann_say).

## Numbers (1.0 build, 2026-12-14, not flashed)

- Package `app/build/big-screen-deep-light-1.0.fwsc` 616,584 B, identity FM-1_436010000 (fm1-base pads the app slot);
  app image 168,764 B.
- RAM: .data + .bss 39,228 of 98,304 B; pool 221,136 of 344,064 B (the sea's canvas 80 KB, the reverb 125 KB); RAM code
  9,944 of 32,768 B.
- CPU (`tools/cpu.py`, fm1-emu, real cycles, the lowest clock that keeps up): a sparse creature (the anglerfish) 34 %;
  all 16 bells busy (the Humboldt squid alone, or four creatures at once in the abyss) 62 %. No breakups at 240 MHz.
- First screen 0.8 s after power-on in the emulator (the platform's splash), a key's display on screen within 60 ms.
- FM-1 Big Screen: a sea frame codes to about 4-6.5 KB in the mirror's run-length code; the sea is drawn at most every
  33 ms and only when the light changes, and a watching viewer paces it (fm1-base waits for the link).

## Building and testing

    python3 tools/make_scores.py                       # app/scores.c, app/scores.h (from deep-light/out/scores.json)
    python3 base/tools/build.py app --host             # the simulator: app/build/host/big-screen-deep-light_host
    FM1B_TOOLCHAIN=open FM1B_OPEN_TC=~/claude-apps/tools/pi32v2-llvm/bin AC79_SDK=~/claude-apps/fm1_toolchain/sdk \
        python3 base/tools/build.py app [--release 1.0]   # the firmware (the open pi32v2 LLVM toolchain)
    python3 tools/render_audio.py OUTDIR               # every creature's song from the simulator (WAVs)
    python3 tools/check_audio.py OUTDIR/*.wav          # not silent, no clipping, no clicks
    python3 tools/shots.py OUTDIR                      # the screen for every creature (PNGs) and a contact sheet
    python3 tools/cpu.py                               # the processor's cost in fm1-emu

Python needs numpy, soundfile, scipy and Pillow (`~/claude-apps/vocal-notes/.venv`). `base` is fm1-base 0a31f39 (its
`bsp` submodule felucca-bsp 7a9d4da), the commit BIRDS and CLASSICAL run on; nothing in it is changed. The app does not
use velocity (APP_TOUCH), so fm1-base#105 (fixed upstream since) does not touch it: FM-1 Big Screen's virtual keys play.

Demo: `docs/demo-atolla.wav` (the Atolla jelly, midnight zone, from the simulator), screens in `docs/img/`.

## Licence and credits

The code in `app/` and `tools/` is MIT (LICENSE), © 2026 Patrick Kellogg. `base/` is fm1-base by Charles Vestal under
the Mozilla Public License 2.0 (base/LICENSE). The light scores and the music are our own, made from facts and numbers
published by the researchers cited above, Edith Widder first among them; they are cited, never their footage, photos
or figures, and nothing here suggests that ORCA, NOAA or any of them endorse it.
