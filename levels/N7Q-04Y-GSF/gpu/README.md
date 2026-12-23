# GPU lock search (CUDA), duck-or-not inputs

State on 2026-11-12, 13:00. **The search is finished: candidate 2 (found 12:38) opens the lock in the game**,
15/15 with a duck-or-not input, as reported by the main session (run `hand2` in smm2recomp; `solutions.txt`). The
search is stopped on purpose and the PC is idle: `stop.flag` exists and `q_ab_e35.txt` holds the `SOLUTION` lines.
Everything under "What is running" below is history. If the search is ever wanted again: rename that file so it
no longer matches `q_*.txt`, delete `stop.flag`, and start a new queue. The window tests so far (parts 8..15, 13-kill
endings): 61 with 9905..9995, 78 with 9915..9995, 94 with 9925..9995; 9935..9995 had done one part (4 with 13,
1 with 14, 1 with 15) when it stopped. `m6_tp9955` and `m4c_split110` of `queue6.cmd` did not run.

Earlier state, 11:45: no input from this search opened the lock. Two populations (seed 1 and seed 2,
256 parts each, 8.7 GPU-hours) are finished without a real 15, and seed 2 mostly found the same inputs again. The
split-130 step was stopped after 50 parts for low yield. Split 110 was stopped after 7 parts at 11:36 for a
test of the timing window, which showed that raising the early edge from 9905 to 9915 gives about a quarter more
13-kill endings, half of them new. Since 12:18 `pc/queue6.cmd` runs two more window tests and then the whole
population again with the window 9915..9995 (`tpmid=9955 tphalf=40`). At 04:55 the search reported one
with 15 kills; in the game it gave 14 of 15 (run `hand1`), because the model counted a Magikoopa whose pick falls on
the event update itself as killable and the game does not (`solutions.txt` has the input and the reason). The rule
is corrected in `lockmodel.h` and `lockcompact.h`, the self-checks pass again, and the search is running. The
numbers behind the time estimate are in `results/estimate_inputs.md`.

## What is running

