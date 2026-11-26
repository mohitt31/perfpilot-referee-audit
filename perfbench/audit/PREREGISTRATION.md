# Referee audit pre-registration

Written and committed on 26 Nov 2026, **before any A/A or A/B timing of any case**. The git
timestamp of the commit that adds this file is the proof of order. Nothing below may change
after the first case starts. Any departure goes in the deviation log at the bottom, with the reason.

## What this audit is, and is not

This is a **referee audit**, not a blinded agent evaluation. For each of the 8 PerfBench cases,
PerfPilot compares the commit before a merged human performance fix (baseline) with the fix commit
(candidate). The fix commits come from the PerfBench answer key. No LLM is used.
The only question is: *does the human's speedup reproduce on this machine, under PerfPilot's
unchanged acceptance rule?*

## Statistical parameters (fixed)

Taken unchanged from `fixtures/cmake-healthy/perfpilot-job.example.json`. They are identical to
the `StatisticalPolicy` defaults in `src/perfpilot/evidence/schema.py`, and the code in
`src/perfpilot/verify/` is unchanged by the audit.

| Parameter | Value |
|---|---|
| alpha | 0.01 |
| Multiple-testing correction | Holm (one candidate per case, so adjusted p = raw p) |
| Hypothesis test | one-sided paired sign-permutation test on the mean of `log(baseline/candidate)`; 50 pairs > 20, so 100,000 seeded Monte Carlo sign flips with +1 correction |
| Effect estimate | median of per-pair `(baseline - candidate) / baseline` |
| Confidence interval | 99% BCa bootstrap of that median, 10,000 resamples |
| Minimum worthwhile effect | 0.05 (5% less time) |
| Warm-up runs | 5 per revision before A/A, and 5 per revision before A/B |
| A/A pairs | 50 (`maximum_pairs`) |
| A/B pairs | 50 (`maximum_pairs`) |
| Random seed | 20261001 (A/A order); 20261002 (A/B order, seed + candidate number) |
| `minimum_pairs` | 15, present in the config but not used by the code; every run uses exactly 50 pairs |

## A/A noise rule

The baseline binary runs against itself for 50 randomized pairs. Calibration is acceptable only if
the 95th percentile of `|a - b| / mean(a, b)` is **below 0.05**. If it is not, the case gets the
verdict *A/A too noisy* and **no A/B is run**. This is the existing pipeline's behaviour.

## Stopping rule

Fixed sample size: exactly 50 A/A pairs and 50 A/B pairs. There is no peeking, no early stopping,
and no extension. Each case gets **one** confirmatory timing run. A case may be re-timed only if
the run was killed by infrastructure (Codespace stopped, network loss) before PerfPilot wrote its
verdict, and every such restart is listed in the deviation log. A finished verdict is never
re-run to get a different one.

## One measurement

One measurement is one invocation of the case's harness. It is pinned with `taskset -c 3`, runs
one untimed warm-up batch and then 7 timed batches, and reports `median batch time / repetitions`
in nanoseconds (`perfbench/audit/harness/pp_harness.h`). PerfPilot's own pairing and statistics
then work on these values. Lower is better.

## Order of operations per case

Clone, check out the baseline and check it is clean. Configure, build and test the baseline. Run
the benchmark once. Run 5 warm-ups and 50 A/A pairs. Check out the fix commit in a separate
worktree, then configure, build and test it. Run 5+5 warm-ups and 50 A/B pairs. Classify. This is
the same order as the agent pipeline: calibration happens before any candidate exists.

## Verdicts (exact definitions)

| Verdict | Definition in code terms |
|---|---|
| **reproduced** | Candidate `accepted`: Holm-adjusted p < 0.01 **and** 99% CI lower bound ≥ 0.05 |
| **did not hold** | Candidate `rejected / does_not_meet_minimum_effect`: median improvement ≤ 0, **or** CI upper bound < 0.05 (the fix is not 5% faster here, even at the optimistic end of the interval) |
| **inconclusive** | Candidate `inconclusive`: adjusted p ≥ 0.01, or the CI straddles 0.05 |
| **A/A too noisy** | Calibration decision `excessive_noise`; no A/B run |
| **build failed** | Configure or build failed at the baseline or the fix (including the harness compile), the benchmark harness failed to run or emitted bad output, or the fix commit could not be checked out, after at most 2 hours of effort on the case |
| **tests failed** | The repository's test command failed or timed out at the baseline or at the fix |

The rows are checked top to bottom in the order of the run: a case that fails to build never
reaches A/A, and a noisy A/A never reaches A/B. `perfpilot.audit.audit_verdict` implements this
mapping.

## Benchmark harnesses

None of the 8 PerfBench cases ships a runnable benchmark recipe. For pb-002, pb-003 and pb-008 the
human PR also edits the repository's own benchmark file, so the repository benchmark would not be
the same program at A and B. With the owner's approval, each case therefore uses one small external
harness (`perfbench/audit/harness/`, provenance `owner_approved_generated`). The harnesses were
written with AI assistance and reviewed by the owner. They:

- are committed together with this file, before any timing, and are frozen from then on;
- compile against each revision's own headers and sources, so A and B run identical harness code;
- target the code path that the PR changed, using the workload the PR author described where there
  was one (simdjson `numbers_scan` / `numbers_type_scan`, Catch2 passing `CHECK` loops, spdlog
  stdout messages, json dump of small signed integers). These are microbenchmarks aimed at the
  claimed path, so they are expected to favour the fix more than a whole real program would;
- were compile-checked at both commits of every case. They were smoke-run **at the baseline only**,
  to confirm valid JSON and a sensible batch length. No fix-commit binary was run before this
  commit. Two repetition counts (spdlog, json) and the simdjson count were reduced after those
  baseline-only smoke runs, to keep batches near 50–150 ms.

Baseline-only smoke batch medians (one run, before tuning, informational only): fmt 41 ms,
simdjson 221 / 248 ms, Catch2 295 / 135 / 44 ms, spdlog 346 ms, json 119 ms.

## Build recipe rule

Recipes are in `perfbench/audit/jobs/pb-00N.json`: CMake Release (`-O3 -DNDEBUG`) and the
repository's own test command (CTest; spdlog 2016 has no CMake tests and uses its `tests/Makefile`).
For a case that fails to build or test, I may spend up to **2 hours** changing **configuration
only**: compiler flags, CMake options or documented config macros. Every change applies identically
to both commits, never edits repository source, and is never made after any A/B pair of that case
has been measured. Each attempt keeps its own evidence bundle, and every change goes in the
deviation log. One such flag is already pre-declared: `-DCATCH_CONFIG_NO_POSIX_SIGNALS` for Catch2,
because 2017 Catch2 does not compile against glibc ≥ 2.34 (`SIGSTKSZ` is no longer a constant).

## Machine

GitHub Codespace `standardLinux32gb`: Azure VM, AMD EPYC 7763, 4 vCPUs (2 cores × 2 SMT threads),
15 GiB RAM, Ubuntu 24.04.5, Linux 6.8.0-1070-azure, gcc 13.3.0, clang 18.1.3, CMake 3.28.3,
Python 3.14.2. The host is **shared**, and the workload runs inside a container on a Linux kernel.
There is no cpufreq interface, so the governor and turbo **cannot be controlled**. Benchmarks are
pinned to vCPU 3. Cases run one at a time, and nothing else runs during a case.

## Deviation log

None yet.
