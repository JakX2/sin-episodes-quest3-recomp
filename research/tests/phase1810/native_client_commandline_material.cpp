// Source-shaped but SYNTHETIC-only native x86 Windows client DLL.
// Do not install as client.dll in the original game.
#include "sin_compat/original_native_client_material_gate_phase1810.hpp"
namespace abi=sin_compat::original_native_client_material_gate_phase1810;
namespace {abi::ClientMaterialSmoke singleton;}
extern "C" void* __cdecl CreateInterface(const char* name,
                                         std::int32_t* code) noexcept {
    const bool match=name&&std::strcmp(name,abi::kClientInterface)==0;
    if(code)*code=match?0:1;
    return match?static_cast<void*>(&singleton):nullptr;
}
extern "C" bool __cdecl SinPhase1810ReadTrace(abi::Trace* result) noexcept {
    if(!result)return false;
    *result=abi::LastTrace();
    return true;
}
extern "C" bool __cdecl SinPhase1810ConfigureCommandLine(
    abi::CommandLineFactory factory) noexcept {
    abi::SyntheticCommandLineHook()=factory;
    return factory!=nullptr;
}
