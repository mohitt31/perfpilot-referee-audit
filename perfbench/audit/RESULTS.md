# Referee audit, Round 1: results

**This is an audit, not a blinded agent evaluation.** PerfPilot judged 8 merged human performance
fixes from the PerfBench catalog. Each fix commit (candidate) was compared with its parent
(baseline), using PerfPilot's unchanged build, test, A/A, A/B and acceptance code. No LLM was
involved. Run on 26 Nov 2026.

- Rules fixed in advance: [PREREGISTRATION.md](PREREGISTRATION.md), commit `4b64a33`, SHA-256
  `0c86bb8ae562a232566f0f3dfdc650bf11da9a93a67883fb98ba5724ec35a6e1`. That file has not changed since.
  Hash posted publicly in [this Gist](https://gist.github.com/mohitt31/dd5c53e8608341bba0ae011e2a2a760c)
  after the runs (see D3).
- Every departure: [DEVIATIONS.md](DEVIATIONS.md). Evidence: [evidence/](evidence/) holds 12
  bundles, one per attempt, all passing `perfpilot validate-bundle`. Rebuild this table with
  `python perfbench/audit/summarize.py perfbench/audit/evidence`.

## Machine

GitHub Codespace `standardLinux32gb` on Azure: **AMD EPYC 7763**, 4 vCPUs (2 cores × 2 SMT
threads), 15 GiB RAM, Ubuntu 24.04.5, Linux 6.8.0-1070-azure, gcc 13.3.0 (harnesses and repo
builds), CMake 3.28.3, Python 3.14.2. **Shared host**; the workload ran in a container on the VM's
Linux kernel. There is no cpufreq interface, so the governor and turbo could not be set. Every
benchmark ran pinned to vCPU 3 (`taskset -c 3`). Cases ran one at a time, with nothing else running.
Raw capture: [evidence/machine.txt](evidence/machine.txt). (The bundles' own `cpu_model` field reads
`x86_64`, because PerfPilot's Linux environment probe did not read the model name at the time.
Fixed afterwards in perfpilot commit `926467d`; these bundles are left as recorded.)

## Results

Speedup = (baseline time − fix time) / baseline time, median over 50 randomized pairs. The
pre-registered acceptance rule is Holm-adjusted p < 0.01 **and** 99% CI lower bound ≥ 5%.

| Case | Repo / PR | Baseline | Fix | Claimed by PR author | A/A noise (p95) | Median ratio fix/base | Median speedup (99% CI) | Adj. p | Verdict | Wall time |
|---|---|---|---|---|---|---|---|---|---|---|
| pb-001 | [fmtlib/fmt #2477](https://github.com/fmtlib/fmt/pull/2477) | `2520f410c8` | `8029bf955c` | no number claimed | **50.4%** | — | — | — | **A/A too noisy** | 2m01s |
| pb-002 | [simdjson #719](https://github.com/simdjson/simdjson/pull/719) | `6d7c77ddc1` | `326c175dcb` | 1.23× (numbers_scan) | 2.4% | 0.975 (1.03×) | 2.5% (2.0 – 3.0%) | <1e-5 | **did not hold** | 7m23s |
| pb-003 | [simdjson #721](https://github.com/simdjson/simdjson/pull/721) | `326c175dcb` | `befa6423be` | 2.64× (numbers_type_scan) | 2.1% | 0.876 (1.14×) | 12.4% (11.8 – 12.9%) | <1e-5 | **reproduced** | 7m52s |
| pb-004 | [Catch2 #937](https://github.com/catchorg/Catch2/pull/937) | `017a63da62` | `dcab8a5971` | 1.63× (10M CHECKs) | 4.1% | 0.429 (2.33×) | 57.1% (56.8 – 57.4%) | <1e-5 | **reproduced** | 8m26s |
| pb-005 | [Catch2 #1104](https://github.com/catchorg/Catch2/pull/1104) | `502da4b38d` | `c443afcca0` | 2.26× (author's test run) | — | — | — | — | **tests failed** (baseline) | 1m10s |
| pb-006 | [Catch2 #1107](https://github.com/catchorg/Catch2/pull/1107) | `b0c379f621` | `505d2f8977` | 1.76× (author's test run) | — | — | — | — | **tests failed** (baseline) | 1m12s |
| pb-007 | [spdlog #196](https://github.com/gabime/spdlog/pull/196) | `083d6c0d2f` | `1d74f1d7c9` | ">28×" (cout vs fwrite, not via spdlog, Windows) | 2.6% | 0.974 (1.03×) | 2.6% (2.3 – 3.0%) | <1e-5 | **did not hold** | 2m59s |
| pb-008 | [nlohmann/json #1411](https://github.com/nlohmann/json/pull/1411) | `29a03f465e` | `daeb48b01a` | 1.26× (Dump small_signed_ints) | — | — | — | — | **tests failed** (baseline) | 6m44s |

"<1e-5" is the floor of the 100,000-permutation test: the exact printed value is 9.9999e-06 =
1/100,001. Full commit hashes are in `cases.json` and in each bundle's manifest. Wall time is for
the final attempt only.

**Verdict counts (8 cases):** reproduced **2** · did not hold **2** · inconclusive **0** · A/A too
noisy **1** · build failed **0** · tests failed **3**.

### Why each non-verdict stopped

- **pb-001:** the same fmt binary differed from itself by more than 5% in 13 of 50 pairs, and by up
  to 58% in the worst. The median pair differed by only 1.2%. The machine was too noisy that hour to
  judge a 5% effect, so no A/B was run.
- **pb-005, pb-006:** at the baseline, 3 of 4 CTest tests passed. `ApprovalTests` failed because
  modern glibc prints `INFINITY` as `(__builtin_inff ())`, which does not match the stored text.
  Cosmetic, but skipping a test is not a configuration change, so the rule stops the case (D2).
- **pb-008:** the 2019 test suite cannot be both compiled and passed with gcc 13. C++11/14 fail to
  compile `unit-allocator.cpp` (libstdc++'s rebind assertion). C++20 compiles, but fails 2 of 88
  tests, `test-comparison_default` and `test-comparison_all`, at the baseline (D4, D5).

### Earlier attempts (kept, not counted)

| Bundle | Outcome | Fixed by |
|---|---|---|
| `pb-002-attempt1`, `pb-003-attempt1` | build failed: repo fuzzer missing `<cstdint>` under gcc 13 | `-include cstdint` (D1) |
| `pb-008-attempt1` | build failed: bundled Catch uses `SIGSTKSZ` as an array size (glibc ≥ 2.34) | `CATCH_CONFIG_NO_POSIX_SIGNALS` (D4) |
| `pb-008-attempt2` | build failed: allocator rebind assertion in `unit-allocator.cpp` | C++20 + `-fno-char8_t` (D5) |

None of the retries happened after any A/B timing of that case, and no finished verdict was re-timed.

## What this does and does not show

**It shows that:**
- PerfPilot's referee path works end to end on real repositories: real clones, 2016–2020 code, a
  2026 toolchain, fixed-size randomized paired A/B, and tamper-evident bundles. Before this, it had
  only run on a toy fixture.
- The acceptance rule makes distinctions in both directions. It **accepted** two human fixes, one
  bigger than claimed (Catch2 #937: 2.33× vs 1.63×) and one much smaller than claimed but clearly
  above 5% (simdjson #721: 1.14× vs 2.64×). It **refused** two fixes that are real (the fix was
  faster in 49–50 of 50 pairs) but below the pre-declared 5% bar (simdjson #719, spdlog #196).
- It **declined to judge** when the machine's own noise check failed (fmt), instead of printing a
  number.
- Old commits are often not buildable or testable on today's toolchain as-is: 3 of 8 needed
  configuration changes after attempt 1 just to build, and 3 of 8 never passed their own tests. Any real deployment
  needs pinned, period-appropriate toolchains.

**It does not show:**
- **Anything beyond this one machine.** It's a single shared cloud VM, one CPU model and one
  compiler. "Did not hold" means "not ≥ 5% here", not "the fix is wrong". The authors measured on
  other CPUs, compilers and workloads between 2016 and 2020.
- **Real-application speedups.** The harnesses are microbenchmarks aimed at the changed code path,
  written for this audit with AI assistance and frozen before timing. They are expected to
  *overstate* whole-program gains, if anything.
- **A reproduction rate for the field.** 5 measured cases is a demonstration, not a sample.
- **Anything about the agent.** No LLM was involved. These fixes are public and probably in model
  training data, so a later blinded agent run on these same cases would be contaminated. That run
  needs fresh cases, and this audit (which names every fix) must be kept away from the agent's
  workspace.
- **A clean noise floor.** The A/A p95 of the passing cases ranged from 2.1% to 4.1%, close to the
  5% gate. On this machine, effects much below about 5% cannot be judged reliably, which is exactly
  what the gate encodes.

## The sentence

> "This week I used PerfPilot as a referee on 8 merged human performance fixes, from fmt, simdjson,
> Catch2, spdlog and nlohmann/json, with the rules committed before any timing. 2 reproduced. 2 were
> real but under my pre-registered 5% bar on my machine, including spdlog's '28×', which measured
> 2.6%. 1 it refused to judge, because the machine failed its own noise check. 3 never got past
> their own 2017–2019 test suites on a modern compiler, and I report those as results too."

## Next (not done, not pre-registered)

The Round 2 trigger ("most cases A/A too noisy") did not fire: 1 of the 5 cases that reached A/A
failed it. A replication on a dedicated machine with fixed CPU frequency would still be the most
valuable next step. It would get a verdict on fmt and test whether the two "did not hold" results
are machine-specific. If it runs, it gets its own `PREREGISTRATION_v2.md`, and this round stays
untouched.

A paid, blinded agent run was not done (no API spend in Round 1). It is future work, and it needs
fresh cases that are not in public history, since every fix audited here is public and likely in
model training data.
