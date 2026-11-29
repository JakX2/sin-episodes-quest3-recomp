#!/usr/bin/env python3
"""Phase1786 read-only proof of original 2006 PE32 28-byte helper write map.

Source function hashes, caller instructions and inert metadata are published;
no executable retail bytes, callback pointers or original DLL are committed.
"""
from __future__ import annotations
import argparse
import hashlib
import json
from pathlib import Path
import struct
import sys

CLIENT_SHA="6535f13e3c5d8f0205b5d198a3124d3b99971404de30c3fdacaf0f8728e1841d"
METHODS=(
 (0x240C0780,65,"f0e59c3637bdfdae7c8a73b72119f9a26992a6c57b81686cfbb8bece9a40fbdd"),
 (0x240C3500,353,"df9c1ac392cba85a2108dc7ff8e5130d4aaaed33e94a6c64c0aca54957abe309"),
 (0x240C3670,154,"c8aa73df252fc0487e9ec0afdcca4e575f9518817195896beb2e2425f438a629"),
 (0x24126B50,113,"dfac126f022ba2ac878f7d708e52d341477fb4f251cce7b919266837afb5355f"),
 (0x24126CE0,11,"016529308820e753867bd2c2dc5176a2ef2d947df9772b7b58425b0192893ec1"),
 (0x24127100,29,""),(0x24127120,35,""),
 (0x24127150,44,"d242eefc3be987bc2737d990d2570fcb1b8baee658423c52d5e9cb50d19863f5"),
 (0x24127180,46,"10b210d9c6cec8dbd257b131df49f1c0631a9fbf50af8e4f439f536d8fbb948e"),
 (0x241271B0,621,"a41703fce2d6cd865d2457b21738fa927ee63cda2ca34b473188d213528df4c6"),
)
# These are source opcode witnesses, NOT routines copied for execution.
INSTRUCTIONS=(
 (0x240C369C,"68e06c1224"),(0x240C36BB,"6a0f"),
 (0x240C36BD,"6880070c24"),(0x240C36C2,"6800350c24"),
 (0x240C36C7,"6a20"),(0x240C36C9,"68a4070000"),
 (0x24126BAD,"c744240c05000000"),
 (0x24127231,"6a1c"),  # 28B helper allocation
 (0x2412724F,"895510"),(0x24127264,"897d18"),
 (0x24127267,"894508"),(0x2412726A,"894d0c"),
 (0x2412726D,"895514"),
 (0x2412725C,"83bc24b800000005"),
 (0x24127279,"894500"),(0x24127285,"894d04"),
 (0x24127116,"ff5008"),(0x24127135,"ff500c"),
 (0x24127173,"ff5004"),(0x241271A6,"ff10"),
 (0x24127394,"c7401080711224"),(0x2412739D,"c7400c50711224"),
 (0x240C0792,"8b7e0c"),(0x240C350D,"8b8fb0070000"),
 (0x240C3513,"8d9fa4070000"),
)
DIRECT_CALLS=(
 (0x240C36B1,0x24126B50),(0x240C36E1,0x241271B0),
 (0x24127233,0x2416FCF0),
)

def need(ok:bool,reason:str)->None:
 if not ok:raise ValueError("Phase1786 original helper: "+reason)

