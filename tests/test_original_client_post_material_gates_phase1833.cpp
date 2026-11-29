// Phase1833: original 2006 PE32 client.dll entire 1220B Init
// selected mandatory post-material gate source semantics.
//
// Source only. Host callbacks NEVER execute original commercial
// client.dll code, and do not claim a working Windows game client.
#include "sin_compat/original_client_post_material_gates_phase1833.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>
namespace source=sin_compat::original_client_post_material_gates_phase1833;
struct Host final:source::IHost {
    bool noSurface=false;
    bool rejectSurfaceCallback=false;
    bool rejectSurfaceStore=false;
    bool rejectFinal=false;
    std::size_t rejectGateIndex=static_cast<std::size_t>(-1);
    std::size_t failGateResultIndex=static_cast<std::size_t>(-1);
    std::size_t rejectRegistrationIndex=static_cast<std::size_t>(-1);
    std::size_t gateCalls=0u,surfaceCalls=0u,stores=0u,registrationCalls=0u,finalCalls=0u;
    std::vector<std::uint32_t> staticObjects{};
    std::uint32_t savedSurface=0u;
    std::uint32_t secondInitArgument=0x32323232u;
    std::uint32_t engineFactory=0x31313131u;
    std::uint32_t materialSystem=0x33333333u;
    bool SyntheticOriginalDirectBoolCall(
        std::uint32_t site,std::uint32_t target,
        std::uint32_t arg0,std::uint32_t arg1,
        bool& originalReturnAL) noexcept override {
        const auto i=gateCalls++;
        assert(i<source::kDirectGates.size());
        const auto& g=source::kDirectGates[i];
        assert(site==g.originalCallsiteVA && target==g.originalTargetVA);
        const auto expected0=i==1u?0x800u:i==2u?engineFactory:
                              i==4u?secondInitArgument:0u;
        const auto expected1=i==1u?materialSystem:0u;
        assert(arg0==expected0 && arg1==expected1);
        if(i==rejectGateIndex)return false;
        originalReturnAL=i!=failGateResultIndex;
        return true;
    }
    bool SyntheticSurfaceVirtualSlotTwo(
        const char* version,std::uint32_t& result) noexcept override {
        assert(std::strcmp(version,"MatSystemSurface003")==0);
        ++surfaceCalls;
        if(rejectSurfaceCallback)return false;
        result=noSurface?0u:0x34343434u;
        return true;
    }
    bool StoreOriginalGlobal(
        std::uint32_t originalSourceVA,std::uint32_t token) noexcept override {
        assert(originalSourceVA==0x2433F6D0u);
        ++stores;
        if(rejectSurfaceStore)return false;
        savedSurface=token;return true;
    }
    bool SyntheticRegisterStaticObject(
        std::uint32_t site,std::uint32_t object) noexcept override {
        const auto i=registrationCalls++;
        assert(i<source::kOriginalGetters.size());
        assert(site==source::kOriginalGetters[i].originalVirtualCallsiteVA);
        assert(object==source::kOriginalGetters[i].originalReturnStaticObjectVA);
        if(i==rejectRegistrationIndex)return false;
        staticObjects.push_back(object);
        return true;
    }
    bool SyntheticFinalSideEffect(std::uint32_t target) noexcept override {
        assert(target==0x240FCDD0u);
        ++finalCalls;return !rejectFinal;
    }
};
static source::Result Run(Host& host,bool bypass) {
    return source::RunSelectedSource(
        host,host.engineFactory,host.secondInitArgument,
        host.materialSystem,bypass);
}
int main() {
    static_assert(source::kOriginalFullClientInitBytes==1220u);
    static_assert(source::kOriginalFullClientInitVA==0x240FE0E0u);
    static_assert(source::kOriginalStaticGetterCount==3u);
    assert(!source::CanPublishRetailModules());
    // Default mode cannot skip original post-material Init helpers
    // just because a test harness has injected fake providers.
    {
        Host h{};
        const auto r=Run(h,false);
        assert(r.code==source::Code::UnimplementedOriginalSideEffectsBeforeGate &&
               r.stage==source::Stage::BeforeFirstOriginalGate &&
               r.sourceDirectBoolCalls==0u &&
               !r.fullOriginalClientInitReconstructed &&
               !r.independentWindowsClientRunnable &&
               h.gateCalls==0u && h.surfaceCalls==0u);
    }
    // Explicit synthetic-only source witness: all five original
    // mandatory BOOL helpers and MatSystemSurface native virtual
    // require success; three returned source singleton pointers are
    // passed through exact original native vtable+0x24 registry.
    for(std::size_t i=0u;i<512u;++i) {
        Host h{};
        const auto r=Run(h,true);
        assert(r.code==source::Code::SyntheticSourceReachedOriginalClientTrueExit &&
               r.stage==source::Stage::SelectedOriginalClientTrueExit &&
               r.sourceSelectedReturnWouldBeTrue &&
               !r.fullOriginalClientInitReconstructed &&
               !r.independentWindowsClientRunnable &&
               r.sourceDirectBoolCalls==5u &&
               r.sourceVirtualRequiredQueries==1u &&
               r.sourceStaticGettersUsed==3u &&
               r.sourceRegistrationVtableCalls==3u &&
               r.originalSurfacePointerToken==0x34343434u &&
               h.savedSurface==0x34343434u &&
               h.gateCalls==5u && h.surfaceCalls==1u &&
               h.registrationCalls==3u && h.finalCalls==1u);
        for(std::size_t n=0u;n<3u;++n)
            assert(h.staticObjects[n]==
                   source::kOriginalGetters[n].originalReturnStaticObjectVA);
    }
    // Source six mandatory gating conditions: 5 direct BOOL
    // function returns and 1 required virtual surface interface.
    for(std::size_t failed=0u;failed<5u;++failed) {
        Host h{};h.failGateResultIndex=failed;
        const auto r=Run(h,true);
        assert(r.code==source::Code::OriginalRequiredDirectBoolFailed &&
               r.stage==source::Stage::RequiredDirectBool &&
               r.sourceFailureVA==source::kDirectGates[failed].originalCallsiteVA &&
               r.sourceDirectBoolCalls==failed+1u &&
               h.gateCalls==failed+1u &&
               r.sourceRegistrationVtableCalls==0u);
    }
    {
        Host h{};h.noSurface=true;
        const auto r=Run(h,true);
        assert(r.code==source::Code::OriginalSurfaceInterfaceMissing &&
               r.sourceFailureVA==0x240FE3E6u &&
               r.sourceDirectBoolCalls==3u &&
               r.sourceVirtualRequiredQueries==1u &&
               h.savedSurface==0u && h.registrationCalls==0u);
    }
    for(std::size_t rejected=0u;rejected<5u;++rejected) {
        Host h{};h.rejectGateIndex=rejected;
        const auto r=Run(h,true);
        assert(r.code==source::Code::SyntheticHostRefusedRequiredCall &&
               r.sourceFailureVA==source::kDirectGates[rejected].originalCallsiteVA &&
               r.sourceDirectBoolCalls==rejected);
    }
    {
        Host h{};h.rejectSurfaceCallback=true;
        const auto r=Run(h,true);
        assert(r.code==source::Code::SyntheticHostRefusedRequiredCall &&
               r.sourceDirectBoolCalls==3u &&
               h.surfaceCalls==1u && h.stores==0u);
    }
    {
        Host h{};h.rejectSurfaceStore=true;
        const auto r=Run(h,true);
        assert(r.code==source::Code::SyntheticHostRefusedRequiredCall &&
               r.sourceDirectBoolCalls==3u &&
               h.surfaceCalls==1u && h.stores==1u);
    }
    for(std::size_t rejected=0u;rejected<3u;++rejected) {
        Host h{};h.rejectRegistrationIndex=rejected;
        const auto r=Run(h,true);
        assert(r.code==source::Code::SyntheticHostRefusedStaticRegistration &&
               r.sourceFailureVA==
                    source::kOriginalGetters[rejected].originalVirtualCallsiteVA &&
               r.sourceStaticGettersUsed==rejected+1u &&
               r.sourceRegistrationVtableCalls==rejected &&
               h.finalCalls==0u);
    }
    {
        Host h{};h.rejectFinal=true;
        const auto r=Run(h,true);
        assert(r.code==source::Code::SyntheticHostRefusedRequiredCall &&
               r.sourceFailureVA==0x240FE590u &&
               h.registrationCalls==3u && h.finalCalls==1u &&
               !r.sourceSelectedReturnWouldBeTrue);
    }
    for(const bool invalidMaterial:{false,true}) {
        Host h{};
        if(invalidMaterial)h.materialSystem=0u;
        else h.engineFactory=0u;
        const auto r=Run(h,true);
        assert(r.code==source::Code::MissingOriginalFactoryContext &&
               h.gateCalls==0u);
    }
    std::puts("PASS Phase1833 original 1220B client post-material source: 512 five-BOOL+surface-gate/three exact 6B static getter virtual+0x24 selected true paths; 19 fail-stop cases; not a runnable game client DLL");
}
