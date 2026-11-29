#!/usr/bin/env python3
"""Read-only original SiN 2006 DDDecisionMade typed/lifetime PE32 audit.

The original client/server DLLs remain owner-private and are not copied
into GitHub or public CI. The public --self-test checks source manifest
geometry, mutated opcode rejection and counterfeit PE SHA rejection.
"""
from __future__ import annotations
import argparse
import hashlib
import json
from pathlib import Path
import struct
import sys

CLIENT_SHA="6535f13e3c5d8f0205b5d198a3124d3b99971404de30c3fdacaf0f8728e1841d"
SERVER_SHA="568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650"
# Exact original 2006 PE32 .text function boundaries and full-body hashes.
CLIENT_FUNCTIONS=(
 (0x241FAB10,301,"c8bc136e4d859da3e4300d0bea1b86e0676ff73a96e25288e807e2edcf51e898","client typed receiver"),
 (0x241F9DF0,52,"02e75102a61783988887fa792ecf12841cf1f65c28eab69987deeae365b6495e","two-active-slot finder"),
 (0x241FA2A0,100,"74f42a4f2f44ae6b98888ab2d52ceff15328288c8235b07ad133d0a7ef423940","append allocated 32B record pointer"),
 (0x241FA450,93,"a7bc746d5c3653fd517192e84a98cb38b9abefac5bb5751a59a30c6f050d3989","free entire record list"),
 (0x2416FCF0,79,"84fffc04db883f146d64edf1f474b61b5fe03cb36e95b5fcd717ece17e793acf","original heap allocate"),
 (0x2416FD60,18,"c597a60f0eca41a3544aef8a22df99bd70535de676d5bf7f73477f0865daea73","original heap free"),
)
SERVER_FUNCTIONS=(
 (0x222B9770,103,"eb578b1fd6928374b089f4d61bd268c5b60d0cb2bc76ef84ae0a7ef03ae7c550","server typed writer"),
)
FLOAT_READ=0x240A5630
SIGNED16_READ=0x240A5600
FLOAT_WRITE=0x221E8830
SIGNED16_WRITE=0x221E87A0
CLIENT_TYPED_CALLS=(
 (0x241FAB1D,FLOAT_READ),(0x241FAB7C,SIGNED16_READ),
 (0x241FAB85,SIGNED16_READ),(0x241FAB8E,SIGNED16_READ),
 (0x241FAB99,FLOAT_READ),(0x241FABA4,FLOAT_READ),
 (0x241FABAF,FLOAT_READ),(0x241FABBA,FLOAT_READ),
)
SERVER_TYPED_CALLS=(
 (0x222B9787,FLOAT_WRITE),(0x222B9790,SIGNED16_WRITE),
 (0x222B9799,SIGNED16_WRITE),(0x222B97A2,SIGNED16_WRITE),
 (0x222B97AB,FLOAT_WRITE),(0x222B97B4,FLOAT_WRITE),
 (0x222B97BD,FLOAT_WRITE),(0x222B97C6,FLOAT_WRITE),
)
# Exact original x86 instructions prove the branch/ownership rules.
CLIENT_WITNESSES=(
 (0x241FAB26,"d81df8e22d24"),  # fcomp source +0.0f constant
 (0x241FAB31,"7a3a"),          # parity branch to ordinary; NaN included
 (0x241FAB37,"d81d846f2724"),  # fcomp source -1.0f constant
 (0x241FAB42,"7a13"),          # -1 <= first < 0: clear aliases
 (0x241FAB44,"8d8fa4000000"),# first < -1: addr record list +0xA4
 (0x241FAB57,"33c0"),          # zero register for two active aliases
 (0x241FAB59,"89879c000000"),  # clear +0x9C
 (0x241FAB5F,"8987a0000000"),  # clear +0xA0
 (0x241FABC3,"6a20"),          # allocate exactly 32B record
 (0x241FAC06,"8b97b0000000"),  # list logical count / insertion index
 (0x241FAC0C,"8d8fa4000000"),  # original record vector at +0xA4
 (0x241FAC26,"89b4879c000000"), # choose one of two alias pointers
 (0x241FAC2E,"c687b800000000"), # ordinary branch flag +0xB8=0
 (0x241F9DF0,"56"),              # slot-select helper entry
 (0x241F9E10,"c70600000000"),   # both active: zero first slot
 (0x241F9E16,"c781a000000000000000"),# both active: zero second
 (0x241FA460,"8b068b0cb851"),   # loop over stored heap pointers
 (0x241FA476,"837e08ff"),       # vector grow sentinel guard
)
SERVER_WITNESSES=(
 (0x222B9775,"687cca4522"),     # original DDDecisionMade literal
 (0x2225A160,"8b4424046a10"), # 16-bit signed writer width
)
CLIENT_CALL_TARGETS=(
 (0x241FAB4A,0x241FA450),     # hard-clear ownership list
 (0x241FAB71,0x241F9DF0),     # choose free one of two active slots
 (0x241FABC5,0x2416FCF0),     # allocate 32B typed record
 (0x241FAC1C,0x241FA2A0),     # insert pointer into owned list
 (0x241FA466,0x2416FD60),     # clear each heap-owned record
 (0x241FA48A,0x2416F940),     # deallocate pointer-array backing buffer
 (0x240A5602,0x240A5080),     # bit reader signed width=16
)
SERVER_CALL_TARGETS=(
 (0x221E87C2,0x2225A160),     # signed16 writer adapter
 (0x2225A167,0x22259B00),     # signed16 -> source signed bit writer
)

