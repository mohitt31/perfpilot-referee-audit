# 3-minute screen-share demo: PerfPilot as a referee

Everything here reads **recorded evidence**, so it runs in seconds on a laptop with no network.
A live re-run of one case takes 3–8 minutes on Linux; the command is at the end if they ask.

## Before the call (once)

```bash
cd perfpilot                       # the audit checkout
python3 -m venv .venv && .venv/bin/pip install -q -e .
rm -rf /tmp/ppdemo && cp -R perfbench/audit/evidence /tmp/ppdemo   # `report` writes into a bundle
```

Open `perfbench/audit/RESULTS.md` in a second tab.

## 0:00–0:30 · The inputs (what was decided before any timing)

```bash
git log --format='%h %ad %s' --date=iso -- perfbench/audit/PREREGISTRATION.md
python3 -c "import json;[print(c['case_id'],c['reference_url'],'|',c['claimed']) for c in json.load(open('perfbench/audit/cases.json'))['cases']]"
```

Say: *"Eight merged human performance fixes, picked on 1 October. Before running anything I
committed the rules: alpha 0.01, a 5% minimum effect, 50 pairs, no early stopping. The hash of that
file is public. Each line here is the speedup the PR author claimed."*

Optionally show one harness: `perfbench/audit/harness/catch2-passing-checks.cpp`.

## 0:30–1:00 · The evidence can't be quietly edited

```bash
.venv/bin/perfpilot validate-bundle /tmp/ppdemo/pb-004-attempt1
```

Say: *"Each run is a bundle. Every command, log and raw timing is stored with its SHA-256, and this
re-checks all of them."*

## 1:00–1:30 · A/A: the machine checks itself first

```bash
python3 -c "import json;d=json.load(open('/tmp/ppdemo/pb-004-attempt1/artifacts/calibration-raw-timings.json'));print('A/A p95 |diff| =',round(d['p95_absolute_pair_difference_fraction'],4),' rule: <',d['minimum_effect_fraction'])"
```

Expected: `A/A p95 |diff| = 0.0406  rule: < 0.05`. Say: *"Same binary against itself, 50 times.
The bad-case noise is 4.1%, under the 5% we want to detect, so it's allowed to judge."*

## 1:30–2:15 · An accepted A/B: Catch2 #937

```bash
.venv/bin/perfpilot report /tmp/ppdemo/pb-004-attempt1 >/dev/null
sed -n '/^### candidate-001/,/Raw timing/p' /tmp/ppdemo/pb-004-attempt1/reports/evidence-report.md
```

Point at: decision `accepted`, median speedup **0.571** (median ns per CHECK 293 → 126; median pair ratio 0.429, so 2.33×), 99% CI
**[0.568, 0.574]**, adjusted p **9.99990e-06** (the floor of the 100,000-permutation test). Say:
*"Fifty randomized pairs, faster in all fifty, and the whole interval is far above 5%. Accepted. The
author claimed 1.63×."*

## 2:15–2:50 · Two things PerfPilot refused

```bash
.venv/bin/perfpilot report /tmp/ppdemo/pb-007-attempt1 >/dev/null
grep -E "Decision: |Reason|speedup fraction|Confidence|p-value" /tmp/ppdemo/pb-007-attempt1/reports/evidence-report.md
```

Say: *"spdlog's PR said 'more than 28×'. Measured through spdlog it's 2.6%, CI 2.3–3.0%. Real,
since it's faster in 49 of 50 pairs, but below the 5% bar I set in advance, so it's rejected: 'did
not hold'."*

```bash
python3 -c "import json;m=json.load(open('/tmp/ppdemo/pb-001-attempt1/manifest.json'));c=m['calibration'];print(m['status'],c['decision'],'p95=',round(c['p95_absolute_pair_difference_fraction'],3))"
```

Expected: `calibration_inconclusive excessive_noise p95= 0.504`. Say: *"And for fmt it refused to
give any verdict: identical code differed by up to 58% between runs on this shared VM. Saying
'I can't tell' beats a confident wrong answer."*

## 2:50–3:00 · The whole table, rebuilt from evidence

```bash
.venv/bin/python perfbench/audit/summarize.py /tmp/ppdemo | python3 -c "import json,sys;[print(r['case_id'],r['verdict']) for r in json.load(sys.stdin) if r['final']]"
```

Closing line: see "The sentence" in RESULTS.md.

## If they ask for a live run (Linux x86_64 only, 3–8 minutes)

```bash
PERFPILOT=.venv/bin/perfpilot AUDIT_BUNDLES=/tmp/live perfbench/audit/run_case.sh pb-007
```

The harness paths in `jobs/*.json` assume the checkout is at `/workspaces/perfpilot` (the
Codespace). Elsewhere, either clone there or replace that prefix in the job files first.
