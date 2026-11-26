#!/usr/bin/env bash
# Run one referee-audit case and append its summary to results.jsonl.
# Usage: perfbench/audit/run_case.sh pb-001
# Every attempt gets its own bundle directory; nothing is overwritten or deleted.
set -uo pipefail
case_id="$1"
here="$(cd "$(dirname "$0")" && pwd)"
perfpilot="${PERFPILOT:-perfpilot}"
bundles="${AUDIT_BUNDLES:-/tmp/audit-bundles}"
mkdir -p "$bundles"
attempt=1
while [ -e "$bundles/$case_id-attempt$attempt" ]; do attempt=$((attempt + 1)); done
bundle="$bundles/$case_id-attempt$attempt"
read -r fix url title < <(python3 -c '
import json, sys
c = {x["case_id"]: x for x in json.load(open(sys.argv[1]))["cases"]}[sys.argv[2]]
print(c["fix_commit"], c["reference_url"], c["title"])' "$here/cases.json" "$case_id")
start=$(date +%s)
summary=$("$perfpilot" audit "$here/jobs/$case_id.json" -o "$bundle" \
  --case-id "$case_id" --candidate-commit "$fix" --reference-url "$url" --title "$title")
status=$?
end=$(date +%s)
python3 - "$summary" "$attempt" "$bundle" "$((end - start))" "$status" >> "$here/results.jsonl" <<'PY'
import json, sys
raw, attempt, bundle, seconds, status = sys.argv[1:]
try:
    row = json.loads(raw)
except json.JSONDecodeError:
    row = {"error": raw or "perfpilot audit produced no summary"}
row.update({"attempt": int(attempt), "bundle": bundle, "wall_seconds": int(seconds), "exit_status": int(status)})
print(json.dumps(row, sort_keys=True))
PY
tail -n 1 "$here/results.jsonl"
