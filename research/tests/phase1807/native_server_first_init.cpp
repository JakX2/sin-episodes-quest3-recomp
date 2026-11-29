// Test-only Win32 x86 server interface. NOT a game replacement DLL.
#include "sin_compat/original_native_init_first_prefix_phase1807.hpp"
namespace abi=sin_compat::original_native_init_first_prefix_phase1807;
namespace {abi::ServerStartupSmoke singleton;}
extern "C" void* __cdecl CreateInterface(const char* name,
                                         std::int32_t* code) noexcept {
    const bool match=name&&std::strcmp(name,abi::kServerInterface)==0;
    if(code)*code=match?0:1;
    return match?static_cast<void*>(&singleton):nullptr;
}
