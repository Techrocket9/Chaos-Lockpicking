# Cue videos for the hand-playable input (N7Q-04Y-GSF)

Builds, from the confirmed recording `extracted/video/lock_hand_playable.mp4` and its recorder folder
`extracted/record/lock_hand_playable/`:

| File (in `extracted/video/`, git-ignored) | What it is |
|---|---|
| `lock_hand_follow_along.mp4` | The recording, same length and frames, with the cue graphics, a voice saying "Down" / "Release" at each of the 69 changes (plus "Release" after the last pipe and "Up" at 15/15), a metronome tick on every landing and the game's sound underneath. |
| `lock_hand_play_along.mp4` | For use at a console: a hold screen (frame 0), then the lock from Mario's first landing, the recording retimed to an even 60 updates a second, the same graphics, voice and ticks, no game sound. Press play the instant Mario first lands on the note block. |
| `lock_hand_play_along.m4a` | The play-along's sound alone. |
| `lock_hand_follow_along_audition_<voice>.m4a` | The same 10 s of the follow-along mix (landings 5 to 14, five words: Down, Release, Down, Release, Down) in Daniel (the default), Samantha, Moira and Karen. |
| `lock_hand_follow_along_cues.txt` | Every landing with its frame and time in both files, every word with its onset and margins. |

## Rebuild

```bash
sh levels/N7Q-04Y-GSF/cue_video/build.sh [work dir]          # default $TMPDIR/lock_cue
VOICE=Samantha sh levels/N7Q-04Y-GSF/cue_video/build.sh      # another voice: any name `say -v '?'` lists, e.g. an Enhanced or Premium
                                          # voice installed in System Settings > Accessibility > Spoken Content
```

About 8 minutes on an M3 Pro (two 1080p60 encodes, run one after the other at `nice 10`); the work folder holds
about 250 MB (no frames are written to disk: they are piped). Needs `.venv` (numpy), ffmpeg, swiftc
and macOS `say`; nothing is downloaded. `build.sh` runs, in order:

| Step | Script | |
|---|---|---|
| 1 | `landings.py` | The landing table, by two independent methods that must agree (below). Exits non-zero if they don't. |
| 2 | `cues.py` (uses `voicemeasure.py`) | The plan (ticks, words, margins), the voice clips, the metronome, the game bed, both mixes, the auditions, the cue list, and a timeline per video for the renderer. |
| 3 | `render.swift` | Draws the graphics over each frame with CoreGraphics / CoreText: ffmpeg decodes the recording to BGRA on a pipe, the renderer composites, ffmpeg encodes from a pipe (H.264 CRF 18, BT.709, AAC 256 kb/s). |
| 4 | `verify.py` | Checks the finished files (below). Exits non-zero if a check fails; frames to look at go to `<work>/look/`. |

`preview.py <render binary> <timeline> <dir> <frame>...` renders single frames to PNG without encoding (for design work).

## What is on screen

Hallmark's "arcade" look, as in the written guide: aubergine ground, lilac-white ink, ember for DOWN held, acid for
the now line, hard offset shadows, no blur. Fonts are the guide's fallbacks on this Mac (Impact for Bungee, the
system face for Chivo, SF Mono for Silkscreen). Held and released differ in shape and word as well as colour: a
filled block with a down triangle and "HOLD DOWN", an open circle and "RELEASED".

- Top left, over the rock wall and the grid's first columns: the now block (the state DOWN should be in right now;
  it switches on the word's own frame and is "pressed" toward its shadow while DOWN is held), how many landings that
  state still lasts (a number and one pip per landing of the run), and the landing number with its row and column
  on the sheet. During each landing's 7 frames a tag reads "LANDING n: NO CHANGE".
- Right: the sheet, 16 rows of 10 as in the guide; landings done are dimmed, the next one is outlined.
- Bottom, on the ground strip beside Mario's cell: the lane. Landings move right to left at 240 px/s and cross the
  now line on their landing frame (the line thickens and a box lights for the 7-update window); ember bars span the
  time DOWN is held, from the "Down" word to the "Release" word; each word is marked where it will be said.
