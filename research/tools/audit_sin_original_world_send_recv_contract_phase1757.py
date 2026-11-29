#!/usr/bin/env python3
"""Authenticate original 2006 PE32 client/server World Send/Recv table pair.

Owner-private binary audit, SHA-pinned against BOTH original DLL files.
Server.dll original 422B initializer 0x221D6B60 builds exactly nine
76-byte SendProp records. Client.dll original 342B init 0x240FC980
builds the corresponding nine 60-byte RecvProp records. The same
property names/types occur in identical order, BUT the client and
server CWorld host-field offsets differ substantially. Moreover, the
table name STRING SPELLING differs in case: client "DT_World" versus
server "DT_WORLD". The original game runtime/network matcher has not
been reverse engineered; do not conclude this causes incompatibility,
and do not silently modify either original name.

No game DLL bytes are committed; --self-test works in original-free CI.
A --client/--server pair is required for private original verification.
"""
from __future__ import annotations
import argparse
import hashlib
from pathlib import Path
import struct
import sys
from audit_sin_original_client_world_embedded_word_phase1726 import (
    CLIENT_SHA, executable_text, need, read, sha_ok
)
from audit_sin_original_client_world_interpolator_zeroed_phase1729 import pe_section
from audit_sin_original_client_world_lazy_static_phase1727 import expected_e8
from audit_sin_original_client_recvprop_constructors_phase1756 import (
    verify_original as verify_original_client
)
SERVER_SHA="568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650"
SERVER_INIT=0x221D6B60
SERVER_INIT_BYTES=422
SERVER_INIT_SHA="673d1fd18351fec9bc676b354cc4af2de71915c66eb3dbf5cfab5defb7a06968"
SERVER_TABLE=0x225700C4
SERVER_PROP_ARRAY=0x2257012C
SERVER_PROP_STRIDE=76
SERVER_GUARD=0x225703D8
SERVER_NAME_GLOBAL=0x2250D770
SERVER_NAME_VA=0x2243D020
SERVER_TABLE_CTOR=0x2225E850
CLIENT_NAME_VA=0x242961DC
SERVER_FIELDS=(
  ("baseclass",0x223D25C4,None,0x2225EDD0),
  ("m_flWaveHeight",0x2240FC5C,0x398,0x2225E8C0),
  ("m_WorldMins",0x2243D0A8,0x39C,0x2225E9D0),
  ("m_WorldMaxs",0x2243D09C,0x3A8,0x2225E9D0),
  ("m_bStartDark",0x2243D08C,0x3C4,0x2225EBF0),
  ("m_flMaxOccludeeArea",0x2243D078,0x3B4,0x2225E8C0),
  ("m_flMinOccluderArea",0x2243D064,0x3B8,0x2225E8C0),
  ("m_flMaxPropScreenSpaceWidth",0x2243D048,0x3C0,0x2225E8C0),
  ("m_flMinPropScreenSpaceWidth",0x2243D02C,0x3BC,0x2225E8C0)
)
CLIENT_OFFSETS=(None,0x480,0x484,0x490,0x49C,0x4A0,0x4A4,0x4AC,0x4A8)
SERVER_BUILDER_CALLS=(
    0x221D6BA4,0x221D6BCA,0x221D6BF3,
    0x221D6C19,0x221D6C38,0x221D6C5E,
    0x221D6C87,0x221D6CAD,0x221D6CD6
)
CLIENT_PROPS=0x2433F454
CLIENT_PROP_STRIDE=60
CLIENT_GUARD=0x2433F670

