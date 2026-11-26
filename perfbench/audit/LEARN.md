# Learn the referee audit (for Mohit)

Plain-English notes so you can explain and defend every part of this audit. The numbers come
from `RESULTS.md`, which is rebuilt from the evidence bundles by `summarize.py`.

## 1. What each step did, and why

1. **Picked the cases before running anything.** The 8 PerfBench cases were chosen on 1 Oct
   2026. Each is a real C++ repo where a human merged a "this is faster" change. I did not add or
   swap any case after seeing results.
2. **Added audit mode** (`src/perfpilot/audit.py`). Normally PerfPilot judges patches an LLM wrote.
   Audit mode judges the human's fix commit instead, using the **same** build, test, A/A, A/B and
   statistics code, unchanged. Every bundle says "AUDIT MODE … not a blinded agent evaluation",
   because the fix came from the answer key.
3. **Wrote one small benchmark harness per case.** The cases had no benchmark command, and three
   PRs even edited the repo's own benchmark, so the "same" benchmark would differ between A and B.
   Each harness compiles against that commit's own library code, so A and B run identical
   benchmark code. Each harness times the code path the PR changed.
4. **Pre-registered the rules** (`PREREGISTRATION.md`, commit `4b64a33`) before any timing:
   alpha 0.01, 5% minimum effect, 50 A/A pairs, 50 A/B pairs, no early stopping, and exact verdict
   definitions. I published its hash so nobody can say I moved the goalposts later.
5. **Ran each case** on a 4-vCPU GitHub Codespace (shared AMD EPYC VM). In order: build the
   baseline, run its tests, check noise with A/A, build the fix, run its tests, then A/B.
6. **Logged every departure** in `DEVIATIONS.md`. Old code (2016 to 2020) broke on a 2026
   compiler in a few places. The only allowed fixes were compiler flags or CMake options, applied
   identically to both commits, never source edits, and never after any A/B timing.
7. **Rebuilt the table from the evidence files**, so every number traces back to a raw file.

## 2. The A/B, in one paragraph

Run the old version and the new version back to back, 50 times, flipping a fair coin each time
for which goes first (so "the second one always benefits from a warm cache" cannot bias the
result). Each pair gives one number: how much less time the new version took. Then ask two
questions. (a) **Is it real?** If the fix did nothing, each pair would be equally likely to come
out faster or slower. The p-value says how surprising the observed result would be under that
"did nothing" story. (b) **Is it big enough to care about?** The 99% confidence interval gives the
range of plausible true speedups. PerfPilot accepts only when p < 0.01 **and** the whole interval
is at or above 5%.

## 3. How to read every column of the results table