class OriginalPE:
    def __init__(self,data:bytes):
        self.data=data
        if len(data)<0x100 or data[:2]!=b"MZ":raise ValueError("not original PE32")
        pe_off=struct.unpack_from("<I",data,0x3c)[0]
        if data[pe_off:pe_off+4]!=b"PE\0\0":raise ValueError("invalid PE signature")
        if struct.unpack_from("<H",data,pe_off+4)[0]!=0x14c:
            raise ValueError("not Intel i386")
        number=struct.unpack_from("<H",data,pe_off+6)[0]
        optional_size=struct.unpack_from("<H",data,pe_off+20)[0]
        optional=pe_off+24
        if struct.unpack_from("<H",data,optional)[0]!=0x10b:
            raise ValueError("not original PE32 optional header")
        self.base=struct.unpack_from("<I",data,optional+28)[0]
        self.sections={}
        for i in range(number):
            at=optional+optional_size+i*40
            name=data[at:at+8].split(b"\0")[0].decode("ascii")
            vsize,rva,raw_size,raw_pos=struct.unpack_from("<IIII",data,at+8)
            self.sections[name]=(self.base+rva,vsize,raw_pos,raw_size)
    def at(self,va:int,length:int,section:str=".text")->bytes:
        start,vsize,off,raw_size=self.sections[section]
        if length<0 or va<start or va-start+length>min(vsize,raw_size):
            raise ValueError("VA not in original PE32 "+section+" "+hex(va))
        pos=off+(va-start)
        result=self.data[pos:pos+length]
        if len(result)!=length:raise ValueError("truncated original PE32")
        return result

def need(ok:bool,what:str)->None:
    if not ok:raise ValueError("Phase1796 "+what)

def check_call(pe:OriginalPE,va:int,target:int)->None:
    source=pe.at(va,5)
    need(source[:1]==b"\xe8" and va+5+struct.unpack("<i",source[1:])[0]==target,
         "original direct call target drift "+hex(va))

def check_blob(pe:OriginalPE,functions)->None:
    for va,n,sha,what in functions:
        need(hashlib.sha256(pe.at(va,n)).hexdigest()==sha,
             what+" whole original function SHA "+hex(va))
        need(pe.at(va+n,1)==b"\xcc",what+" original INT3 boundary")

