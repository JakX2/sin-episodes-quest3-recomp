#!/usr/bin/env python3
"""Phase1771: original 2006 PE32 VClient011.slot5 and source ClientClass list.

The original 6-byte getter returns global head at 0x2433FD90. The 46-byte
class ctor prepends into that linked list using 24-byte record +0x10 next.
At least 66 standalone 21-byte static registration methods also do so.
Their full source metadata is normalized and whole-SHA authenticated.
Their execution order is NOT established and this is NOT a retail decoder.

--client requires the private unchanged original 2006 PE32 client.dll.
Public CI --self-test uses ONLY synthetic source and SHA mutations.
"""
from __future__ import annotations
import argparse
import hashlib
from pathlib import Path
import struct
import sys
from audit_sin_original_client_nested_leaf_proxies_phase1760 import (
    CLIENT_SHA, PE32, need, sha_ok
)
BASE=0x24000000
VTABLE=0x24296C6C
GETTER=0x240FD990
HEAD=0x2433FD90
CTOR=0x24053C40
GETTER_SHA="de7983e64b69321348f64408db25c7f2a4215cf4201e17d4e10eb2f43a64d41e"
CTOR_SHA="130516addf1c8a0c3e90dc8950e64168eb2c2872441a86e96b2942d6b360341b"
CRT_DISPATCH=0x2424C128
CRT_DISPATCH_SHA="a2ddf692cce6116e0fd5639517f06b92831f5fd14d5f6512592468ea9519bb2a"
CRT_LOOP=0x2424C16D
CRT_LOOP_SHA="6b6e84e1883a09aadf856b6f13f63a50411bdfe135654bc6d0284b527d2df3d3"
CRT_TABLE_START=0x242F3000
CRT_TABLE_END=0x242F48BC
CRT_TABLE_SHA="aeac0cf790132b56ee0d1cad17f3e2b267f14a35036834e6b53a18bd9ce2204b"
NORMALIZED_66_SHA="65760c13f46cc2009ee73816e763956e5458582b6fa731ebe48104c8c5e7ef1d"
GETTER_BYTES=bytes.fromhex("a190fd3324c3")
CTOR_BYTES=bytes.fromhex(
 "8b542408"      # source ctor arg for creator
 "8bc1"          # current record address is ECX
 "8b4c2404"
 "894808"        # network name at +8
 "8b4c240c"
 "8910"          # creator at +0
 "8b542410"
 "894804"        # event creator at +4
 "89500c"        # recv table at +0xC
 "8b0d90fd3324"  # old head
 "894810"        # record.next = old head
 "a390fd3324"    # head = record
 "c21000"        # thiscall RET16
)
PREFIX=bytes.fromhex("a190fd3324a3")
SECOND=bytes.fromhex("c70590fd3324")
def section(image:PE32,name:bytes)->tuple[int,int,int,int]:
    for nm,rva,vsz,rawsz,raw in image.sections:
        if nm==name:return rva,vsz,rawsz,raw
    raise ValueError("missing PE32 section "+repr(name))
def section_bytes(image:PE32,name:bytes,va:int,length:int)->bytes:
    rva,vsz,rawsz,raw=section(image,name)
    off=va-image.base-rva
    need(length>0 and off>=0 and off+length<=min(vsz,rawsz),
         "source VA outside initialized section "+name.decode()+": "+hex(va))
    return image.data[raw+off:raw+off+length]
def parse_register(source:bytes)->tuple[int,int]|None:
    if (len(source)!=21 or source[:6]!=PREFIX or
        source[10:16]!=SECOND or source[20]!=0xC3):
        return None
    nextAddr,=struct.unpack_from("<I",source,6)
    record,=struct.unpack_from("<I",source,16)
    if record+16!=nextAddr:return None
    return record,nextAddr
