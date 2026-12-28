# Tests

| Test | What it checks | What it needs |
|---|---|---|
| `tools/map/check.py` | decodes every item of the map from the original | the original in `original/`. Pillow for the PNGs |
| `test/rules/lockstep.py SEED PASSES [c [DAY WEEK]]` | runs `src/rules/` next to the original with the same random keys, and compares state, objects and map after each pass | the original, a C compiler, the Python packages `z80` and Pillow |
| `test/next/play.sh PLAN.lua SECONDS [debug]` | runs the program from NextZXOS in the Pinesy emulator. The plan presses the keys and reads the variables | the original, a build, and `PINESY_HARNESS`, the folder of the pinesy harness |

The plans of `test/next/`:

| Plan | What it does |
|---|---|
| `first.lua` | the first minutes, with a snapshot of each page |
| `pages.lua` | the pages that a normal ride does not show |
| `week.lua` | days with the mailboxes filled, over the end of a week. `WEEK_DAY` is the first day |
| `busy.lua` | the scene with the most objects, and the frames with no new picture. It must say 0 |
| `line.lua` | the same scene, and the time after the interrupt at which a picture is ready. 60 Hz has 16.7 ms |
| `record.lua` | rides at random and writes each pass to `build/play/record/passes.log`. Then `test/next/replay.py` puts them through the rules on the computer. Run both on each release build: the compiler makes other code for it than for the debug build |

After a change, run only the tests of what changed.
