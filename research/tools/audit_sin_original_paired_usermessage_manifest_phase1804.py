#!/usr/bin/env python3
"""Phase1804: authenticate all 39 paired 2006 PE32 usermessage registrations.

No original DLL bytes are committed; the source catalog records only
name, size, source callsite and order in each initialization function.
"""
import argparse
import hashlib
import json
import re
import struct
from pathlib import Path
from audit_sin_original_engine_usermessage_phase1801 import PE

CATALOG=Path(__file__).resolve().parents[1]/"catalog"/"original_paired_usermessage_manifest_phase1804.json"
MODULES={
    "server":{
        "sha":"568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650",
        "base":0x22000000,"start":0x222CFC20,"length":703,
        "bodySHA":"bec80201e4bb1351f4b47714b5af8898b7f792e32507c3e6aa65bee3a5960261",
        "global":0x224DB198,"target":0x220229A0,"prefix":"server_callsite_va",
    },
    "client":{
        "sha":"6535f13e3c5d8f0205b5d198a3124d3b99971404de30c3fdacaf0f8728e1841d",
        "base":0x24000000,"start":0x2420F670,"length":703,
        "bodySHA":"714ff1f663b4a77241bf7f31fd5ab5df9579e9e8748912649d698e391c083f78",
        "global":0x243010A8,"target":0x241D0280,"prefix":"client_callsite_va",
    },
}
def rows():
    item=json.loads(CATALOG.read_text(encoding="utf-8"))
    data=item["entries"]
    if len(data)!=39:
        raise ValueError("manifest must contain exactly 39 entries")
    if len({r["name"] for r in data})!=39:
        raise ValueError("duplicate registered name")
    for i,r in enumerate(data):
        if r["sequence_index"]!=i:
            raise ValueError("wrong manifest sequence index")
        name=r["name"]
        if not isinstance(name,str) or not name or len(name)>127 or not name.isascii():
            raise ValueError("invalid original message name")
        if not isinstance(r["declared_length"],int) or not -1<=r["declared_length"]<=255:
            raise ValueError("invalid original declared length")
        for mod in MODULES.values():
            expected="0x%X"%(mod["start"]+18*i)
            if r[mod["prefix"]].upper()!=expected.upper():
                raise ValueError("wrong original callsite VA")
    if data[20]["name"]!="ArenaMode" or data[20]["declared_length"]!=1:
        raise ValueError("alternate argument ordering witness wrong")
    if data[35]["name"]!="DDDecisionMade" or data[35]["declared_length"]!=-1:
        raise ValueError("DDDecisionMade original relative registration index wrong")
    return data

def audit(blobs):
    expected=rows()
    observed={}
    for side,meta in MODULES.items():
        binary=blobs[side]
        if hashlib.sha256(binary).hexdigest()!=meta["sha"]:
            raise ValueError(side+" entire original DLL SHA-256 mismatch")
        pe=PE(binary)
        if pe.base!=meta["base"]:
            raise ValueError("unexpected "+side+" PE32 image base")
        fn=pe.read(meta["start"],meta["length"])
        if hashlib.sha256(fn).hexdigest()!=meta["bodySHA"]:
            raise ValueError(side+" complete 703-byte initializer function mismatch")
        if fn[-1:]!=b"\xc3":
            raise ValueError("missing source initializer RET")
        found=[]
        for i,row in enumerate(expected):
            callAt=meta["start"]+18*i
            block=fn[18*i:18*(i+1)]
            if i==20:
                # The single compiler variant moves its PUSH 1 before
                # loading ECX from the registry pointer global.
                if block[:2]!=b"\x6a\x01" or block[2:4]!=b"\x8b\x0d" or \
                   struct.unpack_from("<I",block,4)[0]!=meta["global"]:
                    raise ValueError("wrong alternate arg order "+side)
                n=1
            else:
                if block[:2]!=b"\x8b\x0d" or \
                   struct.unpack_from("<I",block,2)[0]!=meta["global"] or \
                   block[6]!=0x6a:
                    raise ValueError("wrong named registration preamble "+side)
                n=struct.unpack_from("<b",block,7)[0]
            if block[8]!=0x68 or block[13]!=0xe8:
                raise ValueError("wrong original name or CALL opcode "+side)
            nameVA=struct.unpack_from("<I",block,9)[0]
            target=(callAt+18+struct.unpack_from("<i",block,14)[0])&0xffffffff
            if target!=meta["target"]:
                raise ValueError("wrong original register function "+side)
            if n!=row["declared_length"]:
                raise ValueError("original declared length mismatch "+side)
            literal=(row["name"]+"\0").encode("ascii")
            if pe.read(nameVA,len(literal))!=literal:
                raise ValueError("original name literal mismatch "+side)
            found.append((row["name"],n))
        observed[side]=found
    if observed["server"]!=observed["client"]:
        raise ValueError("original server/client registration sequence diverges")
    return {"whole_PE32_DLLs":2,"whole_initializer_SHA256s":2,
            "original_registration_calls_authenticated":78,
            "per_side_calls":39,"DDDecisionMade_position_zero_based":35,
            "variable_messages":sum(x[1]==-1 for x in observed["server"]),
            "fixed_length_messages":sum(x[1]>=0 for x in observed["server"])}

def self_test():
    data=rows()
    # The C++ host declaration array is required to match the
    # separately audited 39-entry JSON research catalog exactly.
    header=(Path(__file__).resolve().parents[2]/"include"/"sin_compat"/
            "original_paired_usermessage_manifest_phase1804.hpp")
    nativeRows=[(name,int(length)) for name,length in
                re.findall(r'\{"([^"]+)",(-?\d+)\}',header.read_text(encoding="utf-8"))]
    expectedRows=[(r["name"],r["declared_length"]) for r in data]
    if nativeRows!=expectedRows:
        raise ValueError("C++ declarations diverge from original research manifest")
    assert len(data)==39
    assert data[0]["name"]=="Train" and data[-1]["name"]=="PoliceRadioMessage"
    assert data[35]["name"]=="DDDecisionMade"
    fake={"server":b"MZ"+bytes(254),"client":b"MZ"+bytes(254)}
    try:
        audit(fake)
    except ValueError as exc:
        assert "entire original DLL SHA-256 mismatch" in str(exc)
    else:
        raise AssertionError("counterfeit accepted")
    print("PASS Phase1804 39-entry paired manifest structure and fake-original rejection")

if __name__=="__main__":
    parser=argparse.ArgumentParser()
    parser.add_argument("--self-test",action="store_true")
    parser.add_argument("--server",type=Path)
    parser.add_argument("--client",type=Path)
    a=parser.parse_args()
    if not a.self_test and not (a.server and a.client):
        parser.error("provide --self-test or both --server and --client")
    if a.self_test:self_test()
    if a.server and a.client:
        print("PASS Phase1804 full original message sequence source audit:",
              audit({"server":a.server.read_bytes(),
                     "client":a.client.read_bytes()}))
