"""Rebuild the referee-audit results table from evidence bundles only.

Usage: python perfbench/audit/summarize.py perfbench/audit/evidence

Every number printed here is read from a bundle's manifest.json or its raw-timing
artifacts. The final attempt of each case is the one that counts. Earlier attempts
are listed separately so that nothing is dropped.
"""

from __future__ import annotations

import json
import re
import sys
from datetime import datetime, timedelta
from pathlib import Path
from statistics import median

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "src"))

from perfpilot.audit import audit_verdict
from perfpilot.evidence.io import load_and_validate_bundle


def _wall_seconds(manifest: dict) -> int:
    commands = manifest["commands"]
    start = min(datetime.fromisoformat(c["started_at"]) for c in commands)
    end = max(
        datetime.fromisoformat(c["started_at"]) + timedelta(seconds=c["duration_seconds"])
        for c in commands
    )
    return round((end - start).total_seconds())


def _failure_reason(bundle_dir: Path, manifest: dict) -> str:
    candidate = manifest["candidates"][0] if manifest["candidates"] else None
    if candidate and candidate["decision"] != "accepted":
        return candidate["reason_codes"][0]
    if manifest["status"] in {"failed", "baseline_failed"}:
        failed = [c for c in manifest["commands"] if c["exit_code"] != 0 or c["timed_out"]]
        if failed:
            return f"{failed[-1]['command_id']} exited {failed[-1]['exit_code']}"
    return ""


def _ratio(bundle_dir: Path, manifest: dict) -> float | None:
    """Median of per-pair candidate/baseline time ratios (below 1 means the fix is faster)."""
    candidate = manifest["candidates"][0] if manifest["candidates"] else None
    if not candidate or not candidate.get("raw_timing_artifact_id"):
        return None
    artifact = next(
        a for a in manifest["artifacts"] if a["artifact_id"] == candidate["raw_timing_artifact_id"]
    )
    raw = json.loads((bundle_dir / artifact["path"]).read_text())
    return median(p["candidate"] / p["baseline"] for p in raw["pairs"])


def summarize(root: Path) -> list[dict]:
    rows = []
    for bundle_dir in sorted(root.iterdir()):
        match = re.fullmatch(r"(pb-\d{3})-attempt(\d+)", bundle_dir.name)
        if not match:
            continue
        bundle = load_and_validate_bundle(bundle_dir)
        manifest = json.loads((bundle_dir / "manifest.json").read_text())
        candidate = bundle.candidates[0] if bundle.candidates else None
        rows.append(
            {
                "case_id": match.group(1),
                "attempt": int(match.group(2)),
                "bundle": bundle_dir.name,
                "run_id": bundle.run_id,
                "baseline_commit": bundle.repository.commit,
                "verdict": audit_verdict(bundle).value,
                "aa_p95": (
                    bundle.calibration.p95_absolute_pair_difference_fraction
                    if bundle.calibration
                    else None
                ),
                "median_speedup": candidate.observed_speedup_fraction if candidate else None,
                "ci": candidate.confidence_interval_fraction if candidate else None,
                "adjusted_p": candidate.adjusted_p_value if candidate else None,
                "median_ratio": _ratio(bundle_dir, manifest),
                "wall_seconds": _wall_seconds(manifest),
                "reason": _failure_reason(bundle_dir, manifest),
            }
        )
    final = {}
    for row in rows:
        if row["case_id"] not in final or row["attempt"] > final[row["case_id"]]["attempt"]:
            final[row["case_id"]] = row
    for row in rows:
        row["final"] = final[row["case_id"]] is row
    return rows


if __name__ == "__main__":
    print(json.dumps(summarize(Path(sys.argv[1])), indent=2))
