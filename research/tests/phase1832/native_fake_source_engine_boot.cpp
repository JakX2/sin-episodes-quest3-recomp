// Phase1832: an independently compiled ORIGINAL-FREE synthetic
// Windows Source 2006 engine process actually dynamically loads
// native client.dll/server.dll created from our production proxies,
// calls their CreateInterface, then ACTUALLY CALLS VClient011 Init
// (3 x86 native stack args) and ServerGameDLL003 Init (4 x86 args).
//
// Both synthetic owner-original sibling DLLs provide 48 and 31
// source-shaped native x86 function pointers and TRUE/FALSE Init.
// Public CI proves the real DLL-loader/proxy/factory/virtual-call
// mechanics without requiring proprietary executable or game data.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

#if !defined(_M_IX86) && !defined(__i386__)
#error Source 2006 GameDLL virtual Init test must be Win32 x86
#endif
namespace {
using Factory=void* (__cdecl*)(const char*,int*);
using GetCount=std::uint32_t (__cdecl*)();
using SetResult=void (__cdecl*)(std::uint32_t);
using ClientInit=int (__thiscall*)(
    void*,void*,void*,void*);
using ServerInit=unsigned char (__thiscall*)(
    void*,void*,void*,void*,void*);
using OtherSlot=unsigned (__thiscall*)(void*);
struct LoadedRole {
    HMODULE proxy=nullptr;
    HMODULE fake=nullptr;
    void* originalInterface=nullptr;
    void** nativeVtable=nullptr;
    GetCount initCalls=nullptr;
    GetCount initArgsMatched=nullptr;
    GetCount otherCalls=nullptr;
    GetCount factoryNameObserved=nullptr;
    SetResult setReturn=nullptr;
};
bool Verify(bool value,const char* context) {
    if(!value)std::fprintf(stderr,
        "FAIL Phase1832 native engine-to-game DLL smoke: %s\n",context);
    return value;
}
template<class Method>
Method Slot(void** table,std::size_t index) {
    Method method=nullptr;
    static_assert(sizeof(method)==sizeof(void*));
    std::memcpy(&method,&table[index],sizeof(method));
    return method;
}
template<class Method>
Method Export(HMODULE module,const char* name) {
    Method method=nullptr;
    const auto ptr=GetProcAddress(module,name);
    static_assert(sizeof(method)==sizeof(ptr));
    std::memcpy(&method,&ptr,sizeof(method));
    return method;
}
bool LoadRole(LoadedRole& role,bool server) {
    role.proxy=LoadLibraryW(server?L"server.dll":L"client.dll");
    if(!Verify(role.proxy!=nullptr,"production game-named proxy DLL failed LoadLibrary"))
        return false;
    const auto factory=Export<Factory>(role.proxy,"CreateInterface");
    if(!Verify(factory!=nullptr,"compiled real proxy lacks CreateInterface"))
        return false;
    int badStatus=-1;
    const void* missing=factory("__SiN_Phase1832_NotAnInterface__",&badStatus);
    if(!Verify(missing==nullptr && badStatus==1,
               "proxy incorrectly exposed a non-original interface"))
        return false;
    int status=-1;
    role.originalInterface=factory(
        server?"ServerGameDLL003":"VClient011",&status);
    if(!Verify(role.originalInterface && status==0,
               "proxy failed to resolve actual original-named singleton"))
        return false;
    role.fake=GetModuleHandleW(server?
        L"sin_original_server.dll":L"sin_original_client.dll");
    if(!Verify(role.fake!=nullptr,
               "independently built original-free sibling DLL not loaded"))
        return false;
    role.initCalls=Export<GetCount>(role.fake,
        "SinPhase1832OriginalInitCallCount");
    role.initArgsMatched=Export<GetCount>(role.fake,
        "SinPhase1832OriginalInitArgumentMatches");
    role.otherCalls=Export<GetCount>(role.fake,
        "SinPhase1832OriginalOtherSlotCalls");
    role.factoryNameObserved=Export<GetCount>(role.fake,
        "SinPhase1832OriginalFakeFactoryObserved");
    role.setReturn=Export<SetResult>(role.fake,
        "SinPhase1832OriginalSetInitReturn");
    if(!Verify(role.initCalls&&role.initArgsMatched&&
               role.otherCalls&&role.factoryNameObserved&&role.setReturn,
               "synthetic original fixture introspection exports unavailable"))
        return false;
    if(!Verify(role.factoryNameObserved()==1u,
               "original fake CreateInterface never saw exact Source version"))
        return false;
    std::memcpy(&role.nativeVtable,role.originalInterface,
                sizeof(role.nativeVtable));
    if(!Verify(role.nativeVtable!=nullptr &&
               role.nativeVtable[0]!=nullptr &&
               role.nativeVtable[1]!=nullptr,
               "returned native original singleton has invalid vtable"))
        return false;
    // The real production SHA256 gate MUST reject this obviously
    // NON-RETAIL test DLL and leave the FAKE object's native
    // vtable pointer unchanged. Witness never fakes an original
    // SHA-pass or claims this is actual retail initialization.
    const auto factoryAgain=Export<Factory>(role.proxy,"CreateInterface");
    int same=1;
    const auto repeat=factoryAgain(
        server?"ServerGameDLL003":"VClient011",&same);
    void** after=nullptr;
    std::memcpy(&after,repeat,sizeof(after));
    if(!Verify(repeat==role.originalInterface && same==0 &&
               after==role.nativeVtable,
               "original SHA gate incorrectly changed fake game's vptr"))
        return false;
    return true;
}
bool CheckClient(LoadedRole& client) {
    const auto init=Slot<ClientInit>(client.nativeVtable,0u);
    const auto other=Slot<OtherSlot>(client.nativeVtable,1u);
    const auto engine=reinterpret_cast<void*>(0x11100000u);
    const auto second=reinterpret_cast<void*>(0x22200000u);
    const auto globals=reinterpret_cast<void*>(0x44400000u);
    client.setReturn(1u);
    const auto good=init(client.originalInterface,engine,second,globals);
    if(!Verify(good==1 && client.initCalls()==1u &&
               client.initArgsMatched()==1u,
               "engine-called actual Win32 client proxy Init TRUE/3 args mismatch"))
        return false;
    if(!Verify(other(client.originalInterface)==42u &&
               client.otherCalls()==1u,
               "client non-Init virtual slot1 was not original"))
        return false;
    client.setReturn(0u);
    const auto fail=init(client.originalInterface,engine,second,globals);
    if(!Verify(fail==0 && client.initCalls()==2u &&
               client.initArgsMatched()==2u,
               "native client original Init FALSE did not propagate"))
        return false;
    return true;
}
bool CheckServer(LoadedRole& server) {
    const auto init=Slot<ServerInit>(server.nativeVtable,0u);
    const auto other=Slot<OtherSlot>(server.nativeVtable,1u);
    const auto engine=reinterpret_cast<void*>(0x11100000u);
    const auto second=reinterpret_cast<void*>(0x22200000u);
    const auto filesystem=reinterpret_cast<void*>(0x33300000u);
    const auto globals=reinterpret_cast<void*>(0x44400000u);
    server.setReturn(1u);
    const auto good=init(server.originalInterface,
                         engine,second,filesystem,globals);
    if(!Verify(good==1u && server.initCalls()==1u &&
               server.initArgsMatched()==1u,
               "engine-called actual Win32 server proxy Init TRUE/4 args mismatch"))
        return false;
    if(!Verify(other(server.originalInterface)==42u &&
               server.otherCalls()==1u,
               "server non-Init virtual slot1 was not original"))
        return false;
    server.setReturn(0u);
    const auto fail=init(server.originalInterface,
                         engine,second,filesystem,globals);
    if(!Verify(fail==0u && server.initCalls()==2u &&
               server.initArgsMatched()==2u,
               "native server original Init FALSE did not propagate"))
        return false;
    const char* exports[]={
        "?Detonate@CGrenadeHomer@@UAEXXZ",
        "?Detonate@CGrenadePathfollower@@UAEXXZ",
        "?Detonate@CGrenadeSpitMutant@@UAEXXZ",
        "?Detonate@CGrenadeSpitPoison@@UAEXXZ"};
    for(const auto* name:exports)
        if(!Verify(GetProcAddress(server.proxy,name)!=nullptr,
                   "original server decorated grenade export forwarder missing"))
            return false;
    return true;
}
} // namespace
int main() {
    // This actual proxy opt-in MUST NOT accept the fake non-retail
    // game DLL SHA256. The fake engine still tests real forwarding.
    SetEnvironmentVariableA("SIN_PC_INIT_WITNESS","1");
    SetEnvironmentVariableA("SIN_PC_PROXY_TRACE_FILE","0");
    LoadedRole client{},server{};
    if(!LoadRole(client,false))return 1;
    if(!LoadRole(server,true))return 2;
    if(!CheckClient(client))return 3;
    if(!CheckServer(server))return 4;
    // Turn the optional witness off in the same process, and
    // verify both actual production proxies still provide the
    // exact fake original singleton and unmodified method slots.
    SetEnvironmentVariableA("SIN_PC_INIT_WITNESS","0");
    LoadedRole* roles[]={&client,&server};
    for(auto* r:roles) {
        const auto factory=Export<Factory>(r->proxy,"CreateInterface");
        int status=-1;
        const void* original=factory(r==&client?
            "VClient011":"ServerGameDLL003",&status);
        void** table=nullptr;
        std::memcpy(&table,original,sizeof(table));
        if(!Verify(status==0 && original==r->originalInterface &&
                   table==r->nativeVtable,
                   "turning off SHA-pinned witness altered default DLL forwarding"))
            return 5;
    }
    // Unload original-free compiled proxies, check original
    // stack-independent test process cleanup. No game code bundled.
    if(!Verify(FreeLibrary(server.proxy)!=0 && FreeLibrary(client.proxy)!=0,
               "original-free dynamically loaded proxy FreeLibrary failed"))
        return 6;
    std::puts("PASS Phase1832 actual native PE32 i386 client.dll/server.dll dynamically loaded by synthetic engine, both game-named CreateInterfaces + original-sibling vtable Init 3/4 args TRUE and FALSE, slot1 unchanged, four decorated server grenade forwards, SHA rejects fakes, zero original game DLLs");
    return 0;
}
