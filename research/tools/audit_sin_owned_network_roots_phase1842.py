#!/usr/bin/env python3
"""Phase1842 original-free source audit: 191 RecvTable +164 SendTable
root headers, name identities and declared-property counts only.

Source is existing owner-private-binary-authenticated PUBLIC metadata:
Phase1791 original ClientClass -> RecvTable roots, 191 first entries of
211 static tables; Phase1783 original ServerClass SendTable 164 entries.
No original game DLL binaries, networking proxy addresses, or raw
commercial PE sections are read by this source audit.
"""
import argparse
import pathlib
import re
ROOT=pathlib.Path(__file__).resolve().parents[2]
SRC=ROOT/"pc/windows_x86_proxy/src"
TESTS=ROOT/"pc/windows_x86_proxy/tests"

def require(source,markers,context):
    for marker in markers:
        if marker not in source:
            raise AssertionError(f"{context}: absent {marker!r}")

def source_data():
    client=(ROOT/"include/sin_compat/original_client_static_table_names_phase1791.hpp").read_text()
    rows=[
        (int(ord_s),name,int(n))
        for name,n,ord_s in re.findall(
            r'\{0x[0-9a-f]+u,"([^"]+)",(\d+)u,0x[0-9a-f]+u\},\s*// (\d+)',
            client,re.I)
    ]
    if len(rows)!=211 or any(idx!=r[0] for idx,r in enumerate(rows)):
        raise AssertionError("original client 211 source constructor tables incomplete or unordered")
    client_roots=[(x[1],x[2]) for x in rows[:191]]
    server_rows=[]
    for line in (ROOT/"research/manifests/original_server_sendtable_names_phase1783.csv").read_text().splitlines()[1:]:
        if not line:continue
        ordinal,name,count=line.split(",")
        server_rows.append((int(ordinal),name,int(count)))
    if len(server_rows)!=164 or any(i!=x[0] for i,x in enumerate(server_rows)):
        raise AssertionError("original 164 server SendTable ID-order catalog drift")
    server_roots=[(x[1],x[2]) for x in server_rows]
    clients=[
        l.split("|",1)[0]
        for l in (ROOT/"research/manifests/original_client_class_catalog_phase1696.tsv").read_text().splitlines()
        if l and not l.startswith("#")
    ]
    servers=[
        l.split(",",1)[1]
        for l in (ROOT/"research/manifests/original_server_source_class_ids_phase1782.csv").read_text().splitlines()[1:]
        if l
    ]
    if len(clients)!=191 or len(servers)!=164:
        raise AssertionError("original class manifests missing")
    if sum(c for _,c in client_roots)!=939 or sum(c for _,c in server_roots)!=858:
        raise AssertionError("original top-level class table declared prop count changed")
    by_client={name.lower():i for i,name in enumerate(clients)}
    if len(by_client)!=191:
        raise AssertionError("client class duplicates under source casefold")
    counts=[]
    spelling=0
    for i,klass in enumerate(servers):
        cidx=by_client.get(klass.lower())
        if cidx is None:
            raise AssertionError("original server class missing client class: "+klass)
        send,sc=server_roots[i]
        recv,rc=client_roots[cidx]
        if send.lower()!=recv.lower():
            raise AssertionError("nonmatching original send/recv source table names: "+klass)
        if send!=recv:
            if klass!="CWorld" or send!="DT_WORLD" or recv!="DT_World":
                raise AssertionError("unexpected actual table spelling difference: "+klass)
            spelling+=1
        if sc!=rc:
            counts.append((klass,i,cidx,sc,rc))
    extras=[
        ("CEnvWind",34,188,1,2),
        ("CFuncOccluder",44,102,2,3),
        ("CPhysBox",63,97,1,2),
        ("CPlasma",68,94,7,8),
        ("CShadowControl",90,85,3,4),
        ("CTEImpact",125,147,4,5),
        ("CWaterLODControl",146,76,2,3),
    ]
    if counts!=extras or spelling!=1 or len(clients)-len(servers)!=27:
        raise AssertionError("Phase1783 exactly seven extra client props or single DT_WORLD table exception changed")
    return client_roots,server_roots

def check_generated(client,server):
    content=(SRC/"source_network_table_roots_phase1842.hpp").read_text()
    def group(symbol,expected):
        a=re.search(symbol+r"\[\w+\]\s*=\s*\{(.*?)\};",content,re.S)
        if a is None:
            raise AssertionError("missing generated source table root array "+symbol)
        got=[(name,int(count)) for name,count in re.findall(
             r'\{"([^"]+)",(\d+)u\}',a.group(1))]
        if got!=expected:
            raise AssertionError("independent class network root catalog does not match original source constructor list: "+symbol)
    group("kRecvRoots",client)
    group("kSendRoots",server)

