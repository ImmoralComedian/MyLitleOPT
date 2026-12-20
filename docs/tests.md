# What the measurements show

[Overview](../README.md) · [Player guide](players.md) · [File verification](verify.md)

## Workshop 165.3 · Functional check

One Windows x64 Steam session on Stellaris 4.6.2 (9281), with only MyLitleOPT active. All 19 additional defaults were active. Physical mining stations remained enabled.

| Check | Observation |
| --- | --- |
| Late-game observer | 370 daily observations, starting on 2502.07.29 |
| Play as a normal empire | 35 days in the same process, 99 ships per day |
| Ship ownership | No player ships classified as AI in 3,465 observations |
| Shutdown | Exit code 0, descriptor restored |

The observer log recorded four AI economic defaults. Ten localization warnings were also recorded. The test did not isolate the cause. The sample is too small to establish balance or stability in other campaigns. This session did not measure speed relative to an unmodified game.

## Earlier timings

| Version | Scenario | Elapsed time |
| --- | --- | ---: |
| 165.2 | 720 late-game days, first run | 69.569 s |
| 165.2 | Same starting save, reloaded in the same process | 70.227 s |

Each 165.2 run used only MyLitleOPT, with the additional settings explicitly enabled. The starting galaxy had 123 empires, 6,313 fleets and 676 colonies. These two observations give a sense of variation between runs. They do not measure speedup against the base game.

### Historical 150-year comparison

The [Workshop chart](https://images.steamusercontent.com/ugc/16165596994137590780/B134CBEEEDD9A65A8871BC7F1516C0D42F39F020/) covered 2200.01.02 to 2350.01.02 on the same PC with the same DLC and display settings.

| Setup | Elapsed time |
| --- | ---: |
| No mod | 2 h 01 min 13 s |
| 90.1 | 1 h 38 min 07 s |
| 129.3 | 50 min 54 s |

There was one run per setup. The unmodified control combined two recordings and estimated a 53-day gap from the next 307 days. Gameplay rules and the resulting galaxies differed. Treat these numbers as historical observations only.

## Planned comparison

The next benchmark should start each run from the same **unmodified** save and use a separate copy for each setup. Compare no mod, Light, Standard and Hard on one game build. Measure wall time, time per year and long stalls with the same speed, view, background load and autosave settings. Record the enabled components for each run. Preset results are pending.
