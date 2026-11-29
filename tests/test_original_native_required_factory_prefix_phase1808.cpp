// Phase1808: actual synthetic native 32-bit Windows interface factory
// execution across the entire Phase658-authenticated 16+21 required
// query prefix. Original game PE32 DLLs are NEVER executed.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "sin_compat/original_native_required_factory_prefix_phase1808.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
namespace abi=sin_compat::original_native_required_factory_prefix_phase1808;
namespace init=sin_compat::original_module_init_phase658;
struct Call final {std::string name;init::Factory provenance;bool nullCode=false;};
namespace {
std::vector<Call> calls;
std::size_t failAt=static_cast<std::size_t>(-1);
std::uint32_t token=0x2006u;
}
static void* ReturnQuery(const char* name,std::int32_t* code,
                         init::Factory provenance) {
    assert(name && name[0]);
    const auto index=calls.size();
    calls.push_back({name,provenance,code==nullptr});
    if(code)*code=0;
    return index==failAt?nullptr:&token;
}
static void* __cdecl Engine(const char* name,std::int32_t* code) {
    return ReturnQuery(name,code,init::Factory::Engine);
}
static void* __cdecl Filesystem(const char* name,std::int32_t* code) {
    return ReturnQuery(name,code,init::Factory::FileSystem);
}
template <typename Fn>
static Fn Export(FARPROC original) noexcept {
    static_assert(sizeof(Fn)==sizeof(original));
    Fn output=nullptr;
    std::memcpy(&output,&original,sizeof(output));
    return output;
}
template <typename Fn>
static Fn Slot(const void* instance,std::size_t slot) noexcept {
    static_assert(sizeof(Fn)==sizeof(void*));
    const std::uintptr_t* table=nullptr;
    std::memcpy(&table,instance,sizeof(table));
    assert(table);
    const auto word=table[slot];
    Fn output=nullptr;
    std::memcpy(&output,&word,sizeof(output));
    return output;
}
static void CheckTrace(init::Role role,std::size_t expected) {
    const auto source=init::original_manifest(role);
    assert(expected<=source.count);
    assert(calls.size()==expected);
    for(std::size_t i=0u;i<calls.size();++i) {
        assert(calls[i].name==source.queries[i].name);
        assert(calls[i].provenance==source.queries[i].factory);
        assert(calls[i].nullCode);
    }
}
static void CheckHostGlobalScratch(init::Role role,std::size_t failing) {
    const auto source=init::original_manifest(role);
    calls.clear();failAt=failing;
    const auto result=abi::RunRequiredQueries(
        role,&Engine,&Filesystem,&token);
    const auto attempts=failing<source.count?failing+1u:source.count;
    assert(result.attempted==attempts && calls.size()==attempts);
    const auto complete=failing>=source.count;
    assert(result.complete==complete);
    assert(result.required_complete==(complete?source.count:failing));
    assert(result.clientStoredGlobalsEarly==(role==init::Role::Client));
    if(role==init::Role::Client) {
        assert(result.clientGlobalsBeforeQueries.original_va==
               init::kClientGlobalsVA);
        assert(result.clientGlobalsBeforeQueries.value_token==
               abi::NativeToken(&token));
    } else {
        assert(result.clientGlobalsBeforeQueries.original_va==0u);
        assert(result.clientGlobalsBeforeQueries.value_token==0u);
    }
    for(std::size_t i=0u;i<attempts;++i) {
        assert(result.stores[i].original_va==source.queries[i].target_global_va);
        const auto expectedToken=i==failing?0u:abi::NativeToken(&token);
        assert(result.stores[i].value_token==expectedToken);
    }
    CheckTrace(role,attempts);
}
int main(int argc,char** argv) {
    assert(argc==3 && argv[1] && argv[2]);
    HMODULE clientDll=LoadLibraryA(argv[1]);
    HMODULE serverDll=LoadLibraryA(argv[2]);
    assert(clientDll && serverDll);
    const auto clientRaw=GetProcAddress(clientDll,"CreateInterface");
    const auto serverRaw=GetProcAddress(serverDll,"CreateInterface");
    assert(clientRaw && serverRaw);
    const auto createClient=Export<abi::CreateInterfaceFn>(clientRaw);
    const auto createServer=Export<abi::CreateInterfaceFn>(serverRaw);
    std::int32_t result=-1;
    auto* client=createClient(abi::kClientInterface,&result);
    assert(client && result==0);
    result=-1;
    auto* server=createServer(abi::kServerInterface,&result);
    assert(server && result==0);
    result=-1;
    assert(!createClient(abi::kServerInterface,&result) && result==1);
    result=-1;
    assert(!createServer(abi::kClientInterface,&result) && result==1);
    const auto clientInit=Slot<abi::ClientInitFn>(client,0u);
    const auto serverInit=Slot<abi::ServerInitFn>(server,0u);
    assert(clientInit && serverInit);
    // Native x86 THISCALL uses 3 stack words client, 4 server.
    calls.clear();failAt=static_cast<std::size_t>(-1);
    assert(clientInit(client,&Engine,&token,&token)==0);
    CheckTrace(init::Role::Client,21u);
    calls.clear();
    assert(!serverInit(server,&Engine,&token,&Filesystem,&token));
    CheckTrace(init::Role::Server,16u);
    assert(init::original_manifest(init::Role::Client).count==21u &&
           init::original_manifest(init::Role::Server).count==16u);
    // The source server requests VFileSystem012 through the distinct
    // THIRD factory. The source client requests through ENGINE.
    assert(init::original_manifest(init::Role::Server).queries[10u].factory==
           init::Factory::FileSystem);
    assert(init::original_manifest(init::Role::Client).queries[16u].factory==
           init::Factory::Engine);
    // The original prefixes stop immediately after writing a failed
    // query result. Test first, middle and last missing interfaces.
    for(const std::size_t failing:{0u,10u,20u}) {
        calls.clear();failAt=failing;
        assert(clientInit(client,&Engine,&token,&token)==0);
        CheckTrace(init::Role::Client,failing+1u);
    }
    for(const std::size_t failing:{0u,10u,15u}) {
        calls.clear();failAt=failing;
        assert(!serverInit(server,&Engine,&token,&Filesystem,&token));
        CheckTrace(init::Role::Server,failing+1u);
    }
    CheckHostGlobalScratch(init::Role::Client,0u);
    CheckHostGlobalScratch(init::Role::Client,10u);
    CheckHostGlobalScratch(init::Role::Client,20u);
    CheckHostGlobalScratch(init::Role::Client,21u);
    CheckHostGlobalScratch(init::Role::Server,0u);
    CheckHostGlobalScratch(init::Role::Server,10u);
    CheckHostGlobalScratch(init::Role::Server,15u);
    CheckHostGlobalScratch(init::Role::Server,16u);
    // Host-only refusal; missing globals or factory must not invoke
    // any further source-shaped native callbacks.
    calls.clear();failAt=static_cast<std::size_t>(-1);
    assert(clientInit(client,nullptr,&token,&token)==0);
    assert(clientInit(client,&Engine,&token,nullptr)==0);
    assert(!serverInit(server,&Engine,&token,nullptr,&token));
    assert(!serverInit(server,&Engine,&token,&Filesystem,nullptr));
    assert(calls.empty());
    // Ensure verified Phase1806 message vtable positions did not move.
    abi::NativeBfRead reader{{1u,2u,3u,4u,5u,6u}};
    const auto dispatch=Slot<abi::ClientDispatchFn>(
        client,abi::kClientDispatchSlot);
    assert(dispatch(client,abi::kSyntheticDDId,&reader));
    const auto getInfo=Slot<abi::ServerMessageInfoFn>(
        server,abi::kServerMessageInfoSlot);
    char name[256]{};
    std::int32_t declared=0;
    assert(getInfo(server,abi::kSyntheticDDId,name,256,&declared));
    assert(std::strcmp(name,abi::kDDName)==0 && declared==-1);
    assert(FreeLibrary(serverDll)!=0 && FreeLibrary(clientDll)!=0);
    assert(!abi::CanPublishRetailModules());
    std::puts("PASS Phase1808 Win32 DLL Init native x86 16+21 source-required factory calls, distinct filesystem provenance, missing-first/mid/last, source host globals, retail OFF");
}