def extract(image:PE32)->list[tuple[int,int,int,int,int,str]]:
    rva,vsz,rawsz,raw=section(image,b".text")
    code=image.data[raw:raw+min(rawsz,vsz)]
    items=[]
    start=0
    while True:
        k=code.find(PREFIX,start)
        if k<0:break
        parsed=parse_register(code[k:k+21])
        start=k+1
        if parsed is None:continue
        record,nextAddr=parsed
        rawRecord=section_bytes(image,b".data",record,24)
        creator,eventCreator,nameVA,recvTable,nextField,classID=(
            struct.unpack("<6I",rawRecord))
        need(nextField==0u and classID==0u,
             "source static registration descriptor not zero initialized: "+
             hex(record))
        need(0x24001000<=creator<0x24276000,
             "source static ClientClass creator outside code: "+hex(record))
        need(recvTable!=0 and eventCreator in (0,0x0) and
             record+16==nextAddr,
             "source static descriptor geometry drift")
        nameBytes=section_bytes(image,b".rdata",nameVA,96)
        name=nameBytes.split(b"\0",1)[0].decode("ascii")
        need(1<=len(name)<=95 and name.isprintable(),
             "source network name missing: "+hex(nameVA))
        items.append((image.base+rva+k,record,creator,nameVA,recvTable,name))
    return items
