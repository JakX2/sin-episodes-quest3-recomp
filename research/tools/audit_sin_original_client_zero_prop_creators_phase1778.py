#!/usr/bin/env python3
"""Phase1778: authenticate the two original zero-property ClientClass creators.

Read-only original 2006 PE32 client.dll, whole SHA-gated; checks the
complete 82B CBaseTempEntity and 92B CGameRulesProxy functions, native
call ordering, exact vtable stores, owner publication and return offsets.
Only original-free invented CALL mutation tests run in public CI.
"""
from __future__ import annotations
import argparse
import hashlib
from pathlib import Path
import struct
import sys
from audit_sin_original_dll_interface_abi import ORIGINALS, PEImage, VerificationError
from audit_sin_original_client_class_recvtable_links import verify as verify_tables
from audit_sin_original_client_class_registry import registration_records

TEMP=0x24053DC0
TEMP_SIZE=82
TEMP_SHA="5dbce3a6852f0b166bf734c76a594ff6f08644c2765e201e1431ab58bbe66ed7"
RULES=0x2413CFD0
RULES_SIZE=92
RULES_SHA="a39a6bdc570805019e3de092708c06c99a3b8cd5a40cd87d992422f5f7b4648b"
TEMP_GLOBAL=0x24323108
RULES_GLOBAL=0x24361FB0

def need(ok:bool,why:str)->None:
    if not ok: raise VerificationError("Phase1778: "+why)

def exact(pe:PEImage,va:int,raw:bytes)->None:
    need(pe.at(va,len(raw))==raw,
         "source instruction witness mismatch "+hex(va))

def source_call(pe:PEImage,site:int,target:int)->None:
    raw=pe.at(site,5)
    need(raw[0]==0xE8 and site+5+struct.unpack("<i",raw[1:])[0]==target,
         "source native CALL mismatch "+hex(site))

def verify(source:bytes)->dict:
    need(hashlib.sha256(source).hexdigest()==ORIGINALS["client"]["sha256"],
         "entire original client.dll SHA256 mismatch")
    pe=PEImage(source)
    need(pe.base==0x24000000,"wrong PE32 client.dll image base")
    for addr,size,sha,padding in ((TEMP,TEMP_SIZE,TEMP_SHA,10),
                                   (RULES,RULES_SIZE,RULES_SHA,4)):
        need(pe.section_of(addr)==".text" and
             hashlib.sha256(pe.at(addr,size)).hexdigest()==sha and
             pe.at(addr+size,padding)==b"\xCC"*padding,
             "complete original class creator SHA/function boundary differs "+
             hex(addr))
    for site,target in (
        (0x24053DC2,0x2416FCF0), # native 16B temp allocation
        (0x2413CFD6,0x240C4FF0), # native 0x480B entity allocator
        (0x2413CFE7,0x240CCE30), # native CBaseEntity constructor
    ):source_call(pe,site,target)
    for va,hx in (
        (0x24053DC0,"6a10"),
        (0x24053DCE,"c74004f4622724"),
        (0x24053DD9,"c70094632724"),
        (0x24053DDF,"c70638632724"),
        (0x24053DE5,"8b0d08313224"),
        (0x24053DEB,"894808"),
        (0x24053DF7,"a308313224"),
        (0x24053DFC,"c7400c00000000"),
        (0x24053E08,"ff5230"),
        (0x24053E0B,"8bc65ec3"),
        (0x2413CFD0,"566880040000"),
        (0x2413CFF4,"c706f4a92924"),
        (0x2413CFFA,"c746048ca92924"),
        (0x2413D004,"c70758a92924"),
        (0x2413D00A,"c7460c40a92924"),
        (0x2413D012,"8935b01f3624"),
        (0x2413D01D,"ff9094000000"),
        (0x2413D023,"8bc75f5ec3"),
    ):exact(pe,va,bytes.fromhex(hx))
    # Independently source-authenticate both class creator identities AND
    # their complete zero-property original receive-table definitions.
    classes=registration_records(pe)
    tables=verify_tables(source)["class_links"]
    need(len(classes)==len(tables)==191,
         "original client classes/receive tables not complete")
    records={c["name"]:c for c in classes}
    linked={t["class_name"]:t for t in tables}
    need({x["class_name"] for x in tables if x["property_count"]==0}==
         {"CBaseTempEntity","CGameRulesProxy"},
         "original two zero-RecvProp classes changed")
    for name,method in (("CBaseTempEntity",TEMP),("CGameRulesProxy",RULES)):
        need(records[name]["entity_creator_va"]==method and
             records[name]["event_creator_va"]==0 and
             linked[name]["property_count"]==0,
             "zero-property class creator/RecvTable pairing mismatch "+name)
    need(records["CBaseTempEntity"]["node_va"]==0x242F490C and
         records["CGameRulesProxy"]["node_va"]==0x2436206C,
         "original source class descriptor addresses changed")
    return {
        "status":"ORIGINAL_TWO_ZERO_PROPERTY_CLIENT_CLASS_CREATORS_AUTHENTICATED",
        "original_client_sha256":ORIGINALS["client"]["sha256"],
        "CBaseTempEntity":{
            "creator_va":hex(TEMP), "complete_bytes":TEMP_SIZE,
            "sha256":TEMP_SHA, "allocation_bytes":16,
            "allocation_call":"0x2416fcf0",
            "source_global_list":hex(TEMP_GLOBAL),
            "source_return_subobject":"+4",
            "source_virtual_byte_offset":"+0x30",
            "source_list_prepend":True,
        },
        "CGameRulesProxy":{
            "creator_va":hex(RULES), "complete_bytes":RULES_SIZE,
            "sha256":RULES_SHA, "allocation_bytes":0x480,
            "allocation_call":"0x240c4ff0",
            "base_constructor_call":"0x240cce30",
            "source_global_singleton":hex(RULES_GLOBAL),
            "source_return_subobject":"+8",
            "source_virtual_byte_offset":"+0x94",
        },
        "game_facing_class_creator_enabled":False,
        "retail_recvtable_published":False,
    }

def self_test()->None:
    callsite,target=0x10002400,0x10002660
    raw=b"\xE8"+struct.pack("<i",target-callsite-5)
    class Mock:
        def __init__(self,x:bytes):self.x=x
        def at(self,addr:int,n:int)->bytes:return self.x[:n]
    source_call(Mock(raw),callsite,target)
    for i in range(len(raw)):
        changed=bytearray(raw);changed[i]^=1
        try:source_call(Mock(bytes(changed)),callsite,target)
        except VerificationError:pass
        else:raise AssertionError("mutated invented CALL accepted")
    need(TEMP_SIZE==82 and RULES_SIZE==92 and
         len(TEMP_SHA)==len(RULES_SHA)==64,
         "original creator source manifest constants changed")
    try:verify(b"synthetic PE32 not source game binary")
    except VerificationError:pass
    else:raise AssertionError("untrusted game module accepted")
    print("PASS Phase1778 invented source-CALL mutations and original SHA refusal")

def main()->None:
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--client",type=Path)
    p.add_argument("--self-test",action="store_true")
    args=p.parse_args()
    need(args.self_test or args.client is not None,
         "supply --self-test or owner-original --client")
    if args.self_test:self_test()
    if args.client is not None:
        import json
        print(json.dumps(verify(args.client.read_bytes()),indent=2,sort_keys=True))
if __name__=="__main__":
    try:main()
    except (OSError,ValueError,struct.error) as error:
        print("FAIL Phase1778: "+str(error),file=sys.stderr)
        sys.exit(1)
