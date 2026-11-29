// Phase1689: LoadLibrary the ACTUAL independently built production
// client.dll and exercise real exported CreateInterface, authentic
// 21-query VClient011.Init, opt-in VClientPrediction001 and
// original-layout VClientEntityList003 secondary +0x10014.
// All real nine MSVC x86 virtual slots are invoked with actual
// ESP cleanup; no original game DLL, entity, map or asset is used.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include "server_console_object_abi.h"
#include "native_original_client_entitylist_empty_factory.h"
#if defined(SIN_PHASE1754_TEST_DESCRIPTOR)
#include "native_original_client_class_descriptor_phase1754.h"
#endif
#if defined(SIN_PHASE1755_TEST_METADATA)
#include "native_original_client_world_recvtable_metadata_phase1755.h"
#endif
#if defined(SIN_PHASE1756_TEST_RECVPROPS)
#include "native_original_client_world_recvprops_phase1756.h"
#endif
#if defined(SIN_PHASE1758_TEST_BASEENTITY)
#include "native_original_client_baseentity_recvtable_phase1758.h"
#endif
#if defined(SIN_PHASE1759_TEST_NESTED)
#include "native_original_client_baseentity_nested_tables_phase1759.h"
#endif
#if defined(SIN_PHASE1760_TEST_LEAVES)
#include "native_original_client_nested_leaf_proxies_phase1760.h"
#endif
#if defined(SIN_PHASE1761_TEST_COLLISION)
#include "native_original_client_collision_change_phase1761.h"
#endif
#if defined(SIN_PHASE1762_TEST_SOLIDFLAGS)
#include "native_original_client_collision_solidflags_phase1762.h"
#endif
#if defined(SIN_PHASE1763_TEST_SOLID)
#include "native_original_client_collision_solid_phase1763.h"
#endif
#if defined(SIN_PHASE1764_TEST_BOUNDS)
#include "native_original_client_collision_bounds_phase1764.h"
#endif
#if defined(SIN_PHASE1765_TEST_DEFAULTS)
#include "sin_compat/original_client_baseentity_default_int_phase1765.hpp"
#include "native_original_client_baseentity_default_int_phase1765.h"
#endif
#if defined(SIN_PHASE1766_TEST_SIMTIME)
#include "native_original_client_baseentity_simtime_phase1766.h"
#endif
#if defined(SIN_PHASE1767_TEST_EFFECTS)
#include "native_original_client_baseentity_effects_phase1767.h"
#endif
#if defined(SIN_PHASE1768_TEST_EVERYTICK)
#include "native_original_client_baseentity_everytick_phase1768.h"
#endif
#if defined(SIN_PHASE1769_TEST_MOVE)
#include "native_original_client_baseentity_move_phase1769.h"
#endif
#if defined(SIN_PHASE1770_TEST_HANDLES)
#include "native_original_client_baseentity_handle_receive_phase1770.h"
#endif
#if defined(SIN_PHASE1747_TEST_SPATIAL)
#include "sin_compat/original_client_world_native32_spatial_phase1745.hpp"
#endif
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

#if !defined(_MSC_VER) || !defined(_M_IX86)
#error Phase1689 native MSVC x86 only
#endif

namespace api=sin_independent::native_original_client_entitylist_factory;
namespace ca=sin_independent::console_abi;
namespace {
using Factory=void* (__cdecl *)(const char*,int*);
constexpr const char* kExpectedFactoryOrder[]={
 "VEngineClient012","VEngineModel012","VEngineEffects001",
 "VEngineCvar002","EngineTraceClient003","VEngineRenderView011",
 "VDebugOverlay003","VMaterialSystem076","VEngineCache001",
 "VModelInfoClient003","VEngineVGui001",
 "VEngineClientStringTable001","SpatialPartition001",
 "VEngineShadowMgr002","StaticPropMgrClient004",
 "IEngineSoundClient003","VFileSystem012","VEngineRandom001",
 "VENGINE_GAMEUIFUNCS_VERSION004","GAMEEVENTSMANAGER002",
 "VSoundEmitter001"
};
constexpr std::size_t kExpectedQueries=
    sizeof(kExpectedFactoryOrder)/sizeof(kExpectedFactoryOrder[0]);
int fail(int n,const char* why) {
    std::fprintf(stderr,
      "FAIL Phase1689 actual client entity-list factory #%d: %s\n",n,why);
    return n;
}
struct FakeCvar {
    virtual void __thiscall Register(void*) noexcept {}
    virtual const char* __thiscall CommandLine(
       const char*) noexcept {return nullptr;}
    virtual void* __thiscall FindMutable(
       const char*) noexcept {return nullptr;}
    virtual const void* __thiscall FindConst(
       const char* name) const noexcept {
       return name && std::strcmp(name,"cl_predict")==0?
           static_cast<const void*>(predict):nullptr;
    }
    virtual void* __thiscall GetCommands() noexcept {return nullptr;}
    ca::Variable* predict=nullptr;
};
FakeCvar g_cvar{};
#if defined(SIN_PHASE1747_TEST_SPATIAL)
namespace source_spatial=
    sin_compat::original_client_world_native32_spatial_phase1745;
source_spatial::FixturePartition g_fixtureSpatial{nullptr};
bool g_fixtureSpatialEnabled=false;
#endif
ca::Variable g_predict{};
std::uint32_t g_ignoredFactory=0u;
unsigned g_factoryCalls=0u;
unsigned g_factoryErrors=0u;
unsigned g_physicsQueries=0u;
void* __cdecl appFactory(const char* name,int* status) {
    if(g_factoryCalls>=kExpectedQueries || !name || status ||
       std::strcmp(name,kExpectedFactoryOrder[g_factoryCalls])!=0)
        ++g_factoryErrors;
    ++g_factoryCalls;
    if(name && std::strcmp(name,"VEngineCvar002")==0)
        return &g_cvar;
#if defined(SIN_PHASE1747_TEST_SPATIAL)
    if(g_fixtureSpatialEnabled && name &&
       std::strcmp(name,"SpatialPartition001")==0)
        return &g_fixtureSpatial;
#endif
    return &g_ignoredFactory;
}
void* __cdecl physicsFactory(const char*,int*) {
    ++g_physicsQueries;
    return nullptr;
}
bool env(const char* key,const char* value) {
    return SetEnvironmentVariableA(key,value)!=0;
}
bool session(bool entity) {
    return env("SIN_INDEPENDENT_TRACE_SESSION",
               "0123456789abcdef0123456789abcdef") &&
           env("SIN_INDEPENDENT_TRACE_FILE","1") &&
           env("SIN_INDEPENDENT_CLIENT_SOUND_PROBE","0") &&
           env("SIN_INDEPENDENT_CLIENT_PREDICTION_FACTORY_PROBE","1") &&
           env("SIN_INDEPENDENT_CLIENT_PREDICTION_CVAR_REGISTER_PROBE","0") &&
           env("SIN_INDEPENDENT_CLIENT_ENTITYLIST_FACTORY_PROBE",
               entity?"1":"0");
}
bool owned(HMODULE module,const void* pointer) {
    HMODULE out=nullptr;
    return pointer && GetModuleHandleExA(
      GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|
      GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
      reinterpret_cast<LPCSTR>(pointer),&out) && out==module;
}
bool invoke_init(void* object,void* fn,int expected) {
    std::uintptr_t before=0u,after=0u;
    int actual=-1;
    std::uint32_t inventedGlobals=0x5E11DAB1u;
    void* globals=&inventedGlobals;
    Factory app=&appFactory,physics=&physicsFactory;
    __asm {
        mov before,esp
        push globals
        push physics
        push app
        mov ecx,object
        mov eax,fn
        call eax
        mov actual,eax
        mov after,esp
    }
    return before==after && actual==expected;
}
bool invoke_void(void* owner,void* fn) {
    std::uintptr_t before=0u,after=0u;
    __asm {
        mov before,esp
        mov ecx,owner
        mov eax,fn
        call eax
        mov after,esp
    }
    return before==after;
}
bool invoke_int(void* owner,void* fn,int expected) {
    std::uintptr_t before=0u,after=0u;
    int result=0;
    __asm {
        mov before,esp
        mov ecx,owner
        mov eax,fn
        call eax
        mov result,eax
        mov after,esp
    }
    return before==after && result==expected;
}
bool invoke_one(void* owner,void* fn,std::uint32_t arg,
                std::uintptr_t expected) {
    std::uintptr_t before=0u,after=0u;
    std::uintptr_t result=0x12345678u;
    __asm {
        mov before,esp
        push arg
        mov ecx,owner
        mov eax,fn
        call eax
        mov result,eax
        mov after,esp
    }
    return before==after && result==expected;
}
bool invoke_one_void(void* owner,void* fn,std::uint32_t arg) {
    std::uintptr_t before=0u,after=0u;
    __asm {
        mov before,esp
        push arg
        mov ecx,owner
        mov eax,fn
        call eax
        mov after,esp
    }
    return before==after;
}
bool invoke_two_void(void* owner,void* fn,void* entity,
                     std::uint32_t handle) {
    std::uintptr_t before=0u,after=0u;
    __asm {
        mov before,esp
        push handle
        push entity
        mov ecx,owner
        mov eax,fn
        call eax
        mov after,esp
    }
    return before==after;
}
bool invoke_cdecl_three(void* fn,const void* sourceData,
                        void* entity,void* target) {
    std::uintptr_t before=0u,after=0u;
    __asm {
        mov before,esp
        push target
        push entity
        push sourceData
        mov eax,fn
        call eax
        add esp,12
        mov after,esp
    }
    return before==after;
}
bool invoke_two_return(void* owner,void* fn,std::uint32_t first,
                       std::uint32_t second,std::uint32_t expected) {
    std::uintptr_t before=0u,after=0u,result=0u;
    __asm {
        mov before,esp
        push second
        push first
        mov ecx,owner
        mov eax,fn
        call eax
        mov result,eax
        mov after,esp
    }
    return before==after && result==expected;
}
bool invoke_noarg_ptr(void* owner,void* fn,std::uintptr_t expected) {
    std::uintptr_t before=0u,after=0u,result=0u;
    __asm {
        mov before,esp
        mov ecx,owner
        mov eax,fn
        call eax
        mov result,eax
        mov after,esp
    }
    return before==after && result==expected;
}
bool init_production(const char* path,HMODULE& module,
                     Factory& create,void*& client,
                     void**& clientVtable) {
    module=LoadLibraryA(path);
    if(!module)return false;
    const auto exported=GetProcAddress(module,"CreateInterface");
    if(!owned(module,reinterpret_cast<void*>(exported)))
        return false;
    create=reinterpret_cast<Factory>(exported);
    int status=-1;
    client=create("VClient011",&status);
    if(!client || status!=0)return false;
    clientVtable=*reinterpret_cast<void***>(client);
    return clientVtable && owned(module,clientVtable[0]) &&
           owned(module,clientVtable[1]);
}
bool run_guard_child(const char* path) {
    if(!session(true))return false;
    g_predict.CreateVariable(
      "cl_predict","1",0x200,nullptr,false,0,false,0,nullptr);
    if(!g_predict.string)return false;
    g_cvar.predict=&g_predict;
    HMODULE module=nullptr;
    Factory create=nullptr;
    void* client=nullptr;
    void** clientVtable=nullptr;
    if(!init_production(path,module,create,client,clientVtable))
        return false;
    g_factoryCalls=g_factoryErrors=g_physicsQueries=0u;
    if(!invoke_init(client,clientVtable[0],1) ||
       g_factoryErrors || g_factoryCalls!=kExpectedQueries)
        return false;
    void* secondary=create(api::kInterfaceName,nullptr);
    if(!secondary)return false;
    const auto parent=reinterpret_cast<std::uintptr_t>(secondary)-
                      api::kOriginalSecondaryOffset;
    auto** primarySlots=*reinterpret_cast<void***>(parent);
    if(!primarySlots || !owned(module,primarySlots[0]))
        return false;
    // An attempted ORIGINAL primary registration must refuse
    // through the production fatal callback, not invent live
    // C_BaseEntity state or silently return.
    void* someSyntheticEntity=&g_predict;
    std::uint32_t serialHandle=2u;
    __asm {
        push serialHandle
        push someSyntheticEntity
        mov ecx,parent
        mov eax,primarySlots
        call dword ptr[eax]
    }
    return false; // fail if prohibited parent registration returns
}
bool check_guard_in_child(const char* dll) {
    char executable[MAX_PATH]{};
    if(!GetModuleFileNameA(nullptr,executable,MAX_PATH))return false;
    std::string command="\"";
    command+=executable;
    command+="\" \"";
    command+=dll;
    command+="\" --guard";
    STARTUPINFOA startup{};
    startup.cb=sizeof(startup);
    PROCESS_INFORMATION process{};
    if(!CreateProcessA(nullptr,command.data(),nullptr,nullptr,FALSE,
                       CREATE_NO_WINDOW,nullptr,nullptr,
                       &startup,&process))
        return false;
    const DWORD waited=WaitForSingleObject(process.hProcess,30000u);
    DWORD code=0u;
    const bool success=waited==WAIT_OBJECT_0 &&
        GetExitCodeProcess(process.hProcess,&code) &&
        code==0x53494E45u;
    if(waited==WAIT_TIMEOUT)TerminateProcess(process.hProcess,1u);
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return success;
}
std::uint32_t read32(const void* ptr,unsigned offset) {
    std::uint32_t out=0u;
    std::memcpy(&out,static_cast<const std::uint8_t*>(ptr)+offset,
                sizeof(out));
    return out;
}
} // namespace