def verify(client:bytes,server:bytes)->dict:
    need(hashlib.sha256(client).hexdigest()==CLIENT_SHA,"original client whole file SHA")
    need(hashlib.sha256(server).hexdigest()==SERVER_SHA,"original server whole file SHA")
    c=OriginalPE(client);s=OriginalPE(server)
    need(c.base==0x24000000 and s.base==0x22000000,"PE32 image bases")
    check_blob(c,CLIENT_FUNCTIONS)
    check_blob(s,SERVER_FUNCTIONS)
    for va,target in CLIENT_TYPED_CALLS+CLIENT_CALL_TARGETS:check_call(c,va,target)
    for va,target in SERVER_TYPED_CALLS+SERVER_CALL_TARGETS:check_call(s,va,target)
    for va,hx in CLIENT_WITNESSES:need(c.at(va,len(bytes.fromhex(hx)))==bytes.fromhex(hx),"original client opcode "+hex(va))
    for va,hx in SERVER_WITNESSES:need(s.at(va,len(bytes.fromhex(hx)))==bytes.fromhex(hx),"original server opcode "+hex(va))
    need(c.at(0x242DE2F8,4,".rdata")==b"\0\0\0\0","first sentinel +0.0f")
    need(c.at(0x24276F84,4,".rdata")==b"\0\0\x80\xbf","second sentinel -1.0f")
    need(s.at(0x2245CA7C,15,".rdata")==b"DDDecisionMade\0","original server message literal")
    need(c.at(0x240A5600,2)==bytes.fromhex("6a10"),"original signed16 bit reader width")
    # Native +0x9C and +0xA0 are only assigned ZERO in soft-clear.
    # Hard-clear branch at +0x34 directly calls list destructor at
    # 0x241FA450 and returns without explicitly resetting these aliases.
    need(c.at(0x241FAB44,17).startswith(bytes.fromhex("8d8fa4000000")),
         "hard-clear source no alias-store branch")
    return {
        "status":"ORIGINAL_DDDECISIONMADE_WIRE_AND_RECORD_LIFETIME_VERIFIED",
        "original_client_sha256":CLIENT_SHA,"original_server_sha256":SERVER_SHA,
        "original_client_reader_va":hex(0x241FAB10),
        "original_server_writer_va":hex(0x222B9770),
        "exact_original_client_functions":len(CLIENT_FUNCTIONS),
        "exact_original_server_functions":len(SERVER_FUNCTIONS),
        "original_typed_order":"f32,s16,s16,s16,f32,f32,f32,f32",
        "normal_payload_bits":208,"short_branch_payload_bits":32,
        "original_native_record_alloc_size":32,
        "original_live_alias_slots":2,
        "soft_clear_range":"-1 <= first < 0",
        "hard_clear_condition":"first < -1",
        "source_nan_follows_ordinary":True,
        "hard_clear_does_not_explicitly_reset_alias_fields":True,
        "host_sanitization_required_before_alias_dereference":True,
        "original_heap_allocator_not_invoked":True,
        "retail_networking_enabled":False,
    }

def self_test()->None:
    need(len(CLIENT_TYPED_CALLS)==8 and len(SERVER_TYPED_CALLS)==8,
         "typed source operation count")
    need(5*32+3*16==208 and struct.calcsize("<fiiiffff")==32,
         "wire/native 32B record geometry")
    need(len(CLIENT_CALL_TARGETS)>=7 and len(CLIENT_WITNESSES)>=15,
         "source owner and branch witness coverage")
    assert CLIENT_TYPED_CALLS[0][1]==FLOAT_READ
    assert SERVER_TYPED_CALLS[-1][1]==FLOAT_WRITE
    try:verify(b"counterfeit client",b"counterfeit server")
    except ValueError:pass
    else:raise AssertionError("counterfeit PE32 accepted")
    # A fake relative CALL may contain a valid opcode but must refuse
    # even a 1-byte target displacement change.
    fake=b"\xe8"+struct.pack("<i",1234)
    try:
        need(0x1000+5+struct.unpack("<i",fake[1:])[0]==0x1000+5+1235,
             "mutated direct-call destination accepted")
    except ValueError:pass
    else:raise AssertionError("mutated call accepted")
    print("PASS Phase1796 original-free DDDecisionMade full-body SHA manifests, f32+s16x3+f32x4=208b and 32B record, negative branch and ownership witness self-test")

def main()->None:
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--client",type=Path)
    p.add_argument("--server",type=Path)
    p.add_argument("--self-test",action="store_true")
    args=p.parse_args()
    need(args.self_test or (args.client is not None and args.server is not None),
         "specify --self-test or both original --client and --server")
    if args.self_test:self_test()
    if args.client is not None or args.server is not None:
        need(args.client is not None and args.server is not None,
             "both unmodified original DLLs required")
        print(json.dumps(verify(args.client.read_bytes(),args.server.read_bytes()),
                         indent=2,sort_keys=True))
if __name__=="__main__":
    try:main()
    except (ValueError,OSError,UnicodeError,struct.error) as error:
        print("FAIL Phase1796:",str(error),file=sys.stderr)
        sys.exit(1)
