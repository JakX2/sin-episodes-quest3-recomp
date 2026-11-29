// Deliberately non-retail, fail-closed native x86 test DLL.
#include "sin_compat/original_native_required_factory_prefix_phase1808.hpp"
namespace abi=sin_compat::original_native_required_factory_prefix_phase1808;
namespace {abi::ClientPrefixSmoke singleton;}
extern "C" void* __cdecl CreateInterface(const char* name,
                                         std::int32_t* code) noexcept {
    const bool match=name&&std::strcmp(name,abi::kClientInterface)==0;
    if(code)*code=match?0:1;
    return match?static_cast<void*>(&singleton):nullptr;
}
