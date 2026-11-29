#pragma once
// Phase1770: source-exact 2006 PE32 CBaseEntity EHANDLE RecvProxies:
// two source field callbacks share identical 49B function 0x241A8DB0,
// and moveparent uses byte-identical 49B 0x241A8DF0.
// A raw network UINT32 0x001FFFFF maps to 0xFFFFFFFF. Otherwise
// 11 low index bits stay unchanged; the serial portion is shifted to
// begin at bit 12 (with source x86 signed SAR/SHL DWORD wraparound).
// No entity resolver or game-service call in these original wrappers.
// All address constants are inert labels; only synthetic owner allowed.
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace sin_compat::original_client_baseentity_handle_receive_phase1770 {
inline constexpr std::uint32_t kSharedHandleProxyVA=0x241A8DB0u;
inline constexpr std::uint32_t kMoveparentProxyVA=0x241A8DF0u;
inline constexpr std::uint32_t kHandlePropBuilderVA=0x241A8C90u;
inline constexpr std::uint32_t kOriginalIntBuilderVA=0x24126DF0u;
inline constexpr std::uint32_t kOriginalBaseEntityBuilderVA=0x240C7350u;
inline constexpr std::size_t kSyntheticOwnerBytes=1200u;
inline constexpr std::uint32_t kInvalidNetworkHandle=0x001FFFFFu;
inline constexpr std::uint32_t kInvalidHostHandle=0xFFFFFFFFu;
inline constexpr std::uint32_t kNetworkIndexMask=0x7FFu;
inline constexpr std::uint32_t kNetworkSerialShift=11u;
inline constexpr std::uint32_t kHostSerialShift=12u;
enum class Kind:std::uint8_t {OwnerEntity,EffectEntity,MoveParent};
struct Field final {
    Kind kind;
    unsigned baseSlot;
    std::size_t offset;
    std::uint32_t sourceNameVA;
    std::uint32_t sourceCallbackVA;
};
inline constexpr std::array<Field,3u> kFields{{
    {Kind::OwnerEntity,13u,0x464u,0x24288DBCu,kSharedHandleProxyVA},
    {Kind::EffectEntity,14u,0x468u,0x24289058u,kSharedHandleProxyVA},
    {Kind::MoveParent,15u,0x160u,0x2427DBF0u,kMoveparentProxyVA}
}};
inline constexpr const Field* BySlot(unsigned slot) noexcept {
    for(const auto& item:kFields)if(item.baseSlot==slot)return &item;
    return nullptr;
}
inline constexpr std::uint32_t DecodeNetworkHandle(
    std::uint32_t incoming) noexcept {
    if(incoming==kInvalidNetworkHandle)return kInvalidHostHandle;
    // x86: MOV ECX,EAX; SAR ECX,11; SHL ECX,12;
    // AND EAX,0x7FF; OR ECX,EAX. The low 32 bits of SAR+SHL
    // are exactly the unsigned 32-bit shift expression below.
    return ((incoming>>kNetworkSerialShift)<<kHostSerialShift) |
           (incoming & kNetworkIndexMask);
}
inline bool TryApply(unsigned sourceSlot,std::uint32_t incoming,
                     void* owner,std::size_t ownerBytes) noexcept {
    const auto* const item=BySlot(sourceSlot);
    if(!item || !owner || ownerBytes!=kSyntheticOwnerBytes ||
       item->offset+4u>ownerBytes)return false;
    const auto decoded=DecodeNetworkHandle(incoming);
    std::memcpy(static_cast<std::uint8_t*>(owner)+item->offset,
                &decoded,sizeof(decoded));
    return true;
}
inline constexpr bool CanPublishRetailHandleProxies() noexcept {
    return false;
}
static_assert(kFields[0].offset+4u<=kSyntheticOwnerBytes);
static_assert(kFields[1].offset+4u<=kSyntheticOwnerBytes);
static_assert(kFields[2].offset+4u<=kSyntheticOwnerBytes);
static_assert(DecodeNetworkHandle(kInvalidNetworkHandle)==kInvalidHostHandle);
static_assert(!CanPublishRetailHandleProxies());
}
