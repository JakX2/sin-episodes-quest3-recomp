# Phase 1783: complete original SendTable/RecvTable class-name pairing

## Result: all 164 original server classes have a compatible client table

Owner-private, read-only analysis of the unchanged original **SiN Episodes: Emergence (2006)** PE32 binaries:

- `server.dll` SHA-256 `568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650`.
- `client.dll` SHA-256 `6535f13e3c5d8f0205b5d198a3124d3b99971404de30c3fdacaf0f8728e1841d`.

This phase removes the artificial client-name mirroring from Phase1782. It recovers **actual original server SendTable names and declared SendProp counts** by scanning native constructor calls at `0x2225E850`, then joins every source ServerClass with the corresponding genuine ClientClass and original client RecvTable at `0x24126A30`.

The native server SendTable constructor is 34 bytes, stores property-array pointer at +0, declared count at +4, **table name at +8**, clears +0x0C and status bytes +0x10/+0x11, and returns with RET12. The client RecvTable's source name is at **+0x0C**, not +8. These offsets are **different native objects**, not an ABI discrepancy.

Across the original source executable text:

- **184** direct native SendTable constructor CALLs, **184** distinct native server table objects and **184** unique table names.
- Server name initialization is sourced through **142** `MOV ECX,[global]; PUSH ECX`, **40** `MOV EAX,[global]; PUSH EAX` and **2** `MOV EDX,[global]; PUSH EDX` sequences. No name is invented from the network-class identifier.
- **214** original client RecvTable constructor calls describe **211** distinct client static table objects.
- All **164** statically registered original ServerClass table pointers resolve unambiguously to an authentic SendTable constructor. All corresponding **164** original client classes resolve to authentic client RecvTable constructors.
- **163** class pairs have exact case-sensitive SendTable/RecvTable name equality.
- The one remaining pair is `CWorld`: original server `DT_WORLD`, original client `DT_World`. Phase1781's complete original 2006 engine matching function `0x20007C30` proves that comparison is case-insensitive, so **all 164 pairs match by the real engine name semantics**.
- **Zero** original server class pairs have incompatible table names.

The full owner-derived class ID, class name, server table name, client table name, two original constructor data addresses and server/client declared property counts have a private metadata-only CSV fingerprint:

`33729bf55719c61108b8ebe3baaa15276a3ef882f0518a208f94780a24e3aa2a`.

This metadata fingerprint covers **source address labels only**, not binary executable code. It establishes traceable object identity without embedding the 2006 original executable.

## Seven real declared-property count differences

Comparing the genuine original server SendTable and client RecvTable **top-level** declaration counts revealed exactly seven legitimate-to-investigate asymmetries:

| Original network class | Server declared SendProps | Client declared RecvProps |
| --- | ---: | ---: |
| `CEnvWind` | 1 | 2 |
| `CFuncOccluder` | 2 | 3 |
| `CPhysBox` | 1 | 2 |
| `CPlasma` | 7 | 8 |
| `CShadowControl` | 3 | 4 |
| `CTEImpact` | 4 | 5 |
| `CWaterLODControl` | 2 | 3 |

Each of the seven extra client properties is now also authenticated by the original native **PUSH name; PUSH 60-byte RecvProp destination** x86 instruction sequence, matched against the complete original 76-byte server SendProp name sequence:

| Class | Actual additional client RecvProp | Client slot index |
| --- | --- | ---: |
| `CEnvWind` | `baseclass` | 0 |
| `CFuncOccluder` | `baseclass` | 0 |
| `CPhysBox` | `m_mass` | 1 |
| `CPlasma` | `m_flStartScale` | 1 |
| `CShadowControl` | `baseclass` | 0 |
| `CTEImpact` | `m_ucFlags` | 4 |
| `CWaterLODControl` | `baseclass` | 0 |

For every asymmetric class, removing that single additional client property produces **the identical ordered sequence** of original source property names on both sides, not merely the same names as an unordered set. Four extras are client-side `baseclass` links; three are concrete client-only fields.