class PE32:
 def __init__(self,data:bytes):
  need(len(data)>=256 and data[:2]==b"MZ","DOS signature")
  peoff=struct.unpack_from("<I",data,0x3c)[0]
  need(peoff+24<len(data) and data[peoff:peoff+4]==b"PE\0\0","PE signature")
  machine,sections=struct.unpack_from("<HH",data,peoff+4)
  optional_size=struct.unpack_from("<H",data,peoff+20)[0]
  need(machine==0x14c and sections>0 and optional_size>=96,"PE32 x86 metadata")
  optional=peoff+24
  need(struct.unpack_from("<H",data,optional)[0]==0x10b,"PE32 option")
  self.base=struct.unpack_from("<I",data,optional+28)[0]
  self.data=data
  self.sections=[]
  for i in range(sections):
   at=optional+optional_size+40*i
   need(at+40<=len(data),"section headers")
   name=data[at:at+8].rstrip(b"\0").decode("ascii")
   vsize,rva,rawsize,raw=struct.unpack_from("<IIII",data,at+8)
   need(raw<=len(data) and rawsize<=len(data)-raw,"section bounds")
   self.sections.append((name,rva,vsize,rawsize,raw))
 def at(self,va:int,length:int,section:str=".text")->bytes:
  need(length>=0 and va>=self.base,"source address")
  rva=va-self.base
  for name,start,vsize,rawsize,raw in self.sections:
   available=min(vsize,rawsize)
   if name==section and rva>=start and rva-start<=available and length<=available-(rva-start):
    return self.data[raw+rva-start:raw+rva-start+length]
  raise ValueError("Phase1786 original helper: source RVA unavailable "+hex(va))

def verify(data:bytes)->dict:
 need(hashlib.sha256(data).hexdigest()==CLIENT_SHA,"original client SHA-256")
 pe=PE32(data)
 need(pe.base==0x24000000,"client image base")
 for va,length,digest in METHODS:
  blob=pe.at(va,length)
  if digest:need(hashlib.sha256(blob).hexdigest()==digest,"complete original method "+hex(va))
  need(pe.at(va+length,2)==b"\xCC\xCC","method boundary "+hex(va))
 for va,hx in INSTRUCTIONS:
  need(pe.at(va,len(bytes.fromhex(hx)))==bytes.fromhex(hx),"instruction "+hex(va))
 for va,target in DIRECT_CALLS:
  call=pe.at(va,5)
  need(call[0]==0xE8 and va+5+struct.unpack("<i",call[1:])[0]==target,
       "direct call "+hex(va))
 return {
  "status":"ORIGINAL_2006_OVERLAY_HELPER_SEVEN_DWORDS_AND_FOUR_DISPATCHES_AUTHENTICATED",
  "original_client_sha256":CLIENT_SHA,
  "original_auxiliary_bytes":28,
  "source_original_type5_helper_written_offsets":[0,8,12,16,20,24],
  "source_original_type5_helper_unwritten_offset":4,
  "template_datatable_proxy_va":"0x24126ce0",
  "length_change_handler_va":"0x240c3500",
  "length_change_handler_bytes":353,
  "array_capacity_handler_va":"0x240c0780",
  "array_capacity_handler_bytes":65,
  "parent_array_member_offset":"0x7a4",
  "array_length_member_offset":"0x7b0",
  "element_stride":32,
  "element_limit":15,
  "original_indirect_dispatch_offsets":[8,12,4,0],
  "original_dispatch_word_counts":[3,3,3,4],
  "native_callback_abi_fully_ported":False,
  "original_allocation_ownership_reconstructed":False,
  "game_networking_or_slot5_enabled":False,
 }

def self_test()->None:
 need(len(INSTRUCTIONS)>=20 and len(DIRECT_CALLS)>=2,"source witness count")
 need(len({p for p,_ in INSTRUCTIONS})==len(INSTRUCTIONS),"unique instructions")
 need(len({p for p,_,_ in METHODS})==len(METHODS),"unique functions")
 try:verify(b"fabricated original client")
 except ValueError:pass
 else:raise AssertionError("untrusted original accepted")
 print("PASS Phase1786 source-only witness uniqueness and false-original refusal")

def main()->None:
 parser=argparse.ArgumentParser(description=__doc__)
 parser.add_argument("--client",type=Path)
 parser.add_argument("--self-test",action="store_true")
 args=parser.parse_args()
 need(args.self_test or args.client is not None,"provide --self-test or read-only --client")
 if args.self_test:self_test()
 if args.client is not None:
  print(json.dumps(verify(args.client.read_bytes()),indent=2,sort_keys=True))
if __name__=="__main__":
 try:main()
 except (OSError,ValueError,UnicodeError,struct.error) as error:
  print("FAIL Phase1786:",str(error),file=sys.stderr)
  sys.exit(1)