| Column | Meaning |
|---|---|
| **case** | PerfBench case ID (pb-001 … pb-008) |
| **repo** | The upstream project |
| **baseline commit** | The commit just before the human fix (the fix's first parent) |
| **fix commit** | The merged human change being audited |
| **claimed speedup** | What the PR author said, with a link. Measured on *their* machine and workload, not mine |
| **A/A noise (p95)** | Same binary vs itself, 50 times. The 95th-percentile size of the difference between two runs of identical code. Must be **below 5%**, or the machine is too noisy to judge a 5% effect |
| **median ratio** | Median over the 50 pairs of (fix time / baseline time). 0.429 means the fix took 43% of the old time (2.33× faster); 0.974 means about 3% faster |
| **median speedup** | Median over pairs of (old − new) / old. Same information as the ratio: speedup = 1 − ratio |
| **99% CI** | Range of plausible true speedups (BCa bootstrap). Narrow means the measurement is precise |
| **adjusted p** | Chance of a result this strong if the fix did nothing. "Adjusted" is the Holm correction for testing several candidates; with one candidate per case it equals the raw p. **9.99990e-06 = 1/100,001 is the smallest value the test can print** (100,000 random sign flips, +1 correction), so it means "less than 1 in 100,000" |
| **verdict** | reproduced / did not hold / inconclusive / A/A too noisy / build failed / tests failed, as defined in PREREGISTRATION.md |
| **wall time** | From the first to the last recorded command in the bundle, covering clone, build, tests and timing |

## 4. The pb-001 noise finding (fmt), in simple English

For pb-001 the machine ran **the same fmt binary against itself** 50 times. Half the time the two
runs were within about **1.2%** of each other: the median difference was 0.0123. If you only looked
at that median, the machine would look quiet enough.

But 13 of the 50 pairs differed by more than 5%, and the worst ones by **45–58%**. Most runs took
about 205 ns per format call, while a few took up to 369 ns. Inside a single run, a couple of
timing batches came in about 37% slower than the others. This is what a **shared cloud machine**
looks like. Other customers' programs on the same physical server sometimes grab the CPU, cache or
memory bandwidth for a moment, and a run that lands in that moment looks much slower for reasons
that have nothing to do with the code.

Why the gate looks at the 95th percentile and not the median: a verdict needs **every** pair to be
trustworthy, not just the typical one. If 1 in 4 pairs can swing by 50% with **no code change at
all**, then a 5% or 10% difference between old and new fmt could be pure luck. PerfPilot asks "what
does the noise look like on a bad pair?" (p95 = **50.4%**), compares that with the smallest effect
it claims to detect (**5%**), and stops.

Why refusing is the correct behaviour: the honest answer to "is the fmt fix faster?" on this
machine is "**I can't tell from here**." A tool that printed a speedup anyway would sometimes
report a speedup that isn't real, and sometimes miss one that is. Refusing costs one data point.
Printing a wrong verdict would cost trust in every other verdict. PerfPilot also did not get a
second try: the pre-registration forbids re-running a case to get a nicer verdict. The other four
cases that reached A/A passed it with p95 between 2.1% and 4.1%, so the gate is not simply
rejecting everything.

## 5. What happened per case (one line each)

- **pb-001 fmt #2477:** A/A too noisy (p95 50.4%). No verdict on the fix.
- **pb-002 simdjson #719:** did not hold. The fix is truly faster, in 50 of 50 pairs, but only by
  2.5% (CI 2.0–3.0%). The PR claimed 18.6%.
- **pb-003 simdjson #721:** reproduced. 12.4% less time (CI 11.8–12.9%), faster in 49 of 50 pairs.
  The PR claimed 62%: real, but much smaller here.
- **pb-004 Catch2 #937:** reproduced. 57.1% less time (median pair ratio 0.429, so 2.33× faster;
  CI 56.8–57.4%), faster in 50 of 50 pairs. Bigger than the claimed 1.63×.
- **pb-005 Catch2 #1104, pb-006 Catch2 #1107:** tests failed at the baseline. One approval test
  compares printed text, and modern glibc prints `INFINITY` as `(__builtin_inff ())`. The rules
  allow config changes only, not skipping tests, so these stop here.
- **pb-007 spdlog #196:** did not hold. Faster in 49 of 50 pairs, but by only 2.6% (CI 2.3–3.0%).
  The PR's "28×" came from a std::cout vs fwrite microbenchmark on Windows, not from logging through
  spdlog.
- **pb-008 nlohmann/json #1411:** tests failed. The 2019 test suite cannot be both compiled and
  passed with gcc 13. C++11/14 won't compile one allocator test; C++20 compiles but fails 2 of 88
  comparison tests at the baseline (D4, D5 in DEVIATIONS.md).

## 6. Fifteen hard interview questions, with honest answers

**1. "Why should I trust one machine?"**
You shouldn't trust it for *general* claims, and I don't make any. Every verdict is labelled "on
this recorded machine". What one machine *can* do is falsify a claim locally: spdlog's "28×"
became 2.6% here. The A/A gate is the machine's self-check, and it refused fmt when the machine was
too noisy.

**2. "What if the human fix only helps on other hardware?"**
Possible, and that's why the verdict is "did not hold *on this machine*", not "the fix is wrong".
The simdjson #719 author measured 18.6% on their machine, and I measured 2.5% on a 2021 AMD EPYC
with gcc 13. Compilers and CPUs have changed since 2020; newer gcc may already optimize the old
switch well. A second, different machine is the obvious next step.