int main(int argc,char** argv) {
    if(argc!=2 && argc!=3)
        return fail(1,"expected real independent client DLL path");
    if(argc==3 && std::strcmp(argv[2],"--guard")==0)
        return run_guard_child(argv[1])?
            fail(2,"primary registration unexpectedly returned"):
            fail(3,"guard-mode could not create actual DLL instance");
    // All inherited test flags are off before first negotiation.
    if(!env("SIN_INDEPENDENT_TRACE_SESSION",nullptr) ||
       !env("SIN_INDEPENDENT_TRACE_FILE","0") ||
       !env("SIN_INDEPENDENT_CLIENT_ENTITYLIST_FACTORY_PROBE","0") ||
       !env("SIN_INDEPENDENT_CLIENT_PREDICTION_FACTORY_PROBE","0") ||
       !env("SIN_INDEPENDENT_CLIENT_PREDICTION_CVAR_REGISTER_PROBE","0") ||
       !env("SIN_INDEPENDENT_CLIENT_SOUND_PROBE","0"))
        return fail(4,"cannot reset inherited session flags");
#if defined(SIN_PHASE1747_TEST_SPATIAL)
    if(argc==3 &&
       (std::strcmp(argv[2],"--fixture-spatial-phase1747")==0 ||
        std::strcmp(argv[2],"--fixture-refhandle-phase1748")==0 ||
        std::strcmp(argv[2],"--fixture-world-getters-phase1749")==0 ||
        std::strcmp(argv[2],"--fixture-manager-phase1750")==0 ||
        std::strcmp(argv[2],"--fixture-render-list-phase1751")==0 ||
        std::strcmp(argv[2],"--fixture-render-growth-phase1752")==0 ||
        std::strcmp(argv[2],"--fixture-class-creator-phase1753")==0 ||
        std::strcmp(argv[2],"--fixture-class-descriptor-phase1754")==0 ||
        std::strcmp(argv[2],"--fixture-recvtable-metadata-phase1755")==0 ||
        std::strcmp(argv[2],"--fixture-recvprops-phase1756")==0 ||
        std::strcmp(argv[2],"--fixture-baseentity-phase1758")==0 ||
        std::strcmp(argv[2],"--fixture-baseentity-nested-phase1759")==0 ||
        std::strcmp(argv[2],"--fixture-nested-leaves-phase1760")==0 ||
        std::strcmp(argv[2],"--fixture-collision-change-phase1761")==0 ||
        std::strcmp(argv[2],"--fixture-solidflags-phase1762")==0 ||
        std::strcmp(argv[2],"--fixture-solid-phase1763")==0 ||
        std::strcmp(argv[2],"--fixture-bounds-phase1764")==0 ||
        std::strcmp(argv[2],"--fixture-baseentity-defaults-phase1765")==0 ||
        std::strcmp(argv[2],"--fixture-simtime-phase1766")==0 ||
        std::strcmp(argv[2],"--fixture-effects-phase1767")==0 ||
        std::strcmp(argv[2],"--fixture-everytick-phase1768")==0 ||
        std::strcmp(argv[2],"--fixture-move-phase1769")==0 ||
        std::strcmp(argv[2],"--fixture-handles-phase1770")==0))
        g_fixtureSpatialEnabled=true;
#endif
    HMODULE module=nullptr;
    Factory create=nullptr;
    void* client=nullptr;
    void** clientVtable=nullptr;
    if(!init_production(argv[1],module,create,client,clientVtable))
        return fail(5,"load actual independent client.dll / VClient011");
    int status=-1;
    if(create(api::kInterfaceName,&status)||status!=1)
        return fail(6,"default factory must refuse incomplete entity list");
    if(!env("SIN_INDEPENDENT_CLIENT_ENTITYLIST_FACTORY_PROBE","1"))
        return fail(7,"cannot enable entitylist without prediction session");
    status=-1;
    if(create(api::kInterfaceName,&status)||status!=1)
        return fail(8,"gating requires prediction & verified prior Init");
    if(!session(false))return fail(9,"configure owner prediction");
    status=-1;
    if(create(api::kInterfaceName,&status)||status!=1)
        return fail(10,"ungated entity factory must remain refused");
    g_predict.CreateVariable(
      "cl_predict","1",0x200,nullptr,false,0,false,0,nullptr);
    if(!g_predict.string ||
       g_predict.parent!=&g_predict ||
       g_predict.integer!=1)
        return fail(11,"original-guided host-owned ConVar view");
    g_cvar.predict=&g_predict;
    g_factoryCalls=g_factoryErrors=g_physicsQueries=0u;
    if(!invoke_init(client,clientVtable[0],1) ||
       g_factoryErrors || g_factoryCalls!=kExpectedQueries ||
       g_physicsQueries)
        return fail(12,"original 21 client factory requests and prediction Init");
    if(!create("VClientPrediction001",nullptr))
        return fail(13,"prediction must remain available when entity probe off");
    status=-1;
    if(create(api::kInterfaceName,&status)||status!=1)
        return fail(14,"entitylist remains refused without separate opt-in");
    if(!session(true))return fail(15,"configure entity secondary factory session");
    status=-1;
    if(create(api::kInterfaceName,&status)||status!=1)
        return fail(16,"cannot publish entity list without reentering owner Init");
    g_factoryCalls=g_factoryErrors=g_physicsQueries=0u;
    if(!invoke_init(client,clientVtable[0],1) ||
       g_factoryErrors || g_factoryCalls!=kExpectedQueries ||
       g_physicsQueries)
        return fail(17,"authentic 21 factory requests with entitylist opt-in");
    status=-1;
    void* secondary=create(api::kInterfaceName,&status);
    if(!secondary || status!=0 ||
       create(api::kInterfaceName,nullptr)!=secondary)
        return fail(18,"stable secondary CreateInterface identity");
    auto** slots=*reinterpret_cast<void***>(secondary);
    if(!slots || !owned(module,slots))
        return fail(19,"source secondary vptr must be in actual client.dll");
    for(unsigned i=0u;i<api::kSecondaryVirtualCount;++i)
        if(!slots[i] || !owned(module,slots[i]))
            return fail(20,"nine original secondary PE32 vtable slots owned");
    const auto sub=reinterpret_cast<std::uintptr_t>(secondary);
    const auto base=sub-api::kOriginalSecondaryOffset;
    auto** parentSlots=*reinterpret_cast<void***>(base);
    if(!parentSlots || !owned(module,parentSlots))
        return fail(21,"source +0x10014 secondary vs primary vfptr");
    for(unsigned i=0u;i<api::kParentVirtualCount;++i)
        if(!parentSlots[i] || !owned(module,parentSlots[i]))
            return fail(22,"source three native parent vtable slots owned");
    // Source offsets on the EXACT real replacement object.
    if(read32(secondary,0x04u)!=0u ||
       read32(secondary,0x08u)!=0u ||
       read32(secondary,0x0Cu)!=0u ||
       read32(secondary,0x10u)!=0xFFFFFFFFu ||
       read32(secondary,0x14u)!=0u ||
       read32(secondary,0x14u+8u*4095u)!=0u ||
       read32(reinterpret_cast<void*>(base),4u)!=0u)
        return fail(23,"original entitylist secondary offsets / empty state");
    // Retail base constructor 0x24127E80 initializes the
    // raw+8 and raw+12 intrusive links to each own raw record.
    // The host serial remains safely deterministic (0), not
    // a fabricated original vstdlib RandomInt sample.
    const std::uintptr_t firstRaw=base+api::kOriginalRawOffset;
    const std::uintptr_t lastRaw=firstRaw+
        (api::kRawCount-1u)*api::kOriginalRawStride;
    if(read32(reinterpret_cast<void*>(base),
              api::kOriginalRawOffset+8u)!=firstRaw ||
       read32(reinterpret_cast<void*>(base),
              api::kOriginalRawOffset+12u)!=firstRaw ||
       read32(reinterpret_cast<void*>(base),
              api::kOriginalRawOffset+
              (api::kRawCount-1u)*api::kOriginalRawStride+8u)!=lastRaw ||
       read32(reinterpret_cast<void*>(base),
              api::kOriginalRawOffset+
              (api::kRawCount-1u)*api::kOriginalRawStride+12u)!=lastRaw)
        return fail(36,"original 4096 raw records must begin self-linked");

    // Phase1746: the ACTUAL client module is built twice from slot0.cpp.
    // The ordinary client.dll stays EMPTY-only/fatal on all primary
    // register/remove calls. Only this fixture-only DLL contains a
    // trusted locally owned sentinel and host-side serial registry.
    const bool phase1746Fixture=argc==3 &&
        std::strcmp(argv[2],"--fixture-live-phase1746")==0;
#if defined(SIN_PHASE1770_TEST_HANDLES)
    const bool phase1770Fixture=argc==3 &&
        std::strcmp(argv[2],"--fixture-handles-phase1770")==0;
#else
    const bool phase1770Fixture=false;
#endif
#if defined(SIN_PHASE1769_TEST_MOVE)
    const bool phase1769Fixture=phase1770Fixture ||
        (argc==3 &&
        std::strcmp(argv[2],"--fixture-move-phase1769")==0);
#else
    const bool phase1769Fixture=false;
#endif
#if defined(SIN_PHASE1768_TEST_EVERYTICK)
    const bool phase1768Fixture=phase1769Fixture ||
        (argc==3 &&
        std::strcmp(argv[2],"--fixture-everytick-phase1768")==0);
#else
    const bool phase1768Fixture=false;
#endif
#if defined(SIN_PHASE1767_TEST_EFFECTS)
    const bool phase1767Fixture=phase1768Fixture ||
        (argc==3 &&
        std::strcmp(argv[2],"--fixture-effects-phase1767")==0);
#else
    const bool phase1767Fixture=false;
#endif
#if defined(SIN_PHASE1766_TEST_SIMTIME)
    const bool phase1766Fixture=phase1767Fixture ||
        (argc==3 &&
        std::strcmp(argv[2],"--fixture-simtime-phase1766")==0);
#else
    const bool phase1766Fixture=false;
#endif
#if defined(SIN_PHASE1765_TEST_DEFAULTS)
    const bool phase1765Fixture=phase1766Fixture ||
        (argc==3 &&
        std::strcmp(argv[2],"--fixture-baseentity-defaults-phase1765")==0);
#else
    const bool phase1765Fixture=false;
#endif
#if defined(SIN_PHASE1764_TEST_BOUNDS)
    const bool phase1764Fixture=phase1765Fixture ||
        (argc==3 &&
        std::strcmp(argv[2],"--fixture-bounds-phase1764")==0);
#else
    const bool phase1764Fixture=false;
#endif
#if defined(SIN_PHASE1763_TEST_SOLID)
    const bool phase1763Fixture=phase1764Fixture ||
        (argc==3 &&
        std::strcmp(argv[2],"--fixture-solid-phase1763")==0);
#else
    const bool phase1763Fixture=false;
#endif
#if defined(SIN_PHASE1762_TEST_SOLIDFLAGS)
    const bool phase1762Fixture=phase1763Fixture ||
        (argc==3 &&
        std::strcmp(argv[2],"--fixture-solidflags-phase1762")==0);
#else
    const bool phase1762Fixture=false;
#endif
#if defined(SIN_PHASE1761_TEST_COLLISION)
    const bool phase1761Fixture=phase1762Fixture ||
        (argc==3 &&
        std::strcmp(argv[2],"--fixture-collision-change-phase1761")==0);
#else
    const bool phase1761Fixture=false;
#endif
#if defined(SIN_PHASE1760_TEST_LEAVES)
    const bool phase1760Fixture=phase1761Fixture ||
        (argc==3 &&
        std::strcmp(argv[2],"--fixture-nested-leaves-phase1760")==0);
#else
    const bool phase1760Fixture=false;
#endif
#if defined(SIN_PHASE1759_TEST_NESTED)
    const bool phase1759Fixture=phase1760Fixture ||
        (argc==3 &&
        std::strcmp(argv[2],"--fixture-baseentity-nested-phase1759")==0);
#else
    const bool phase1759Fixture=false;
#endif
#if defined(SIN_PHASE1758_TEST_BASEENTITY)
    const bool phase1758Fixture=phase1759Fixture ||
        (argc==3 &&
        std::strcmp(argv[2],"--fixture-baseentity-phase1758")==0);
#else
    const bool phase1758Fixture=false;
#endif
#if defined(SIN_PHASE1756_TEST_RECVPROPS)
    const bool phase1756Fixture=phase1758Fixture ||
        (argc==3 &&
        std::strcmp(argv[2],"--fixture-recvprops-phase1756")==0);
#else
    const bool phase1756Fixture=false;
#endif
#if defined(SIN_PHASE1755_TEST_METADATA)
    const bool phase1755Fixture=phase1756Fixture ||
        (argc==3 &&
        std::strcmp(argv[2],"--fixture-recvtable-metadata-phase1755")==0);
#else
    const bool phase1755Fixture=false;
#endif
#if defined(SIN_PHASE1754_TEST_DESCRIPTOR)
    const bool phase1754Fixture=phase1755Fixture ||
        (argc==3 &&
        std::strcmp(argv[2],"--fixture-class-descriptor-phase1754")==0);
#else
    const bool phase1754Fixture=false;
#endif
#if defined(SIN_PHASE1753_TEST_CREATOR)
    const bool phase1753Fixture=phase1754Fixture ||
        (argc==3 &&
        std::strcmp(argv[2],"--fixture-class-creator-phase1753")==0);
#else
    const bool phase1753Fixture=false;
#endif
#if defined(SIN_PHASE1748_TEST_HANDLE)
#if defined(SIN_PHASE1749_TEST_WORLD_GETTERS)
#if defined(SIN_PHASE1750_TEST_MANAGER)
#if defined(SIN_PHASE1751_TEST_RENDER)
#if defined(SIN_PHASE1752_TEST_GROWTH)
    const bool phase1752Fixture=phase1753Fixture ||
        (argc==3 &&
        std::strcmp(argv[2],"--fixture-render-growth-phase1752")==0);
#else
    const bool phase1752Fixture=false;
#endif
    const bool phase1751Fixture=phase1752Fixture ||
        (argc==3 &&
        std::strcmp(argv[2],"--fixture-render-list-phase1751")==0);
#else
    const bool phase1752Fixture=false;
    const bool phase1751Fixture=false;
#endif
    const bool phase1750Fixture=phase1751Fixture ||
        (argc==3 &&
        std::strcmp(argv[2],"--fixture-manager-phase1750")==0);
#else
    const bool phase1752Fixture=false;
    const bool phase1751Fixture=false;
    const bool phase1750Fixture=false;
#endif
    const bool phase1749Fixture=phase1750Fixture ||
        (argc==3 &&
        std::strcmp(argv[2],"--fixture-world-getters-phase1749")==0);
#else
    const bool phase1752Fixture=false;
    const bool phase1751Fixture=false;
    const bool phase1750Fixture=false;
    const bool phase1749Fixture=false;
#endif
    const bool phase1748Fixture=phase1749Fixture ||
        (argc==3 &&
        std::strcmp(argv[2],"--fixture-refhandle-phase1748")==0);
#else
    const bool phase1752Fixture=false;
    const bool phase1751Fixture=false;
    const bool phase1750Fixture=false;
    const bool phase1749Fixture=false;
    const bool phase1748Fixture=false;
#endif
#if defined(SIN_PHASE1747_TEST_SPATIAL)
    const bool phase1747Fixture=phase1748Fixture ||
        (argc==3 &&
        std::strcmp(argv[2],"--fixture-spatial-phase1747")==0);
#else
    const bool phase1747Fixture=false;
#endif
    if(phase1746Fixture || phase1747Fixture) {
        using SourceToken=void*(__cdecl *)() noexcept;
        const auto tokenFn=GetProcAddress(
            module,"SiNTestGetNativeEntityTokenPhase1746");
        if(!tokenFn || !owned(module,reinterpret_cast<const void*>(tokenFn)))
            return fail(37,"fixture-only trusted entity token export missing");
        auto token=reinterpret_cast<SourceToken>(tokenFn);
        void* const fixtureEntity=token();
        if(!fixtureEntity)return fail(38,"fixture token before native entity binding");
        // This synthetic entity is now the genuine Phase1744 native
        // CWorld 1200-byte owner with four module-owned vtables. No
        // guessed retail entity/vtable methods are published to engine.
        auto** worldPrimary=*reinterpret_cast<void***>(fixtureEntity);
        auto* const worldSub=static_cast<std::uint8_t*>(fixtureEntity)+4u;
        auto** worldSecondary=*reinterpret_cast<void***>(worldSub);
        if(!worldPrimary || !worldSecondary ||
           !owned(module,worldPrimary[17u]) ||
           !owned(module,worldSecondary[0u]) ||
           !invoke_noarg_ptr(worldSub,worldSecondary[0u],
                             reinterpret_cast<std::uintptr_t>(fixtureEntity)))
            return fail(48,"real module-owned native CWorld source ABI and this adjustment");
#if defined(SIN_PHASE1747_TEST_SPATIAL)
        if(phase1747Fixture) {
            // g_fixtureSpatial came from the ACTUAL 13th VClient011
            // appFactory request. The test only now binds its trusted
            // owner, after client.dll exposed the independent CWorld.
            g_fixtureSpatial.SetExpectedOwner(fixtureEntity);
            using RoundTrip=std::uint32_t(__cdecl *)() noexcept;
            const auto api=GetProcAddress(
                module,"SiNTestRunSpatialFactoryRoundTripPhase1747");
            if(!api || !owned(module,reinterpret_cast<const void*>(api)))
                return fail(50,"source spatial host handoff export missing");
            auto run=reinterpret_cast<RoundTrip>(api);
            const auto result=run();
            if(result!=0x137u || g_fixtureSpatial.Created()!=1u ||
               g_fixtureSpatial.Destroyed()!=1u ||
               g_fixtureSpatial.LastDestroyed()!=0x137u ||
               run()!=0u)
                return fail(51,"real engineFactory spatial native roundtrip not one-shot");
            std::uint16_t observed=0u;
            std::memcpy(&observed,
                static_cast<const std::uint8_t*>(fixtureEntity)+0x192u,
                sizeof(observed));
            if(observed!=source_spatial::kInvalid)
                return fail(52,"CWorld original spatial handle must return to FFFF");
        }
#endif
#if defined(SIN_PHASE1749_TEST_WORLD_GETTERS)
        if(phase1749Fixture) {
            // Source 573B CWorld ctor at 0x240CCE8E initializes
            // packed ref handle +0xB4 to FFFFFFFF before client
            // entity-list registration, not to allocator zero.
            if(read32(fixtureEntity,0xB4u)!=api::kInvalidEhandle)
                return fail(61,"original CWorld ctor initial handle must be FFFFFFFF");
            // Source 2006 PE32 CWorld primary vtable 3..8 correspond
            // exactly to 0x24054EE0, 0x24054EF0, 0x24054F00,
            // 0x24054F10, 0x24054F20, 0x24054F30. These methods
            // only return source object/subobject pointers; no original
            // engine IClientRenderable/Networkable virtuals may run.
            constexpr unsigned indices[]={3u,4u,5u,6u,7u,8u};
            constexpr std::uintptr_t deltas[]={0x16Cu,8u,4u,0u,0u,12u};
            for(unsigned k=0u;k<6u;++k) {
                if(!owned(module,worldPrimary[indices[k]]) ||
                   !invoke_noarg_ptr(
                       fixtureEntity,worldPrimary[indices[k]],
                       reinterpret_cast<std::uintptr_t>(fixtureEntity)+deltas[k]))
                    return fail(60,"source six CWorld getter native vtable routes or ABI");
            }
        }
#endif
#if defined(SIN_PHASE1748_TEST_HANDLE)
        if(phase1748Fixture) {
            // Complete original CWorld primary vtable+4 (15B RET4)
            // and +8 (7B RET0), both executed by MSVC x86 module.
            if(!owned(module,worldPrimary[1u]) ||
               !owned(module,worldPrimary[2u]) ||
               !invoke_noarg_ptr(fixtureEntity,worldPrimary[2u],
                   reinterpret_cast<std::uintptr_t>(fixtureEntity)+0xB4u))
                return fail(54,"native original Set/GetRefEHandle source slots");
            std::uint32_t probe=0x5E11DAB1u;
            if(!invoke_one_void(fixtureEntity,worldPrimary[1u],
                   reinterpret_cast<std::uintptr_t>(&probe)) ||
               read32(fixtureEntity,0xB4u)!=probe)
                return fail(55,"original 15B SetRefEHandle RET4 +0xB4 write");
            probe=api::kInvalidEhandle;
            if(!invoke_one_void(fixtureEntity,worldPrimary[1u],
                   reinterpret_cast<std::uintptr_t>(&probe)) ||
               read32(fixtureEntity,0xB4u)!=probe)
                return fail(56,"original source SetRefEHandle FFFF reset");
        }
#endif
#if defined(SIN_PHASE1750_TEST_MANAGER)
        if(phase1750Fixture) {
            // The original PE32 CClientEntityList primary vfptr methods
            // are OnAddEntity/OnRemoveEntity callbacks, NOT the core
            // CBaseEntityList insert/remove entrypoints. This test
            // stages the base 4096x16 record separately, then invokes
            // real native MSVC x86 parent virtual slots at the correct
            // source-relative point.
            using Stage=std::uint32_t(__cdecl *)(std::uint32_t) noexcept;
            const auto beginRaw=GetProcAddress(
                module,"SiNTestBeginBaseInsertPhase1750");
            const auto prepRaw=GetProcAddress(
                module,"SiNTestPrepareBaseRemovePhase1750");
            const auto finishRaw=GetProcAddress(
                module,"SiNTestFinalizeBaseRemovePhase1750");
            if(!beginRaw || !prepRaw || !finishRaw ||
               !owned(module,reinterpret_cast<const void*>(beginRaw)) ||
               !owned(module,reinterpret_cast<const void*>(prepRaw)) ||
               !owned(module,reinterpret_cast<const void*>(finishRaw)))
                return fail(62,"phase1750 base-list separate fixture exports absent");
            auto begin=reinterpret_cast<Stage>(beginRaw);
            auto prepare=reinterpret_cast<Stage>(prepRaw);
            auto finalize=reinterpret_cast<Stage>(finishRaw);
#if defined(SIN_PHASE1753_TEST_CREATOR)
            if(phase1753Fixture) {
                // Source 40B CWorld ClientClass creator original:
                // CDECL (first,second) -> global singleton ->
                // native thiscall world primary byte+0x94, RET8 ->
                // host-authorized singleton+8 IClientNetworkable pointer.
                // Fails closed until the still-unported engine
                // initializer supplies a nonzero completion witness.
                using Creator=void*(__cdecl *)(std::uint32_t,std::uint32_t) noexcept;
                using SetGate=std::uint32_t(__cdecl *)(std::uint32_t) noexcept;
                using Read=std::uint32_t(__cdecl *)(std::uint32_t) noexcept;
                const auto pCreate=GetProcAddress(
                    module,"SiNTestCallWorldClientClassCreatorPhase1753");
                const auto pGate=GetProcAddress(
                    module,"SiNTestSetHostClientClassGatePhase1753");
                const auto pRead=GetProcAddress(
                    module,"SiNTestReadClientClassWitnessPhase1753");
                if(!pCreate || !pGate || !pRead ||
                   !owned(module,reinterpret_cast<const void*>(pCreate)) ||
                   !owned(module,reinterpret_cast<const void*>(pGate)) ||
                   !owned(module,reinterpret_cast<const void*>(pRead)) ||
                   !owned(module,worldPrimary[0x94u/4u]))
                    return fail(80,"native source ClientClass callback in actual PE32 DLL");
                const auto createWorld=reinterpret_cast<Creator>(pCreate);
                Creator selectedCreateWorld=createWorld;
#if defined(SIN_PHASE1754_TEST_DESCRIPTOR)
                if(phase1754Fixture) {
                    namespace desc=
                        sin_independent::native_original_client_class_descriptor_phase1754;
                    using DescGetter=const desc::ClientClassRecord*(__cdecl *)() noexcept;
                    const auto pDescriptor=GetProcAddress(
                        module,"SiNTestGetClientClassDescriptorPhase1754");
                    if(!pDescriptor ||
                       !owned(module,reinterpret_cast<const void*>(pDescriptor)))
                        return fail(86,"source ClientClass descriptor getter export missing");
                    auto getter=reinterpret_cast<DescGetter>(pDescriptor);
                    const auto* const record=getter();
                    if(!record || getter()!=record ||
                       !owned(module,record) ||
                       !record->create ||
                       !owned(module,reinterpret_cast<const void*>(record->create)) ||
                       record->create!=createWorld ||
                       record->createEvent!=nullptr ||
                       !record->networkName ||
                       !owned(module,record->networkName) ||
                       std::strcmp(record->networkName,"CWorld")!=0 ||
                       record->recvTable!=nullptr ||
                       record->next!=nullptr || record->classId!=0 ||
                       sizeof(*record)!=24u)
                        return fail(87,"authentic 24B CWorld ClientClass fields or safe null RecvTable");
                    // Source CWorld IClientNetworkable lives at
                    // owner+8, and tertiary vfptr+8 is the exact
                    // original 6B 0x240FC970 GetClientClass getter.
                    auto* const networkable=
                        static_cast<std::uint8_t*>(fixtureEntity)+8u;
                    auto** third=*reinterpret_cast<void***>(networkable);
                    if(!third || !owned(module,third) ||
                       !owned(module,third[2u]) ||
                       !invoke_noarg_ptr(networkable,third[2u],
                           reinterpret_cast<std::uintptr_t>(record)))
                        return fail(88,"source CWorld+8 networkable GetClientClass native RET0");
#if defined(SIN_PHASE1755_TEST_METADATA)
                    if(phase1755Fixture) {
                        namespace meta=sin_independent::
                            native_original_client_world_recvtable_metadata_phase1755;
                        using GetMeta=const meta::InertTableMetadata*(__cdecl *)() noexcept;
                        const auto pMeta=GetProcAddress(
                            module,"SiNTestGetWorldRecvTableMetadataPhase1755");
                        if(!pMeta || !owned(module,reinterpret_cast<const void*>(pMeta)))
                            return fail(89,"original DT_World native metadata fixture missing");
                        auto getMeta=reinterpret_cast<GetMeta>(pMeta);
                        const auto* const table=getMeta();
                        if(!table || getMeta()!=table || !owned(module,table) ||
                           table->count!=9u ||
                           table->sourceTableVA!=0x2433F3FCu ||
                           table->sourcePropArrayVA!=0x2433F454u ||
                           !table->fields || !owned(module,table->fields) ||
                           !table->tableName || !owned(module,table->tableName) ||
                           std::strcmp(table->tableName,"DT_World")!=0 ||
                           record->recvTable!=nullptr)
                            return fail(90,"source CWorld RecvTable metadata root or safe unported RecvTable");
                        constexpr const char* names[9]{
                            "baseclass","m_flWaveHeight","m_WorldMins",
                            "m_WorldMaxs","m_bStartDark",
                            "m_flMaxOccludeeArea","m_flMinOccluderArea",
                            "m_flMaxPropScreenSpaceWidth",
                            "m_flMinPropScreenSpaceWidth"};
                        constexpr std::uint32_t fields[9]{
                            0xFFFFFFFFu,0x480u,0x484u,0x490u,0x49Cu,
                            0x4A0u,0x4A4u,0x4ACu,0x4A8u};
                        for(std::size_t k=0u;k<9u;++k) {
                            const auto& prop=table->fields[k];
                            if(!prop.name || !owned(module,prop.name) ||
                               std::strcmp(prop.name,names[k])!=0 ||
                               prop.ownerFieldOffset!=fields[k] ||
                               prop.originalRecvPropVA!=0x2433F454u+60u*k ||
                               (k!=0u && prop.ownerFieldOffset>=1200u))
                                return fail(91,"source nine 60B RecvProp names or field offsets");
                        }
                    }
#endif
#if defined(SIN_PHASE1756_TEST_RECVPROPS)
                    if(phase1756Fixture) {
                        namespace rx=sin_independent::
                            native_original_client_world_recvprops_phase1756;
                        namespace source=sin_compat::
                            original_client_recvprop_layout_phase1756;
                        using GetRx=const rx::NativeRecvTable*(__cdecl *)() noexcept;
                        const auto found=GetProcAddress(
                            module,"SiNTestGetNativeWorldRecvPropsPhase1756");
                        if(!found || !owned(module,reinterpret_cast<const void*>(found)))
                            return fail(92,"native 60B world RecvProp builder export missing");
                        const auto get=reinterpret_cast<GetRx>(found);
                        const auto* const native=get();
                        if(!native || get()!=native ||
                           !owned(module,native) ||
                           !native->props || !owned(module,native->props) ||
                           !native->tableName || !owned(module,native->tableName) ||
                           std::strcmp(native->tableName,"DT_World")!=0 ||
                           native->count!=9 ||
                           native->decoder!=nullptr ||
                           native->initialized!=0u ||
                           native->inMainList!=0u ||
                           sizeof(rx::NativeRecvProp)!=60u ||
                           sizeof(rx::NativeRecvTable)!=20u ||
                           record->recvTable!=nullptr)
                            return fail(93,"real native 60B property and 20B table geometry");
                        for(std::size_t k=0u;k<source::kWorldFields.size();++k) {
                            const auto& original=source::kWorldFields[k];
                            const auto& p=native->props[k];
                            if(!p.name || !owned(module,p.name) ||
                               std::strcmp(p.name,original.name)!=0 ||
                               static_cast<std::uint32_t>(p.type)!=
                                 static_cast<std::uint32_t>(original.type) ||
                               p.flags!=0u || p.stringBufferSize!=0u ||
                               p.insideArray!=0u || p.extraData!=nullptr ||
                               p.arrayProp!=nullptr || p.arrayLength!=nullptr ||
                               p.tableProxy!=nullptr || p.dataTable!=nullptr ||
                               p.fieldOffset!=(k==0u?0:
                                    static_cast<std::int32_t>(original.offset)) ||
                               p.elementStride!=-1 || p.elements!=1 ||
                               p.parentArrayName!=nullptr ||
                               (k==0u && p.valueProxy!=nullptr) ||
                               (k!=0u && (!p.valueProxy ||
                                !owned(module,
                                    reinterpret_cast<const void*>(p.valueProxy)))))
                                return fail(94,"original RecvProp type/field/proxy source layout");
                        }
                        // Execute ORIGINAL-SHAPED CDECL float, Vec3 and
                        // int8 receive proxies from the actual loaded DLL,
                        // writing exactly the source-owned CWorld fields.
                        auto* const world=
                            static_cast<std::uint8_t*>(fixtureEntity);
                        rx::NativeProxyData input{};
                        for(std::size_t k=1u;k<9u;++k) {
                            const auto& p=native->props[k];
                            const auto& src=source::kWorldFields[k];
                            input.prop=&p;
                            auto* const out=world+src.offset;
                            if(src.type==source::Type::Float) {
                                const std::uint32_t bits=
                                    0x3E800000u+static_cast<std::uint32_t>(k);
                                input.value.integer=bits;
                                if(!invoke_cdecl_three(
                                     reinterpret_cast<void*>(p.valueProxy),
                                     &input,fixtureEntity,out) ||
                                   read32(fixtureEntity,src.offset)!=bits)
                                    return fail(95,"source 14B FloatToFloat CDECL bits/stack");
                            } else if(src.type==source::Type::Vector) {
                                const std::uint32_t bits[3]{
                                    0x3F800000u,0xC0000000u,
                                    0x41000000u+static_cast<std::uint32_t>(k)};
                                std::memcpy(&input.value,bits,sizeof(bits));
                                if(!invoke_cdecl_three(
                                     reinterpret_cast<void*>(p.valueProxy),
                                     &input,fixtureEntity,out))
                                    return fail(96,"source 26B VectorToVector CDECL cleanup");
                                for(unsigned j=0u;j<3u;++j)
                                    if(read32(fixtureEntity,src.offset+4u*j)!=bits[j])
                                        return fail(97,"source native Vec3 exact 12B copy");
                            } else if(src.type==source::Type::Int) {
                                const std::uint32_t sentinel=0xA1B2C3D4u;
                                std::memcpy(out,&sentinel,sizeof(sentinel));
                                input.value.integer=0xFEEDBA42u;
                                if(!invoke_cdecl_three(
                                     reinterpret_cast<void*>(p.valueProxy),
                                     &input,fixtureEntity,out) ||
                                   read32(fixtureEntity,src.offset)!=0xA1B2C342u)
                                    return fail(98,"source 14B Int32ToInt8 one-BYTE copy");
                            } else return fail(99,"unexpected baseclass proxy exposed");
                        }
                        if(native->props[0u].dataTable!=nullptr ||
                           native->props[0u].tableProxy!=nullptr ||
                           record->recvTable!=nullptr)
                            return fail(100,"retail baseclass decoder incorrectly published");
                    }
#endif
#if defined(SIN_PHASE1758_TEST_BASEENTITY)
                    if(phase1758Fixture) {
                        namespace be=sin_compat::
                            original_client_baseentity_recvtable_phase1758;
                        namespace rx=sin_independent::
                            native_original_client_world_recvprops_phase1756;
                        using Getter=const rx::NativeRecvTable*(__cdecl *)() noexcept;
                        const auto proc=GetProcAddress(module,
                            phase1770Fixture?
                            "SiNTestGetWorldHandlesPhase1770":
                            phase1769Fixture?
                            "SiNTestGetWorldMovePhase1769":
                            phase1768Fixture?
                            "SiNTestGetWorldEveryTickPhase1768":
                            phase1767Fixture?
                            "SiNTestGetWorldEffectsPhase1767":
                            phase1766Fixture?
                            "SiNTestGetWorldSimulationTimePhase1766":
                            phase1765Fixture?
                            "SiNTestGetWorldBaseDefaultsPhase1765":
                            phase1764Fixture?
                            "SiNTestGetWorldBoundsPhase1764":
                            phase1763Fixture?
                            "SiNTestGetWorldSolidPhase1763":
                            phase1762Fixture?
                            "SiNTestGetWorldSolidFlagsPhase1762":
                            phase1761Fixture?
                            "SiNTestGetWorldCollisionChangePhase1761":
                            phase1760Fixture?
                            "SiNTestGetWorldNestedLeafProxiesPhase1760":
                            phase1759Fixture?
                            "SiNTestGetWorldNestedBaseEntityLinkPhase1759":
                            "SiNTestGetWorldBaseEntityLinkPhase1758");
                        if(!proc || !owned(module,reinterpret_cast<const void*>(proc)))
                            return fail(101,"source BaseEntity native test-only link absent");
                        const auto get=reinterpret_cast<Getter>(proc);
                        const auto* const world=get();
                        if(!world || get()!=world || !owned(module,world) ||
                           world->count!=9 || !world->props ||
                           !owned(module,world->props) ||
                           world->props[0].type!=rx::RecvType::DataTable ||
                           !world->props[0].dataTable ||
                           !owned(module,world->props[0].dataTable))
                            return fail(102,"source DT_World baseclass inherited table absent");
                        const auto* const base=world->props[0].dataTable;
                        if(base->count!=24 || !base->props ||
                           !owned(module,base->props) ||
                           !base->tableName || !owned(module,base->tableName) ||
                           std::strcmp(base->tableName,"DT_BaseEntity")!=0 ||
                           base->initialized!=0u || base->inMainList!=0u ||
                           base->decoder!=nullptr || record->recvTable!=nullptr)
                            return fail(103,"original BaseEntity 24x60B table missing or published");
                        for(std::size_t k=0u;k<be::kProperties;++k) {
                            const auto& meta=be::kFields[k];
                            const auto& p=base->props[k];
                            if(!be::Valid(meta) || !p.name ||
                               !owned(module,p.name) ||
                               std::strcmp(p.name,meta.name)!=0 ||
                               static_cast<std::uint32_t>(p.type)!=
                                 static_cast<std::uint32_t>(meta.kind) ||
                               p.fieldOffset!=(meta.objectOffset==be::kUnmapped?
                                  0:static_cast<std::int32_t>(meta.objectOffset)) ||
                               p.flags!=0u || p.stringBufferSize!=0u ||
                               p.elementStride!=-1 || p.elements!=1 ||
                               ((k==0u || k==19u || k==21u) &&
                                phase1759Fixture?
                                (p.dataTable==nullptr ||
                                 !owned(module,p.dataTable)):
                                p.dataTable!=nullptr) ||
                               p.tableProxy!=nullptr ||
                               p.arrayProp!=nullptr || p.arrayLength!=nullptr)
                                return fail(104,"source 24 BaseEntity field types/offsets/custom guards");
                            bool safe=
                                meta.policy==be::ProxyPolicy::SourceVector ||
                                meta.policy==be::ProxyPolicy::SourceFloat;
#if defined(SIN_PHASE1765_TEST_DEFAULTS)
                            if(phase1765Fixture &&
                               sin_compat::
                                  original_client_baseentity_default_int_phase1765::
                                  BySlot(static_cast<unsigned>(k))!=nullptr)
                                safe=true;
#endif
#if defined(SIN_PHASE1766_TEST_SIMTIME)
                            if(phase1766Fixture && k==1u)
                                safe=true;
#endif
#if defined(SIN_PHASE1767_TEST_EFFECTS)
                            if(phase1767Fixture && k==5u)
                                safe=true;
#endif
#if defined(SIN_PHASE1768_TEST_EVERYTICK)
                            if(phase1768Fixture && (k==22u || k==23u))
                                safe=true;
#endif
#if defined(SIN_PHASE1769_TEST_MOVE)
                            if(phase1769Fixture && (k==17u || k==18u))
                                safe=true;
#endif
#if defined(SIN_PHASE1770_TEST_HANDLES)
                            if(phase1770Fixture &&
                               (k==13u || k==14u || k==15u))
                                safe=true;
#endif
                            if((!safe && p.valueProxy!=nullptr) ||
                               (safe && (!p.valueProxy ||
                                !owned(module,
                                    reinterpret_cast<const void*>(p.valueProxy)))))
                                return fail(105,"unverified original BaseEntity proxy leaked");
                        }
                        // Execute only FOUR original-proven CDECL proxy
                        // paths: m_vecOrigin/m_angRotation Vec3 and
                        // m_flElasticity/m_flShadowCastDistance floats.
                        const std::size_t safeIndices[]{2u,3u,11u,12u};
                        for(const auto k:safeIndices) {
                            const auto& src=be::kFields[k];
                            const auto& p=base->props[k];
                            rx::NativeProxyData input{};
                            input.prop=&p;
                            auto* out=static_cast<std::uint8_t*>(fixtureEntity)+
                                      src.objectOffset;
                            if(src.kind==be::Kind::Vector) {
                                const std::uint32_t bits[3]{
                                    0x3F800000u,0xC0000000u,
                                    static_cast<std::uint32_t>(0x40000000u+k)};
                                std::memcpy(&input.value,bits,sizeof(bits));
                                if(!invoke_cdecl_three(
                                     reinterpret_cast<void*>(p.valueProxy),
                                     &input,fixtureEntity,out))
                                    return fail(106,"source BaseEntity Vec3 native CDECL balance");
                                for(unsigned j=0u;j<3u;++j)
                                    if(read32(fixtureEntity,src.objectOffset+4u*j)!=bits[j])
                                        return fail(107,"source BaseEntity native vector write drift");
                            } else {
                                input.value.integer=0x3F200000u+
                                    static_cast<std::uint32_t>(k);
                                if(!invoke_cdecl_three(
                                     reinterpret_cast<void*>(p.valueProxy),
                                     &input,fixtureEntity,out) ||
                                   read32(fixtureEntity,src.objectOffset)!=
                                     input.value.integer)
                                    return fail(108,"source BaseEntity native float/ESP drift");
                            }
                        }
#if defined(SIN_PHASE1759_TEST_NESTED)
                        if(phase1759Fixture) {
                            namespace nx=sin_compat::
                                original_client_baseentity_nested_tables_phase1759;
                            const nx::Field* arrays[3]{
                                nx::kAnimFields.data(),
                                nx::kPredictionFields.data(),
                                nx::kCollisionFields.data()
                            };
                            for(std::size_t t=0u;t<3u;++t) {
                                const auto& meta=nx::kTables[t];
                                const auto* const child=
                                    base->props[meta.baseSlot].dataTable;
                                if(!nx::Valid(meta) || !child ||
                                   !owned(module,child) ||
                                   !child->props || !owned(module,child->props) ||
                                   !child->tableName ||
                                   !owned(module,child->tableName) ||
                                   std::strcmp(child->tableName,meta.name)!=0 ||
                                   child->count!=static_cast<int>(meta.count) ||
                                   child->decoder!=nullptr ||
                                   child->initialized!=0u ||
                                   child->inMainList!=0u)
                                    return fail(110,"source three nested tables native geometry");
                                for(std::size_t k=0u;k<meta.count;++k) {
                                    const auto& src=arrays[t][k];
                                    const auto& item=child->props[k];
                                    if(!nx::Valid(src) || !item.name ||
                                       !owned(module,item.name) ||
                                       std::strcmp(item.name,src.name)!=0 ||
                                       static_cast<std::uint32_t>(item.type)!=
                                         static_cast<std::uint32_t>(src.kind) ||
                                       item.fieldOffset!=(src.offset==nx::kUnmapped?
                                          0:static_cast<std::int32_t>(src.offset)) ||
                                       item.elementStride!=-1 ||
                                       item.elements!=1 ||
                                       (((phase1760Fixture &&
                                         ((t==0u && k==0u) ||
                                          (t==1u && k<2u))) ||
                                         (phase1761Fixture && t==2u && k>=4u) ||
                                         (phase1762Fixture && t==2u && k==3u) ||
                                         (phase1763Fixture && t==2u && k==2u) ||
                                         (phase1764Fixture && t==2u && k<2u)) ?
                                        (!item.valueProxy || !owned(module,
                                            reinterpret_cast<const void*>(
                                                item.valueProxy))) :
                                        item.valueProxy!=nullptr) ||
                                       item.tableProxy!=nullptr ||
                                       item.dataTable!=nullptr)
                                        return fail(111,"source nested 1+2+8 game callbacks not guarded");
                                }
                            }

#if defined(SIN_PHASE1760_TEST_LEAVES)
                            if(phase1760Fixture) {
                                namespace px=sin_compat::
                                    original_client_nested_leaf_proxies_phase1760;
                                using Clock=bool(__cdecl *)(std::int32_t,float) noexcept;
                                const auto clockProc=GetProcAddress(module,
                                    "SiNTestSetHostClientAnimationClockPhase1760");
                                if(!clockProc ||
                                   !owned(module,reinterpret_cast<const void*>(clockProc)))
                                    return fail(113,"host animation clock setter absent");
                                const auto clock=reinterpret_cast<Clock>(clockProc);
                                if(!clock(109,0.015f) || clock(109,0.f))
                                    return fail(114,"host animation clock gate");
                                const auto* anim=base->props[0u].dataTable;
                                const auto* pred=base->props[21u].dataTable;
                                rx::NativeProxyData input{};
                                input.prop=&anim->props[0u];
                                input.value.integer=250u;
                                float expected=0.f,actual=0.f;
                                std::uint32_t ignored=0xA1B2C3D4u;
                                if(!px::TryDecodeAnimationTime(250,109,0.015f,expected) ||
                                   !invoke_cdecl_three(
                                     reinterpret_cast<void*>(anim->props[0].valueProxy),
                                     &input,fixtureEntity,&ignored))
                                    return fail(115,"source animation CDECL ESP balance");
                                std::memcpy(&actual,
                                    static_cast<std::uint8_t*>(fixtureEntity)+0x64u,
                                    sizeof(actual));
                                if(actual!=expected || ignored!=0xA1B2C3D4u)
                                    return fail(116,"source animation pStruct+0x64 write");
                                input.prop=&pred->props[0u];
                                input.value.integer=0xFACEBEEFu;
                                if(!invoke_cdecl_three(
                                     reinterpret_cast<void*>(pred->props[0].valueProxy),
                                     &input,fixtureEntity,
                                     static_cast<std::uint8_t*>(fixtureEntity)+0xA4u) ||
                                   read32(fixtureEntity,0xA4u)!=0xFACEBEEFu)
                                    return fail(117,"source predictable-ID DWORD/ESP");
                                input.prop=&pred->props[1u];
                                if(!invoke_cdecl_three(
                                     reinterpret_cast<void*>(pred->props[1].valueProxy),
                                     &input,fixtureEntity,
                                     static_cast<std::uint8_t*>(fixtureEntity)+0x458u) ||
                                   static_cast<std::uint8_t*>(fixtureEntity)[0x458u]!=0xEFu)
                                    return fail(118,"source simulated-byte CDECL/ESP");
                                if(record->recvTable!=nullptr)
                                    return fail(119,"partial original nested proxy published");
                            }
#endif

#if defined(SIN_PHASE1761_TEST_COLLISION)
                            if(phase1761Fixture) {
                                namespace cx=sin_compat::
                                    original_client_collision_change_phase1761;
                                using Install=bool(__cdecl *)(void*,std::size_t) noexcept;
                                using ReadEvent=unsigned(__cdecl *)(unsigned) noexcept;
                                const auto pi=GetProcAddress(module,
                                    "SiNTestInstallHostCollisionChangePhase1761");
                                const auto pr=GetProcAddress(module,
                                    "SiNTestReadHostCollisionEventsPhase1761");
                                if(!pi || !pr ||
                                   !owned(module,reinterpret_cast<const void*>(pi)) ||
                                   !owned(module,reinterpret_cast<const void*>(pr)))
                                    return fail(120,"original collision host fixture services absent");
                                const auto install=reinterpret_cast<Install>(pi);
                                const auto readEvent=reinterpret_cast<ReadEvent>(pr);
                                if(install(nullptr,1200u) ||
                                   install(fixtureEntity,1199u) ||
                                   !install(fixtureEntity,1200u) ||
                                   readEvent(0u)!=0u)
                                    return fail(121,"collision owner install gate refused");
                                auto* owner=static_cast<std::uint8_t*>(fixtureEntity);
                                auto* sub=owner+0x16Cu;
                                std::memset(sub+0x28u,0,0x24u);
                                cx::Store32(owner+cx::kEntityDirtyFlagsOffset,
                                    cx::Load32(owner+cx::kEntityDirtyFlagsOffset)&
                                    ~cx::kEntityDirtyMask);
                                const auto* const coll=
                                    base->props[19u].dataTable;
                                for(std::size_t k=0u;k<2u;++k)
                                    if(phase1764Fixture ?
                                       (!coll->props[k].valueProxy ||
                                        !owned(module,reinterpret_cast<const void*>(
                                             coll->props[k].valueProxy))) :
                                       coll->props[k].valueProxy!=nullptr)
                                        return fail(122,"unexpected bounds proxy state");
                                if((!phase1763Fixture && coll->props[2u].valueProxy) ||
                                   (phase1763Fixture && (!coll->props[2u].valueProxy ||
                                    !owned(module,reinterpret_cast<const void*>(
                                        coll->props[2u].valueProxy)))))
                                    return fail(122,"unexpected solid proxy publication");
                                if((!phase1762Fixture && coll->props[3u].valueProxy) ||
                                   (phase1762Fixture && (!coll->props[3u].valueProxy ||
                                   !owned(module,reinterpret_cast<const void*>(
                                        coll->props[3u].valueProxy)))))
                                    return fail(122,"unexpected solidflags proxy publication");
                                rx::NativeProxyData input{};
                                input.prop=&coll->props[4u];
                                input.value.integer=0x12345678u;
                                if(!invoke_cdecl_three(
                                     reinterpret_cast<void*>(coll->props[4u].valueProxy),
                                     &input,sub,sub+0x28u) ||
                                   cx::Load32(sub+0x28u)!=0x12345678u ||
                                   readEvent(0u)!=2u)
                                    return fail(123,"source surround type 32-bit/ESP");
                                if(!invoke_cdecl_three(
                                     reinterpret_cast<void*>(coll->props[4u].valueProxy),
                                     &input,sub,sub+0x28u) ||
                                   readEvent(0u)!=2u)
                                    return fail(124,"source identical surround type not skipped");
                                input.prop=&coll->props[5u];
                                input.value.integer=0x40600000u;
                                if(!invoke_cdecl_three(
                                     reinterpret_cast<void*>(coll->props[5u].valueProxy),
                                     &input,sub,sub+0x30u) ||
                                   cx::Load32(sub+0x30u)!=0x40600000u ||
                                   readEvent(0u)!=4u)
                                    return fail(125,"source trigger bloat float/ESP");
                                const std::uint32_t dims[3]{
                                    0x3F800000u,0x40000000u,0x40400000u};
                                input.prop=&coll->props[6u];
                                std::memcpy(&input.value,dims,sizeof(dims));
                                if(!invoke_cdecl_three(
                                     reinterpret_cast<void*>(coll->props[6u].valueProxy),
                                     &input,sub,sub+0x34u) ||
                                   cx::Load32(sub+0x34u)!=dims[0] ||
                                   cx::Load32(sub+0x3Cu)!=dims[2] ||
                                   readEvent(0u)!=6u)
                                    return fail(126,"source specified mins Vec3/ESP");
                                input.prop=&coll->props[7u];
                                if(!invoke_cdecl_three(
                                     reinterpret_cast<void*>(coll->props[7u].valueProxy),
                                     &input,sub,sub+0x40u) ||
                                   cx::Load32(sub+0x40u)!=dims[0] ||
                                   cx::Load32(sub+0x48u)!=dims[2] ||
                                   readEvent(0u)!=8u)
                                    return fail(127,"source specified maxs Vec3/ESP");
                                for(unsigned i=1u;i<=8u;++i) {
                                    const unsigned expected=i%2u?1u:2u;
                                    if(readEvent(i)!=expected)
                                        return fail(128,"source invalidation/refresh order");
                                }
                                if(!(cx::Load32(owner+0x140u)&0x14000u) ||
                                   readEvent(9u)!=0u ||
                                   record->recvTable!=nullptr)
                                    return fail(129,"collision dirty gate leaked to engine");
                            }
#endif

#if defined(SIN_PHASE1762_TEST_SOLIDFLAGS)
                            if(phase1762Fixture) {
                                namespace sf=sin_compat::
                                    original_client_collision_solidflags_phase1762;
                                namespace cx=sin_compat::
                                    original_client_collision_change_phase1761;
                                using Install=bool(__cdecl *)(void*,std::size_t) noexcept;
                                using ReadEvent=unsigned(__cdecl *)(unsigned) noexcept;
                                const auto pi=GetProcAddress(module,
                                    "SiNTestInstallHostSolidFlagsPhase1762");
                                const auto pr=GetProcAddress(module,
                                    "SiNTestReadHostSolidFlagsEventsPhase1762");
                                if(!pi || !pr ||
                                   !owned(module,reinterpret_cast<const void*>(pi)) ||
                                   !owned(module,reinterpret_cast<const void*>(pr)))
                                    return fail(130,"original solidflags host fixture services absent");
                                const auto install=reinterpret_cast<Install>(pi);
                                const auto readEvent=reinterpret_cast<ReadEvent>(pr);
                                if(install(nullptr,1200u) ||
                                   install(fixtureEntity,1199u) ||
                                   !install(fixtureEntity,1200u) ||
                                   readEvent(0u)!=0u)
                                    return fail(131,"solidflags owner install refusal");
                                auto* owner=static_cast<std::uint8_t*>(fixtureEntity);
                                auto* sub=owner+0x16Cu;
                                sf::Store16(sub+sf::kFieldOffset,0u);
                                const auto originalBefore=sub[0x23u];
                                const auto originalAfter=sub[0x26u];
                                cx::Store32(owner+cx::kEntityDirtyFlagsOffset,
                                    0xA0000001u);
                                const auto* const coll=
                                    base->props[19u].dataTable;
                                rx::NativeProxyData input{};
                                input.prop=&coll->props[3u];
                                input.value.integer=0xABCD0001u;
                                auto invoke=[&](std::uint32_t val)->bool {
                                    input.value.integer=val;
                                    return invoke_cdecl_three(
                                        reinterpret_cast<void*>(
                                            coll->props[3u].valueProxy),
                                        &input,sub,sub+sf::kFieldOffset);
                                };
                                if(!invoke(0xABCD0001u) ||
                                   sf::Load16(sub+0x24u)!=1u ||
                                   readEvent(0u)!=1u ||
                                   readEvent(1u)!=1u ||
                                   cx::Load32(owner+0x140u)!=0xA0000001u)
                                    return fail(132,"source solidflags WORD CDECL/first virtual event");
                                if(!invoke(0xABCD0001u) || readEvent(0u)!=1u)
                                    return fail(133,"source unchanged low-WORD skips event");
                                if(!invoke(0x0005u) || readEvent(0u)!=3u ||
                                   readEvent(2u)!=1u || readEvent(3u)!=4u)
                                    return fail(134,"source bit0x04 physics-only event");
                                if(!invoke(0x00C5u) || readEvent(0u)!=6u ||
                                   readEvent(4u)!=1u || readEvent(5u)!=2u ||
                                   readEvent(6u)!=3u ||
                                   cx::Load32(owner+0x140u)!=(0xA0000001u|0x14000u))
                                    return fail(135,"source bit0xC0 collision event order");
                                if(!invoke(0x00C1u) || readEvent(0u)!=8u ||
                                   readEvent(7u)!=1u || readEvent(8u)!=4u)
                                    return fail(136,"source bit0x04 transition independently fires");
                                if(!invoke(0x0005u) || readEvent(0u)!=12u ||
                                   readEvent(9u)!=1u || readEvent(10u)!=2u ||
                                   readEvent(11u)!=3u || readEvent(12u)!=4u)
                                    return fail(137,"source simultaneous collision/physics order");
                                if(sf::Load16(sub+0x24u)!=0x0005u ||
                                   sub[0x23u]!=originalBefore ||
                                   sub[0x26u]!=originalAfter ||
                                   readEvent(13u)!=0u ||
                                   record->recvTable!=nullptr)
                                    return fail(138,"solidflags width/retail isolation");
                            }
#endif

#if defined(SIN_PHASE1763_TEST_SOLID)
                            if(phase1763Fixture) {
                                namespace src=sin_compat::
                                    original_client_collision_solid_phase1763;
                                namespace c=sin_compat::
                                    original_client_collision_change_phase1761;
                                using Install=bool(__cdecl *)(void*,std::size_t) noexcept;
                                using Configure=bool(__cdecl *)(unsigned) noexcept;
                                using ReadEvent=unsigned(__cdecl *)(unsigned) noexcept;
                                const auto pi=GetProcAddress(module,
                                    "SiNTestInstallHostSolidPhase1763");
                                const auto pc=GetProcAddress(module,
                                    "SiNTestConfigureHostSolidProbePhase1763");
                                const auto pr=GetProcAddress(module,
                                    "SiNTestReadHostSolidEventsPhase1763");
                                if(!pi || !pc || !pr ||
                                   !owned(module,reinterpret_cast<const void*>(pi)) ||
                                   !owned(module,reinterpret_cast<const void*>(pc)) ||
                                   !owned(module,reinterpret_cast<const void*>(pr)))
                                    return fail(139,"source solid host-only functions absent");
                                const auto install=reinterpret_cast<Install>(pi);
                                const auto configure=reinterpret_cast<Configure>(pc);
                                const auto readEvent=reinterpret_cast<ReadEvent>(pr);
                                if(install(nullptr,1200u) || install(fixtureEntity,1199u) ||
                                   !install(fixtureEntity,1200u) ||
                                   !configure(0u) || configure(5u) || readEvent(0u)!=0u)
                                    return fail(140,"solid registry installation/capability gate");
                                auto* owner=static_cast<std::uint8_t*>(fixtureEntity);
                                auto* sub=owner+0x16Cu;
                                const auto oldHandle=c::Load32(owner+0x14Cu);
                                const auto* const coll=base->props[19u].dataTable;
                                rx::NativeProxyData input{};
                                input.prop=&coll->props[2u];
                                auto invoke=[&](std::uint32_t val)->bool {
                                    input.value.integer=val;
                                    return invoke_cdecl_three(
                                        reinterpret_cast<void*>(
                                            coll->props[2u].valueProxy),
                                        &input,sub,sub+src::kFieldOffset);
                                };
                                c::Store32(owner+0x14Cu,src::kInvalidHandle);
                                c::Store32(owner+0x140u,0xA0000001u);
                                c::Store32(sub+0x20u,0u);
                                if(!invoke(1u) || c::Load32(sub+0x20u)!=1u ||
                                   readEvent(0u)!=3u || readEvent(1u)!=1u ||
                                   readEvent(2u)!=2u || readEvent(3u)!=4u)
                                    return fail(141,"source solid no-handle/first CDECL call");
                                if(!invoke(1u) || readEvent(0u)!=3u)
                                    return fail(142,"source solid unchanged early-out");
                                const std::uint32_t fakeHandle=(0x1234u<<12)|7u;
                                c::Store32(owner+0x14Cu,fakeHandle);
                                c::Store32(sub+0x20u,6u);
                                c::Store32(owner+0x140u,0xA0000001u);
                                if(!configure(2u) || !invoke(1u) ||
                                   c::Load32(sub+0x20u)!=6u ||
                                   readEvent(0u)!=3u || readEvent(1u)!=1u ||
                                   readEvent(2u)!=2u || readEvent(3u)!=3u ||
                                   (c::Load32(owner+0x140u)&0x14000u)!=0x14000u)
                                    return fail(143,"source solid 1->6 side-effects-only");
                                if(!configure(1u) || !invoke(1u) ||
                                   c::Load32(sub+0x20u)!=1u ||
                                   readEvent(0u)!=4u || readEvent(3u)!=3u ||
                                   readEvent(4u)!=4u)
                                    return fail(144,"source solid authenticated probe result 1");
                                c::Store32(sub+0x20u,0u);
                                if(!configure(4u) || !invoke(1u) ||
                                   c::Load32(sub+0x20u)!=1u ||
                                   readEvent(0u)!=3u || readEvent(3u)!=4u)
                                    return fail(145,"source solid stale serial rejects probe");
                                c::Store32(owner+0x14Cu,oldHandle);
                                c::Store32(sub+0x20u,0u);
                                if(record->recvTable!=nullptr ||
                                   (!phase1764Fixture &&
                                    (coll->props[0u].valueProxy ||
                                     coll->props[1u].valueProxy)) ||
                                   (phase1764Fixture &&
                                    (!coll->props[0u].valueProxy ||
                                     !coll->props[1u].valueProxy)))
                                    return fail(146,"solid/bounds leaked to retail engine");
                            }
#endif

#if defined(SIN_PHASE1764_TEST_BOUNDS)
                            if(phase1764Fixture) {
                                namespace bounds=sin_compat::
                                    original_client_collision_bounds_phase1764;
                                namespace c=sin_compat::
                                    original_client_collision_change_phase1761;
                                using Install=bool(__cdecl *)(void*,std::size_t) noexcept;
                                using ReadEvent=unsigned(__cdecl *)(unsigned) noexcept;
                                using RadiusGate=bool(__cdecl *)(bool) noexcept;
                                const auto pi=GetProcAddress(module,
                                    "SiNTestInstallHostBoundsPhase1764");
                                const auto pr=GetProcAddress(module,
                                    "SiNTestReadHostBoundsEventsPhase1764");
                                const auto pg=GetProcAddress(module,
                                    "SiNTestSetHostBoundsRadiusKnownPhase1764");
                                if(!pi || !pr || !pg ||
                                   !owned(module,reinterpret_cast<const void*>(pi)) ||
                                   !owned(module,reinterpret_cast<const void*>(pr)) ||
                                   !owned(module,reinterpret_cast<const void*>(pg)))
                                    return fail(147,"host-only source bounds fixture exports absent");
                                const auto install=reinterpret_cast<Install>(pi);
                                const auto readEvent=reinterpret_cast<ReadEvent>(pr);
                                const auto radiusGate=reinterpret_cast<RadiusGate>(pg);
                                if(install(nullptr,1200u) || install(fixtureEntity,1199u) ||
                                   !install(fixtureEntity,1200u) ||
                                   readEvent(0u)!=0u || !radiusGate(true))
                                    return fail(148,"bounds host owner/radius gate refusal");
                                auto* const owner=static_cast<std::uint8_t*>(fixtureEntity);
                                auto* const sub=owner+0x16Cu;
                                std::memset(sub+0x08u,0,24u);
                                const std::uint32_t sentinel=0xC2C60000u;
                                c::Store32(sub+0x2Cu,sentinel);
                                c::Store32(owner+0x140u,0xA0000001u);
                                const auto* const coll=base->props[19u].dataTable;
                                rx::NativeProxyData input{};
                                std::uint32_t dims[3]{0xC0400000u,0xC0800000u,0u};
                                input.prop=&coll->props[0u];
                                std::memcpy(&input.value,dims,sizeof(dims));
                                if(!invoke_cdecl_three(
                                     reinterpret_cast<void*>(coll->props[0u].valueProxy),
                                     &input,sub,sub+bounds::kMinsOffset) ||
                                   c::Load32(sub+0x08u)!=dims[0] ||
                                   c::Load32(sub+0x0Cu)!=dims[1] ||
                                   c::Load32(sub+0x2Cu)!=0x40200000u ||
                                   readEvent(0u)!=4u ||
                                   readEvent(1u)!=1u || readEvent(2u)!=3u ||
                                   readEvent(3u)!=4u || readEvent(4u)!=5u)
                                    return fail(149,"original min getter, 2.5 radius, CDECL ABI");
                                dims[0]=0x40400000u;
                                dims[1]=0x40800000u;
                                input.prop=&coll->props[1u];
                                std::memcpy(&input.value,dims,sizeof(dims));
                                if(!invoke_cdecl_three(
                                     reinterpret_cast<void*>(coll->props[1u].valueProxy),
                                     &input,sub,sub+bounds::kMaxsOffset) ||
                                   c::Load32(sub+0x14u)!=dims[0] ||
                                   c::Load32(sub+0x18u)!=dims[1] ||
                                   c::Load32(sub+0x2Cu)!=0x40A00000u ||
                                   readEvent(0u)!=8u ||
                                   readEvent(5u)!=2u || readEvent(6u)!=3u ||
                                   readEvent(7u)!=4u || readEvent(8u)!=5u ||
                                   c::Load32(owner+0x140u)!=(0xA0000001u|0x14000u))
                                    return fail(150,"original max getter, 5 radius, CDECL ABI");
                                if(!invoke_cdecl_three(
                                     reinterpret_cast<void*>(coll->props[1u].valueProxy),
                                     &input,sub,sub+bounds::kMaxsOffset) ||
                                   readEvent(0u)!=8u || readEvent(9u)!=0u ||
                                   record->recvTable!=nullptr)
                                    return fail(151,"bounds unchanged and retail isolation");
                                // No real imported x87 sqrt or partition engine
                                // callback runs. Those remain blocked.
                            }
#endif

#if defined(SIN_PHASE1765_TEST_DEFAULTS)
                            if(phase1765Fixture) {
                                namespace ints=sin_compat::
                                    original_client_baseentity_default_int_phase1765;
                                using Install=bool(__cdecl *)(void*,std::size_t) noexcept;
                                const auto procInstall=GetProcAddress(module,
                                    "SiNTestInstallHostBaseDefaultsPhase1765");
                                if(!procInstall ||
                                   !owned(module,reinterpret_cast<const void*>(procInstall)))
                                    return fail(152,"default original int host service absent");
                                const auto install=reinterpret_cast<Install>(procInstall);
                                if(install(nullptr,1200u) ||
                                   install(fixtureEntity,1199u) ||
                                   !install(fixtureEntity,1200u))
                                    return fail(153,"base default int owner capacity gate");
                                auto* owner=static_cast<std::uint8_t*>(fixtureEntity);
                                for(const auto& item:ints::kFields) {
                                    const auto& prop=base->props[item.baseSlot];
                                    if(!prop.valueProxy || !owned(module,
                                         reinterpret_cast<const void*>(prop.valueProxy)) ||
                                       prop.fieldOffset!=item.offset ||
                                       prop.type!=rx::RecvType::Int)
                                        return fail(154,"source eight native default proxy addresses");
                                    const std::uint32_t val=0xF00DBAAAu+
                                        static_cast<unsigned>(item.baseSlot);
                                    rx::NativeProxyData input{};
                                    input.prop=&prop;
                                    input.value.integer=val;
                                    std::uint8_t saved[4]{};
                                    std::memcpy(saved,owner+item.offset,item.width);
                                    const auto prev=owner[item.offset-1u];
                                    const auto next=owner[item.offset+item.width];
                                    if(!invoke_cdecl_three(
                                         reinterpret_cast<void*>(prop.valueProxy),
                                         &input,fixtureEntity,owner+item.offset))
                                        return fail(155,"original default int CDECL ESP balance");
                                    if(item.width==4u ?
                                       read32(owner,item.offset)!=val :
                                       owner[item.offset]!=static_cast<std::uint8_t>(val))
                                        return fail(156,"default source DWORD/low BYTE write mismatch");
                                    if(owner[item.offset-1u]!=prev ||
                                       owner[item.offset+item.width]!=next)
                                        return fail(157,"default original primitive adjacent bytes altered");
                                    std::memcpy(owner+item.offset,saved,item.width);
                                }
                                if(record->recvTable!=nullptr)
                                    return fail(158,"default integer properties leaked to retail engine");
                            }
#endif

#if defined(SIN_PHASE1766_TEST_SIMTIME)
                            if(phase1766Fixture) {
                                namespace src=sin_compat::
                                    original_client_baseentity_simtime_phase1766;
                                namespace baseClock=sin_compat::
                                    original_client_nested_leaf_proxies_phase1760;
                                using Install=bool(__cdecl *)(void*,std::size_t) noexcept;
                                using SetClock=bool(__cdecl *)(std::int32_t,float) noexcept;
                                const auto pi=GetProcAddress(module,
                                    "SiNTestInstallHostSimulationTimePhase1766");
                                const auto pc=GetProcAddress(module,
                                    "SiNTestSetHostClientAnimationClockPhase1760");
                                if(!pi || !pc ||
                                   !owned(module,reinterpret_cast<const void*>(pi)) ||
                                   !owned(module,reinterpret_cast<const void*>(pc)))
                                    return fail(159,"simtime host clock/owner services absent");
                                const auto install=reinterpret_cast<Install>(pi);
                                const auto setClock=reinterpret_cast<SetClock>(pc);
                                if(install(nullptr,1200u) ||
                                   install(fixtureEntity,1199u) ||
                                   !install(fixtureEntity,1200u) ||
                                   !setClock(109,0.015f) ||
                                   setClock(109,0.f))
                                    return fail(160,"source simtime owner/clock refusal");
                                auto* owner=static_cast<std::uint8_t*>(fixtureEntity);
                                const auto& prop=base->props[1u];
                                if(prop.fieldOffset!=0x6C ||
                                   prop.type!=rx::RecvType::Int ||
                                   !prop.valueProxy ||
                                   !owned(module,reinterpret_cast<const void*>(
                                        prop.valueProxy)))
                                    return fail(161,"source m_flSimulationTime proxy source slot");
                                const auto beforeLow=owner[0x6Bu];
                                const auto afterHigh=owner[0x70u];
                                std::uint32_t prevAnim=0u;
                                std::memcpy(&prevAnim,owner+0x64u,4u);
                                rx::NativeProxyData input{};
                                input.prop=&prop;
                                input.value.integer=250u;
                                float expected=0.f;
                                if(!baseClock::TryDecodeAnimationTime(
                                     250,109,0.015f,expected) ||
                                   !invoke_cdecl_three(
                                     reinterpret_cast<void*>(prop.valueProxy),
                                     &input,fixtureEntity,owner+0x6Cu))
                                    return fail(162,"source simtime CDECL tick decode");
                                std::uint32_t actualBits=0u,expectedBits=0u;
                                std::uint32_t afterAnim=0u;
                                std::memcpy(&actualBits,owner+0x6Cu,4u);
                                std::memcpy(&expectedBits,&expected,4u);
                                std::memcpy(&afterAnim,owner+0x64u,4u);
                                if(actualBits!=expectedBits ||
                                   owner[0x6Bu]!=beforeLow ||
                                   owner[0x70u]!=afterHigh ||
                                   prevAnim!=afterAnim ||
                                   record->recvTable!=nullptr)
                                    return fail(163,"simtime only entity+0x6C, game decoder blocked");
                            }
#endif

#if defined(SIN_PHASE1767_TEST_EFFECTS)
                            if(phase1767Fixture) {
                                namespace ef=sin_compat::
                                    original_client_baseentity_effects_phase1767;
                                namespace mem=sin_compat::
                                    original_client_collision_change_phase1761;
                                using Install=bool(__cdecl *)(void*,std::size_t) noexcept;
                                using ReadEvents=unsigned(__cdecl *)(unsigned) noexcept;
                                const auto pi=GetProcAddress(module,
                                    "SiNTestInstallHostEffectsPhase1767");
                                const auto pr=GetProcAddress(module,
                                    "SiNTestReadHostEffectsEventsPhase1767");
                                if(!pi || !pr ||
                                   !owned(module,reinterpret_cast<const void*>(pi)) ||
                                   !owned(module,reinterpret_cast<const void*>(pr)))
                                    return fail(164,"source effects host-only exports absent");
                                const auto install=reinterpret_cast<Install>(pi);
                                const auto readEvents=reinterpret_cast<ReadEvents>(pr);
                                if(install(nullptr,1200u) ||
                                   install(fixtureEntity,1199u) ||
                                   !install(fixtureEntity,1200u) ||
                                   readEvents(0u)!=0u)
                                    return fail(165,"effects host-only owner capacity gate");
                                auto* const owner=static_cast<std::uint8_t*>(fixtureEntity);
                                const auto& prop=base->props[5u];
                                if(prop.type!=rx::RecvType::Int ||
                                   prop.fieldOffset!=0x78u ||
                                   !prop.valueProxy ||
                                   !owned(module,reinterpret_cast<const void*>(
                                        prop.valueProxy)))
                                    return fail(166,"effects original source field/slot");
                                const auto old=mem::Load32(owner+0x78u);
                                const auto left=owner[0x77u];
                                const auto right=owner[0x7Cu];
                                rx::NativeProxyData input{};
                                input.prop=&prop;
                                auto invoke=[&](std::uint32_t val)->bool {
                                    input.value.integer=val;
                                    return invoke_cdecl_three(
                                        reinterpret_cast<void*>(
                                            prop.valueProxy),
                                        &input,fixtureEntity,owner+0x78u);
                                };
                                const auto next=old^0x20u;
                                if(!invoke(next) ||
                                   mem::Load32(owner+0x78u)!=next ||
                                   readEvents(0u)!=1u || readEvents(1u)!=1u)
                                    return fail(167,"effects original store + invalidation request");
                                if(!invoke(next) || readEvents(0u)!=1u)
                                    return fail(168,"effects unchanged suppresses event");
                                if(!invoke(old) ||
                                   mem::Load32(owner+0x78u)!=old ||
                                   readEvents(0u)!=2u ||
                                   readEvents(2u)!=1u ||
                                   readEvents(3u)!=0u ||
                                   owner[0x77u]!=left || owner[0x7Cu]!=right ||
                                   record->recvTable!=nullptr)
                                    return fail(169,"effects CDECL field width and game isolation");
                            }
#endif

#if defined(SIN_PHASE1768_TEST_EVERYTICK)
                            if(phase1768Fixture) {
                                namespace tick=sin_compat::
                                    original_client_baseentity_everytick_phase1768;
                                using Install=bool(__cdecl *)(void*,std::size_t) noexcept;
                                using ReadEvents=unsigned(__cdecl *)(unsigned) noexcept;
                                const auto pi=GetProcAddress(module,
                                    "SiNTestInstallHostEveryTickPhase1768");
                                const auto pr=GetProcAddress(module,
                                    "SiNTestReadHostEveryTickEventsPhase1768");
                                if(!pi || !pr ||
                                   !owned(module,reinterpret_cast<const void*>(pi)) ||
                                   !owned(module,reinterpret_cast<const void*>(pr)))
                                    return fail(170,"source shared every-tick custom exports absent");
                                const auto install=reinterpret_cast<Install>(pi);
                                const auto readEvents=reinterpret_cast<ReadEvents>(pr);
                                if(install(nullptr,1200u) ||
                                   install(fixtureEntity,1199u) ||
                                   !install(fixtureEntity,1200u) ||
                                   readEvents(0u)!=0u)
                                    return fail(171,"two every-tick custom owner refusal");
                                auto* owner=static_cast<std::uint8_t*>(fixtureEntity);
                                const auto oldLeft=owner[tick::kSimulatedOffset-1u];
                                const auto oldRight=owner[tick::kAnimatedOffset+1u];
                                owner[tick::kSimulatedOffset]=0u;
                                owner[tick::kAnimatedOffset]=0u;
                                const auto* baseProp=base->props;
                                if(!baseProp[22u].valueProxy ||
                                   !baseProp[23u].valueProxy ||
                                   baseProp[22u].valueProxy!=baseProp[23u].valueProxy ||
                                   !owned(module,reinterpret_cast<const void*>(
                                        baseProp[22u].valueProxy)))
                                    return fail(172,"source two-field custom shared CDECL ptr");
                                rx::NativeProxyData input{};
                                auto invoke=[&](unsigned slot,std::uint32_t val)->bool {
                                    input.prop=&baseProp[slot];
                                    input.value.integer=val;
                                    return invoke_cdecl_three(
                                        reinterpret_cast<void*>(
                                            baseProp[slot].valueProxy),
                                        &input,fixtureEntity,
                                        owner+(slot==22u?
                                            tick::kSimulatedOffset:
                                            tick::kAnimatedOffset));
                                };
                                // Raw low byte is zero but normalized truth=1:
                                // original callback still requests refresh.
                                if(!invoke(22u,0x100u) ||
                                   owner[tick::kSimulatedOffset]!=0u ||
                                   readEvents(0u)!=3u ||
                                   readEvents(1u)!=221u ||
                                   readEvents(2u)!=222u ||
                                   readEvents(3u)!=223u)
                                    return fail(173,"source noncanonical side-effects-only tick receive");
                                if(!invoke(22u,1u) ||
                                   owner[tick::kSimulatedOffset]!=1u ||
                                   readEvents(0u)!=6u ||
                                   readEvents(4u)!=221u ||
                                   readEvents(5u)!=222u ||
                                   readEvents(6u)!=223u)
                                    return fail(174,"source low byte transition after side-effects-only");
                                if(!invoke(22u,2u) || readEvents(0u)!=6u ||
                                   owner[tick::kSimulatedOffset]!=1u)
                                    return fail(175,"source normalized bool suppresses changed raw input");
                                if(!invoke(23u,0x101u) ||
                                   owner[tick::kAnimatedOffset]!=1u ||
                                   readEvents(0u)!=9u ||
                                   readEvents(7u)!=231u ||
                                   readEvents(8u)!=232u ||
                                   readEvents(9u)!=233u)
                                    return fail(176,"source animated every tick shared callback");
                                if(!invoke(23u,2u) || readEvents(0u)!=9u)
                                    return fail(177,"animated normalized true suppresses raw2");
                                if(!invoke(23u,0u) ||
                                   owner[tick::kAnimatedOffset]!=0u ||
                                   readEvents(0u)!=12u ||
                                   readEvents(10u)!=231u ||
                                   readEvents(11u)!=232u ||
                                   readEvents(12u)!=233u)
                                    return fail(178,"source animated false and three ordered events");
                                if(owner[tick::kSimulatedOffset-1u]!=oldLeft ||
                                   owner[tick::kAnimatedOffset+1u]!=oldRight ||
                                   readEvents(13u)!=0u ||
                                   record->recvTable!=nullptr)
                                    return fail(179,"source every-tick width/retail isolation");
                            }
#endif

#if defined(SIN_PHASE1769_TEST_MOVE)
                            if(phase1769Fixture) {
                                namespace move=sin_compat::
                                    original_client_baseentity_move_phase1769;
                                namespace mem=sin_compat::
                                    original_client_collision_change_phase1761;
                                using Install=bool(__cdecl *)(void*,std::size_t) noexcept;
                                const auto pi=GetProcAddress(module,
                                    "SiNTestInstallHostMovePhase1769");
                                if(!pi ||
                                   !owned(module,reinterpret_cast<const void*>(pi)))
                                    return fail(180,"move original custom host installer absent");
                                const auto install=reinterpret_cast<Install>(pi);
                                if(install(nullptr,1200u) ||
                                   install(fixtureEntity,1199u) ||
                                   !install(fixtureEntity,1200u))
                                    return fail(181,"move source owner exact fixture refusal");
                                auto* owner=static_cast<std::uint8_t*>(fixtureEntity);
                                const auto left=owner[move::kMoveTypeOffset-1u];
                                const auto right=owner[move::kMoveCollideOffset+4u];
                                const auto& mt=base->props[17u];
                                const auto& mc=base->props[18u];
                                if(mt.type!=rx::RecvType::Int ||
                                   mc.type!=rx::RecvType::Int ||
                                   mt.fieldOffset!=0 || mc.fieldOffset!=0 ||
                                   !mt.valueProxy || !mc.valueProxy ||
                                   mt.valueProxy==mc.valueProxy ||
                                   !owned(module,reinterpret_cast<const void*>(
                                        mt.valueProxy)) ||
                                   !owned(module,reinterpret_cast<const void*>(
                                        mc.valueProxy)))
                                    return fail(182,"source movetype/movecollide custom leaves");
                                rx::NativeProxyData input{};
                                auto invoke=[&](unsigned slot,std::uint32_t val)->bool {
                                    input.prop=&base->props[slot];
                                    input.value.integer=val;
                                    return invoke_cdecl_three(
                                        reinterpret_cast<void*>(
                                            base->props[slot].valueProxy),
                                        &input,fixtureEntity,fixtureEntity);
                                };
                                if(!invoke(18u,0x12345678u) ||
                                   mem::Load32(owner+move::kMoveCollideOffset)!=0x12345678u)
                                    return fail(183,"original movecollide CDECL direct DWORD");
                                if(!invoke(17u,4u) ||
                                   mem::Load32(owner+move::kMoveTypeOffset)!=4u ||
                                   mem::Load32(owner+move::kMoveCollideOffset)!=0u)
                                    return fail(184,"original movetype unconditionally resets collide");
                                if(!invoke(18u,0xFFFFFFFFu) ||
                                   mem::Load32(owner+move::kMoveCollideOffset)!=0xFFFFFFFFu ||
                                   !invoke(17u,4u) ||
                                   mem::Load32(owner+move::kMoveTypeOffset)!=4u ||
                                   mem::Load32(owner+move::kMoveCollideOffset)!=0u)
                                    return fail(185,"unchanged movetype still clears collide");
                                if(owner[move::kMoveTypeOffset-1u]!=left ||
                                   owner[move::kMoveCollideOffset+4u]!=right ||
                                   record->recvTable!=nullptr)
                                    return fail(186,"move DWORD owner isolation and retail decoder");
                            }
#endif

#if defined(SIN_PHASE1770_TEST_HANDLES)
                            if(phase1770Fixture) {
                                namespace handles=sin_compat::
                                    original_client_baseentity_handle_receive_phase1770;
                                using Install=bool(__cdecl *)(void*,std::size_t) noexcept;
                                const auto pi=GetProcAddress(module,
                                    "SiNTestInstallHostHandlesPhase1770");
                                if(!pi ||
                                   !owned(module,reinterpret_cast<const void*>(pi)))
                                    return fail(187,"source three EHANDLE fixture installer absent");
                                const auto install=reinterpret_cast<Install>(pi);
                                if(install(nullptr,1200u) ||
                                   install(fixtureEntity,1199u) ||
                                   !install(fixtureEntity,1200u))
                                    return fail(188,"EHANDLE receiver synthetic owner refusal");
                                auto* owner=static_cast<std::uint8_t*>(fixtureEntity);
                                const auto* const slots=base->props;
                                if(slots[13u].valueProxy==nullptr ||
                                   slots[14u].valueProxy==nullptr ||
                                   slots[15u].valueProxy==nullptr ||
                                   slots[13u].valueProxy!=slots[14u].valueProxy ||
                                   slots[15u].valueProxy==slots[13u].valueProxy)
                                    return fail(189,"original identical 49B owner/effect handle callbacks");
                                rx::NativeProxyData input{};
                                auto invoke=[&](unsigned slot,std::uint32_t val)->bool {
                                    input.prop=&slots[slot];
                                    input.value.integer=val;
                                    return invoke_cdecl_three(
                                        reinterpret_cast<void*>(
                                            slots[slot].valueProxy),
                                        &input,fixtureEntity,
                                        owner+slots[slot].fieldOffset);
                                };
                                const std::uint32_t samples[]{
                                    0u,1u,0x7ffu,0x800u,0x1ffffeu,0x1fffffu,
                                    0x7fffffffu,0x80000000u,0xffffffffu
                                };
                                for(const auto& item:handles::kFields) {
                                    const auto& prop=slots[item.baseSlot];
                                    if(prop.type!=rx::RecvType::Int ||
                                       prop.fieldOffset!=static_cast<std::int32_t>(
                                             item.offset) ||
                                       !owned(module,reinterpret_cast<const void*>(
                                             prop.valueProxy)))
                                        return fail(190,"source EHANDLE original exact native slot geometry");
                                    const auto before=owner[item.offset-1u];
                                    const auto after=owner[item.offset+4u];
                                    for(const auto val:samples) {
                                        if(!invoke(item.baseSlot,val))
                                            return fail(191,"source handle CDECL caller ESP balance");
                                        const auto actual=handles::DecodeNetworkHandle(val);
                                        std::uint32_t loaded=0u;
                                        std::memcpy(&loaded,owner+item.offset,4u);
                                        if(loaded!=actual ||
                                           owner[item.offset-1u]!=before ||
                                           owner[item.offset+4u]!=after)
                                            return fail(192,"source 11-bit index / 12-bit serial and sentinel");
                                    }
                                }
                                const auto* const collision=base->props[19u].dataTable;
                                // All 24 original BaseEntity metadata slots are
                                // represented with source-shaped test proxies,
                                // including three nested tables with child leaves.
                                if(!collision || collision->count!=8 ||
                                   !collision->props ||
                                   record->recvTable!=nullptr)
                                    return fail(193,"complete fixture must not publish retail datatable");
                                for(unsigned j=0u;j<24u;++j) {
                                    const auto& prop=slots[j];
                                    if(j==0u || j==19u || j==21u) {
                                        if(!prop.dataTable || !prop.dataTable->props)
                                            return fail(194,"missing source nested receive subtree");
                                    } else if(!prop.valueProxy ||
                                       !owned(module,reinterpret_cast<const void*>(
                                           prop.valueProxy))) {
                                        return fail(195,"source BaseEntity 24-slot fixture leaf incomplete");
                                    }
                                }
                                for(unsigned j=0u;j<8u;++j)
                                    if(!collision->props[j].valueProxy ||
                                       !owned(module,reinterpret_cast<const void*>(
                                           collision->props[j].valueProxy)))
                                        return fail(196,"source collision child proxy incomplete");
                            }
#endif
                            if(record->recvTable!=nullptr)
                                return fail(112,"incomplete Source nested RecvTables leaked to game");
                        }
#endif
                        // The original CWorld class' networkable +8
                        // interface is STILL not actually published.
                        if(record->recvTable!=nullptr ||
                           (!phase1759Fixture &&
                            (base->props[0].dataTable!=nullptr ||
                             base->props[19u].dataTable!=nullptr ||
                             base->props[21u].dataTable!=nullptr)))
                            return fail(109,"unported nested baseclass sent to engine");
                    }
#endif
                    selectedCreateWorld=record->create;
                }
#endif
                const auto setGate=reinterpret_cast<SetGate>(pGate);
                const auto read=reinterpret_cast<Read>(pRead);
                if(read(0u)!=0u || read(5u)!=0u)
                    return fail(81,"initial source Class creator witness must be cold");
                constexpr std::uint32_t index=7u;
                constexpr std::uint32_t serial=0x1234u;
                const std::uint32_t stale=0xDEADBEEFu;
                std::memcpy(static_cast<std::uint8_t*>(fixtureEntity)+0x480u,
                            &stale,sizeof(stale));
                // Even when CWorld’s test virtual+0x94 is executable,
                // no retail game network initialization can be asserted.
                if(createWorld(index,serial)!=nullptr ||
                   read(0u)!=1u || read(1u)!=index || read(2u)!=serial ||
                   read(3u)!=0u || read(4u)!=0u ||
                   read32(fixtureEntity,0x480u)!=0u)
                    return fail(82,"original 44B network wrapper prelude and strict refusal");
                if(setGate(1u)!=1u ||
                   selectedCreateWorld(index,serial)!=
                       static_cast<std::uint8_t*>(fixtureEntity)+8u ||
                   read(0u)!=2u || read(5u)!=1u)
                    return fail(83,"host-allowed only source ClientClass +8 return");
                if(!invoke_two_return(fixtureEntity,worldPrimary[0x94u/4u],
                                      index,serial,1u) ||
                   read(0u)!=3u)
                    return fail(84,"original vtable+0x94 two-arg RET8 ABI stack balance");
                if(setGate(0u)!=1u || setGate(2u)!=0u ||
                   selectedCreateWorld(index,serial)!=nullptr ||
                   read(0u)!=4u || read(5u)!=0u)
                    return fail(85,"original creator host gate revocation");
            }
#endif
            constexpr unsigned i=7u;
            constexpr std::uint32_t first=0x01234007u;
            constexpr std::uint32_t next=0x01235007u;
            const std::uint32_t expectedRenderHandle=
                phase1751Fixture?0u:0x0052u;
#if defined(SIN_PHASE1751_TEST_RENDER)
            using RenderField=std::uint32_t(__cdecl *)(std::uint32_t) noexcept;
            RenderField renderState=nullptr;
            if(phase1751Fixture) {
                const auto fn=GetProcAddress(
                    module,"SiNTestGetHostRenderableListStatePhase1751");
                if(!fn || !owned(module,reinterpret_cast<const void*>(fn)))
                    return fail(73,"host source render allocator introspection not in DLL");
                renderState=reinterpret_cast<RenderField>(fn);
                if(renderState(0u)!=0xFFFFu || renderState(1u)!=0xFFFFu ||
                   renderState(2u)!=0xFFFFu || renderState(3u)!=0u ||
                   renderState(4u)!=0u || renderState(5u)!=0xFFFFu ||
                   renderState(6u)!=1u ||
                   (phase1752Fixture &&
                    (renderState(7u)!=0u || renderState(8u)!=0u)))
                    return fail(74,"host source 8B list initial head/free/highwater");
            }
#endif
            constexpr unsigned mirrorOffset=0x14u+i*8u;
            constexpr unsigned rawOffset=api::kOriginalRawOffset+
                                         i*api::kOriginalRawStride;
            // Each source 3B accessor returns EAX=0, no stack args,
            // while world+0x14 and networkable/renderable have earlier
            // source-authenticated interior-pointer ABIs.
            auto** worldSubVtable=*reinterpret_cast<void***>(
                static_cast<std::uint8_t*>(fixtureEntity)+4u);
            if(!owned(module,worldPrimary[0xC4u/4u]) ||
               !owned(module,worldSubVtable[0x14u/4u]) ||
               !owned(module,worldSubVtable[0x48u/4u]) ||
               !invoke_noarg_ptr(fixtureEntity,worldPrimary[0xC4u/4u],0u) ||
               !invoke_noarg_ptr(static_cast<std::uint8_t*>(fixtureEntity)+4u,
                                 worldSubVtable[0x14u/4u],0u) ||
               !invoke_noarg_ptr(static_cast<std::uint8_t*>(fixtureEntity)+4u,
                                 worldSubVtable[0x48u/4u],0u))
                return fail(63,"source PVS/renderable zero native vtable helpers");
            if(begin(api::kInvalidEhandle)!=0u || prepare(first)!=0u ||
               finalize(first)!=0u)
                return fail(64,"base insertion and removal must enforce ordering");
            if(begin(first)!=1u || begin(first)!=0u ||
               read32(fixtureEntity,0xB4u)!=first ||
               read32(reinterpret_cast<void*>(base),rawOffset)!=
                     reinterpret_cast<std::uintptr_t>(fixtureEntity) ||
               !invoke_one(secondary,slots[0],i,0u) ||
               !invoke_one(secondary,slots[5],0u,0u) ||
               !invoke_int(secondary,slots[6],-1))
                return fail(65,"source CBaseEntityList must insert BEFORE OnAdd");
            // Real parent slot0 = OnAddEntity; source networkable cache
            // must store CWorld+8, not the CWorld base pointer.
            if(!invoke_two_void(reinterpret_cast<void*>(base),
                                parentSlots[0],fixtureEntity,first) ||
               !invoke_one(secondary,slots[0],i,
                           reinterpret_cast<std::uintptr_t>(fixtureEntity)+8u) ||
               !invoke_one(secondary,slots[1],first,
                           reinterpret_cast<std::uintptr_t>(fixtureEntity)+8u) ||
               !invoke_one(secondary,slots[2],first,
                           reinterpret_cast<std::uintptr_t>(fixtureEntity)) ||
               !invoke_one(secondary,slots[5],0u,1u) ||
               !invoke_one(secondary,slots[5],1u,1u) ||
               !invoke_int(secondary,slots[6],static_cast<int>(i)) ||
               (read32(secondary,mirrorOffset+4u)&0xFFFFu)!=expectedRenderHandle)
                return fail(66,"source manager OnAdd mirror count/highwater/render index");
#if defined(SIN_PHASE1751_TEST_RENDER)
            if(phase1751Fixture &&
               (renderState(0u)!=0u || renderState(1u)!=0u ||
                renderState(2u)!=0xFFFFu || renderState(3u)!=1u ||
                renderState(4u)!=1u || renderState(5u)!=0u ||
                renderState(6u)!=1u))
                return fail(75,"native manager linked-list first real 8B index");
#endif
            if(prepare(next)!=0u || finalize(first)!=0u ||
               prepare(first)!=1u || read32(fixtureEntity,0xB4u)!=
                     api::kInvalidEhandle ||
               !invoke_one(secondary,slots[5],0u,1u))
                return fail(67,"source base removal must clear refhandle BEFORE OnRemove");
            // Real parent slot1 = OnRemoveEntity. It clears the
            // networkable mirror and renderable index; source highwater
            // scan runs BEFORE base raw slot clear and still sees slot7.
            if(!invoke_two_void(reinterpret_cast<void*>(base),
                                parentSlots[1],fixtureEntity,first) ||
               !invoke_one(secondary,slots[0],i,0u) ||
               !invoke_one(secondary,slots[5],0u,0u) ||
               !invoke_int(secondary,slots[6],static_cast<int>(i)) ||
               (read32(secondary,mirrorOffset+4u)&0xFFFFu)!=0xFFFFu ||
               read32(reinterpret_cast<void*>(base),rawOffset)!=
                     reinterpret_cast<std::uintptr_t>(fixtureEntity))
                return fail(68,"source OnRemove callback ran after base raw unlink");
#if defined(SIN_PHASE1751_TEST_RENDER)
            if(phase1751Fixture &&
               (renderState(0u)!=0xFFFFu || renderState(1u)!=0xFFFFu ||
                renderState(2u)!=0u || renderState(3u)!=0u ||
                renderState(4u)!=1u || renderState(5u)!=0xFFFFu ||
                renderState(6u)!=1u))
                return fail(76,"native source list free stack after manager OnRemove");
#endif
            if(finalize(first)!=1u || finalize(first)!=0u ||
               read32(reinterpret_cast<void*>(base),rawOffset)!=0u ||
               read32(reinterpret_cast<void*>(base),rawOffset+4u)!=0x1235u ||
               !invoke_one(secondary,slots[2],first,0u) ||
               !invoke_int(secondary,slots[6],static_cast<int>(i)))
                return fail(69,"source base finalize removes raw and increments serial");
            // Reuse the same 12-bit slot with a new 15-bit serial.
            if(begin(next)!=1u ||
               !invoke_two_void(reinterpret_cast<void*>(base),
                                parentSlots[0],fixtureEntity,next) ||
               !invoke_one(secondary,slots[1],first,0u) ||
               !invoke_one(secondary,slots[1],next,
                           reinterpret_cast<std::uintptr_t>(fixtureEntity)+8u) ||
               prepare(next)!=1u ||
               !invoke_two_void(reinterpret_cast<void*>(base),
                                parentSlots[1],fixtureEntity,next) ||
               finalize(next)!=1u ||
               read32(reinterpret_cast<void*>(base),rawOffset+4u)!=0x1236u ||
               read32(fixtureEntity,0xB4u)!=api::kInvalidEhandle)
                return fail(70,"manager source serial reuse and second remove");
#if defined(SIN_PHASE1751_TEST_RENDER)
            if(phase1751Fixture &&
               (renderState(0u)!=0xFFFFu || renderState(1u)!=0xFFFFu ||
                renderState(2u)!=0u || renderState(3u)!=0u ||
                renderState(4u)!=1u || renderState(5u)!=0xFFFFu ||
                renderState(6u)!=1u ||
                (read32(secondary,mirrorOffset+4u)&0xFFFFu)!=0xFFFFu))
                return fail(77,"reused source-linked render index leaked after second remove");
#endif
#if defined(SIN_PHASE1752_TEST_GROWTH)
            if(phase1752Fixture) {
                using Probe=std::uint32_t(__cdecl *)() noexcept;
                const auto fn=GetProcAddress(
                    module,"SiNTestRunRenderGrowthProbePhase1752");
                if(!fn || !owned(module,reinterpret_cast<const void*>(fn)))
                    return fail(78,"source 116B growth probe missing from fixture DLL");
                auto run=reinterpret_cast<Probe>(fn);
                if(renderState(7u)!=4u || renderState(8u)!=0u ||
                   run()!=1u ||
                   renderState(0u)!=0xFFFFu ||
                   renderState(1u)!=0xFFFFu ||
                   renderState(2u)!=7u ||
                   renderState(3u)!=0u ||
                   renderState(4u)!=8u ||
                   renderState(5u)!=0xFFFFu ||
                   renderState(6u)!=1u ||
                   renderState(7u)!=8u ||
                   run()!=0u)
                    return fail(79,"real Win32 host source growth 4-to-8 and free-stack reuse");
            }
#endif
            if(!check_guard_in_child(argv[1]))
                return fail(71,"phase1750 untrusted native manager caller was accepted");
            if(!invoke_void(client,clientVtable[1]) ||
               create(api::kInterfaceName,nullptr) ||
               token()!=nullptr || begin(next)!=0u)
                return fail(72,"source manager must revoke base export at shutdown");
            std::puts(phase1770Fixture?
                      "PASS Phase1770 loaded PE32 client.dll: source-identical "
                      "49B owner/effect/moveparent handle conversion, all "
                      "24 BaseEntity source slots and all 8 collision child "
                      "test-only proxies, x86 ESP balanced, production "
                      "engine networking BLOCKED" :
                      phase1769Fixture?
                      "PASS Phase1769 loaded PE32 client.dll: original 28B "
                      "movetype and 18B movecollide CDECL; unconditional "
                      "owner+0x144/+0x148 reset, ordered updates and x86 "
                      "ESP balanced, original engine/decoder BLOCKED" :
                      phase1768Fixture?
                      "PASS Phase1768 loaded PE32 client.dll: two original "
                      "every-tick custom CDECL bool-compare/low-byte writes, "
                      "noncanonical side-effect requests, x86 ESP balanced "
                      "and game engine/dependent callbacks BLOCKED" :
                      phase1767Fixture?
                      "PASS Phase1767 loaded PE32 client.dll: original m_fEffects "
                      "18B CDECL, 20B comparison setter, source +0x78 DWORD, "
                      "one host-only invalidate request per change, x86 ESP "
                      "balanced and retail decoder BLOCKED" :
                      phase1766Fixture?
                      "PASS Phase1766 loaded PE32 client.dll: original 141B "
                      "m_flSimulationTime CDECL using host tick globals, "
                      "source +0x6C bounded write, native x86 balanced; "
                      "game networking and original engine BLOCKED" :
                      phase1765Fixture?
                      "PASS Phase1765 loaded PE32 client.dll: 7 original DWORD "
                      "and 1 BYTE default DT_BaseEntity CDECL callbacks "
                      "strictly owner-bounded; 24x metadata and complete "
                      "collision subtree preserved; retail client and engine "
                      "registration BLOCKED" :
                      phase1764Fixture?
                      "PASS Phase1764 loaded PE32 client.dll: both source min/max "
                      "custom Vec3 proxies with proven CCollisionProperty "
                      "getters, host-radius half-diagonal, x86 CDECL balanced "
                      "and complete 8-leaf test-only collision table; "
                      "game networking/engine callbacks BLOCKED" :
                      phase1763Fixture?
                      "PASS Phase1763 loaded PE32 client.dll: source solid DWORD "
                      "setter, owned handle registry/probe 1->6, source "
                      "ordered invalidation and native x86 CDECL balanced; "
                      "original engine/retail registration BLOCKED" :
                      phase1762Fixture?
                      "PASS Phase1762 loaded PE32 client.dll: source solidflags "
                      "custom 16-bit write, ordered 0xC0/0x04 event paths, "
                      "native x86 CDECL balanced; retail/dependent calls BLOCKED" :
                      phase1761Fixture?
                      "PASS Phase1761 loaded diagnostic PE32 client.dll: "
                      "four collision receive predicates with ordered "
                      "dirty/invalidation host-only witness, MSVC x86 "
                      "CDECL ESP balanced; solid/bounds callbacks and "
                      "retail network registration BLOCKED" :
                      phase1760Fixture?
                      "PASS Phase1760 loaded diagnostic PE32 client.dll: "
                      "three original nested receive leaves execute with "
                      "source tick unwrap, PredictableID DWORD setter and "
                      "simulated byte; MSVC CDECL ESP balanced; "
                      "collision callbacks and engine registration BLOCKED" :
                      phase1759Fixture?
                      "PASS Phase1759 real loaded PE32 client.dll: "
                      "DT_World->24x60B DT_BaseEntity plus original "
                      "DT_AnimTimeMustBeFirst 1, DT_PredictableId 2 "
                      "and DT_CollisionProperty 8 nested 60B RecvProps "
                      "with verified source table/name/field offsets; "
                      "native pointer graph and disabled custom setters "
                      "preserved, engine ClientClass.recvTable NULL" :
                      phase1758Fixture?
                      "PASS Phase1758 loaded PE32 client.dll: "
                      "actual DT_World baseclass to host DT_BaseEntity "
                      "24x60B parent table link, source field names "
                      "and offsets, source 748B builder authority, "
                      "native float/Vec3 CDECL proxy writes, strict "
                      "custom/nested proxy refusal and game-facing "
                      "ClientClass.recvTable NULL; retail engine BLOCKED" :
                      phase1756Fixture?
                      "PASS Phase1756 real native PE32 client.dll: nine "
                      "actual 60B typed RecvProp structures and 20B "
                      "RecvTable source ABI, original type/offset/stride "
                      "and eight local CDECL float, vector, int8 proxy "
                      "callbacks writing original CWorld fields with "
                      "native stack cleanup; baseclass and engine "
                      "decoder remain BLOCKED" :
                      phase1755Fixture?
                      "PASS Phase1755 loaded PE32 client.dll: original "
                      "DT_World 9 x 60-byte RecvProp source metadata, "
                      "baseclass plus eight declared source property names "
                      "and CWorld owner offsets, original constructor "
                      "table ptr/count/DT_World name, real native "
                      "GetClientClass through world+8 tertiary vtable; "
                      "recvproxy and engine table registration BLOCKED" :
                      phase1754Fixture?
                      "PASS Phase1754 actual loaded PE32 client.dll: "
                      "original six-DWORD ClientClass descriptor offsets "
                      "and 24B ABI, source CWorld network class name, "
                      "native CDECL creator pointer to 40B source route, "
                      "source +0x94 MSVC RET8 world wrapper, zero event/next "
                      "and ID; true receive table deliberately NULL and "
                      "retail registration BLOCKED" :
                      phase1753Fixture?
                      "PASS Phase1753 loaded PE32 client.dll: complete "
                      "source 40B ClientClass native cdecl creator calls "
                      "real CWorld primary+0x94 two-arg MSVC x86 RET8 "
                      "44B wrapper ABI, owner+0x480 and synthetic "
                      "global resets, strictly host-only gate refusal "
                      "and explicit opt-in creator +8 result; real 75B "
                      "engine initializer and ClientClass game registration "
                      "remain BLOCKED" :
                      phase1752Fixture?
                      "PASS Phase1752 loaded native PE32 client.dll: "
                      "source-authenticated 116B node growth policy "
                      "4-to-8, real host reallocation of exact 8B nodes "
                      "across native DLL boundary, 16-bit list highwater "
                      "and free-index reuse, original networkable and "
                      "manager callbacks, 1200B CWorld and spatial handoff; "
                      "retail CRT and engine allocations remain BLOCKED" :
                      phase1751Fixture?
                      "PASS Phase1751 real loaded native PE32 client.dll: "
                      "authentic CClientEntityList callbacks and bounded "
                      "source 8B render node alloc/unlink, 16-bit index0 "
                      "recycled by freeHead, source head/tail/count/highwater "
                      "and mirror offset+4, two insertion/removal cycles, "
                      "native x86 parent RET8 with game engine still BLOCKED" :
                      "PASS Phase1750 real loaded native PE32 client.dll: "
                      "authentic CClientEntityList OnAddEntity/OnRemoveEntity "
                      "parent virtual roles, separate base add/remove stages, "
                      "source CWorld+8 networkable, three 3B zero helpers, "
                      "157B/161B manager source order, two 16-bit render "
                      "handle field writes via synthetic collector, raw "
                      "entity serial reuse, 0xB4 invalidation and original "
                      "highwater callback ordering; RET8 x86 ABI; "
                      "retail engine callbacks and render allocator BLOCKED");
            return 0;
        }
#endif
        constexpr unsigned kIndex=7u;
        constexpr std::uint32_t kFirstHandle=0x01234007u;
        constexpr std::uint32_t kSecondHandle=0x01235007u;
        if(!invoke_two_void(reinterpret_cast<void*>(base),
                            parentSlots[0],fixtureEntity,kFirstHandle))
            return fail(39,"native parent slot0 register RET8 stack balance");
        // Original CWorld primary virtual +0x44 is dispatched via the
        // independently compiled client module, not a standalone EXE.
        if(!invoke_noarg_ptr(fixtureEntity,worldPrimary[17u],
                             reinterpret_cast<std::uintptr_t>(fixtureEntity)+0x10u) ||
           static_cast<const std::uint8_t*>(fixtureEntity)[0x24u]!=1u ||
           read32(fixtureEntity,0x28u)!=0u)
            return fail(49,"real client.dll CWorld primary virtual +0x44");
#if defined(SIN_PHASE1748_TEST_HANDLE)
        if(phase1748Fixture && read32(fixtureEntity,0xB4u)!=kFirstHandle)
            return fail(57,"original CBaseEntityList AddAtSlot did not call SetRefEHandle");
#endif
        if(read32(reinterpret_cast<void*>(base),
                  api::kOriginalRawOffset+
                  kIndex*api::kOriginalRawStride)!=
                  reinterpret_cast<std::uintptr_t>(fixtureEntity) ||
           read32(reinterpret_cast<void*>(base),
                  api::kOriginalRawOffset+
                  kIndex*api::kOriginalRawStride+4u)!=0x1234u)
            return fail(40,"actual client.dll source raw 16B slot not initialized");
        if(!invoke_one(secondary,slots[0],kIndex,
                       reinterpret_cast<std::uintptr_t>(fixtureEntity)) ||
           !invoke_one(secondary,slots[1],kFirstHandle,
                       reinterpret_cast<std::uintptr_t>(fixtureEntity)) ||
           !invoke_one(secondary,slots[2],kFirstHandle,
                       reinterpret_cast<std::uintptr_t>(fixtureEntity)) ||
           !invoke_one(secondary,slots[3],kIndex,
                       reinterpret_cast<std::uintptr_t>(fixtureEntity)) ||
           !invoke_one(secondary,slots[4],kFirstHandle,
                       reinterpret_cast<std::uintptr_t>(fixtureEntity)) ||
           !invoke_one(secondary,slots[5],0u,1u) ||
           !invoke_one(secondary,slots[5],1u,1u) ||
           !invoke_int(secondary,slots[6],static_cast<int>(kIndex)))
            return fail(41,"live synthetic entity through all six read slots");
        if(!invoke_one(secondary,slots[2],0x01235007u,0u) ||
           !invoke_one(secondary,slots[1],0x01235007u,0u) ||
           !invoke_one(secondary,slots[4],0x01235007u,0u))
            return fail(42,"wrong 15-bit serial must never resolve");
        if(!invoke_two_void(reinterpret_cast<void*>(base),
                            parentSlots[1],fixtureEntity,kFirstHandle) ||
           !invoke_one(secondary,slots[0],kIndex,0u) ||
           !invoke_one(secondary,slots[2],kFirstHandle,0u) ||
           !invoke_one(secondary,slots[3],kIndex,0u) ||
           !invoke_one(secondary,slots[5],0u,0u) ||
           !invoke_int(secondary,slots[6],-1) ||
           read32(reinterpret_cast<void*>(base),
                  api::kOriginalRawOffset+
                  kIndex*api::kOriginalRawStride+4u)!=0x1235u)
            return fail(43,"source fixture unlink and serial invalidation");
#if defined(SIN_PHASE1748_TEST_HANDLE)
        if(phase1748Fixture &&
           read32(fixtureEntity,0xB4u)!=api::kInvalidEhandle)
            return fail(58,"original RemoveAtSlot did not clear CWorld source handle");
#endif
        // Re-add to the same physical slot using the incremented
        // serial. Original 12-bit index/15-bit serial lookup remains
        // stable on the exact CreateInterface secondary object.
        if(!invoke_two_void(reinterpret_cast<void*>(base),
                            parentSlots[0],fixtureEntity,kSecondHandle) ||
           !invoke_one(secondary,slots[2],kFirstHandle,0u) ||
           !invoke_one(secondary,slots[1],kSecondHandle,
                       reinterpret_cast<std::uintptr_t>(fixtureEntity)) ||
           !invoke_two_void(reinterpret_cast<void*>(base),
                            parentSlots[1],fixtureEntity,kSecondHandle) ||
           !invoke_one(secondary,slots[0],kIndex,0u))
            return fail(44,"native slot reuse and stale serial isolation");
#if defined(SIN_PHASE1748_TEST_HANDLE)
        if(phase1748Fixture &&
           read32(fixtureEntity,0xB4u)!=api::kInvalidEhandle)
            return fail(59,"reused source CWorld handle not invalid after second unlink");
#endif
        // Even in the synthetic-only live build, an arbitrary entity
        // pointer presented to the real parent vtable must terminate.
        // This child process sends the untrusted g_predict pointer and
        // verifies the same fail-closed diagnostic exit used by retail.
        if(!check_guard_in_child(argv[1]))
            return fail(47,"fixture accepted untrusted entity pointer");
        if(!invoke_void(client,clientVtable[1]) ||
           create(api::kInterfaceName,nullptr) ||
           token()!=nullptr)
            return fail(45,"fixture owner must revoke on original client shutdown");
        std::puts(phase1749Fixture?
                  "PASS Phase1749 loaded PE32 native client DLL: all six "
                  "source-2006 CWorld primary virtual +0x0C..+0x20 "
                  "subobject getter methods, actual MSVC x86 RET0, "
                  "module-owned executable pointers, source +0x10 "
                  "networkable and +0x1C renderable owner returns, "
                  "prior source handle callbacks, entity-list and "
                  "SpatialPartition001 host handoff; manager rendering "
                  "callbacks remain BLOCKED" :
                  phase1748Fixture?
                  "PASS Phase1748 loaded PE32 client DLL: complete source "
                  "CWorld vtable+4/+8 native SetRefEHandle/GetRefEHandle, "
                  "MSVC RET4/RET0, exact owner+0xB4 writes and FFFF "
                  "on original entity register/remove slot order, "
                  "native SpatialPartition001 factory roundtrip; "
                  "game engine callbacks BLOCKED" :
                  phase1747Fixture?
                  "PASS Phase1747 actual loaded PE32 client DLL: "
                  "VClient011 21-name original factory route, captured "
                  "host SpatialPartition001 from appFactory, real "
                  "CWorld owner+0x16C source getter, cross-DLL native "
                  "MSVC virtual +4/+8 create/destroy, 16-bit FFFF "
                  "lifecycle, entity registration, native vtable "
                  "dispatch and shutdown; retail engine BLOCKED" :
                  "PASS Phase1746 actual loaded PE32 fixture-only client DLL: "
                  "CreateInterface VClient011/EntityList003, original 21 "
                  "engine factory queries, real primary virtual RET8 "
                  "registration/removal, all nine native secondary slots, "
                  "4096x16 raw records, serial stale rejection and reuse, "
                  "empty-state after unlink, shutdown revocation. "
                  "Production client.dll still refuses entity callbacks.");
        return 0;
    }

    // Verify ALL 9 real MSVC vcall slot return and cleanup ABIs.
    if(!invoke_one(secondary,slots[0],0u,0u) ||
       !invoke_one(secondary,slots[0],4095u,0u) ||
       !invoke_one(secondary,slots[0],4096u,0u) ||
       !invoke_one(secondary,slots[0],0xFFFFFFFFu,0u))
        return fail(24,"slot0 GET networkable RET4 safe absent");
    if(!invoke_one(secondary,slots[1],0u,0u) ||
       !invoke_one(secondary,slots[1],api::kInvalidEhandle,0u))
        return fail(25,"slot1 GET networkable from handle RET4");
    if(!invoke_one(secondary,slots[2],0u,0u) ||
       !invoke_one(secondary,slots[2],api::kInvalidEhandle,0u) ||
       !invoke_one(secondary,slots[2],0x10000000u,0u))
        return fail(26,"slot2 GET unknown handle resolution RET4");
    if(!invoke_one(secondary,slots[3],0u,0u) ||
       !invoke_one(secondary,slots[3],4095u,0u) ||
       !invoke_one(secondary,slots[3],0xFFFFFFFFu,0u) ||
       !invoke_one(secondary,slots[3],4096u,0u))
        return fail(27,"slot3 GET entity by signed index RET4");
    if(!invoke_one(secondary,slots[4],0u,0u) ||
       !invoke_one(secondary,slots[4],api::kInvalidEhandle,0u))
        return fail(28,"slot4 GET entity from handle RET4");
    if(!invoke_one(secondary,slots[5],0u,0u) ||
       !invoke_one(secondary,slots[5],1u,0u) ||
       !invoke_int(secondary,slots[6],-1))
        return fail(29,"count and highest original native ABI RET4/RET0");
    if(!invoke_one_void(secondary,slots[7],2048u) ||
       !invoke_int(secondary,slots[8],2048) ||
       read32(secondary,api::kOriginalSecondaryMaxEntities)!=2048u ||
       !invoke_one_void(secondary,slots[7],4096u) ||
       !invoke_int(secondary,slots[8],4096) ||
       !invoke_one_void(secondary,slots[7],0u) ||
       !invoke_int(secondary,slots[8],0))
        return fail(30,"slot7 setter RET4 and slot8 getter RET0");
    // The test confirms the future requested *next* interface is
    // still denied. We did not conjure a centerprint/leaf object.
    if(create("VCENTERPRINT002",nullptr) ||
       create("ClientLeafSystem001",nullptr) ||
       create("VClientEntityList004",nullptr))
        return fail(31,"cannot invent next unimplemented factories");
    if(GetProcAddress(module,"SiNTestGetNativeEntityTokenPhase1746") ||
       GetProcAddress(module,"SiNTestRunSpatialFactoryRoundTripPhase1747") ||
       GetProcAddress(module,"SiNTestBeginBaseInsertPhase1750") ||
       GetProcAddress(module,"SiNTestPrepareBaseRemovePhase1750") ||
       GetProcAddress(module,"SiNTestFinalizeBaseRemovePhase1750") ||
       GetProcAddress(module,"SiNTestGetHostRenderableListStatePhase1751") ||
       GetProcAddress(module,"SiNTestRunRenderGrowthProbePhase1752") ||
       GetProcAddress(module,"SiNTestCallWorldClientClassCreatorPhase1753") ||
       GetProcAddress(module,"SiNTestSetHostClientClassGatePhase1753") ||
       GetProcAddress(module,"SiNTestReadClientClassWitnessPhase1753") ||
       GetProcAddress(module,"SiNTestGetClientClassDescriptorPhase1754") ||
       GetProcAddress(module,"SiNTestGetWorldRecvTableMetadataPhase1755") ||
       GetProcAddress(module,"SiNTestGetNativeWorldRecvPropsPhase1756") ||
       GetProcAddress(module,"SiNTestGetWorldBaseEntityLinkPhase1758") ||
       GetProcAddress(module,"SiNTestGetWorldNestedBaseEntityLinkPhase1759") ||
       GetProcAddress(module,"SiNTestSetHostClientAnimationClockPhase1760") ||
       GetProcAddress(module,"SiNTestGetWorldNestedLeafProxiesPhase1760") ||
       GetProcAddress(module,"SiNTestInstallHostCollisionChangePhase1761") ||
       GetProcAddress(module,"SiNTestReadHostCollisionEventsPhase1761") ||
       GetProcAddress(module,"SiNTestGetWorldCollisionChangePhase1761") ||
       GetProcAddress(module,"SiNTestInstallHostSolidFlagsPhase1762") ||
       GetProcAddress(module,"SiNTestReadHostSolidFlagsEventsPhase1762") ||
       GetProcAddress(module,"SiNTestGetWorldSolidFlagsPhase1762") ||
       GetProcAddress(module,"SiNTestInstallHostSolidPhase1763") ||
       GetProcAddress(module,"SiNTestConfigureHostSolidProbePhase1763") ||
       GetProcAddress(module,"SiNTestReadHostSolidEventsPhase1763") ||
       GetProcAddress(module,"SiNTestGetWorldSolidPhase1763") ||
       GetProcAddress(module,"SiNTestInstallHostBoundsPhase1764") ||
       GetProcAddress(module,"SiNTestReadHostBoundsEventsPhase1764") ||
       GetProcAddress(module,"SiNTestSetHostBoundsRadiusKnownPhase1764") ||
       GetProcAddress(module,"SiNTestGetWorldBoundsPhase1764") ||
       GetProcAddress(module,"SiNTestInstallHostBaseDefaultsPhase1765") ||
       GetProcAddress(module,"SiNTestGetWorldBaseDefaultsPhase1765") ||
       GetProcAddress(module,"SiNTestInstallHostSimulationTimePhase1766") ||
       GetProcAddress(module,"SiNTestGetWorldSimulationTimePhase1766") ||
       GetProcAddress(module,"SiNTestInstallHostEffectsPhase1767") ||
       GetProcAddress(module,"SiNTestReadHostEffectsEventsPhase1767") ||
       GetProcAddress(module,"SiNTestGetWorldEffectsPhase1767") ||
       GetProcAddress(module,"SiNTestInstallHostEveryTickPhase1768") ||
       GetProcAddress(module,"SiNTestReadHostEveryTickEventsPhase1768") ||
       GetProcAddress(module,"SiNTestGetWorldEveryTickPhase1768") ||
       GetProcAddress(module,"SiNTestInstallHostMovePhase1769") ||
       GetProcAddress(module,"SiNTestGetWorldMovePhase1769") ||
       GetProcAddress(module,"SiNTestInstallHostHandlesPhase1770") ||
       GetProcAddress(module,"SiNTestGetWorldHandlesPhase1770"))
        return fail(46,"production client.dll accidentally exports fixture-only native services");
    if(!check_guard_in_child(argv[1]))
        return fail(32,"source parent register RET8 must terminate not fabricate entities");
    if(!invoke_void(client,clientVtable[1]) ||
       create(api::kInterfaceName,nullptr) ||
       create("VClientPrediction001",nullptr))
        return fail(33,"client Shutdown revokes both source factory gates");
    if(!env("SIN_INDEPENDENT_CLIENT_ENTITYLIST_FACTORY_PROBE","0") ||
       create(api::kInterfaceName,nullptr))
        return fail(34,"entity factory unavailable after opting out");
    // The original engine may hold the secondary pointer after
    // the LoadLibrary caller releases its own reference. Pinning
    // the actual module protects its native vptr code.
    const auto retained=module;
    if(!FreeLibrary(module) ||
       GetModuleHandleA("client.dll")!=retained)
        return fail(35,"owner VClientEntityList003 vptr module pin lifetime");
    std::puts("PASS Phase1689 actual production PE32 client.dll: "
              "21 original VClient011 factory dependencies, "
              "original VClientPrediction001 available, "
              "source secondary VClientEntityList003 +0x10014 from "
              "raw original 4096x16 owner +4, all 3 parent and "
              "9 secondary native MSVC vtable members DLL-owned, "
              "exact original secondary live/max/flagged/highwater/"
              "4096x8 mirror byte offsets, all nine actual "
              "native slot ESP return ABIs, source-faithful "
              "empty entity state, restricted mutable max entities, "
              "default/session gates, shutdown revocation, "
              "fatal parent registration child test, module pin. "
              "No original game runtime or gameplay proven.");
    return 0;
}