def verify_original(client:bytes,server:bytes)->None:
    need(hashlib.sha256(client).hexdigest()==CLIENT_SHA,
         "unchanged 2006 client.dll whole SHA mismatch")
    need(hashlib.sha256(server).hexdigest()==SERVER_SHA,
         "unchanged 2006 server.dll whole SHA mismatch")
    verify_original_client(client)
    s_base,scode=executable_text(server)
    init=read(s_base,scode,SERVER_INIT,SERVER_INIT_BYTES)
    need(sha_ok(init,SERVER_INIT_BYTES,SERVER_INIT_SHA) and
         init[-1:]==b"\xc3" and
         read(s_base,scode,SERVER_INIT+SERVER_INIT_BYTES,8)==b"\xcc"*8,
         "complete 422B original server CWorld SendTable static init drift")
    need(bytes.fromhex("f605d803572201") in init and
         bytes.fromhex("6a09") in init and
         struct.pack("<I",SERVER_PROP_ARRAY) in init and
         struct.pack("<I",SERVER_TABLE) in init and
         struct.pack("<I",SERVER_NAME_GLOBAL) in init,
         "original server CWorld 9-prop array, table, guard or name-pointer drift")
    need(len(SERVER_FIELDS)==len(CLIENT_OFFSETS)==
         len(SERVER_BUILDER_CALLS)==9 and
         SERVER_PROP_ARRAY+9*SERVER_PROP_STRIDE==SERVER_GUARD and
         CLIENT_PROPS+9*CLIENT_PROP_STRIDE==CLIENT_GUARD,
         "original client/server 9-property send/receive record geometry drift")
    sr_base,sr,_,_=pe_section(server,".rdata")
    sd_base,sd,_,_=pe_section(server,".data")
    cr_base,cr,_,_=pe_section(client,".rdata")
    def ascii_name(buf:bytes,start:int,va:int,value:str)->None:
        pos=va-start
        expected=value.encode("ascii")+b"\0"
        need(0<=pos<=len(buf)-len(expected) and
             buf[pos:pos+len(expected)]==expected,
             f"original network table name/field changed: {value}")
    ascii_name(sr,sr_base,SERVER_NAME_VA,"DT_WORLD")
    ascii_name(cr,cr_base,CLIENT_NAME_VA,"DT_World")
    need("DT_WORLD"!="DT_World" and
         "DT_WORLD".lower()=="DT_World".lower(),
         "source table-name case distinction unexpectedly changed")
    nameoff=SERVER_NAME_GLOBAL-sd_base
    need(0<=nameoff<=len(sd)-4 and
         struct.unpack_from("<I",sd,nameoff)[0]==SERVER_NAME_VA,
         "server original .data SendTable name pointer drift")
    for i,((name,name_va,server_offset,ctor),call,client_offset) in enumerate(
            zip(SERVER_FIELDS,SERVER_BUILDER_CALLS,CLIENT_OFFSETS)):
        ascii_name(sr,sr_base,name_va,name)
        expected_e8(s_base,scode,call,ctor)
        need(struct.pack("<I",SERVER_PROP_ARRAY+i*SERVER_PROP_STRIDE) in init,
             f"server original 76B SendProp record target drift: {name}")
        need(struct.pack("<I",name_va) in init,
             f"server original SendProp property name pointer drift: {name}")
        if server_offset is None:
            need(client_offset is None,"baseclass not a scalar network field")
        else:
            need(server_offset!=client_offset and
                 struct.pack("<I",server_offset) in init and
                 0<=server_offset<0x400 and
                 0<=client_offset<1200,
                 f"source server/client CWorld offset mismatch: {name}")
    expected_e8(s_base,scode,0x221D6CFB,SERVER_TABLE_CTOR)
    # The server original 2006 SendTable constructor is source RET12,
    # and has a NULL decoder/zero status, analogous to the client ctor.
    table_ctor=read(s_base,scode,SERVER_TABLE_CTOR,34)
    need(table_ctor[-3:]==b"\xc2\x0c\x00",
         "original SendTable constructor native RET12 changed")
    print("PASS Phase1757 original 2006 PE32 client+server whole SHA: "
          "complete 342B DT_World 9x60B receive setup and complete "
          "422B DT_WORLD 9x76B send setup, nine equal ordered source "
          "field names/types with DIFFERENT host object offsets, "
          "server nine exact E8 builder targets and original table "
          "ctor; original table-name capitalization difference "
          "recorded WITHOUT guessing engine matcher semantics")

def self_test()->None:
    need(len(SERVER_FIELDS)==9 and len(CLIENT_OFFSETS)==9 and
         len(SERVER_BUILDER_CALLS)==9 and
         SERVER_PROP_ARRAY+9*SERVER_PROP_STRIDE==SERVER_GUARD and
         CLIENT_PROPS+9*CLIENT_PROP_STRIDE==CLIENT_GUARD and
         len(SERVER_SHA)==64 and len(SERVER_INIT_SHA)==64 and
         not sha_ok(b"\x90"*SERVER_INIT_BYTES,
                    SERVER_INIT_BYTES,SERVER_INIT_SHA),
         "source 9-field client/server contract or SHA mutation refusal drift")
    for (_,_,server_offset,_),client_offset in zip(
            SERVER_FIELDS,CLIENT_OFFSETS):
        need((server_offset is None and client_offset is None) or
             (server_offset is not None and client_offset is not None and
              server_offset!=client_offset),
             "wrongly conflated server and client original entity field offsets")
    print("PASS Phase1757 original-free client/server network "
          "nine-field map, 76B/60B record and 422B source SHA refusal")

def main()->None:
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--client",type=Path,help="private original client.dll")
    p.add_argument("--server",type=Path,help="private original server.dll")
    p.add_argument("--self-test",action="store_true")
    args=p.parse_args()
    need(args.self_test or (args.client is not None and
                            args.server is not None),
         "use --self-test or BOTH --client /private/client.dll --server /private/server.dll")
    if args.self_test:self_test()
    if args.client is not None and args.server is not None:
        verify_original(args.client.read_bytes(),args.server.read_bytes())

if __name__=="__main__":
    try:main()
    except (OSError,ValueError) as exc:
        print(f"FAIL Phase1757: {exc}",file=sys.stderr)
        sys.exit(1)
