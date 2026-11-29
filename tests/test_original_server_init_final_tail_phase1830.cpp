// Phase1830: original 875-byte server Init FINAL source tail.
// Does original optional VDebugOverlay003 acquisition, original
// 0x510-byte alloc, constructor and required stats slot+0x04,
// then original AL1 on BOTH alloc/NULL branches.
// SOURCE ONLY; all callbacks use synthetic host-owned objects.
#include "sin_compat/original_server_init_final_tail_phase1830.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <unordered_map>
#include <vector>

namespace tail=sin_compat::original_server_init_final_tail_phase1830;
struct Host final:tail::IHost {
    bool optionalDebugNull=false;
    bool allocationNull=false;
    bool failFactory=false,failGlobalDebug=false,failAllocation=false,
         failConstructor=false,failGlobalObject=false,failStats=false;
    std::uint32_t factoryToken=0x10010010u,statsToken=0x20020020u;
    std::uint32_t originalDebugToken=0x30030030u;
    std::uint32_t originalAllocationToken=0x50050050u;
    std::uint32_t constructedToken=0x60060060u;
    std::vector<std::string> events{};
    std::unordered_map<std::uint32_t,std::uint32_t> globals{};
    std::size_t factoryCalls=0u,allocCalls=0u,ctorCalls=0u,statsCalls=0u;
    bool OriginalEngineFactoryQuery(std::uint32_t engine,
        const char* version,std::uint32_t& result) noexcept override {
        assert(engine==factoryToken);
        assert(std::strcmp(version,"VDebugOverlay003")==0);
        ++factoryCalls;events.push_back("optional-engine-query");
        if(failFactory)return false;
        result=optionalDebugNull?0u:originalDebugToken;
        return true;
    }
    bool StoreOriginalGlobal(
        std::uint32_t va,std::uint32_t value) noexcept override {
        events.push_back(va==tail::kOriginalDebugInterfaceGlobalVA?
                         "store-overlay":"store-object");
        if(va==tail::kOriginalDebugInterfaceGlobalVA&&failGlobalDebug)
            return false;
        if(va==tail::kOriginalAllocatedObjectGlobalVA&&failGlobalObject)
            return false;
        globals[va]=value;
        return true;
    }
    bool OriginalAllocate(
        std::uint32_t bytes,std::uint32_t& allocation) noexcept override {
        assert(bytes==0x510u);
        events.push_back("alloc-0x510");
        ++allocCalls;
        if(failAllocation)return false;
        allocation=allocationNull?0u:originalAllocationToken;
        return true;
    }
    bool OriginalConstruct_220CB5D0(
        std::uint32_t allocation,std::uint32_t& object) noexcept override {
        assert(allocation==originalAllocationToken);
        events.push_back("constructor-0x220cb5d0");
        ++ctorCalls;
        if(failConstructor)return false;
        object=constructedToken;
        return true;
    }
    bool OriginalGameStatsVirtualSlotOne(
        std::uint32_t provider) noexcept override {
        assert(provider==statsToken);
        events.push_back("stats-vtable+0x04");
        ++statsCalls;return !failStats;
    }
};
static void NoFullGame(const tail::Result& result) {
    assert(!result.completeOriginalGameDllReconstruction);
    assert(!result.originalEngineBootProven);
}
static void CheckSuccess(bool nullDebug,bool nullAlloc) {
    Host h{};
    h.optionalDebugNull=nullDebug;
    h.allocationNull=nullAlloc;
    const auto r=tail::Run(h,h.factoryToken,h.statsToken);
    NoFullGame(r);
    assert(r.code==tail::Code::SourceSuccessfulTrue &&
           r.stage==tail::Stage::OriginalNativeReturnTrue &&
           r.sourceGlobalWrites==2u &&
           r.sourceGameStatsVirtualCalls==1u &&
           r.originalSourceReturnedAL &&
           r.sourceReachedNativeTrueExit &&
           r.optionalDebugOverlayWasNull==nullDebug &&
           r.originalNativeAllocationWasNull==nullAlloc);
    assert(h.factoryCalls==1u && h.allocCalls==1u &&
           h.statsCalls==1u && h.ctorCalls==(nullAlloc?0u:1u));
    assert(h.globals[tail::kOriginalDebugInterfaceGlobalVA]==
           (nullDebug?0u:h.originalDebugToken));
    assert(h.globals[tail::kOriginalAllocatedObjectGlobalVA]==
           (nullAlloc?0u:h.constructedToken));
    assert(r.selectedOriginalReturnVA==
           (nullAlloc?0x221E7997u:0x221E7978u));
    std::vector<std::string> expected{
        "optional-engine-query","store-overlay","alloc-0x510"};
    if(!nullAlloc)expected.push_back("constructor-0x220cb5d0");
    expected.push_back("store-object");
    expected.push_back("stats-vtable+0x04");
    assert(h.events==expected);
}
int main() {
    assert(!tail::CanPublishRetailModules());
    static_assert(tail::kOriginalFullServerInitBytes==875u);
    static_assert(tail::kOriginalAllocationBytes==0x510u);
    static_assert(tail::kOriginalGameStatsVirtualByteOffset==4u);
    for(std::size_t iter=0u;iter<128u;++iter) {
        CheckSuccess(false,false);CheckSuccess(true,false);
        CheckSuccess(false,true);CheckSuccess(true,true);
    }
    // A null optional debug interface is normal, not a fatal
    // missing version. Null allocation is ALSO original success,
    // with BOTH branches calling the stats provider once.
    {
        Host h{};
        auto r=tail::Run(h,0u,h.statsToken);
        assert(r.code==tail::Code::InvalidEngineContext &&
               h.events.empty());NoFullGame(r);
        r=tail::Run(h,h.factoryToken,0u);
        assert(r.code==tail::Code::InvalidEngineContext &&
               h.events.empty());NoFullGame(r);
    }
    {
        Host h{};h.failFactory=true;
        const auto r=tail::Run(h,h.factoryToken,h.statsToken);
        assert(r.code==tail::Code::DebugInterfaceFactoryHostFailure &&
               r.sourceGlobalWrites==0u && h.allocCalls==0u);
        NoFullGame(r);
    }
    {
        Host h{};h.failGlobalDebug=true;
        const auto r=tail::Run(h,h.factoryToken,h.statsToken);
        assert(r.code==tail::Code::DebugInterfaceGlobalStoreHostFailure &&
               r.sourceGlobalWrites==0u && h.allocCalls==0u);
        NoFullGame(r);
    }
    {
        Host h{};h.failAllocation=true;
        const auto r=tail::Run(h,h.factoryToken,h.statsToken);
        assert(r.code==tail::Code::AllocationHostFailure &&
               r.sourceGlobalWrites==1u && h.ctorCalls==0u);
        NoFullGame(r);
    }
    {
        Host h{};h.failConstructor=true;
        const auto r=tail::Run(h,h.factoryToken,h.statsToken);
        assert(r.code==tail::Code::ConstructorHostFailure &&
               r.sourceGlobalWrites==1u && h.ctorCalls==1u &&
               h.statsCalls==0u);
        NoFullGame(r);
    }
    {
        Host h{};h.failGlobalObject=true;
        const auto r=tail::Run(h,h.factoryToken,h.statsToken);
        assert(r.code==tail::Code::ObjectGlobalStoreHostFailure &&
               r.sourceGlobalWrites==1u &&
               h.statsCalls==0u);
        NoFullGame(r);
    }
    {
        Host h{};h.failStats=true;
        const auto r=tail::Run(h,h.factoryToken,h.statsToken);
        assert(r.code==tail::Code::GameStatsVirtualHostFailure &&
               r.sourceGlobalWrites==2u && h.statsCalls==1u &&
               !r.originalSourceReturnedAL);
        NoFullGame(r);
    }
    std::puts("PASS Phase1830 512 source-exact optional debug/0x510 alloc/constructor/stats final Init success tails, original no-alloc AL1, 8 source/host fail-stop paths; no original game DLL");
}
