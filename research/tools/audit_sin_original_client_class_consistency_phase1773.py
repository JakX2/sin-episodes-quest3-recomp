#!/usr/bin/env python3
"""Phase1773: independently reconcile the 191-class Phase1696 and 1772 maps.

Private --client compares source CRT ordinals, registrations, creators,
network names and RecvTable VAs from two separate SHA-pinned PE32 audits.
Public --self-test uses invented entries and the published metadata digest.
No executable original bytes are emitted or committed.
"""
from __future__ import annotations
import argparse
import json
from pathlib import Path
import sys

import audit_sin_original_client_class_registry as older
import audit_sin_original_client_191_registrars_phase1772 as newer
from audit_sin_original_dll_interface_abi import PEImage

CATALOG = Path(__file__).resolve().parents[1] / "manifests" / "original_client_class_catalog_phase1696.tsv"


def require(value: bool, why: str) -> None:
    if not value:
        raise ValueError("Phase1773 class consistency: " + why)


def reconcile(old_head: list[dict], crt_order: list[tuple], *, full: bool = True) -> dict:
    """The older scan numbers CRT callbacks from 0; newer from 1.

    'old_head' is engine-list head-to-tail order; 'crt_order' is the
    initializer's ascending execution order. Both scan source independently.
    """
    if full:
        require(len(old_head) == len(crt_order) == 191, "not 191 source classes")
    require(len(old_head) == len(crt_order), "source list length mismatch")
    require(len({x[3] for x in crt_order}) == len(crt_order), "duplicate new node")
    require(len({x[8] for x in crt_order}) == len(crt_order), "duplicate new name")
    require(len({x[0] for x in crt_order}) == len(crt_order), "duplicate CRT ordinal")
    require(all(a[0] < b[0] for a, b in zip(crt_order, crt_order[1:])),
            "new source CRT order not increasing")
    simple = inline = entities = events = 0
    for pos, (new, old) in enumerate(zip(crt_order, reversed(old_head))):
        ordinal, registrar, family, node, creator, event, name_ptr, table, name = new
        require(family in ("simple", "inline"), f"unknown registrar family at {pos}")
        require(ordinal == old["crt_index"] + 1,
                f"CRT numbering differs beyond 0/1 base at {name}")
        require(node == old["node_va"] and table == old["recvtable_va"],
                f"source descriptor/RecvTable mismatch at {name}")
        require(name == old["name"], f"network name mismatch at {pos}")
        require(creator == old["entity_creator_va"] and
                event == old["event_creator_va"],
                f"source creator/event function mismatch at {name}")
        require((creator == 0) != (event == 0),
                f"source class has zero or dual creators at {name}")
        require(registrar != 0 and name_ptr != 0,
                f"missing source initializer/name pointer at {name}")
        simple += family == "simple"
        inline += family == "inline"
        entities += creator != 0
        events += event != 0
    if full:
        require((simple, inline, entities, events) == (66, 125, 149, 42),
                "registrar family or factory kind counts mismatch")
        require(old_head[0]["name"] == "CWeaponMelee" and
                old_head[-1]["name"] == "CBaseTempEntity",
                "recovered prepend head/tail differs")
    return {"classes": len(old_head), "simple21": simple, "inline61": inline,
            "entity_creators": entities, "event_creators": events,
            "crt_base_conversion": "phase1772_ordinal = phase1696_index + 1",
            "host_runtime_enabled": False}


def self_test(catalog_text: str) -> None:
    older.verify_public_catalog(catalog_text)
    old = []
    new = []
    for i in range(191):
        name = ("CBaseTempEntity" if i == 0 else
                "CWeaponMelee" if i == 190 else f"SyntheticClass{i:03d}")
        node, table = 0x50000000 + 24*i, 0x51000000 + 20*i
        is_event = i >= 149
        creator = 0 if is_event else 0x52000000 + 16*i
        event = 0x53000000 + 16*i if is_event else 0
        ordinal = 2*i+1
        old.append(dict(crt_index=ordinal-1, node_va=node,
                        recvtable_va=table, entity_creator_va=creator,
                        event_creator_va=event, name=name))
        new.append((ordinal, 0x54000000+8*i,
                    "simple" if i < 66 else "inline", node,
                    creator, event, 0x55000000+16*i, table, name))
    original = list(reversed(old))
    assert reconcile(original, new)["classes"] == 191
    def reject(rows: list[tuple], why: str) -> None:
        try:
            reconcile(original, rows)
        except ValueError:
            return
        raise AssertionError("mutated synthetic " + why + " was accepted")
    for offset, label in ((0, "ordinal"), (3, "node"), (4, "creator"),
                          (5, "event"), (7, "recvtable"), (8, "name")):
        changed = new.copy()
        record = list(changed[65]); record[offset] = (
            record[offset] + "Corrupt" if isinstance(record[offset], str)
            else record[offset] + 1)
        changed[65] = tuple(record)
        reject(changed, label)
    changed = new.copy(); changed[0], changed[1] = changed[1], changed[0]
    reject(changed, "CRT execution order")
    changed = new.copy(); changed[90] = changed[89]
    reject(changed, "duplicate class")
    changed = new.copy(); changed.pop()
    reject(changed, "missing class")
    changed = new.copy(); record = list(changed[170]);record[2] = "simple"
    changed[170] = tuple(record)
    reject(changed, "family count")
    print("PASS Phase1773 public 191-class metadata checksum and invented "
          "cross-audit positive/mutation controls: CRT 0/1 base, source "
          "descriptor, creator, RecvTable, names, order and family split")


def run_original(data: bytes, public_catalog: str, engine: bytes | None) -> None:
    # Both predecessor audits independently verify the complete owner-original
    # SHA and actual machine-code instructions before this comparison.
    older.verify(data, public_catalog)
    newer.verify_original(data)
    legacy_head = older.registration_records(PEImage(data))
    new_crt_order = newer.catalog(data, newer.PE32(data))
    summary = reconcile(legacy_head, new_crt_order)
    if engine is not None:
        from audit_sin_original_engine_clientclass_consumers import verify as engine_verify
        engine_result = engine_verify(data, engine)
        require(engine_result["original_class_link_count"] == 191,
                "engine collector source class count mismatch")
        summary["engine_consumers_sha_authenticated"] = True
    else:
        summary["engine_consumers_sha_authenticated"] = False
    print(json.dumps({"status": "OWNER_SOURCE_CROSS_AUDIT_PASSED", **summary},
                     indent=2, sort_keys=True))


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--client", type=Path)
    parser.add_argument("--engine", type=Path)
    parser.add_argument("--catalog", type=Path, default=CATALOG)
    parser.add_argument("--self-test", action="store_true")
    args = parser.parse_args()
    require(args.self_test or args.client is not None,
            "supply --self-test and/or owner-private --client")
    require(args.engine is None or args.client is not None,
            "--engine requires owner-original --client")
    text = args.catalog.read_text(encoding="utf-8")
    older.verify_public_catalog(text)
    if args.self_test:
        self_test(text)
    if args.client is not None:
        run_original(args.client.read_bytes(), text,
                     args.engine.read_bytes() if args.engine else None)


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, AssertionError, UnicodeError) as error:
        print("FAIL Phase1773: " + str(error), file=sys.stderr)
        sys.exit(1)