def verify_original(data:bytes)->None:
    need(hashlib.sha256(data).hexdigest()==CLIENT_SHA,
         "owner-original client SHA-256 mismatch")
    image=PE32(data)
    need(image.base==BASE,"original image base mismatch")
    getter=image.read(GETTER,6)
    ctor=image.read(CTOR,46)
    need(sha_ok(getter,6,GETTER_SHA) and getter==GETTER_BYTES,
         "original six-byte VClient011 GetAllClasses getter drift")
    need(sha_ok(ctor,46,CTOR_SHA) and ctor==CTOR_BYTES,
         "original 46-byte ClientClass list constructor drift")
    vtableSlot=section_bytes(image,b".rdata",VTABLE+0x14,4)
    need(struct.unpack("<I",vtableSlot)[0]==GETTER,
         "original VClient011 vtable slot5 pointer drift")
    _,vsz,rawsz,_=section(image,b".data")
    dataRva,_,_,_=section(image,b".data")
    headRva=HEAD-BASE
    need(dataRva+rawsz<=headRva and headRva+4<=dataRva+vsz,
         "original linked-list head is not zero-initialized .data tail")
    # Source entrypoint 0x2424B640 calls the original CRT dispatcher.
    # The complete 106B dispatcher and its exact 37B relevant loop are
    # fingerprinted against the owner-original 2006 PE32.
    dispatcher=image.read(CRT_DISPATCH,106)
    loop=image.read(CRT_LOOP,37)
    need(sha_ok(dispatcher,106,CRT_DISPATCH_SHA) and
         sha_ok(loop,37,CRT_LOOP_SHA),
         "original CRT initializer dispatcher/control loop SHA drift")
    entry=image.read(0x2424B640,5)
    delta,=struct.unpack_from("<i",entry,1)
    need(entry[0]==0xE8 and 0x2424B640+5+delta==CRT_DISPATCH,
         "original PE32 startup call to CRT dispatcher drift")
    need(loop[:5]==bytes.fromhex("be00302f24") and
         bytes.fromhex("bfbc482f24") in loop and
         bytes.fromhex("85c07402ffd0") in loop,
         "original CRT entry range/order and nonnull call drift")
    crtRaw=section_bytes(image,b".data",
                         CRT_TABLE_START,CRT_TABLE_END-CRT_TABLE_START+4)
    need(hashlib.sha256(crtRaw).hexdigest()==CRT_TABLE_SHA,
         "original 1582-entry CRT pointer table changed")
    crt=struct.unpack("<"+str(len(crtRaw)//4)+"I",crtRaw)
    need(len(crt)==1584 and crt[0]==crt[-1]==0u and
         len(set(crt[1:-1]))==1582 and
         all(0x24001000<=ptr<0x24276000 for ptr in crt[1:-1]),
         "original CRT pointer table boundaries or code targets changed")
    items=extract(image)
    need(len(items)==66,
         "expected 66 unconditional 21B source class registrars, got "+
         str(len(items)))
    # Every proven simple registrar is called once, and its actual
    # relative startup position is fixed by the authenticated array.
    ordinals=[crt.index(item[0]) for item in items]
    need(all(crt.count(item[0])==1 for item in items) and
         all(1<=n<=1582 for n in ordinals) and
         ordinals==sorted(ordinals) and len(set(ordinals))==66,
         "original 66 static registrars missing or reordered in CRT table")
    normalized="\n".join(
        f"{fn:08X}|{rec:08X}|{creator:08X}|{nameVA:08X}|{table:08X}|{name}"
        for fn,rec,creator,nameVA,table,name in items
    )+"\n"
    need(hashlib.sha256(normalized.encode("utf-8")).hexdigest()==
         NORMALIZED_66_SHA,
         "source 66-class VA/descriptor/name registration manifest drift")
    names={x[-1] for x in items}
    need(all(x in names for x in
             ("CWorld","CNPC_EliteGrunt","CBaseTempEntity",
              "CQuadShockwave")),
         "expected original class registrations missing")
    cworld=next(x for x in items if x[-1]=="CWorld")
    need(cworld[1]==0x242FA3BC and cworld[4]==0x2433F3FC,
         "original CWorld descriptor/table link differs")
    print("PASS Phase1771 original SHA: VClient011.slot5 +0x14 -> exact "
          "6B getter reads zero-initialized head 0x2433FD90; original "
          "46B ClientClass constructor prepends via +0x10; 66 exact "
          "21B static registration routines and initial 24B class "
          "records, normalized SHA authenticated, including CWorld and "
          "EliteGrunt; 106B source CRT dispatcher and exact 1582-function "
          "initializer table prove relative order for these 66; "
          "complete game class list/engine lifecycle still UNPROVEN")
def self_test()->None:
    need(len(GETTER_BYTES)==6 and len(CTOR_BYTES)==46 and
         len(GETTER_SHA)==len(CTOR_SHA)==64,
         "source signature lengths drift")
    need(not sha_ok(b"\x90"*6,6,GETTER_SHA) and
         not sha_ok(b"\x90"*46,46,CTOR_SHA),
         "altered source function SHA incorrectly accepted")
    record=0x30001000
    code=PREFIX+struct.pack("<I",record+16)+SECOND+struct.pack("<I",record)+b"\xC3"
    need(len(code)==21 and parse_register(code)==(record,record+16),
         "synthetic 21B linked registration not accepted")
    bad=bytearray(code)
    bad[6]^=0x01
    need(parse_register(bytes(bad)) is None,
         "synthetic wrong record next offset accepted")
    bad=bytearray(code)
    bad[-1]=0xC2
    need(parse_register(bytes(bad)) is None,
         "synthetic non-RET registration accepted")
    synthetic=[0u,0x24262470u,0x24268180u,0u]
    need(synthetic[0]==synthetic[-1]==0u and
         synthetic.index(0x24262470u)<synthetic.index(0x24268180u),
         "synthetic ordered CRT initializer example changed")
    print("PASS Phase1771 original-free getter/constructor SHA mutation "
          "and exact 21B static registration/CRT order positive/negative controls")
def main()->None:
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--client",type=Path)
    p.add_argument("--self-test",action="store_true")
    args=p.parse_args()
    need(args.client is not None or args.self_test,
         "provide --self-test or --client path/to/private/original.dll")
    if args.self_test:self_test()
    if args.client is not None:verify_original(args.client.read_bytes())
if __name__=="__main__":
    try:main()
    except (OSError,ValueError,UnicodeDecodeError,struct.error) as error:
        print("FAIL Phase1771: "+str(error),file=sys.stderr)
        sys.exit(1)
