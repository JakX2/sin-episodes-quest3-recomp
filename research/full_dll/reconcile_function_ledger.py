#!/usr/bin/env python3
"""Compare Ghidra function export ledger with candidate evidence; no code publishing."""
import argparse
import collections
import csv
import json
from pathlib import Path

def read_rows(path, delimiter):
    # A running exporter flushes rows individually. Ignore a trailing fragment.
    raw = Path(path).read_bytes()
    end = raw.rfind(b"\n")
    if end == -1:
        raise ValueError(f"No complete header in {path}")
    return list(csv.DictReader(raw[:end+1].decode("utf-8").splitlines(), delimiter=delimiter))

def compare(candidates, ledger, out):
    candidates = read_rows(candidates, ",")
    rows = read_rows(ledger, "\t")
    by_address = {}
    for row in rows:
        address = int(row["address"], 16)
        if address in by_address:
            raise ValueError(f"Duplicate function: {address:#x}")
        if row["status"] not in ("ok", "failed"):
            raise ValueError(f"Unknown status at {address:#x}")
        by_address[address] = row
    cand = {int(r["va"], 16): r for r in candidates}
    common = set(cand) & set(by_address)
    status = collections.Counter(r["status"] for r in rows)
    completion = Path(ledger).with_name("completed.txt")
    complete = False
    if completion.exists():
        totals = dict(line.split("=", 1) for line in completion.read_text().splitlines())
        complete = int(totals["ok"]) == status["ok"] and int(totals["failed"]) == status["failed"]
    result = {
        "export_completion_marker_matches": complete,
        "exported_function_rows": len(rows),
        "successful_pseudocode_rows": status["ok"],
        "failed_pseudocode_rows": status["failed"],
        "heuristic_candidate_addresses": len(cand),
        "candidate_addresses_matching_export": len(common),
        "candidate_addresses_not_in_current_export": len(set(cand)-set(by_address)),
        "exported_function_addresses_without_candidate": len(set(by_address)-set(cand)),
        "note": "Unmatched candidates are not necessarily functions. With a partial export, unmatched addresses also include functions not yet processed. This is not a completeness percentage."
    }
    out = Path(out)
    out.mkdir(parents=True, exist_ok=True)
    (out/"summary.json").write_text(json.dumps(result, indent=2)+"\n")
    with (out/"unmatched_candidates.csv").open("w", newline="") as f:
        writer = csv.DictWriter(f, fieldnames=list(candidates[0]))
        writer.writeheader()
        writer.writerows(cand[a] for a in sorted(set(cand)-set(by_address)))
    with (out/"failed_functions.tsv").open("w", newline="") as f:
        fields = ["address", "name", "body_bytes", "thunk", "status", "diagnostic"]
        writer = csv.DictWriter(f, fieldnames=fields, delimiter="\t")
        writer.writeheader()
        writer.writerows(r for r in rows if r["status"] == "failed")
    print(json.dumps(result, indent=2))

if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("candidates")
    p.add_argument("ledger")
    p.add_argument("out")
    a = p.parse_args()
    compare(a.candidates, a.ledger, a.out)