The committed evidence `research/manifests/original_server_client_extra_recvprops_phase1783.csv` (SHA-256 `aee473af69499b2a84ac235278792ee4f0dbd6d0ca03859a6845787f189212cf`) and private original auditor pin the exact seven class/slot/name/count tuples. Original-free CI validates the manifest hash and source-specific expected names, but cannot independently execute the vendor's constructor bytes.

All seven contain **one extra top-level client RecvProp**. They are **not automatically network incompatibilities**. SendTables/RecvTables can have different sets of local receive definitions. A real network decoder must establish which server fields are sent, how nested properties are flattened, and which local receive callbacks apply. Never compare the counts alone as an equality requirement or invent a missing server property.

The source-audit tests pin those exact seven class names and per-class differences rather than silently forcing equal counts.

## Committed artifacts

1. **Exact original source SendTable names/counts**: `research/manifests/original_server_sendtable_names_phase1783.csv` with all 164 source server class IDs, actual SendTable names, actual declared SendProp counts, SHA-256 `e2cb1c68ee61a61c9ad896e211553fa6446b005cd86abcef1cab8a8ccb18d0f5`.
2. **Read-only original-only source auditor**: `research/tools/audit_sin_original_server_client_send_recv_pairs_phase1783.py`. It independently verifies original whole-DLL identities, all 164 server registrar identities, 184 server SendTable constructor paths, client 191 registration records and 211 RecvTable constructors. It authenticates exact original name load opcodes, class-to-table pointer linkage, counts, both full canonical source-pair fingerprints and the casefold-compatible comparison. Public CI uses only its invented `--self-test`, not the original DLLs.
3. **Seven exact original client-only RecvProps**: `research/manifests/original_server_client_extra_recvprops_phase1783.csv`, read-only source name/slot audit and source-only host regression.
4. **Executable host-only cross-DLL regression**: `tests/test_original_server_client_send_recv_pairs_phase1783.cpp`. Loads the genuine class-ID catalog and native32 client graph, plus all **actual server table names**. Checks precisely 164 class-ID assignments, 163 exact and one case-insensitive table match, 27 client-only records, seven count deltas, no nonmatching table names, and a wrong-table-name refusal. The source catalog is read-only and original executable pointers are inert.

## Why this matters

The previous Phase1782 host test had to supply 163 server names by copying their matched client names as fabricated fixture data; only `CWorld` had a source-authenticated server name. **That assumption is now eliminated.** The server and client metadata can be checked against one another independently, including unexpected exceptions like `DTKeypad` and `DT_ProxyToggle`.

This is a concrete improvement to class-ID and name-level network compatibility. It is not complete network decoding or working entity replication. The 164 static original registrations do not absolutely prove the absence of startup-time dynamic class additions without a runtime ClassInfo packet capture. Original entity creators, proxy calling conventions, flattened property paths, specialized dynamic animation overlay, network payload parsing and real engine-owned memory lifetimes remain incomplete.

**Retail `VClient011.slot5` and active `ClientClass.recvTable` remain disabled. No playable Windows map or Android/Quest 3 session is established.**

### Reproduction

Public original-free:
```sh
sha256sum research/manifests/original_server_sendtable_names_phase1783.csv
python3 research/tools/audit_sin_original_server_client_send_recv_pairs_phase1783.py --self-test
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror -UNDEBUG -Iinclude tests/test_original_server_client_send_recv_pairs_phase1783.cpp -o /tmp/sin-phase1783
/tmp/sin-phase1783 research/manifests/original_client_class_catalog_phase1696.tsv research/manifests/original_server_source_class_ids_phase1782.csv research/manifests/original_server_sendtable_names_phase1783.csv research/manifests/original_server_client_extra_recvprops_phase1783.csv
```

Private owner read-only:
```sh
python3 research/tools/audit_sin_original_server_client_send_recv_pairs_phase1783.py \
  --server /private/server.dll --client /private/client.dll \
  --catalog research/manifests/original_server_sendtable_names_phase1783.csv --extra-catalog research/manifests/original_server_client_extra_recvprops_phase1783.csv
```
