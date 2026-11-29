// Phase1807 actual Win32 LoadLibrary original-first-Init prefix ABI smoke.
// ONLY synthetic DLLs are loaded. Both original tails remain unimplemented.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "sin_compat/original_native_init_first_prefix_phase1807.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
namespace abi=sin_compat::original_native_init_first_prefix_phase1807;
namespace {
std::size_t engineFactoryCalls=0u;
std::size_t fileFactoryCalls=0u;
std::size_t clientFirstCalls=0u;
std::size_t serverFirstCalls=0u;
std::uint32_t token=0x1234ABCDu;
}
static void* __cdecl EngineFactory(const char* requested,
                                   std::int32_t* code) {
    ++engineFactoryCalls;
    assert(requested!=nullptr);
    if(std::strcmp(requested,abi::kClientFirstQuery)==0)
        ++clientFirstCalls;
    else if(std::strcmp(requested,abi::kServerFirstQuery)==0)
        ++serverFirstCalls;
    else assert(false && "unexpected source engine factory query");
    if(code)*code=0;
    return &token;
}
static void* __cdecl FileSystemFactory(const char*,
                                       std::int32_t*) {
    ++fileFactoryCalls;
    return &token;
}
template <typename Fn>
static Fn FromFARPROC(FARPROC original) noexcept {
    static_assert(sizeof(Fn)==sizeof(original));
    Fn output=nullptr;
    std::memcpy(&output,&original,sizeof(output));
    return output;
}
template <typename Fn>
static Fn VtableCall(const void* instance,std::size_t slot) noexcept {
    static_assert(sizeof(Fn)==sizeof(void*));
    const std::uintptr_t* table=nullptr;
    std::memcpy(&table,instance,sizeof(table));
    assert(table!=nullptr);
    Fn fn=nullptr;const auto ptr=table[slot];
    std::memcpy(&fn,&ptr,sizeof(fn));
    return fn;
}
int main(int argc,char** argv) {
    assert(argc==3 && argv[1] && argv[2]);
    HMODULE clientDll=LoadLibraryA(argv[1]);
    HMODULE serverDll=LoadLibraryA(argv[2]);
    assert(clientDll && serverDll);
    const auto clientRaw=GetProcAddress(clientDll,"CreateInterface");
    const auto serverRaw=GetProcAddress(serverDll,"CreateInterface");
    assert(clientRaw && serverRaw);
    const auto createClient=FromFARPROC<abi::CreateInterfaceFn>(clientRaw);
    const auto createServer=FromFARPROC<abi::CreateInterfaceFn>(serverRaw);
    std::int32_t status=-2;
    void* client=createClient(abi::kClientInterface,&status);
    assert(client && status==0);
    status=-2;
    void* server=createServer(abi::kServerInterface,&status);
    assert(server && status==0);
    status=-2;
    assert(createClient(abi::kServerInterface,&status)==nullptr && status==1);
    status=-2;
    assert(createServer(abi::kClientInterface,&status)==nullptr && status==1);
    const auto clientInit=VtableCall<abi::ClientInitFn>(client,0u);
    const auto serverInit=VtableCall<abi::ServerInitFn>(server,0u);
    assert(clientInit && serverInit);
    // Original x86 client first Init argument is the engine factory;
    // third stack argument is globalvars. Original client failure
    // returns native EAX=0, RET 12. Host has no real engine state.
    assert(clientInit(client,&EngineFactory,&token,&token)==0);
    assert(engineFactoryCalls==1u && clientFirstCalls==1u &&
           serverFirstCalls==0u && fileFactoryCalls==0u);
    // Original server Init first stack argument is engineFactory,
    // THIRD argument is a distinct filesystem factory, and fourth
    // argument globalvars. Original failure AL=0, RET 16.
    assert(!serverInit(server,&EngineFactory,&token,
                       &FileSystemFactory,&token));
    assert(engineFactoryCalls==2u && serverFirstCalls==1u &&
           clientFirstCalls==1u && fileFactoryCalls==0u);
    // Defensive host refusal: original sources do not necessarily
    // guard a missing factory/global, but the synthetic native DLLs do.
    assert(clientInit(client,nullptr,&token,&token)==0);
    assert(!serverInit(server,&EngineFactory,&token,nullptr,&token));
    assert(!serverInit(server,&EngineFactory,&token,
                       &FileSystemFactory,nullptr));
    assert(engineFactoryCalls==2u && fileFactoryCalls==0u);
    // Our real Win32 CALL/RET preserved a stable caller stack across
    // consecutive native THISCALL dispatches with 3 and 4 DWORD args.
    abi::NativeBfRead reader{{1u,2u,3u,4u,5u,6u}};
    const auto clientDispatch=VtableCall<abi::ClientDispatchFn>(
        client,abi::kClientDispatchSlot);
    assert(clientDispatch(client,abi::kSyntheticDDId,&reader));
    assert(!clientDispatch(client,abi::kSyntheticDDId+1,&reader));
    const auto getInfo=VtableCall<abi::ServerGetInfoFn>(
        server,abi::kServerUserMessageInfoSlot);
    char name[256]{};
    std::int32_t length=0;
    assert(getInfo(server,abi::kSyntheticDDId,name,
                   static_cast<std::int32_t>(sizeof(name)),&length));
    assert(std::strcmp(name,abi::kDDName)==0 && length==-1);
    assert(FreeLibrary(serverDll)!=0);
    assert(FreeLibrary(clientDll)!=0);
    assert(!abi::CanPublishRetailModules());
    std::puts("PASS Phase1807 native Win32 slot0 original Init thiscall 3/4 arguments, first required engine factories, fail-closed tails; +0x84/+0x70 preserved");
}