On the PC, detached since 05:05: `queue4.cmd` (copy in `pc/queue4.cmd`, started by `pc/start_queue4.cmd`) runs
`lockgpu4.exe` (built from `src4\`, the sources here) step after step and writes
`%USERPROFILE%\lockgpu\q_<name>.txt`. Every step uses one 40,000,000-state beam from the first bounce to the
split bounce (5.5 minutes), deals its states into 256 parts by key, and finishes each part as its own
40,000,000-state beam (about 59 s each).

| Step | What | About |
|---|---|---|
| `m5_p196`, `m5_p0`, `m5_p16` | the rest of the first population: parts 196..255, then 0..7 and 16..23, at most 2 missed final picks and at most 6 below smin | done 06:35, no 15 |
| `m2_seed2_j04` | seed 2 with score noise 0.4 for the shared beam | done 10:44, no 15 |
| `m3_split130` | split at bounce 130 | stopped by hand at 11:19 after 50 parts (`taskkill` of the run; the queue went on) |
| `m4_split110` | split at bounce 110 | parts 0..6 done (`results/q_m4_split110_parts0to6.txt`: 3 endings, 81 s per part), stopped by hand at 11:36 |
| `ab_base`, `ab_mid9960`, `ab_early` (`queue5.cmd`) | timing test on parts 8..15, 13 and 14 kills reported: window 9905..9995 as before, 9915..10005, 9915..9995 | done 12:16: 61, 75 and 78 13-kill endings; 2 14-kill endings each |
| `ab_e25`, `ab_e35` (`queue6.cmd`) | the same test with windows 9925..9995 and 9935..9995 | 12:18 to about 12:45, then `ab2_done.flag` |
| `m6_tp9955` (`queue6.cmd`) | all 256 parts, seed 1, split 120, window 9915..9995 | about 12:45 to 17:05 |
| `m4c_split110` (`queue6.cmd`) | split 110 from part 7, old window | after that, about 5.6 h |

Parts 24..195 need no re-run: the old rule could only count too many kills, and it reported no other 15 there
(`results/q_m1_bad6_a.txt`; on the PC that file is now `found1_m1_bad6_a.txt` so that its `SOLUTION` lines do not
stop the queue).

```bat
cd /d %USERPROFILE%\lockgpu
findstr /c:"SOLUTION" /c:"NEAR" islands_*.txt q_*.txt
findstr /c:"PART" q_m1_bad6_a.txt
echo x > stop.flag
```

The first line shows results (`SOLUTION` = 15 or more kills, `NEAR` = 14), the second progress (use the name of the
step in hand), the third stops the queue after the part in hand (`taskkill /f /im lockgpu4.exe` stops a run at
once). Each step is skipped once `stop.flag` exists or a `SOLUTION` has been printed, and a run with `stopsol=1`
stops after the part that finds one. `watch.cmd` (detached, started by `pc/start_watch.cmd`) creates `stop.flag` as
soon as any output holds a `SOLUTION` line. Nothing restarts by itself after a reboot: run `start_queue4.cmd` (after
editing the steps that are done out of `queue4.cmd`) and `start_watch.cmd`. Every reported state prints its draw
updates and is re-simulated on the host with the full model; a `SOLUTION` line also says how many of its kills are
Magikoopas whose pick is due on update 10106, one after the event. The program's line still says "not seen in the
game"; since then game run `b10106` has shown that such a Magikoopa dies, so those kills need no special caution.
**A `SOLUTION` is a candidate until it has cleared in the game.** Confirm it first with
`.venv/bin/python -I locksim.py --skips <updates>`.

**Do not load the PC's CPU fully at the same time.** The PC hard-rebooted once with 28 CPU search processes and
the GPU both at full load; with the GPU alone (about 290 W, 71 C) it has been stable since. The CPU loops on the
PC died in that reboot and were not restarted.

## Results so far

| Run | Outcome |
|---|---|
| 21 whole runs, n = 40,000,000, seeds 1..20 (`runs1/out_*.txt`), 6.3 minutes each | All end the same way: the frontier is empty after bounce 156 (update 9923). Different seeds do not give a different population, so 20 of these were wasted. |
| Islands, 256 parts split at bounce 120 (`results/islands_120_256.txt`), 3.45 hours, drop at more than 2 failures | Five 14-kill worlds, no 15. Per part: 1.23 million states at bounce 154, 20,775 after bounce 155, 0.6 after bounce 156. |
| Diagnostic, parts 8..23 under a loose rule (drop at more than 4 failures; `results/q_diag_slack3.txt`) | 2,108 worlds with 12 kills, 140 with 13, 3 with 14, none with 15. Two of the three 14s had been dropped by the normal rule. |
| Targets 8085, 8097, 8103 on parts 8..11 under the loose rule (`results/q_t2_*.txt`), against 8091 | 13-kill states: 76 at 8085, 76 at 8091, 36 at 8097, 34 at 8103. The search stays at 8091. Target 8079 under the normal rule (`results/q_tgt8079.txt`) could not be ranked: too few states get past bounce 156. |
| Below-smin limit 6 and 16 on parts 8..15 (`results/q_lim_bad*.txt`), against 4 | 13-kill states: 144 at limit 4, 192 at 6, the same 192 with no limit. |
| The search, parts 24..195 at limit 2 missed / 6 below smin (`results/q_m1_bad6_a.txt`), 2.82 hours, 59.0 s per part, old kill rule | One reported 15 (part 195), which is 14 under the corrected rule and in the game. 83 reported 14-kill worlds (0.48 per part); of the 20 that were printed, 18 are still 14 under the corrected rule and 2 are 13. |
| The rest of the first population, corrected kill rule: parts 196..255, 0..7, 16..23 (`results/q_m5_p196.txt`, `q_m5_p0.txt`, `q_m5_p16.txt`), 1.48 hours | No 15. 23 14-kill worlds in 76 parts (0.30 per part): 20, 2 and 1. Four of the 23 have a kill with the pick due on update 10106; `results/boundary_10106_test.txt` is one of them, and the game run of it (`b10106`) gave 14/15 exactly as the model said, with that Magikoopa dead. |
| Seed 2, score noise 0.4 in the shared beam, all 256 parts (`results/q_m2_seed2_j04.txt`), 4.15 hours | No 15. 91 14-kill worlds (0.36 per part), but **mostly the same inputs as seed 1**: 13 of its 20 printed worlds are identical to seed-1 inputs and sit in the same part numbers. Roughly a third are new. |
| Split at bounce 130, 50 parts, stopped (`results/q_m3_split130_stopped.txt`) | 6 14-kill worlds (0.12 per part, 36 s per part): under half the yield per hour of split 120, as expected from its narrower effective beam. |

**The below-smin rule was the bottleneck.** `walk()` drops a state when more Magikoopas than allowed are below
`SMIN` (off the k = 0 track or its timing), the same number as for missed final picks. A missed pick is final, but
a Magikoopa below `SMIN` at update 9503..9700 often comes back on track and hits. With the limit at 4 instead of 2
the same 16 parts gave three 14-kill worlds instead of one, and 61% of the 13-kill states had used the one spare
slot they had. `lockgpu3` therefore has `maxbad=<n>`, separate from the missed-pick limit. A test of limits 6 and
16 on parts 8..15 gave a third more 13-kill states than limit 4 at 6% more time per part, and identical results for
6 and 16, so the search now runs with `slack=1 maxbad=6`.

Estimate (`results/estimate_inputs.md`, section 7): with the tail thinning as measured (12 to 13 kills 1 in 38,
13 to 14 1 in 55, so 14 to 15 about 1 in 50 to 1 in 90), the old rule needs 34 to 60 GPU-hours for one solution and
the loosened rule 4 to 7, with a range of about 1.5 to 30 hours. What happened (sections 10 to 12): the whole first population, 256 parts under the loosened rule (4.5 GPU-hours),
gave about 100 real 14-kill worlds and no real 15. With the measured ratio 1.1 to 2.0 were expected; seeing none has
a chance of 14 to 33%. So the ratio is more likely near its unfavourable end (1 in 90) or beyond it. After seed 2
(sections 13 and 14): about 105 distinct real 14-kill endings (inputs that differ before bounce 158; only 47 of
them are printed in the result files), no 15. That has a chance of 12 to 31% at the measured ratio, and bounds it
only from one side (fewer than one 15 per 35 14s, 95%). New endings now come at roughly 7 to 13 per GPU-hour
because reruns repeat known ones, so one real 15 costs about 7 to 13 GPU-hours if the ratio is 1 in 90, and more if
it is worse. The data give no upper limit. "World" in the tables above and in sections 6 to 13 means inputs that
differ before the last bounce, which still counts some endings twice (section 14).

Other things the diagnostics showed: a final pick hits 17 to 25% of the time on the branches the search simulates
(not the 30% assumed earlier); nine states in ten reach the final picks with their failure allowance already used;
states whose first final pick starts at stream index 8094, 8098 or 8103 are over-represented two-fold among those
with 12 or more kills; and one 14-kill world has all 16 final picks hit but two Magikoopas that picked too early,
cycled again and were hidden at the event.

A wider frontier helps more than in proportion (4 million states: 41,000 at bounce 154; 40 million: 2.2 million in
a whole run), and memory caps this card at about 40 million.

## Is it faster than the CPU?

Yes. Measured, duck-only, same parameters:

| | CPU (`locksteer`, one Mac core, nice 19) | GPU (RTX 3080 Ti) |
|---|---|---|
| Children simulated and scored per second | 0.25 million (30,000-wide beam to 9500 in 34-36 s; 400,000-wide in 425-510 s) | 26 million |
| Beam width carried to update 9500 | 400,000 in about 500 s | 38,000,000 in about 350 s |
| Branches that get as far as failing the final picks | about 1,100 per 520 s round | 2.4 million per 378 s whole run; about 1.3 million per 47 s island |

So about 100 times one Mac core in raw throughput (a PC core is about half a Mac core), about 5 times all 34 CPU
processes that were running, and three to four orders of magnitude more branches delivered to the final picks,
because the beam is 95 times wider. The last row compares the CPU's "dropped by two missed picks" count with the
GPU's children at bounce 155; they measure the same thing but are not counted identically.

## What was checked

| Check | Result |
|---|---|
| Device port of the full model against `locksim.c` (`validate`, `ref_final`): 1,000,000 schedules, the whole 520-byte state at update 10105 and both kill counts | identical (`results/validate_1m.txt`); the same record hash from clang on the PC and on the Mac |
| Compact 92-byte search state against the full model at each of the 160 bounces (`lockgpu selftest`): 20,000 patterns, three settings | 0 mismatches in state, key, score and kill counts |
| `state_key()` and `score()` against the CPU program's own values for 30,000 dumped hand-over states | keys identical, scores identical |
| Frontier on the GPU against the same code on the host, every stage (`hostcheck=1`, 15 bounces from the start) | same set of keys |
| Stage-2 drop rules against the CPU: the CPU's 30,000 easy-setting duck-only states at update 9503, finished by both | dropped for two missed picks: 4,037 on both; dropped by the score test: 322,157 CPU, 322,694 GPU (the GPU also tries the rare cases the CPU's slot rule leaves out); none reach the event on either |
| The first two checks again after the kill-rule correction of 2026-11-12 (`validate4`, 200,000 schedules against the corrected `locksim.c`; `lockgpu4 selftest 20000`) | identical, 0 mismatches (`results/validate_200k_rule2.txt`) |

Not checked: the easy setting produced no solution on the CPU or the GPU in duck-only mode, so there is no
end-to-end "GPU finds a known solution" test. **The one game run of a reported input (candidate 1) showed that
these checks only prove agreement with `locksim.c`, not with the game**: the stream, positions and phases matched
the game, the kill rule did not. What stands in for it: every 14-kill state the GPU reported is
confirmed by the host re-simulation and by `analyze` (and the first four by `locksim.py --skips`), and all 809,070
dumped states of the two diagnostic runs replay on the CPU to the same masks, stream position and kill count.

## How it works

- The input is 160 choices: bounce k (update 563 + 60k) draws or is ducked. One stage takes every state at bounce k
  to bounce k + 1: two children each, simulated for the 60 updates, one GPU thread per parent.
- A state is 92 bytes: per Magikoopa its next event, phase, counter and the handful of bits its future depends on
  (what `state_key()` hashes), plus the stream position and the 160-bit history, so a state that wins prints its
  own input. The floats are computed by the same code as the full model when a target is picked, then classified.
- When the children do not fit, a sample of them gives a score cut and only those above it are written (`score()`
  as on the CPU). Duplicates go through a hash table of keys; in duck-only mode there are almost none.
- From update 9500 the stage-2 rules of `walk()` apply: a state is dropped at two missed final picks or two
  Magikoopas below `SMIN` (`slack=1` makes that three, to see near misses; `maxbad=<n>` sets the below-`SMIN`
  limit by itself, see Results).
- `split=<k> parts=<m>`: the states at bounce k are dealt into m parts and each is finished alone. This is what
  turns GPU time into different states; re-running with another seed does not.

## Build and run

```bat
cd /d %USERPROFILE%\lockgpu
call env.cmd
nvcc -O2 -arch=sm_86 --fmad=false -o lockgpu.exe lockgpu.cu
lockgpu.exe selftest 20000
lockgpu.exe run n=40000000 rho=0.0102 prune=9500 auth=20 smin=-3.4 nzpen=1.5 w16=1 nw=32 killext=1 tgt=8091 slack=1 maxbad=6 report=14 split=120 parts=256
```

On the PC the four builds are `lockgpu.exe` (first island run), `lockgpu2.exe` (`src2\`: `stopsol`, pick
statistics, state dumps with `tag=`), `lockgpu3.exe` (`src3\`: `maxbad`) and `lockgpu4.exe` (`src4\`: the corrected
kill rule); the sources here are the last. Use only `lockgpu4.exe` from now on.
`lockgpu run` with no arguments lists the keys. `dump=<file>` starts from a CPU beam dump made by
`locksteer_dump` with `LOCK_DUCK_ONLY=1 LOCK_DUMP_STATES=<file>` and a hand-over update of the form 563 + 60k.

## Toolchain on the PC

Nothing was installed system-wide: no installer was run, and the registry, `PATH` and the NVIDIA
driver are unchanged. Five of NVIDIA's official redistributable archives for **CUDA 13.3.1** were
downloaded with `curl.exe`, checked against the SHA-256 values in
`https://developer.download.nvidia.com/compute/cuda/redist/redistrib_13.3.1.json`, and unpacked
into one folder. 13.3.1 was chosen because driver 610.88 reports CUDA 13.3; `winget`'s 13.5 would
have needed a newer driver.

| Component | Version | What it provides |
|---|---|---|
| `cuda_nvcc` | 13.3.73 | `nvcc.exe`, `ptxas.exe`, `cudafe++.exe`, `fatbinary.exe`, `nvlink.exe` |
| `cuda_crt` | 13.3.73 | compiler runtime headers |
| `libnvvm` | 13.3.73 | `nvvm\bin\cicc.exe` and its DLL |
| `cuda_cudart` | 13.3.29 | `cuda_runtime.h`, `cudart.lib`, `bin\x64\cudart64_13.dll` |
| `cccl` | 13.3.3.4.1 | Thrust / CUB / libcudacxx headers |

Where things are on the PC:

- `%USERPROFILE%\cuda\13.3.1\` — the unpacked toolkit. `%USERPROFILE%\cuda\dl\` — the five zips.
  336 MB in total.
- `%USERPROFILE%\lockgpu\` — sources, executables, the launch scripts of `gpu/pc/` and run outputs.

To remove everything:

```bat
rmdir /s /q %USERPROFILE%\cuda
rmdir /s /q %USERPROFILE%\lockgpu
```

Building (MSVC 14.36 from Visual Studio Enterprise 2022 is the host compiler; `env.cmd` sets both
up for the current `cmd` session only):

```bat
cd /d %USERPROFILE%\lockgpu
call env.cmd
nvcc -O2 -arch=sm_86 --fmad=false -o hello.exe hello.cu
hello.exe
```

`--fmad=false` stops the device compiler fusing multiply-adds, which the model needs to match
`locksim.c` (built with `-ffp-contract=off`) bit for bit.

Proof (2026-11-11): `nvcc --version` reports `release 13.3, V13.3.73`, and `hello.exe` printed
`device: NVIDIA GeForce RTX 3080 Ti, sm_86, 12.0 GiB; saxpy over 1048576 elements: 0 wrong`.

Seen while there: the GPU was in use by the desktop (2.4 GB of 12 GB), so
about 9.5 GB is free for a search and throughput numbers will depend on what else is running.

## Files here

| File | What it is |
|---|---|
| `lockmodel.h` | port of `locksim.c` (full model) and of `score()` / `state_key()`, for host and device |
| `lockcompact.h` | the 92-byte search state, its step function and the stage-2 drop rules |
| `lockgpu.cu` | the frontier search and `selftest` |
| `validate.cu`, `ref_final.c`, `schedgen.h` | the bit-exactness check and its CPU reference |
| `locksim.c` | unmodified copy of the repo's `locksim.c`, the CPU reference |
| `locksteer_dump.c`, `make_dump_copy.py` | the repo's `locksteer.c` plus a state dump; the script rebuilds the copy |
| `analyze.cpp` | CPU replay of reported inputs and of dumped states (`states_<tag>.bin`): final picks, who survives and why, failures carried, hit rates. Build line in its header |
| `pc/` | `fetch_cuda.cmd`, `env.cmd`, `hello.cu`, `queue3.cmd`, `start_queue3.cmd`, `watch.cmd`; `islands.cmd` and `queue.cmd` (the first island run and its queue), `queue2.cmd` and `start_queue2.cmd` (the limit tests), `runloop.cmd` (the old seed loop) and `next.cmd` are superseded |
| `results/validate_1m.txt`, `results/validate_200k_rule2.txt` | output of the 1,000,000-schedule check, and of the checks repeated after the kill-rule correction |
| `results/estimate_inputs.md` | the numbers for the time-to-solution estimate |
| `results/near_14_worlds.txt` | the seven 14-kill worlds: inputs and replays (`near_14.txt`, `near_14_analysis.txt`: the first two, earlier) |
| `results/islands_120_256.txt`, `q_diag_slack1.txt`, `q_diag_slack3.txt`, `q_lim_bad6.txt`, `q_lim_bad16.txt`, `q_tgt8079.txt`, `q_t2_*.txt`, `diag_slack*_states.txt` | run outputs (without the per-bounce tables) and the state analyses |