**3. "Isn't 8 cases too few?"**
For a benchmark of agents, yes. For this question, "does PerfPilot's referee behave sensibly on
real code?", 8 pre-declared cases with every failure reported is enough to show both outcomes:
it accepted 2 real speedups and refused 2 that were real but below 5%. I'm not claiming a
reproduction *rate* for the field from 5 measured cases.

**4. "You wrote the benchmarks. Couldn't you have tuned them to get the answer you wanted?"**
They were committed and hashed before any timing, smoke-run only on the baseline, and they hit
exactly the path the PR changed, which favours the fix if anything. Two of five measured cases
still did not hold, which is not what you'd get by tuning for success.

**5. "spdlog was faster in 49 of 50 pairs with p < 0.00001. Why call that 'did not hold'?"**
Because "real" and "worth it" are different questions. It is almost certainly real, but the
whole 99% interval (2.3–3.0%) is below the 5% threshold I declared in advance. The rule is
exactly what stops a tool from shipping tiny, noisy-to-maintain changes as "verified
speedups". If you think 2.6% matters for logging, that's a policy change to make *before* the
next run, not after.

**6. "Why 5%? Isn't that arbitrary?"**
It's a declared policy, not a law of nature. It's chosen to sit above typical cloud noise, since
the A/A p95 was 2–4% on the cases that passed. Smaller effects need a quieter machine and more
pairs. Changing it after seeing results would be cheating, so it stays 5% for Round 1.

**7. "Why 50 pairs and no early stopping?"**
Stopping when the p-value first dips below alpha inflates false positives. That's the "peeking"
problem. A fixed 50 pairs, declared in advance, keeps the 1% error rate honest.

**8. "Three cases failed on tests/builds. Doesn't that make PerfPilot look broken?"**
None of the failures were PerfPilot's: they were 2016–2019 code meeting a 2026 compiler and C
library. They're reported as results because hiding them would overstate coverage. It's also a
real product finding: old commits often aren't buildable on today's toolchain, so a real
deployment needs pinned toolchains (containers with period compilers).

**9. "Why not just skip the one failing Catch2 approval test?"**
Because the pre-registered rule allowed configuration changes only. Skipping a test is a rule
change, and I decided in advance not to make rule changes mid-run. The failure is cosmetic
(`INFINITY` printed differently), and I documented exactly that.

**10. "The fmt case got no verdict. Isn't that a failure of the tool?"**
It's the tool doing its job. Identical code differed by up to 58% between runs, so any fmt verdict
would have been a coin flip. Refusing is better than a confident wrong answer, and the other 4
calibrated cases show the gate isn't over-strict.

**11. "How do I know you didn't run it ten times and keep the best?"**
Every attempt has its own bundle in `evidence/`, failed ones included (12 bundles for 8 cases).
The pre-registration forbids re-timing a finished verdict, and `DEVIATIONS.md` lists every retry
with its reason. The retries were build fixes that happened before any timing.

**12. "Is this contaminated? These fixes are public."**
For *this* audit, contamination doesn't matter: no model is involved, PerfPilot just measures the
human's code. It would matter for a future blinded agent run, because the fixes are in public
history and probably in training data. That's why the audit, which names the fixes, will live in a
separate repo from the one an agent would work in.

**13. "Catch2 #937 came out bigger than claimed: 2.33× vs 1.63×. Doesn't that look suspicious?"**
The harness isolates the exact thing the PR changed (the cost of one passing CHECK), while the
author timed a loop that also called a clock function every iteration. Removing the other work
makes the same saving a bigger fraction. That's why I report the per-op times (293 → 126 ns), not
just ratios.

**14. "What's your p-value of 9.99990e-06? Did you compute that by hand?"**
It's the floor of the Monte Carlo permutation test: 1/(100,000 + 1). None of the 100,000
random sign-flips beat the observed result. It means "below 1 in 100,000", not an exact value.

**15. "What would you do next?"**
(a) Re-run on a dedicated machine with fixed frequency, to get a verdict on fmt and tighter
intervals. (b) Pinned period toolchains, so old commits build and test unmodified. (c) Only then
run the blinded agent mode on fresh cases that aren't in public history, and compare the agent's
patches with the human ones under this same referee.
