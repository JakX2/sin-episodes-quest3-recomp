#pragma once
// Phase1765: seven native DWORD and one native low-BYTE default integer
// RecvProxies in original 2006 PE32 CBaseEntity DT_BaseEntity 24x60B.
// Exact 748B initializer shows a nullptr custom proxy for these eight:
// 0x24126DF0 RecvPropInt selects 0x24126C90 (width4) or 0x24126C70
// (width1). Strict host-owned diagnostic only, never retail network engine.
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
namespace sin_compat::original_client_baseentity_default_int_phase1765 {
inline constexpr std::uint32_t kBaseEntityBuilderVA=0x240C7350u;
inline constexpr std::uint32_t kDefaultIntBuilderVA=0x24126DF0u;
inline constexpr std::uint32_t kDefaultDwordProxyVA=0x24126C90u;
inline constexpr std::uint32_t kDefaultByteProxyVA=0x24126C70u;
inline constexpr std::uint32_t kOriginalArrayVA=0x24337CACu;
inline constexpr std::size_t kOwnerSize=1200u;
struct Field final {
    std::uint8_t baseSlot;
    std::uint16_t offset;
    std::uint8_t width;
    std::uint32_t sourceNameVA;
    std::uint32_t sourceBuilderCallVA;
};
inline constexpr std::array<Field,8u> kFields{{
    {4u,0x08Cu,4u,0x2427AFB4u,0x240C7404u}, // m_nModelIndex
    {6u,0x07Cu,4u,0x242861A4u,0x240C7438u}, // m_nRenderMode
    {7u,0x054u,4u,0x242861B4u,0x240C744Fu}, // m_nRenderFX
    {8u,0x05Cu,4u,0x2427DBFCu,0x240C7469u}, // m_clrRender
    {9u,0x0A0u,4u,0x24288DCCu,0x240C7483u}, // m_iTeamNum
    {10u,0x2E4u,4u,0x24289090u,0x240C749Du},// m_CollisionGroup
    {16u,0x150u,1u,0x24289044u,0x240C754Au},// m_iParentAttachment
    {20u,0x46Cu,4u,0x24289014u,0x240C75BEu}// m_iTextureFrameIndex
}};
inline constexpr bool Valid(const Field& f) noexcept {
    return f.baseSlot<24u && (f.width==4u || f.width==1u) &&
           f.offset<kOwnerSize && f.width<=kOwnerSize-f.offset &&
           f.sourceNameVA && f.sourceBuilderCallVA;
}
inline constexpr const Field* BySlot(unsigned slot) noexcept {
    for(const auto& item:kFields)
        if(item.baseSlot==slot)return &item;
    return nullptr;
}
inline bool TryApply(unsigned slot,std::uint32_t incoming,
                     void* owner,std::size_t ownerBytes) noexcept {
    const auto* const item=BySlot(slot);
    if(!item || !Valid(*item) || !owner ||
       ownerBytes>kOwnerSize || ownerBytes<item->offset+item->width)
        return false;
    auto* out=static_cast<std::uint8_t*>(owner)+item->offset;
    if(item->width==1u)out[0]=static_cast<std::uint8_t>(incoming);
    else std::memcpy(out,&incoming,4u);
    return true;
}
inline constexpr bool CanPublishRetailBaseDefaults() noexcept{return false;}
static_assert(kFields.size()==8u);
static_assert(Valid(kFields[0])&&Valid(kFields[1])&&
              Valid(kFields[2])&&Valid(kFields[3])&&
              Valid(kFields[4])&&Valid(kFields[5])&&
              Valid(kFields[6])&&Valid(kFields[7]));
static_assert(!CanPublishRetailBaseDefaults());
} // namespace
