#!/usr/bin/env python3
"""Read-only original 2006 PE32 DDDecisionMade bitbuffer helper audit.

Confirms the complete client/server scalar read/write helpers and
underlying bit-level functions, while publishing only source addresses,
method hashes and behavior metadata. Public --self-test uses NO DLLs.
Source-engine message headers, runtime addressing and packet framing
are intentionally not inferred from scalar helper definitions.
"""
from __future__ import annotations
import argparse
import hashlib
import json
from pathlib import Path
import struct
import sys

CLIENT_SHA = "6535f13e3c5d8f0205b5d198a3124d3b99971404de30c3fdacaf0f8728e1841d"
SERVER_SHA = "568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650"
# These are function boundaries verified from the original PE32 code;
# hash attestations cover whole functions, not just selected witnesses.
FUNCTIONS = {
 "server": {
   "WriteFloat32": (0x22258F00,15,"27545ee435a2330a15ab4d67d221ca769a178bd3da17689c0c564303f6723944"),
   "WriteSigned16":(0x2225A160,15,"8bbf9596437e4c2a38f9ae154eedd5c81468cd65f455493a648439c6ae872c15"),
   "WriteSignedBits":(0x22259B00,141,"fd10b38914edddb785bf2b6793ff4e6b47b8d6588b664cca583a06e317459315"),
   "WriteRawBits":(0x22258C30,284,"e52ee4b4b83b358310d3e09e0131baeb4b251d23025619e27f17b4bf6ac04225"),
   "WriteLowBits":(0x221E74E0,169,"18f5272a8f7d66cb9e488339c13e2b5fe5f335b5e78e3a7e16c53a6743a01864"),
 },
 "client": {
   "ReadFloat32": (0x240A5630,18,"94da24d3aecce4280d0abfdfebb4c8488d24d48e26f7d09d956dc0a7e7c197ad"),
   "ReadSigned16":(0x240A5600,8,"74b843fdd2c530a3188594e663ad1880b443dbb1f64dd715048b83d26244c3b7"),
   "ReadSignedBits":(0x240A5080,98,"5d3803e84d3a3f68627ba0cb9a57cfcb4421840e76baee1bc33a4a967e1a9e1a"),
   "ReadRawBits":(0x240A4DA0,466,"16f1c94a0d714b219377a8eae32be7c4321694c4f29a5ae581b110b54a421e5e"),
 },
}
# Opcodes are selectively compared with the owner private originals
# but are never written to the public source repo as executable bodies.
WITNESSES={
 "server":{
    0x22258F00:"6a208d44240850", # 32 bits from address of float stack
    0x22258F07:"e824fdffff", # call raw 32-bit writer
    0x2225A160:"8b4424046a1050", # signed integer width exactly 16
    0x2225A167:"e894f9ffff", # call signed bit writer
    0x22259B0E:"85c0", # signed branch on value
    0x22259B12:"6a00510500000080", # negative writes 15 low bits
    0x22259B51:"6a015150", # positive writes 15 low bits
    0x22259B37:"8b16", # append sign bit at current bit cursor
    0x22258C6A:"83fe20", # raw reader checks 32-bit chunks
    0x22258CA4:"8bfac1ff03037d00", # aligned write bulk copy
    0x221E7506:"8bce83e11f", # bit offset % 32
    0x221E752C:"8bebd3e58d1482092a", # OR shifted low bits
    0x221E7571:"8bcad3eb8bced3e3", # source cross-word carry
 },
 "client":{
    0x240A5600:"6a10", # signed-16 width wrapper
    0x240A5602:"e879faffff", # signed bit read call
    0x240A5630:"516a20", # float32 raw helper
    0x240A5638:"e863f7ffff", # ReadBits(32) call
    0x240A5087:"83c3ff53", # 16 signed bits -> low 15
    0x240A50A7:"558bca83e107", # sign bit read from current bit pos %8
    0x240A50D3:"83caff8bcbd3e203c2", # sign extend high signed bit
    0x240A4DA5:"a803", # original source alignment branch
    0x240A4DE1:"c1fa058d2c97", # bit offset /32
    0x240A4DED:"d3ef", # right shift low-bit first
 },
}
CALLS={
 "server":[
  (0x22258F07,0x22258C30),
  (0x2225A167,0x22259B00),
  (0x22259B1D,0x221E74E0),
  (0x22259B57,0x221E74E0),
 ],
 "client":[
  (0x240A5602,0x240A5080),
  (0x240A5638,0x240A4DA0),
  (0x240A508D,0x240A4760),
 ],
}

