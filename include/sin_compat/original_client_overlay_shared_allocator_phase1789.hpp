#pragma once
// Phase1789: original SiN 2006 PE32 621B m_AnimOverlay builder allocation
// and helper ALIAS topology. The five direct 0x2416FCF0 calls are evidence;
// other allocations via name-formatting helpers may exist. This header
// contains NO original heap pointer, free callback, or engine ABI binding.
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>

namespace sin_compat::original_client_overlay_shared_allocator_phase1789 {
inline constexpr std::uint32_t kOriginalBuilderVA=0x241271B0u;
inline constexpr std::uint32_t kOriginalBuilderAllocatorVA=0x2416FCF0u;
inline constexpr std::uint32_t kOriginalEquivalentAllocatorVA=0x2416F8F0u;
inline constexpr std::uint32_t kOriginalFreeWrapperVA=0x2416FD60u;
inline constexpr std::uint32_t kOriginalEquivalentFreeWrapperVA=0x2416F940u;
inline constexpr std::uint32_t kSourceHelperBytes=28u;
inline constexpr std::uint32_t kSourceRecvPropBytes=60u;
inline constexpr std::uint32_t kSourceRecvTableBytes=20u;
inline constexpr std::size_t kSourceOverlayLayerCount=15u;
inline constexpr std::size_t kSourceGeneratedDescriptors=kSourceOverlayLayerCount+1u;
inline constexpr std::size_t kDirectAllocCount=5u;
inline constexpr std::size_t kSourceHelperAllocationIndex=1u;
inline constexpr std::uint32_t kSourceRecvpHelperPointerOffset=20u;

enum class SourceAllocationRole : std::uint8_t {
    GeneratedRecvProps,
    SharedAuxContext,
    LengthRecvProp,
    LengthRecvTable,
    OverlayRecvTable
};
struct DirectRequest final {
    std::uint32_t originalCallSite;
    std::uint32_t bytes;
    SourceAllocationRole role;
};
inline constexpr std::array<DirectRequest,kDirectAllocCount> kOriginalDirectRequests{{
    {0x241271FEu,static_cast<std::uint32_t>(kSourceGeneratedDescriptors)*kSourceRecvPropBytes,
        SourceAllocationRole::GeneratedRecvProps},
    {0x24127233u,kSourceHelperBytes,SourceAllocationRole::SharedAuxContext},
    {0x2412728Au,kSourceRecvPropBytes,SourceAllocationRole::LengthRecvProp},
    {0x241272F5u,kSourceRecvTableBytes,SourceAllocationRole::LengthRecvTable},
    {0x241273B7u,kSourceRecvTableBytes,SourceAllocationRole::OverlayRecvTable},
}};
inline constexpr std::size_t kDirectRequestedBytes=1088u;
inline constexpr bool OriginalBuilderCallsFreeDirectly() noexcept {return false;}

// All 16 generated property descriptors have a non-owning pointer to
// the SAME 28B helper at RecvProp+0x14. These are synthetic WORD tokens,
// not dereferenceable original x86 addresses. No per-property free.
struct HostOwnershipGraph final {
    std::array<std::uint32_t,kDirectAllocCount> allocationTokens{};
    std::array<std::uint32_t,kSourceGeneratedDescriptors> helperAliasTokens{};
    bool graphValid=false;
    bool HasOriginalDestructionProof() const noexcept {return false;}
    bool CanInstallEnginePointers() const noexcept {return false;}
    bool CanFreeRetailAllocations() const noexcept {return false;}
};
inline bool TryBuildHostGraph(
    const std::array<std::uint32_t,kDirectAllocCount>& sourceTokens,
    HostOwnershipGraph& output) noexcept {
    for(std::size_t i=0u;i<sourceTokens.size();++i) {
        if(sourceTokens[i]==0u || (sourceTokens[i]&3u)!=0u)return false;
        for(std::size_t j=0u;j<i;++j)
            if(sourceTokens[i]==sourceTokens[j])return false;
    }
    HostOwnershipGraph candidate{};
    candidate.allocationTokens=sourceTokens;
    candidate.helperAliasTokens.fill(sourceTokens[kSourceHelperAllocationIndex]);
    candidate.graphValid=true;
    output=candidate;
    return true;
}
inline constexpr bool SourceDirectRequestsConsistent() noexcept {
    std::size_t total=0u;
    for(const auto& r:kOriginalDirectRequests)total+=r.bytes;
    return total==kDirectRequestedBytes &&
           kOriginalDirectRequests[0].bytes==960u &&
           kOriginalDirectRequests[1].bytes==28u &&
           kOriginalDirectRequests[2].bytes==60u &&
           kOriginalDirectRequests[3].bytes==20u &&
           kOriginalDirectRequests[4].bytes==20u;
}
inline constexpr bool CanPublishRetailNetworking() noexcept {return false;}
static_assert(SourceDirectRequestsConsistent());
static_assert(kSourceGeneratedDescriptors==16u);
static_assert(!OriginalBuilderCallsFreeDirectly());
static_assert(!CanPublishRetailNetworking());
} // namespace sin_compat::original_client_overlay_shared_allocator_phase1789
