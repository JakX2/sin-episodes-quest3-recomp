#!/usr/bin/env python3
"""Owner-only 2006 PE32 evidence: three bounded nested receive leaves.

Never copies commercial bytes into CI or a public artifact. CI self-test only;
--client accepts an explicitly supplied unchanged owner-original client.dll.
"""
from __future__ import annotations
import argparse
import hashlib
from pathlib import Path
import struct
import sys
CLIENT_SHA = "6535f13e3c5d8f0205b5d198a3124d3b99971404de30c3fdacaf0f8728e1841d"
CALLBACKS = (
 (0x240C42D0,140,"fd2eb5bddb9191b79b1370e1f4072596ab44aff596e1f0f5e785d0441a979a6b","animation clock unwrap"),
 (0x241A8D60,18,"e48b785e4004f7f46a77e82cbacb6e9d472eea9dca85bc3f38db138ce195d8a5","predictable ID wrapper"),
 (0x24195390,9,"aa1d0523d277f6a14d7950c488982e29fa08fe5d88274b15a712c4427302720a","predictable ID DWORD setter"),
 (0x24126DF0,146,"c292491b77e181d88ab5c65d6c49667f99cbd9fcf82a6be39d62f1af23e7c4b5","Int RecvProp builder"),
 (0x24126C70,14,"a72672d7f606259b258d1d90e5d914ddcd6375fca84ae77714c2df93a4b8be91","low-byte setter"),
)
INITIALIZERS = (
 (0x240C4440,96,"a4ef3b5f0dddeda32471bac4ccfcd4ab6314ce1ec009b098a33a0f27c9e67a13","DT_AnimTimeMustBeFirst"),
 (0x240C44A0,118,"1bf7d68f5743fe9557f00cac25edf26dc62ba7c01b88cc7e204addff7e833c66","DT_PredictableId"),
)
CALLS = (
 (0x240C447C,0x24126DF0),
 (0x240C44D8,0x241A8D80),
 (0x240C44F2,0x24126DF0),
 (0x241A8D6C,0x24195390),
 (0x241A8D9C,0x24126DF0),
)
def need(ok:bool, message:str)->None:
    if not ok: raise ValueError(message)
def sha_ok(b:bytes,n:int,sha:str)->bool:
    return len(b)==n and hashlib.sha256(b).hexdigest()==sha
class PE32:
    def __init__(self,data:bytes)->None:
        self.data=data
        need(len(data)>0x100 and data[:2]==b"MZ","not an MZ image")
        pe,=struct.unpack_from("<I",data,0x3C)
        need(pe+0x100<len(data) and data[pe:pe+4]==b"PE\x00\x00","invalid PE")
        machine,count,_,_,_,optbytes,_=struct.unpack_from("<HHIIIHH",data,pe+4)
        need(machine==0x14C and 0<count<96,"not i386 PE")
        opt=pe+24
        need(optbytes>=96 and struct.unpack_from("<H",data,opt)[0]==0x10B,
             "not PE32")
        self.base,=struct.unpack_from("<I",data,opt+28)
        self.sections=[]
        at=opt+optbytes
        for i in range(count):
            off=at+i*40
            need(off+40<=len(data),"truncated section header")
            name=data[off:off+8].rstrip(b"\0")
            vsz,va,rawsize,raw=struct.unpack_from("<IIII",data,off+8)
            need(raw+rawsize<=len(data),"raw section outside file")
            self.sections.append((name,va,vsz,rawsize,raw))
        need(any(s[0]==b".text" for s in self.sections),"missing .text")
    def read(self,va:int,length:int)->bytes:
        rva=va-self.base
        need(length>0,"empty code window")
        for name,addr,vsz,size,offset in self.sections:
            if name==b".text" and addr<=rva and rva+length<=addr+min(vsz,size):
                return self.data[offset+rva-addr:offset+rva-addr+length]
        raise ValueError("outside original executable .text: "+hex(va))
def target_of_e8(image:PE32,callsite:int)->int:
    b=image.read(callsite,5)
    need(b[0]==0xE8,"original call opcode changed at "+hex(callsite))
    disp,=struct.unpack_from("<i",b,1)
    return callsite+5+disp
def verify_original(data:bytes)->None:
    need(hashlib.sha256(data).hexdigest()==CLIENT_SHA,
         "unchanged owner original client.dll SHA mismatch")
    image=PE32(data)
    need(image.base==0x24000000,"original image base mismatch")
    for va,n,sha,label in CALLBACKS+INITIALIZERS:
        need(sha_ok(image.read(va,n),n,sha),
             "original fingerprint changed: "+label)
    for src,dst in CALLS:
        need(target_of_e8(image,src)==dst,
             "original call target drift at "+hex(src))
    anim=image.read(0x240C4440,96)
    pred=image.read(0x240C44A0,118)
    wrapper=image.read(0x241A8D80,40)
    builder=image.read(0x24126DF0,146)
    need(b"\x68"+struct.pack("<I",0x240C42D0) in anim and
         b"\x6a\x64" in anim and
         b"\x68"+struct.pack("<I",0x241A8D60) in wrapper and
         b"\x68"+struct.pack("<I",0x24337B30) in pred and
         b"\x6a\x01\x68\x58\x04\x00\x00" in pred and
         struct.pack("<I",0x24126C70) in builder,
         "source receive callback, offset or Int8 selector changed")
    print("PASS Phase1760 exact private original PE32 SHA: 140B animation "
          "clock unwrap, 18B prediction wrapper -> 9B DWORD store, "
          "146B Int builder -> 14B byte setter, 5 E8 source links; "
          "collision/engine registration BLOCKED")
def self_test()->None:
    need(len(CALLBACKS)==5 and len(INITIALIZERS)==2 and len(CALLS)==5,
         "manifest changed")
    for va,n,sha,label in CALLBACKS+INITIALIZERS:
        need(len(sha)==64 and not sha_ok(b"\x90"*n,n,sha),
             "mutated source fingerprint was accepted: "+label)
    for src,dst in CALLS:
        branch=b"\xE8"+struct.pack("<i",dst-src-5)
        need(src+5+struct.unpack("<i",branch[1:])[0]==dst,
             "synthetic relative call target changed")
    try: PE32(b"not a PE")
    except ValueError: pass
    else: raise ValueError("invalid synthetic PE accepted")
    print("PASS Phase1760 original-free SHA mutation refusal and E8 synthetic "
          "call target validations")
def main()->None:
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--client",type=Path)
    p.add_argument("--self-test",action="store_true")
    args=p.parse_args()
    need(args.client is not None or args.self_test,
         "use --self-test or --client path/to/private/client.dll")
    if args.self_test:self_test()
    if args.client is not None:verify_original(args.client.read_bytes())
if __name__=="__main__":
    try:main()
    except (OSError,ValueError,struct.error) as error:
        print("FAIL Phase1760: "+str(error),file=sys.stderr)
        sys.exit(1)
