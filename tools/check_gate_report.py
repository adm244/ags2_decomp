#!/usr/bin/env python3
"""Validate a tools/sweep.py JSON report for CI.

The checker verifies report integrity and can enforce a known exact-match
baseline. A mismatch count is not treated as a build failure unless the caller
supplies --require-zero-mismatches; unfinished versions have known mismatches.
"""

from __future__ import annotations

import argparse
import json
import sys
from collections import Counter

KNOWN_STATUSES = {"match", "mismatch", "not_in_objects", "error"}


def parse_offset(value):
    if isinstance(value, bool):
        return None
    if isinstance(value, int):
        return value if value >= 0 else None
    if isinstance(value, str):
        try:
            offset = int(value, 10)
        except ValueError:
            return None
        return offset if offset >= 0 else None
    return None


def validate(
    report: object,
    expected_matches: int | None,
    zero_mismatches: bool,
    expected_total: int | None = None,
    expected_engine_functions: int | None = None,
):
    problems = []
    if not isinstance(report, dict):
        return ["report root must be a JSON object"], {}

    results = report.get("results")
    counts = report.get("counts")
    if not isinstance(results, list):
        return ["results must be a JSON array"], {}
    if not isinstance(counts, dict):
        return ["counts must be a JSON object"], {}

    observed = Counter()
    identities = set()
    for index, row in enumerate(results):
        if not isinstance(row, dict):
            problems.append(f"results[{index}] must be a JSON object")
            continue
        name = row.get("name")
        status = row.get("status")
        if not isinstance(name, str) or not name:
            problems.append(f"results[{index}].name must be a non-empty string")
        start = parse_offset(row.get("start"))
        end = parse_offset(row.get("end"))
        if start is None or end is None or end <= start:
            problems.append(
                f"results[{index}].start/end must be non-negative offsets with end > start"
            )
        elif isinstance(name, str) and name:
            identity = (name, start, end)
            if identity in identities:
                problems.append(
                    f"duplicate result identity: {name} at {start}-{end}"
                )
            else:
                identities.add(identity)
        if not isinstance(status, str) or status not in KNOWN_STATUSES:
            problems.append(f"results[{index}] has unknown status: {status!r}")
        else:
            observed[status] += 1

    declared = {}
    for status in KNOWN_STATUSES:
        value = counts.get(status, 0)
        if not isinstance(value, int) or isinstance(value, bool) or value < 0:
            problems.append(f"counts.{status} must be a non-negative integer")
            continue
        declared[status] = value
        if value != observed[status]:
            problems.append(
                f"counts.{status}={value}, but results contain {observed[status]}"
            )

    total = report.get("total")
    if not isinstance(total, int) or isinstance(total, bool) or total < 0:
        problems.append("total must be a non-negative integer")
    elif total != len(results):
        problems.append(f"total={total}, but results contain {len(results)} rows")
    elif expected_total is not None and total != expected_total:
        problems.append(f"expected {expected_total} total symbols, found {total}")

    matches = observed["match"]
    mismatches = observed["mismatch"]
    engine_functions = report.get("engine_functions")
    if not isinstance(engine_functions, int) or isinstance(engine_functions, bool):
        problems.append("engine_functions must be an integer")
    elif engine_functions != matches + mismatches:
        problems.append(
            f"engine_functions={engine_functions}, but match+mismatch="
            f"{matches + mismatches}"
        )
    if (
        expected_engine_functions is not None
        and isinstance(engine_functions, int)
        and not isinstance(engine_functions, bool)
        and engine_functions != expected_engine_functions
    ):
        problems.append(
            f"expected {expected_engine_functions} engine functions, "
            f"found {engine_functions}"
        )

    if observed["error"]:
        problems.append(f"sweep contains {observed['error']} error result(s)")
    if expected_matches is not None and matches != expected_matches:
        problems.append(f"expected {expected_matches} matches, found {matches}")
    if zero_mismatches and mismatches:
        problems.append(f"expected zero mismatches, found {mismatches}")

    return problems, {
        "matches": matches,
        "mismatches": mismatches,
        "not_in_objects": observed["not_in_objects"],
        "errors": observed["error"],
        "engine_functions": engine_functions,
        "total": len(results),
    }


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("report", help="JSON report written by tools/sweep.py")
    parser.add_argument("--expected-total", type=int)
    parser.add_argument("--expected-engine-functions", type=int)
    parser.add_argument("--expected-matches", type=int)
    parser.add_argument("--require-zero-mismatches", action="store_true")
    args = parser.parse_args(argv)
    try:
        with open(args.report, encoding="utf-8") as fh:
            report = json.load(fh)
    except (OSError, json.JSONDecodeError) as exc:
        print(f"ERROR: cannot read sweep report: {exc}", file=sys.stderr)
        return 2

    problems, summary = validate(
        report,
        args.expected_matches,
        args.require_zero_mismatches,
        args.expected_total,
        args.expected_engine_functions,
    )
    if problems:
        for problem in problems:
            print(f"FAIL: {problem}", file=sys.stderr)
        if summary:
            print(f"observed: {json.dumps(summary, sort_keys=True)}", file=sys.stderr)
        return 1

    print(f"OK: {json.dumps(summary, sort_keys=True)}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
