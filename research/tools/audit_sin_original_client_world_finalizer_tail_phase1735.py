#!/usr/bin/env python3
"""Phase1735: original-client SHA audit of guarded finalizer tail and epilogue.

This privately verifies unchanged owner 2006 PE32 client.dll. Header
semantics are corroborated by the supplied older Source SDK's
CGlobalVarsBase +0x18 tickcount and CHLClient::Init(pGlobals) contract.
Neither original x86 allocator callbacks nor engine interface are called.
"""
from __future__ import annotations

import argparse
import hashlib
from pathlib import Path
import struct
import sys

from audit_sin_original_client_world_embedded_word_phase1726 import (
    CLIENT_SHA, CTOR_VA, CTOR_LEN, CTOR_SHA, executable_text, need, read, sha_ok,
)
from audit_sin_original_client_world_interpolator_zeroed_phase1729 import pe_section
from audit_sin_original_client_world_lazy_static_phase1727 import expected_e8
from audit_sin_original_client_world_finalizer_prefix_phase1734 import (
    verify_original as verify_finalizer_prefix,
    STOP_VA, SOURCE_FINALIZER_VA, SOURCE_FINALIZER_LEN, SOURCE_FINALIZER_SHA,
)

GLOBAL_VARS_VA=0x242FA458
DUMMY_GLOBAL_VARS_VA=0x242FA464
GLOBAL_VARS_TICKCOUNT_OFFSET=0x18
CLIENT_INIT_VA=0x240FE0E0
CLIENT_INIT_STORES_GLOBALS_VA=0x240FE110
SOURCE_FREE_WRAPPER_VA=0x2416FD60
SOURCE_FREE_WRAPPER_BYTES=18
SOURCE_FREE_WRAPPER_SHA='c597a60f0eca41a3544aef8a22df99bd70535de676d5bf7f73477f0865daea73'
SOURCE_CONSTRUCTOR_EPILOGUE_VA=0x240CD063
SOURCE_CONSTRUCTOR_EPILOGUE_BYTES=10
SOURCE_CONSTRUCTOR_EPILOGUE_SHA='3d342a9cfda0b7a45d1175061114672f422b2b5f2e96c4e7c4c972822faab125'
TAIL_JUMP_OFFSET=0x199
SOURCE_TAIL_TARGET_VA=0x240C90B0


def expected_e9(base:int,code:bytes,caller:int,target:int)->None:
    block=read(base,code,caller,5)
    need(block[:1]==b'\xe9' and caller+5+
         struct.unpack_from('<i',block,1)[0]==target,
         f'source native E9 tail jump changed at {caller:#x}')