- Top centre, from the last pipe until 15/15: never press jump (swim), never UP before 15/15.
- Before the lock: a card saying the route does not change the password and to press nothing after the last pipe.
  At 15/15: "HOLD UP" over the rock wall (the grid stays visible for the explosions); after the door: "WALK LEFT,
  then jump onto the pole".
- Kept clear at all times: Mario's cell (x 0..330, y 740..1080), the counter and the clock (checked, below).

## The landing table

A landing is the first frame showing Mario's feet on the resting note block (trace record 1015 + 60k, y = 16.0;
the next record is the block's first dip). That update is where the game's 7-update duck window starts.

- **(a) Timing**, from `timing.json` (when each stored picture appeared and how many output frames it got),
  `trace.bin` (one record per player update) and the file times of `act.bin` (created at the hook of record 927)
  and `trace.bin` (last write at the hook of record 11380). Inside a stretch of play each update is exactly one
  stored picture, so picture = record + c. In the goal stretch c is fixed by Mario's first hop (record 11126 rises
  19 px in one picture) and gives the delay from a record's hook to its picture appearing (21.6 ms when on time);
  carried into the lock through the two hook times this gives c = 636 (0.05 of a picture off). The game's 60
  pictures a second land on a 120 Hz display, so pictures appear on time or 8.3 ms late; the on-time delays are
  matched (in the lock the heavier scene makes most of them one refresh late). The landing's frame is the first
  frame of picture r_k + c, counted with frames_each, so the recorder's repeated frames are included.
- **(b) Pictures**: the note block's vertical offset in every frame of the lock, by matching the resting block (the
  median of its region over the lock). A landing is the last resting picture before an 18 px dip (3.66 world px x 5);
  the first two dip pictures (18, 33 px) and the return to rest 13 pictures later are checked on every landing,
  and Mario's posture in the dip (crouched or upright) is compared with `hand_ducks.txt`.

The two agree on all 160 landings. There are always exactly 60 pictures between landings; the recorder's repeated
frames (hitches at 51.1, 79.4, 146.3 and 170.1 s) make 4 of the 159 intervals 61 to 64 frames, 10 frames in all.

## Timing of the cues

- Tick: starts on the landing frame's first sample (800 samples a frame at 48 kHz), 2.5 ms raised-cosine attack.
  G5 for a bounce (DOWN released), G4 an octave lower for a duck (DOWN held), a fifth added on every tenth landing.
- Word: only where the next landing needs the other state, its measured onset (first 2 ms within 30 dB of the word's
  loudest) 0.25 s after the landing just past. With a reaction time of 0.2 to 0.4 s the thumb moves 0.45 to 0.65 s
  after that landing: 0.333 s after its window closes (0.117 s) and 0.35 s before the next landing.
- The play-along puts landing 1 at -0.30 s (a press of play about 0.3 s after Mario lands) and every landing a
  whole second after the one before (60 updates on a 60 Hz console; the recording's hitches are taken out). A start
  error of up to 0.34 s either way keeps every reaction in the free 0.883 s; at 0.25 s the margins are 0.083 s
  before and 0.10 s after.
- The play-along syncs on the first landing, not the pipe: between the pipe and the lock the screen is black while
  the area loads (66 frames in the recording), and that time will differ on a console.

## Checks (`verify.py`, on the finished files)

Streams (start together, same length, 60 fps, frame count); audio peak, true peak and loudness; every tick found
by matched filtering of the decoded audio and compared with its landing frame; every word's onset found the same
way and its margins recomputed from the measurement; on every landing frame the now-line hit box lit (and not on
the frame before), the now block and the lane showing the landing's state (so the sequence on screen is compared
with `hand_ducks.txt`); the now block switching on its word's frame; Mario's cell, the counter and the clock
unchanged against the recording on every 4th frame (their worst-frame mean difference is below that of a region
that is never drawn on, which shows what re-encoding alone changes).
