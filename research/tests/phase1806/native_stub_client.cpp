// Intentionally synthetic x86 Windows DLL. DO NOT install as client.dll.
// Only exports CreateInterface("VClient011"); all methods except the
// checked +0x84 DispatchUserMessage test are UNSUPPORTED.
#include "sin_compat/original_native_win32_message_vtables_phase1806.hpp"
namespace abi=sin_compat::original_native_win32_message_vtables_phase1806;
namespace { abi::ClientOnlySmoke singleton; }
extern "C" void* __cdecl CreateInterface(const char* name,
                                         std::int32_t* returnCode) noexcept {
    const bool found=name && std::strcmp(name,"VClient011")==0;
    if(returnCode)*returnCode=found?0:1;
    return found?static_cast<void*>(&singleton):nullptr;
}