def verify_original(original:bytes)->None:
    need(hashlib.sha256(original).hexdigest()==CLIENT_SHA,
         'whole original 2006 PE32 client.dll SHA mismatch')
    verify_finalizer_prefix(original)
    base,code=executable_text(original)
    ctor=read(base,code,CTOR_VA,CTOR_LEN)
    final=read(base,code,SOURCE_FINALIZER_VA,SOURCE_FINALIZER_LEN)
    need(sha_ok(ctor,CTOR_LEN,CTOR_SHA) and
         sha_ok(final,SOURCE_FINALIZER_LEN,SOURCE_FINALIZER_SHA),
         'whole source constructor/finalizer source SHA changed')
    need(STOP_VA==SOURCE_FINALIZER_VA+357 and
         final[0x165:0x16B]==b'\x8b\x0d'+struct.pack('<I',GLOBAL_VARS_VA),
         'CWorld first global pointer read/source identity drift')
    need(final[0x16B:0x171]==bytes.fromhex('8b86a8000000') and
         final[0x171:0x174]==bytes.fromhex('8b5118') and
         final[0x174:0x17B]==bytes.fromhex('50899688000000'),
         'CWorld source original gpGlobals +0x18 tickcount copy drift')
    expected_e8(base,code,SOURCE_FINALIZER_VA+0x17B,SOURCE_FREE_WRAPPER_VA)
    need(final[0x180:0x183]==bytes.fromhex('83c404') and
         final[0x183:0x18A]==bytes.fromhex('808e4201000004') and
         final[0x18A:0x190]==bytes.fromhex('89bea8000000') and
         final[0x190:0x199]==bytes.fromhex('5f8bce5e5d5b83c404'),
         'CWorld original post-allocator flag, old ptr clear and epilogue drift')
    expected_e9(base,code,SOURCE_FINALIZER_VA+TAIL_JUMP_OFFSET,
                SOURCE_TAIL_TARGET_VA)
    wrapper=read(base,code,SOURCE_FREE_WRAPPER_VA,SOURCE_FREE_WRAPPER_BYTES)
    need(sha_ok(wrapper,SOURCE_FREE_WRAPPER_BYTES,SOURCE_FREE_WRAPPER_SHA) and
         wrapper==bytes.fromhex('a1cc6127248b088b4424048b1150ff5214c3') and
         read(base,code,SOURCE_FREE_WRAPPER_VA+SOURCE_FREE_WRAPPER_BYTES,14)==b'\xcc'*14,
         'source allocator one-arg indirect virtual +0x14 wrapper ABI drift')
    epilogue=read(base,code,SOURCE_CONSTRUCTOR_EPILOGUE_VA,
                  SOURCE_CONSTRUCTOR_EPILOGUE_BYTES)
    need(sha_ok(epilogue,SOURCE_CONSTRUCTOR_EPILOGUE_BYTES,
                SOURCE_CONSTRUCTOR_EPILOGUE_SHA) and
         epilogue==bytes.fromhex('5f8bc65e5d5b83c40cc3') and
         read(base,code,SOURCE_CONSTRUCTOR_EPILOGUE_VA+
              SOURCE_CONSTRUCTOR_EPILOGUE_BYTES,3)==b'\xcc'*3,
         'original constructor no longer returns ESI owner after finalizer')
    expected_e8(base,code,SOURCE_CONSTRUCTOR_EPILOGUE_VA-5,SOURCE_FINALIZER_VA)
    need(read(base,code,CLIENT_INIT_VA+0x21,4)==bytes.fromhex('8b442430') and
         read(base,code,CLIENT_INIT_STORES_GLOBALS_VA,5)==
         b'\xa3'+struct.pack('<I',GLOBAL_VARS_VA),
         'original CHLClient::Init no longer publishes third pGlobals input')
    data_base,data,_,_=pe_section(original,'.data')
    def data_u32(va):
        off=va-data_base
        need(0<=off<=len(data)-4,'source global pointer data outside native .data')
        return struct.unpack_from('<I',data,off)[0]
    need(data_u32(GLOBAL_VARS_VA)==DUMMY_GLOBAL_VARS_VA and
         data_u32(DUMMY_GLOBAL_VARS_VA+GLOBAL_VARS_TICKCOUNT_OFFSET)==0,
         'source PE original dummy globals pointer/initial tickcount drift')
    print('PASS Phase1735 authenticated original 2006 PE32 client.dll: '
          'CHLClient::Init saves pGlobals, dummy singleton initial VA, '
          'CGlobalVarsBase +0x18 tickcount copy, complete 18B allocator '
          'virtual+0x14 wrapper SHA, 57B finalizer tail with source E9 '
          'to visibility reset and 10B CWorld constructor return epilogue')


def self_test()->None:
    need(SOURCE_FINALIZER_VA+414==0x240CA0DE and
         SOURCE_CONSTRUCTOR_EPILOGUE_VA+10==0x240CD06D and
         CLIENT_INIT_STORES_GLOBALS_VA==CLIENT_INIT_VA+0x30,
         'source finalizer and globals initialization offsets drift')
    need(not sha_ok(b'\x00'*SOURCE_FREE_WRAPPER_BYTES,
                    SOURCE_FREE_WRAPPER_BYTES,SOURCE_FREE_WRAPPER_SHA),
         'fabricated source allocator wrapper falsely accepted')
    print('PASS Phase1735 original-free source pGlobals/tickcount/allocator witness')


def main()->None:
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--client',type=Path,
                   help='private SHA-pinned unchanged 2006 PE32 client.dll')
    p.add_argument('--self-test',action='store_true')
    args=p.parse_args()
    need(args.self_test or args.client is not None,
         'use --self-test or --client /private/client.dll')
    if args.self_test:self_test()
    if args.client is not None:verify_original(args.client.read_bytes())


if __name__=='__main__':
    try:main()
    except (ValueError,OSError) as exc:
        print(f'FAIL Phase1735: {exc}',file=sys.stderr)
        sys.exit(1)
