// Synthetic ONLY Win32 x86 client DLL for original source-shaped ABI.
#include "sin_compat/original_native_emitter_gate_phase1809.hpp"
namespace abi=sin_compat::original_native_emitter_gate_phase1809;
namespace {abi::ClientEmitterSmoke singleton;}
extern "C" void* __cdecl CreateInterface(const char* name,
                                         std::int32_t* code) noexcept {
    const bool match=name&&std::strcmp(name,abi::kClientInterface)==0;
    if(code)*code=match?0:1;
    return match?static_cast<void*>(&singleton):nullptr;
}
extern "C" bool __cdecl SinPhase1809ReadTrace(abi::GateReport* out) noexcept {
    if(!out)return false;
    *out=abi::LastClientReport();
    return true;
}