def check_native():
    root=(SRC/"owned_network_table_roots_phase1842.hpp").read_text()
    bridge=(SRC/"init_witness_phase1828.c").read_text()
    factory=(SRC/"factory_proxy.c").read_text()
    start=(ROOT/"pc/windows_x86_proxy/Invoke-OwnerSiNStartupTrace.ps1").read_text()
    hybrid=(ROOT/"pc/windows_x86_proxy/Invoke-OwnerSiNHybridBootPhase1831.ps1").read_text()
    native=(TESTS/"test_native_init_witness_phase1828.c").read_text()
    fake=(TESTS/"test_owned_network_table_roots_phase1842.cpp").read_text()
    cmake=(ROOT/"pc/windows_x86_proxy/CMakeLists.txt").read_text()
    workflow=(ROOT/".github/workflows/sin-owner-windows-boot-state-phase1831.yml").read_text()
    require(root,[
        "struct RecvTable32 final", "struct SendTable32 final",
        "sizeof(RecvTable32)==20u", "sizeof(SendTable32)==20u",
        "offsetof(RecvTable32,name)==12u",
        "offsetof(SendTable32,name)==8u",
        "root=RecvTable32{};", "root=SendTable32{};",
        "return Status::BadSnapshot",
        "root.props!=0u || root.decoderAux!=0u || root.flags!=0u",
        "root.props!=0u || root.precalc!=0u || root.flags!=0u",
        "image.totalDeclared!=939u",
        "image.totalDeclared!=858u",
        "out.matches==164u", "out.clientOnly==27u",
        "out.caseOnly==1u", "out.equalCounts==157u",
        "out.extraClientProps==7u",
        "sin_phase1841::SourceSnapshot(",
    ],"phase1842 independent 20B root C++ ABI")
    for prohibited in ("CreateInterface(", "WriteProcessMemory(", "VirtualProtect(", "LoadLibrary(", "SendPropDataTable("):
        if prohibited in root:
            raise AssertionError("root header cannot own any original engine API: "+prohibited)
    require(bridge,[
        '#include "owned_network_table_roots_phase1842.hpp"',
        "sin_phase1842_build_network_roots(",
        "g_owned_client_recv_roots", "g_owned_server_send_roots",
        "sin_phase1842::BuildClient(", "sin_phase1842::BuildServer(",
        "sin_phase1842::ValidateClient(", "sin_phase1842::ValidateServer(",
        "sin_phase1842_enable_owned_network_roots(void)",
        "g_witness.retail_source_authenticated",
        "InterlockedCompareExchange(&g_owned_descriptors_state,0L,0L)!=2L",
        "client-own-network-roots-count", "server-own-network-roots-count",
        "client-own-network-roots-declared-recvprops",
        "server-own-network-roots-declared-sendprops",
        "client-own-network-roots-unresolved-recvprops",
        "server-own-network-roots-unresolved-sendprops",
    ],"native proxy original-SHA gated independent table-root builder")
    require(factory,[
        'sin_trace_enabled("SIN_PC_OWN_NETWORK_ROOTS")',
        "sin_phase1842_enable_owned_network_roots()",
        "server-own-network-roots-armed",
        "client-own-network-roots-armed",
    ],"production optional factory")
    require(start,[
        "BuildOwnedNetworkTableRoots",
        "BuildOwnedClassDescriptors",
        "SIN_PC_OWN_NETWORK_ROOTS",
        "previousOwnedNetworkRoots",
        "ORIGINAL_{0}_OWN_NETWORK_ROOTS_BUILT:",
        "NOT engine-published",
    ],"owner startup source witnesses")
    require(hybrid,[
        "BuildOwnedNetworkTableRoots",
        "requires BuildOwnedClassDescriptors",
        "params['BuildOwnedNetworkTableRoots']=$true",
    ],"owner hybrid launch prerequisite")
    require(native,[
        "sin_phase1842_enable_owned_network_roots_test()",
        "client-own-network-roots-count",
        "server-own-network-roots-count",
        "results[7]==939u",
        "results[7]==858u",
        "clientNodes[191]",
        "serverNodes[164]",
    ],"original-free Win32 fake source getter test")
    require(fake,[
        "PairCatalogs(", "caseOnly==1u",
        "extraClientProps==7u",
        "client->totalDeclared==939u",
        "server->totalDeclared==858u",
        "d.props==0u", "Status::AddressOverflow",
    ],"portable original-free source root regression")
    require(cmake,[
        "sin_phase1842_owned_network_roots_test",
        "sin_phase1842_originalfree_owned_network_root_abi",
    ],"PE32 Win32 production test")
    require(workflow,[
        "audit_sin_owned_network_roots_phase1842.py",
        "test_owned_network_table_roots_phase1842.cpp",
        "sin_phase1842_owned_network_roots_test",
        "sin_phase1842_originalfree_owned_network_root_abi",
    ],"Windows and Linux source CI")

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--self-test",action="store_true")
    args=parser.parse_args()
    if not args.self_test:
        parser.error("Phase1842 source-only audit requires --self-test")
    client,server=source_data()
    check_generated(client,server)
    check_native()
    print("PASS Phase1842 authentic source-only 191 RecvTable /164 SendTable native root names/counts, 939/858 declared props, 164 pairs (163 exact /1 case-only), 7 extra client receive properties, 27 client-only, NULL original network pointer boundaries and Win32 owner staging gates")

if __name__=="__main__":
    main()
