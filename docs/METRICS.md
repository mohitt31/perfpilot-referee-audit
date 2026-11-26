# Metrics ledger

This file distinguishes definitions from observations. No Phase 1 agent (product) run or
design-partner run has occurred yet, so the agent-funnel values below are **not measured**. The one
real-repository run so far is the non-blinded referee audit of the 8 PerfBench human fixes, reported
in its own section below and never mixed into agent metrics. The controlled fixture and all unit tests
are engineering validation and are excluded. Counts will be derived from validated run manifests;
costs will be derived from provider receipts and recorded compute duration. Estimates must never be
mixed with observations.

## Current observed outcomes

| Metric | Value | Evidence |
|---|---:|---|
| Repositories attempted | Not measured | No product runs yet |
| Repositories successfully built | Not measured | No product runs yet |
| Baseline test suites passed | Not measured | No product runs yet |
| Benchmarks reproduced | Not measured | No product runs yet |
| Repositories profiled | Not measured | No product runs yet |
| Candidates generated | Not measured | No product runs yet |
| Candidates compiled | Not measured | No product runs yet |
| Candidates passing configured tests | Not measured | No product runs yet |
| Statistically verified candidates | Not measured | No product runs yet |
| Inconclusive candidates | Not measured | No product runs yet |
| Human-approved candidates | Not measured | No product runs yet |
| Maintainer-invited runs | Not measured | No design-partner runs yet |
| PRs submitted | Not measured | No live submissions yet |
| PRs merged | Not measured | No live submissions yet |
| PerfBench cases predeclared | 8 | Catalog status only, not an outcome |
| PerfBench cases attempted (blinded agent mode) | 0 | Complete not-run observation ledger; the referee audit below is not an agent run |
| PerfBench hotspot-identification rate | Undefined (0/0) | PerfBench not run yet |
| PerfBench valid-candidate rate | Undefined (0/0) | PerfBench not run yet |
| PerfBench equivalent-fix recovery rate | Undefined (0/0) | PerfBench not run yet |
| PerfBench verified-speedup rate | Undefined (0/0) | PerfBench not run yet |
| PerfBench review-readiness rate | Undefined (0/0) | PerfBench not run yet |
| Cost per generated candidate | Not measured | Provider and compute costs not recorded yet |
| Cost per verified improvement | Not measured | No verified improvements yet |
| Median human review time | Not measured | No review observations yet |
| Design partners | 0 | No invitations or partner evaluations recorded |
| Waitlist signups | Not measured | Waitlist does not exist yet |

Fixture builds and contract tests are engineering validation, not product traction, and are excluded
from these counts.

## Referee audit, Round 1 (not blinded, no LLM)

PerfPilot judged each merged human fix against its parent commit on one shared Linux x86_64
Codespace (AMD EPYC 7763, 4 vCPU), 26 Nov 2026, under rules pre-registered before any timing.
Source: `perfbench/audit/RESULTS.md`, rebuilt from 12 evidence bundles by
`perfbench/audit/summarize.py`. Counts use each case's final attempt unless stated.

| Metric | Value | Evidence |
|---|---:|---|
| Cases attempted | 8 (5 distinct repositories) | `perfbench/audit/evidence/` |
| Attempts (bundles), including failed ones | 12 | 3 retries logged in `DEVIATIONS.md` |
| Baseline builds succeeded, first attempt | 5 / 8 | `pb-00{2,3,8}-attempt1` failed to build |
| Baseline builds succeeded, final attempt | 8 / 8 | configuration-only flags (D1, D4, D5) |
| Baseline test suites passed | 5 / 8 | pb-005, pb-006, pb-008 failed at baseline |
| Benchmark harness ran at baseline | 5 / 5 reached | |
| A/A calibration acceptable | 4 / 5 reached | pb-001 p95 50.4% |
| Fix commits built and tested | 4 / 4 reached | |
| Verdict: reproduced | 2 | pb-003, pb-004 |
| Verdict: did not hold | 2 | pb-002, pb-007 |
| Verdict: inconclusive | 0 | |
| Verdict: A/A too noisy | 1 | pb-001 |
| Verdict: build failed | 0 | after configuration-only retries |
| Verdict: tests failed | 3 | pb-005, pb-006, pb-008 |
| Compute time, all attempts | 2,560 s (about 43 min) | sum of bundle wall times; off-pipeline trial builds excluded |
| Billed cost | Not measured (expected $0) | Runs used the GitHub Codespaces personal allowance, but no billing receipt was checked; no LLM calls were made |

## Funnel definitions

- **Repository attempted:** a valid job was admitted and source acquisition began.
- **Successfully built:** clean configure and build commands both completed successfully.
- **Baseline passed:** every configured baseline test command completed successfully.
- **Benchmark reproduced:** the existing/approved benchmark emitted valid samples on the pinned
  baseline using the recorded configuration.
- **Profiled:** a profile produced at least one source-mapped hotspot and passed integrity validation.
- **Candidate generated:** a structured patch proposal was recorded, even if it could not be applied.
- **Candidate compiled:** the patch applied and the clean candidate build succeeded.
- **Candidate passing tests:** every configured test command completed successfully for that candidate.
- **Statistically verified:** after family-wise correction, the candidate met all correctness,
  significance, confidence-interval, noise, and minimum-effect gates.
- **Inconclusive:** evidence was insufficient for acceptance or rejection; this is not counted as a
  failure or success.
- **Human approved:** Mohit judged the patch and evidence suitable for maintainer review.
- **PR submitted:** a disclosed PR was manually opened after maintainer contact and Mohit's review.
- **PR merged:** the upstream repository merged the submitted patch without materially removing the
  measured optimization.

## Cost definitions

- **LLM cost:** exact billed input, cached-input, and output token costs for recorded proposal calls.
- **Compute cost:** billed runner time where a receipt exists. Local hardware time is reported
  separately and is not assigned a fictional currency value.
- **Cost per candidate:** attributable LLM plus billed compute cost divided by generated candidates.
- **Cost per verified improvement:** total attributable LLM plus billed compute cost divided by
  statistically verified candidates. If the denominator is zero, report “undefined,” never zero.
- **Human review time:** measured active review duration, not wall-clock elapsed time.

## PerfBench reporting rules

Publish the case list and categories chosen before execution, the blind input commit, model/version,
prompt digest, all attempts, and all failures. Report hotspot identification, valid-candidate,
equivalent-fix, verified-speedup, and review-readiness separately. Do not collapse them into a single
favorable “hit rate.” Potential training-data contamination is a limitation for every historical case.
The score format represents a zero denominator as `null`, not zero percent. Catalog size is never the
denominator for a downstream stage that could not be reached, but unrun cases and setup failures are
reported beside every rate so attrition remains visible.
