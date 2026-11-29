#!/usr/bin/env python3
"""Phase1831: original 2006 PE32 read-only post-game Init state observer.
Checks 15 server and 8 client source global RVAs, whole owner DLL SHA,
actual native Init method hashes, opt-in and 0/1/2-only output.
"""
import argparse,hashlib,struct
from pathlib import Path
from audit_sin_original_engine_usermessage_phase1801 import PE
ORIGINAL={
'server':('568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650',0x22000000,0x221E7640,875,'abb6eb2fc523fc0cb6301630e7ba9f0b61e70e48f15d5809145171250898b680',{
'globalvars':(0x572190,0),'engine':(0x572198,0),'cvar':(0x5721A0,0),'filesystem':(0x5721A4,0),'gameevents':(0x5721C4,0),'emitter':(0x5721D0,0),'svcheats':(0x575E68,0),'autogamesystems':(0x572CB8,1),'scene-cache-initialized':(0x503F1D,1),'scene-cache-rebuild':(0x503F1C,1),'modelsounds-cache-initialized':(0x4F03C5,1),'modelsounds-cache-rebuild':(0x4F03C4,1),'game-stats':(0x572194,0),'optional-overlay':(0x5721CC,0),'optional-object':(0x54B888,0)}),
'client':('6535f13e3c5d8f0205b5d198a3124d3b99971404de30c3fdacaf0f8728e1841d',0x24000000,0x240FE0E0,1220,'14d81449866220aaef1f5f906b577179ea107df78a424a364c715261adbb35db',{
'globalvars':(0x2FA458,0),'engine':(0x33F684,0),'cvar':(0x33F690,0),'material':(0x33F69C,0),'hardware-config':(0x33F6A4,0),'emitter':(0x33F6E4,0),'optional-stub':(0x33F6A0,0),'textmode':(0x33F6FC,1)})}
def source_check():
 root=Path(__file__).resolve().parents[2]
 c=(root/'pc/windows_x86_proxy/src/init_witness_phase1828.c').read_text(encoding='utf-8')
 h=(root/'pc/windows_x86_proxy/src/init_witness_phase1828.h').read_text(encoding='utf-8')
 t=(root/'pc/windows_x86_proxy/tests/test_native_init_witness_phase1828.c').read_text(encoding='utf-8')
 run=(root/'pc/windows_x86_proxy/Invoke-OwnerSiNStartupTrace.ps1').read_text(encoding='utf-8')
 owner=(root/'pc/windows_x86_proxy/Invoke-OwnerSiNHybridBootPhase1831.ps1').read_text(encoding='utf-8')
 for role,(_,_,_,_,_,fields) in ORIGINAL.items():
  for name,(rva,onebyte) in fields.items():
   witness=f'{{0x{rva:X}u,"{role}-init-state-{name}",{onebyte}}}'
   if witness not in c:raise ValueError('source RVA missing '+witness)
 required=('retail_source_authenticated','sin_phase1831_after_original_init(0)','sin_phase1831_after_original_init(1)','if(!g_witness.retail_source_authenticated ||','sin_page_allows((const void*)va,len,0)','return byte!=0u?1u:0u;','return dword!=0u?1u:0u;','sin_full_original_sha256(original,server_role)')
 for s in required:
  if s not in c:raise ValueError('source SHA/read-only guard missing '+s)
 for s in ('sin_phase1831_test_source_flag(',):
  if s not in h or s not in t:raise ValueError('native source helper/test absent '+s)
 for s in ('ORIGINAL_INIT_SOURCE_STATE','ORIGINAL_INIT_BOTH_OBSERVED','ORIGINAL_ENGINE_MODULES_OBSERVED'):
  if s not in run:raise ValueError('owner real Windows boot evidence missing '+s)
 for s in ('if (-not $DisposableTestCopyConfirmed)','-Action Check','-Action Install','-Action Restore','Invoke-OwnerSiNStartupTrace.ps1','InitWitness','ObserveEngineModules','UseGameInfoFromGameBin','SteamAppId','GameInfo.txt','-game'):
  if s not in owner:raise ValueError('owner verified boot/restore prerequisite missing '+s)
 if owner.index('-Action Check')>owner.index('-Action Install'):raise ValueError('stage happened before original SHA preflight')
 for banned in ('WriteProcessMemory(', 'CreateRemoteThread(', 'DebugActiveProcess(', 'TerminateProcess('):
  if banned in c:raise ValueError('remote original process modifications prohibited '+banned)
 return True
def audit(raw,role):
 sha,base,method,n,digest,fields=ORIGINAL[role]
 if hashlib.sha256(raw).hexdigest()!=sha:raise ValueError('whole original '+role+' DLL SHA256 mismatch')
 p=PE(raw)
 if p.base!=base or hashlib.sha256(p.read(method,n)).hexdigest()!=digest:raise ValueError('original source Init mismatch')
 pe=struct.unpack_from('<I',raw,0x3c)[0]
 if raw[pe:pe+4]!=b'PE\x00\x00':raise ValueError('non PE')
 opt=pe+24
 if struct.unpack_from('<H',raw,opt)[0]!=0x10b:raise ValueError('not PE32')
 image=struct.unpack_from('<I',raw,opt+0x38)[0]
 for name,(rva,onebyte) in fields.items():
  if rva+(1 if onebyte else 4)>image:raise ValueError('source RVA outside image '+name)
 return {'complete_original_SHA':True,'post_init_status_witness_count':len(fields),'real_owner_init_observed':False,'independent_windows_recomp_boot_proven':False}
def self_test():
 assert source_check()
 assert len(ORIGINAL['server'][-1])==15 and len(ORIGINAL['client'][-1])==8
 for role in ORIGINAL:
  try:audit(b'MZ'+bytes(256),role)
  except ValueError as exc:assert 'whole original' in str(exc)
  else:raise AssertionError('counterfeit original '+role+' accepted')
 print('PASS Phase1831 source-only original SHA post-Init observer: 15 server+8 client RVAs, owner copy opt-in, read only status 0/1/2, counterfeit refusal')
if __name__=='__main__':
 ap=argparse.ArgumentParser();ap.add_argument('--self-test',action='store_true');ap.add_argument('--client',type=Path);ap.add_argument('--server',type=Path);args=ap.parse_args()
 if not args.self_test and (not args.client or not args.server):ap.error('--self-test or --client and --server owner-original DLLs')
 if args.self_test:self_test()
 if args.client and args.server:
  source_check();print('PASS Phase1831 private original source:',{'client':audit(args.client.read_bytes(),'client'),'server':audit(args.server.read_bytes(),'server')})
