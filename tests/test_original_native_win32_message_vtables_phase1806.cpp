// Phase1806: actual Windows native x86 LoadLibrary/GetProcAddress
// with two SYNTHETIC source-shaped game module stubs. The original
// engine and original owner DLLs are NEVER loaded or executed.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "sin_compat/original_native_win32_message_vtables_phase1806.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
namespace abi=sin_compat::original_native_win32_message_vtables_phase1806;

template <class Fn>
static Fn ReadFunctionPointer(FARPROC original) noexcept {
    static_assert(sizeof(Fn)==sizeof(original));
    Fn f=nullptr;
    std::memcpy(&f,&original,sizeof(f));
    return f;
}
template <class Fn>
static Fn ReadVtableSlot(const void* interfaceObject,std::size_t index) noexcept {
    static_assert(sizeof(Fn)==sizeof(void*));
    const std::uintptr_t* table=nullptr;
    std::memcpy(&table,interfaceObject,sizeof(table));
    assert(table!=nullptr);
    const auto value=table[index];
    Fn f=nullptr;
    std::memcpy(&f,&value,sizeof(f));
    return f;
}
int main(int argc,char** argv) {
    assert(argc==3 && argv[1] && argv[2]);
    HMODULE clientDll=LoadLibraryA(argv[1]);
    assert(clientDll!=nullptr);
    HMODULE serverDll=LoadLibraryA(argv[2]);
    assert(serverDll!=nullptr);

    const auto clientRaw=GetProcAddress(clientDll,"CreateInterface");
    const auto serverRaw=GetProcAddress(serverDll,"CreateInterface");
    assert(clientRaw!=nullptr && serverRaw!=nullptr);
    // Exact original 2006 PE32 module export spelling is undecorated
    // "CreateInterface"; CDECL argument and return-code semantics.
    const auto clientFactory=ReadFunctionPointer<abi::InterfaceFactory>(clientRaw);
    const auto serverFactory=ReadFunctionPointer<abi::InterfaceFactory>(serverRaw);
    assert(clientFactory && serverFactory);
    std::int32_t result=-7;
    void* client=clientFactory("VClient011",&result);
    assert(result==0 && client!=nullptr);
    result=-7;
    assert(clientFactory("VClient011x",&result)==nullptr && result==1);
    result=-7;
    assert(clientFactory("vclient011",&result)==nullptr && result==1);
    result=-7;
    assert(clientFactory("ServerGameDLL003",&result)==nullptr && result==1);
    assert(clientFactory("VClient011",nullptr)==client);
    result=-7;
    void* server=serverFactory("ServerGameDLL003",&result);
    assert(result==0 && server!=nullptr);
    result=-7;
    assert(serverFactory("ServerGameDLL004",&result)==nullptr && result==1);
    result=-7;
    assert(serverFactory("VClient011",&result)==nullptr && result==1);
    assert(serverFactory("ServerGameDLL003",nullptr)==server);

    // Distinct independently compiled native x86 vtables. We call
    // ONLY the two original-source-verified method positions. All
    // other virtual slots in the stub DLLs are unsupported.
    const auto clientDispatch=ReadVtableSlot<abi::NativeClientDispatch>(
        client,abi::kClientDispatchVtableOffset/4u);
    const auto serverGetInfo=ReadVtableSlot<abi::NativeServerMessageInfo>(
        server,abi::kServerGetInfoVtableOffset/4u);
    assert(clientDispatch && serverGetInfo);
    abi::NativeBfReadImage reader{{0x12345678u,0x0u,0x22222222u,
                                    0x33333333u,0x44444444u,0x55555555u}};
    const auto originalReader=reader;
    assert(clientDispatch(client,abi::kSyntheticDDId,&reader));
    assert(!clientDispatch(client,abi::kSyntheticDDId+1,&reader));
    assert(!clientDispatch(client,abi::kSyntheticDDId,nullptr));
    assert(std::memcmp(&reader,&originalReader,sizeof(reader))==0);
    std::int32_t declared=777;
    char name[256]{};
    assert(serverGetInfo(server,abi::kSyntheticDDId,name,
                         static_cast<std::int32_t>(sizeof(name)),&declared));
    assert(std::strcmp(name,abi::kDDName)==0 && declared==-1);
    declared=777;std::memset(name,0x5a,sizeof(name));
    assert(!serverGetInfo(server,abi::kSyntheticDDId+1,name,
                          static_cast<std::int32_t>(sizeof(name)),&declared));
    assert(declared==777 && name[0]=='Z');
    assert(!serverGetInfo(server,abi::kSyntheticDDId,name,4,&declared));
    assert(!serverGetInfo(server,abi::kSyntheticDDId,name,256,nullptr));
    assert(declared==777 && name[0]=='Z');

    assert(FreeLibrary(serverDll)!=0);
    assert(FreeLibrary(clientDll)!=0);
    assert(!abi::CanPublishRetailModules());
    std::puts("PASS Phase1806 native x86 Windows LoadLibrary: both synthetic CreateInterface exports and exact client+0x84/server+0x70 virtual calls, retail OFF");
}
