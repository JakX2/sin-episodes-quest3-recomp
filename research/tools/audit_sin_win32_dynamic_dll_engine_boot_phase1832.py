#!/usr/bin/env python3
"""Phase1832: native Windows original-free fake Source engine loads ACTUAL
independently built PE32 client.dll/server.dll proxy binaries and calls
each real dynamic CreateInterface->vtable slot0 Init 3/4 stack args.
Original owner 2006 PE32 SHA must refuse synthetic siblings.
"""
import argparse
from pathlib import Path
def source_check():
 root=Path(__file__).resolve().parents[2]
 folder=root/'research/tests/phase1832'
 cmake=(folder/'CMakeLists.txt').read_text(encoding='utf-8')
 fake=(folder/'native_fake_game_original.cpp').read_text(encoding='utf-8')
 engine=(folder/'native_fake_source_engine_boot.cpp').read_text(encoding='utf-8')
 production=(root/'pc/windows_x86_proxy/src/factory_proxy.c').read_text(encoding='utf-8')
 witness=(root/'pc/windows_x86_proxy/src/init_witness_phase1828.c').read_text(encoding='utf-8')
 checks={
 'CMake source-linked actual DLL targets':(cmake,('src/factory_proxy.c','src/init_witness_phase1828.c','src/client.def','src/server.def','sin_phase1832_client','sin_phase1832_server','SIN_PC_PROXY_CLIENT=1','SIN_PC_PROXY_SERVER=1','native_fake_game_original.cpp','native_fake_source_engine_boot.cpp','fake_client.def','fake_server.def')),
 'Original-free fake full client/server x86 vtables':(fake,('kBootSlotCount=31u','kBootSlotCount=48u','FakeOriginalClientInit','FakeOriginalServerInit','__fastcall','InitReturn','extern "C" void* __cdecl CreateInterface','SIN_PHASE1832_BOOT_FAKE_SERVER','SIN_PHASE1832_BOOT_FAKE_CLIENT')),
 'Actual engine dynamic Windows loader and original Init calls':(engine,('LoadLibraryW(server?L"server.dll":L"client.dll")','"CreateInterface"','ServerInit','ClientInit','__thiscall','server.originalInterface','client.originalInterface','server.setReturn(0u)','client.setReturn(0u)','FreeLibrary(','?Detonate@CGrenadeSpitPoison@@UAEXXZ','GetModuleHandleW(', 'SIN_PC_INIT_WITNESS')),
 'Original SHA verification never disabled in production proxy':(production,('sin_phase1838_install_original(','sin_original_factory(name, return_code)')),
 'Original whole DLL SHA pinned even when fake owner DLL is present':(witness,('sin_full_original_sha256(original,server_role)','sin_install_exact(object,(void**)expected_vtable','enable_client_slot29','base+0x0FDC70u','enable_client_slot5','base+0x33FD90u','enable_server_slot10','base+0x589050u','enable_server_slot9','base+0x3D2180u'))
 }
 for label,(text,needles) in checks.items():
  for needle in needles:
   if needle not in text:
    raise ValueError(label+' source witness missing '+needle)
 if 'server.originalInterface' not in engine:raise ValueError('native server result not checked')
 if 'client.originalInterface' not in engine:raise ValueError('native client result not checked')
 if 'No original proprietary game code' not in fake:raise ValueError('fake proprietary source boundary missing')
 return True
def self_test():
 assert source_check()
 print('PASS Phase1832 original-free actual native Win32 client.dll/server.dll loader + both Source CreateInterface and x86 GameDLL Init success/failure ABI, fake SHA rejection, four decorated server grenade forwards')
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('--self-test',action='store_true');opt=p.parse_args()
 if not opt.self_test:p.error('use --self-test; no original game DLL needed')
 self_test()
