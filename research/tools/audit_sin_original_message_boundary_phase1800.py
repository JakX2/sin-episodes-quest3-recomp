#!/usr/bin/env python3
"""Original 2006 PE32 DDDecisionMade named message Begin/End source audit.

Read-only private original DLL evidence. Confirms full 68B/25B server
boundary and 67B name->ID helper plus 11B client dispatch wrapper.
The original Source ENGINE is not supplied and its packet envelope is
not recoverable from these wrapper functions alone.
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
METHODS={
 "server":{
  "MessageBegin":(0x221E86D0,68,"3709a3e1d6548cfab75e1c2a036a3983e795036dae5c66542fa1a6520d6c7642"),
  "MessageEnd":(0x221E8720,25,"6621698cfb136a2fa1a7184901662316a923e84481fc32a525305c00e9760f2d"),
  "NameToId":(0x22022710,67,"9920638ef3d8ff60cb7376c13772722648cde249500c8e60363e7f551164c215"),
 },
 "client":{
  "DispatchUserMessageWrapper":(0x240FDCD0,11,"752dd88167675a6869a69faa54642e41edc189b731f89cbeee02e660449992ef"),
 }
}
WITNESSES={
 "server":{
  0x221E86D0:"8b0d98b14d22",    # original 0x224DB198 name-ID registry
  0x221E86DC:"57e82ea0e3ff",  # lookup name, rel32 to 0x22022710
  0x221E86E4:"83feff",        # compare id==-1
  0x221E86F8:"8b0d98215722",  # engine interface global 0x22572198
  0x221E8704:"5652ff90ac000000", # push id,recipient; vtable+0xAC
  0x221E870D:"a3f8215722",    # current bitwriter at 0x225721F8
  0x221E8720:"8b0d98215722",  # same original engine singleton
  0x221E8728:"ff90b0000000",  # vtable+0xB0 MessageEnd
  0x221E872E:"c705f821572200000000", # zero current writer
  0x222B9775:"687cca452250",  # DDDecisionMade literal pushed to begin
  0x222B977B:"e850eff2ff",   # original ordinary sender calls Begin
  0x222B97CE:"e84deff2ff",   # original ordinary sender calls End
 },
 "client":{
  0x240FDCD0:"8b0da8103024",   # original registry singleton
  0x240FDCD6:"e925230d00",   # tail-jump dispatcher 0x241D0000
 }
}
CALLS={
 "server":[
  (0x221E86DD,0x22022710),
  (0x2202272A,0x2228F7A0),
  (0x22022740,0x22021E20),
  (0x222B977B,0x221E86D0),
  (0x222B97CE,0x221E8720),
  (0x222BA880,0x221E86D0),
  (0x222BA892,0x221E8720),
 ],
 "client":[],
}
JUMPS={"client":[(0x240FDCD6,0x241D0000)]}
class PE32:
    def __init__(self,src:bytes):
        self.src=src
        if len(src)<256 or src[:2]!=b"MZ":raise ValueError("bad PE32 image")
        pe=struct.unpack_from("<I",src,0x3c)[0]
        if src[pe:pe+4]!=b"PE\0\0":raise ValueError("not original PE")
        n=struct.unpack_from("<H",src,pe+6)[0]
        opt=struct.unpack_from("<H",src,pe+20)[0]
        if struct.unpack_from("<H",src,pe+24)[0]!=0x10b:
            raise ValueError("not 2006 original PE32")
        self.base=struct.unpack_from("<I",src,pe+24+28)[0]
        self.sections=[]
        for i in range(n):
            at=pe+24+opt+i*40
            name=src[at:at+8].rstrip(b"\0").decode("ascii")
            _,rva,rawlen,fileoff=struct.unpack_from("<IIII",src,at+8)
            self.sections.append((name,rva,rawlen,fileoff))
    def at(self,va:int,length:int,section:str=".text")->bytes:
        rva=va-self.base
        for name,start,rawlen,off in self.sections:
            if name==section and start<=rva and length>=0 and \
                    rva-start+length<=rawlen:
                at=off+rva-start
                if at+length<=len(self.src):return self.src[at:at+length]
        raise ValueError(f"missing original {section} mapping {hex(va)}")
def audit(which:str,src:bytes)->dict:
    if hashlib.sha256(src).hexdigest()!= (CLIENT_SHA if which=="client" else SERVER_SHA):
        raise ValueError(f"wrong original {which} DLL fingerprint")
    pe=PE32(src)
    if pe.base!=(0x24000000 if which=="client" else 0x22000000):
        raise ValueError("PE32 image-base mismatch")
    for key,(va,size,digest) in METHODS[which].items():
        if hashlib.sha256(pe.at(va,size)).hexdigest()!=digest:
            raise ValueError(f"whole original {key} function changed")
    for va,hx in WITNESSES[which].items():
        expected=bytes.fromhex(hx)
        if pe.at(va,len(expected))!=expected:
            raise ValueError(f"original source ABI site {hex(va)} differs")
    for va,target in CALLS[which]:
        b=pe.at(va,5)
        if b[0]!=0xE8 or va+5+struct.unpack_from("<i",b,1)[0]!=target:
            raise ValueError(f"original rel32 call target {hex(va)} differs")
    for va,target in JUMPS.get(which,[]):
        b=pe.at(va,5)
        if b[0]!=0xE9 or va+5+struct.unpack_from("<i",b,1)[0]!=target:
            raise ValueError(f"original rel32 jump {hex(va)} differs")
    if which=="server":
        if pe.at(0x2245CA7C,15,".rdata")!=b"DDDecisionMade\0":
            raise ValueError("source user message name differs")
    return {"dll":which,"status":"original_unmodified_source_abi_verified",
            "whole_methods":len(METHODS[which]),
            "opcode_windows":len(WITNESSES[which]),
            "direct_call_targets":len(CALLS[which]),
            "direct_jump_targets":len(JUMPS.get(which,[]))}
def self_test()->dict:
    assert len(METHODS["server"])==3 and len(METHODS["client"])==1
    assert len(WITNESSES["server"])==12 and len(WITNESSES["client"])==2
    for which in ("server","client"):
        try:audit(which,b"fake original PE32")
        except ValueError:pass
        else:raise ValueError("counterfeit original input accepted")
    return {"server_begin_va":"0x221e86d0",
            "server_end_va":"0x221e8720",
            "server_name_to_id_va":"0x22022710",
            "source_engine_begin_vtable_offset":0xAC,
            "source_engine_end_vtable_offset":0xB0,
            "original_dd_message_name":"DDDecisionMade",
            "engine_net_header_reconstructed":False,
            "original_binary_execution":False,
            "retail_network_enabled":False}
def main()->None:
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--client",type=Path);p.add_argument("--server",type=Path)
    p.add_argument("--self-test",action="store_true")
    a=p.parse_args()
    if not a.self_test and (a.client is None or a.server is None):
        p.error("provide --self-test or BOTH --client and --server")
    r=self_test()
    if a.client is not None or a.server is not None:
        if a.client is None or a.server is None:
            p.error("private source audit requires both original DLLs")
        r["original_evidence"]=[audit("client",a.client.read_bytes()),
                                audit("server",a.server.read_bytes())]
    print(json.dumps(r,sort_keys=True,indent=2))
if __name__=="__main__":
    try:main()
    except (OSError,ValueError,UnicodeError,struct.error) as error:
        print("FAIL Phase1800:",str(error),file=sys.stderr)
        sys.exit(1)
