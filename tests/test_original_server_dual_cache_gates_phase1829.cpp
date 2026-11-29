// Phase1829: original 2006 PE32 576B SCENE.CACHE and
// MODELSOUNDS.CACHE source fast paths at the final two mandatory
// server GameDLL Init BOOL gates after original AutoGameSystem Init.
// This tests SOURCE state transition and vtable+0x08 Open semantics
// with host-private original-free synthetic file probes only.
#include "sin_compat/original_server_dual_cache_gates_phase1829.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>
namespace gates=sin_compat::original_server_dual_cache_gates_phase1829;

struct Host final:gates::IHost {
    bool scenePresent=false;
    bool modelSoundsPresent=false;
    bool failScene=false;
    bool failSounds=false;
    bool failCallback=false;
    std::uint32_t callbackValue=0x5EEDCAFEu;
    std::size_t openCalls=0u;
    std::size_t optionalCallbackCalls=0u;
    std::vector<std::string> opens{};
    bool ProbeOriginalFileOpen(
        const char* name,const char* mode,const char* id,
        bool& present) noexcept override {
        ++openCalls;
        if(std::string(mode)!="rb" || std::string(id)!="MOD")
            return false;
        opens.emplace_back(name);
        if(std::string(name)=="scene.cache") {
            if(failScene)return false;
            present=scenePresent;
        }else if(std::string(name)=="modelsounds.cache") {
            if(failSounds)return false;
            present=modelSoundsPresent;
        }else return false;
        return true;
    }
    bool OriginalOptionalVersionCallback(
        std::uint32_t object,std::uint32_t& result) noexcept override {
        assert(object==gates::kOriginalFirstObjectVA ||
               object==gates::kOriginalSecondObjectVA);
        ++optionalCallbackCalls;
        if(failCallback)return false;
        result=callbackValue;
        return true;
    }
};
static void TestBothSourceFastPaths() {
    Host host{};
    const auto both=gates::TryBothOriginalMissingFileFastPaths(host);
    assert(both.passedBothOriginalMissingFileFastPaths &&
           both.sourceBooleanGatesReturnedTrue==2u &&
           both.failedOriginalGameDLLInitCallVA==0u &&
           !both.completeOriginalGameDLLInit &&
           host.openCalls==2u &&
           host.opens.size()==2u &&
           host.opens[0u]=="scene.cache" &&
           host.opens[1u]=="modelsounds.cache");
    assert(both.scene.status==gates::Status::MissingFileIsOriginalSuccess &&
           both.modelSounds.status==gates::Status::MissingFileIsOriginalSuccess);
    assert(both.scene.originalReturnAL && both.modelSounds.originalReturnAL &&
           both.scene.sourceFileOpenReturnedNull &&
           both.modelSounds.sourceFileOpenReturnedNull);
    assert(both.scene.state.initialized &&
           both.modelSounds.state.initialized &&
           both.scene.state.needsRebuild &&
           both.modelSounds.state.needsRebuild);
    assert(both.scene.sourceOwnerVA==0x22503EE0u &&
           both.modelSounds.sourceOwnerVA==0x224F0388u);
    assert(both.scene.originalCallsiteVA==0x221E7930u &&
           both.modelSounds.originalCallsiteVA==0x221E7939u);
}
int main() {
    assert(!gates::CanPublishRetailModules());
    static_assert(gates::kOriginalReaderBytes==576u);
    static_assert(gates::kOriginalWrapperBytes==10u);
    static_assert(gates::kOriginalInitializedOffset==0x3Du);
    static_assert(gates::kOriginalOpenVirtualByteOffset==0x08u);
    static_assert(gates::kOriginalGates[0u].sourceFileVersion==3u);
    static_assert(gates::kOriginalGates[1u].sourceFileVersion==2u);
    TestBothSourceFastPaths();
    for(std::size_t i=0u;i<512u;++i)TestBothSourceFastPaths();

    // Original initialized=true is unconditional success without
    // opening either cache file, even if a stale dirty flag is set.
    {
        Host h{};
        gates::SourceState scene{true,true,23u};
        gates::SourceState sounds{true,false,42u};
        const auto r=gates::TryBothOriginalMissingFileFastPaths(h,scene,sounds);
        assert(r.passedBothOriginalMissingFileFastPaths &&
               r.scene.status==gates::Status::PreviouslyInitializedIsOriginalSuccess &&
               r.modelSounds.status==gates::Status::PreviouslyInitializedIsOriginalSuccess &&
               h.openCalls==0u &&
               r.scene.state.callbackResult==23u &&
               r.modelSounds.state.callbackResult==42u);
    }
    // Name=NULL or "" is native AL=false, but +0x3D is
    // ALREADY set to one by the original BEFORE filename check.
    {
        Host h{};
        const auto broken=gates::TryOriginalFastPath(
            h,gates::kOriginalGates[0u],{},0u,false,"");
        assert(broken.status==gates::Status::OriginalInvalidRepositoryName &&
               !broken.originalReturnAL && broken.state.initialized &&
               !broken.state.needsRebuild && h.openCalls==0u);
        // Subtle original behavior: a SECOND call on the same
        // state now returns AL=1 through the early guard.
        const auto again=gates::TryOriginalFastPath(
            h,gates::kOriginalGates[0u],broken.state,0u,false,"");
        assert(again.status==gates::Status::PreviouslyInitializedIsOriginalSuccess &&
               again.originalReturnAL && h.openCalls==0u);
    }
    // Existing cache files enter the 576B native version/header
    // parsing path, not safely represented by this source model.
    {
        Host h{};h.scenePresent=true;
        const auto r=gates::TryBothOriginalMissingFileFastPaths(h);
        assert(!r.passedBothOriginalMissingFileFastPaths &&
               r.sourceBooleanGatesReturnedTrue==0u &&
               r.failedOriginalGameDLLInitCallVA==0x221E7930u &&
               r.scene.status==gates::Status::PresentCacheNeedsUnimplementedParser &&
               !r.scene.originalReturnAL &&
               r.scene.filesystemOpenAttempts==1u &&
               h.openCalls==1u);
    }
    {
        Host h{};h.modelSoundsPresent=true;
        const auto r=gates::TryBothOriginalMissingFileFastPaths(h);
        assert(!r.passedBothOriginalMissingFileFastPaths &&
               r.sourceBooleanGatesReturnedTrue==1u &&
               r.failedOriginalGameDLLInitCallVA==0x221E7939u &&
               r.modelSounds.status==gates::Status::PresentCacheNeedsUnimplementedParser &&
               !r.modelSounds.originalReturnAL && h.openCalls==2u);
    }
    {
        Host h{};h.failScene=true;
        const auto r=gates::TryBothOriginalMissingFileFastPaths(h);
        assert(!r.passedBothOriginalMissingFileFastPaths &&
               r.scene.status==gates::Status::HostFilesystemUnavailable &&
               r.scene.state.initialized &&
               !r.scene.originalReturnAL &&
               r.sourceBooleanGatesReturnedTrue==0u &&
               h.openCalls==1u);
    }
    {
        Host h{};h.failSounds=true;
        const auto r=gates::TryBothOriginalMissingFileFastPaths(h);
        assert(!r.passedBothOriginalMissingFileFastPaths &&
               r.modelSounds.status==gates::Status::HostFilesystemUnavailable &&
               r.modelSounds.state.initialized &&
               r.sourceBooleanGatesReturnedTrue==1u);
    }
    // Original optional +0x40 function, when nonnull, returns
    // a token stored at +0x44 before filesystem Open.
    {
        Host h{};
        const auto r=gates::TryOriginalFastPath(
            h,gates::kOriginalGates[0u],{},0u,true);
        assert(r.originalReturnAL &&
               r.sourceCallbackAttempted &&
               r.state.callbackResult==0x5EEDCAFEu &&
               h.openCalls==1u && h.optionalCallbackCalls==1u);
    }
    {
        Host h{};h.failCallback=true;
        const auto r=gates::TryOriginalFastPath(
            h,gates::kOriginalGates[1u],{},1u,true);
        assert(r.status==gates::Status::HostOptionalCallbackRejected &&
               r.state.initialized &&
               !r.originalReturnAL && h.openCalls==0u);
    }
    std::puts("PASS Phase1829 513 dual native original scene.cache/modelsounds.cache missing-file BOOL success, 576B state flags, vtable FS Open rb/MOD, existing-file guard, 7 fail/early tests; original-free");
    return 0;
}