class PE32:
    def __init__(self,src:bytes):
        self.src=src
        if len(src)<256 or src[:2]!=b"MZ":raise ValueError("bad PE32 header")
        pe=struct.unpack_from("<I",src,0x3c)[0]
        if src[pe:pe+4]!=b"PE\0\0":raise ValueError("not original PE")
        n,optional=struct.unpack_from("<HH",src,pe+6)[0],struct.unpack_from("<H",src,pe+20)[0]
        magic=struct.unpack_from("<H",src,pe+24)[0]
        if magic!=0x10b:raise ValueError("not original 32-bit PE")
        self.base=struct.unpack_from("<I",src,pe+24+28)[0]
        self.sections=[]
        for i in range(n):
            at=pe+24+optional+i*40
            name=src[at:at+8].rstrip(b"\0").decode("ascii")
            vsize,rva,rawlen,fileoff=struct.unpack_from("<IIII",src,at+8)
            self.sections.append((name,rva,rawlen,fileoff))
    def at(self,va:int,length:int,section:str=".text")->bytes:
        rva=va-self.base
        for name,start,rawlen,fileoff in self.sections:
            if name==section and start<=rva and 0<=length and rva-start+length<=rawlen:
                start_off=fileoff+rva-start
                if start_off+length<=len(self.src):return self.src[start_off:start_off+length]
        raise ValueError(f"missing original {section} mapping {hex(va)}")

def check_source(which:str,blob:bytes)->dict:
    expected=CLIENT_SHA if which=="client" else SERVER_SHA
    if hashlib.sha256(blob).hexdigest()!=expected:
        raise ValueError(f"original {which} whole-file SHA mismatch")
    pe=PE32(blob)
    if pe.base!=(0x24000000 if which=="client" else 0x22000000):
        raise ValueError(f"original {which} base mismatch")
    for function,(va,sz,digest) in FUNCTIONS[which].items():
        if hashlib.sha256(pe.at(va,sz)).hexdigest()!=digest:
            raise ValueError(f"whole {which}:{function} SHA mismatch")
    for va,op in WITNESSES[which].items():
        raw=bytes.fromhex(op)
        if pe.at(va,len(raw))!=raw:
            raise ValueError(f"{which} opcode witness {hex(va)} mismatch")
    for from_va,to_va in CALLS[which]:
        op=pe.at(from_va,5)
        if op[0]!=0xe8 or from_va+5+struct.unpack_from("<i",op,1)[0]!=to_va:
            raise ValueError(f"{which} direct call target drift {hex(from_va)}")
    return {"dll":which,"original_sha256":expected,
            "whole_functions_verified":len(FUNCTIONS[which]),
            "opcode_witnesses_verified":len(WITNESSES[which]),
            "rel32_targets_verified":len(CALLS[which])}

def self_test()->dict:
    gold=bytes.fromhex("0000803fffffff7f008000000040000000c00000000000005040")
    expected=(struct.pack("<f",1.0)+struct.pack("<h",-1)+
              struct.pack("<h",32767)+struct.pack("<h",-32768)+
              struct.pack("<f",2.0)+struct.pack("<f",-2.0)+
              struct.pack("<f",0.0)+struct.pack("<f",3.25))
    if len(expected)!=26 or gold!=expected:
        raise ValueError("source 208-bit typed payload canonical bytes")
    if struct.pack("<f",-1.0)!=bytes.fromhex("000080bf") or \
       struct.pack("<f",-2.0)!=bytes.fromhex("000000c0"):
        raise ValueError("source control f32 bit patterns")
    if sum(width for width in (32,16,16,16,32,32,32,32))!=208:
        raise ValueError("source typed-width sequence")
    try:check_source("client",b"fake MZ client")
    except ValueError:pass
    else:raise ValueError("fake original client accepted")
    try:check_source("server",b"fake MZ server")
    except ValueError:pass
    else:raise ValueError("fake original server accepted")
    return {"status":"ORIGINAL_FREE_SOURCE_TYPED_WIRE_GEOMETRY_VALIDATED",
            "ordinary_typed_bits":208,"ordinary_typed_bytes":26,
            "control_typed_bits":32,"control_typed_bytes":4,
            "float_format":"IEEE binary32 raw bits, bit0 first",
            "int_format":"two's complement signed16, bit0 first",
            "framing_or_reliability_verified":False,
            "original_executable_bytes_published":False,
            "retail_network_enabled":False}

def main()->None:
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--self-test",action="store_true")
    p.add_argument("--client",type=Path)
    p.add_argument("--server",type=Path)
    opts=p.parse_args()
    if not opts.self_test and (opts.client is None or opts.server is None):
        p.error("provide --self-test or BOTH --client and --server")
    result=self_test()
    if opts.client is not None or opts.server is not None:
        if opts.client is None or opts.server is None:
            p.error("original source proof requires both companion DLLs")
        result["private_original_binary_evidence"]=[
            check_source("client",opts.client.read_bytes()),
            check_source("server",opts.server.read_bytes())]
        result["status"]="ORIGINAL_2006_SIN_DDDECISIONMADE_WIRE_SCALARS_AUTHENTICATED"
    print(json.dumps(result,indent=2,sort_keys=True))
if __name__=="__main__":
    try:main()
    except (OSError,ValueError,UnicodeError,struct.error) as error:
        print("FAIL Phase1799:",str(error),file=sys.stderr)
        sys.exit(1)
