#pragma once
// Phase1758: exact original 2006 PE32 CBaseEntity DT_BaseEntity source
// 24 x 60-byte client RecvProp metadata. Complete original one-time
// initializer 0x240C7350..0x240C763B (748B; SHA pinned in audit).
//
// This is a safe PORTABLE source map. Its 24 original RecvProps are
// constructed at 0x24337CAC, the one-time guard is 0x2433824C,
// and the 20B RecvTable at 0x24337974 has name "DT_BaseEntity".
// Most fields are primitive, but AnimTimeMustBeFirst, m_Collision,
// predictable_id are nested datatables. m_hOwnerEntity/m_hEffectEntity
// and several other primitive properties have custom native proxies.
// Do not replace these custom functions with generic primitive
// setters or expose these incomplete tables to a retail game engine.
//
// Original 2004 Source SDK dt_recv.h supplies the 60B field layout.
// All original virtual addresses are inert labels, not callable
// pointers. No proprietary executable bytes or source are included.
#include <array>
#include <cstddef>
#include <cstdint>

namespace sin_compat::original_client_baseentity_recvtable_phase1758 {
inline constexpr std::uint32_t kBuilderVA=0x240C7350u;
inline constexpr std::uint32_t kBuilderBytes=748u;
inline constexpr std::uint32_t kNameVA=0x24288FC4u;
inline constexpr std::uint32_t kTableVA=0x24337974u;
inline constexpr std::uint32_t kArrayVA=0x24337CACu;
inline constexpr std::uint32_t kGuardVA=0x2433824Cu;
inline constexpr std::size_t kProperties=24u;
inline constexpr std::size_t kRecvPropBytes=60u;
inline constexpr std::uint32_t kUnmapped=0xFFFFFFFFu;
inline constexpr char kTableName[]="DT_BaseEntity";
enum class Kind:std::uint32_t {
    Int=0u,Float=1u,Vector=2u,DataTable=5u
};
enum class ProxyPolicy:std::uint8_t {
    NestedUnported,CustomUnported,SourceVector,SourceFloat,
    SourceIntDefaultUnverified
};
struct Property final {
    const char* name;
    Kind kind;
    std::uint32_t objectOffset;
    std::uint32_t width;
    std::uint32_t sourceNameVA;
    ProxyPolicy policy;
};
inline constexpr std::array<Property,kProperties> kFields{{
    {"AnimTimeMustBeFirst", Kind::DataTable,kUnmapped,0u,0x242890B8u,ProxyPolicy::NestedUnported},
    {"m_flSimulationTime", Kind::Int,0x06Cu,4u,0x242890A4u,ProxyPolicy::CustomUnported},
    {"m_vecOrigin", Kind::Vector,0x2C8u,12u,0x2427B638u,ProxyPolicy::SourceVector},
    {"m_angRotation", Kind::Vector,0x2D4u,12u,0x2427D454u,ProxyPolicy::SourceVector},
    {"m_nModelIndex", Kind::Int,0x08Cu,4u,0x2427AFB4u,ProxyPolicy::SourceIntDefaultUnverified},
    {"m_fEffects", Kind::Int,0x078u,4u,0x24285CB8u,ProxyPolicy::CustomUnported},
    {"m_nRenderMode", Kind::Int,0x07Cu,4u,0x242861A4u,ProxyPolicy::SourceIntDefaultUnverified},
    {"m_nRenderFX", Kind::Int,0x054u,4u,0x242861B4u,ProxyPolicy::SourceIntDefaultUnverified},
    {"m_clrRender", Kind::Int,0x05Cu,4u,0x2427DBFCu,ProxyPolicy::SourceIntDefaultUnverified},
    {"m_iTeamNum", Kind::Int,0x0A0u,4u,0x24288DCCu,ProxyPolicy::SourceIntDefaultUnverified},
    {"m_CollisionGroup", Kind::Int,0x2E4u,4u,0x24289090u,ProxyPolicy::SourceIntDefaultUnverified},
    {"m_flElasticity", Kind::Float,0x1D0u,4u,0x24289080u,ProxyPolicy::SourceFloat},
    {"m_flShadowCastDistance", Kind::Float,0x1D4u,4u,0x24289068u,ProxyPolicy::SourceFloat},
    {"m_hOwnerEntity", Kind::Int,0x464u,4u,0x24288DBCu,ProxyPolicy::CustomUnported},
    {"m_hEffectEntity", Kind::Int,0x468u,4u,0x24289058u,ProxyPolicy::CustomUnported},
    {"moveparent", Kind::Int,0x160u,4u,0x2427DBF0u,ProxyPolicy::CustomUnported},
    {"m_iParentAttachment", Kind::Int,0x150u,1u,0x24289044u,ProxyPolicy::SourceIntDefaultUnverified},
    {"movetype", Kind::Int,kUnmapped,0u,0x24289038u,ProxyPolicy::CustomUnported},
    {"movecollide", Kind::Int,kUnmapped,0u,0x2428902Cu,ProxyPolicy::CustomUnported},
    {"m_Collision", Kind::DataTable,0x16Cu,0u,0x24288E28u,ProxyPolicy::NestedUnported},
    {"m_iTextureFrameIndex", Kind::Int,0x46Cu,4u,0x24289014u,ProxyPolicy::SourceIntDefaultUnverified},
    {"predictable_id", Kind::DataTable,kUnmapped,0u,0x24289004u,ProxyPolicy::NestedUnported},
    {"m_bSimulatedEveryTick", Kind::Int,0x470u,1u,0x24288FECu,ProxyPolicy::CustomUnported},
    {"m_bAnimatedEveryTick", Kind::Int,0x471u,1u,0x24288FD4u,ProxyPolicy::CustomUnported},
}};
inline constexpr bool Valid(const Property& p) noexcept {
    if(!p.name || !p.name[0] || !p.sourceNameVA)return false;
    if(p.objectOffset==kUnmapped)
        return p.policy==ProxyPolicy::NestedUnported ||
               p.policy==ProxyPolicy::CustomUnported;
    if(p.kind==Kind::DataTable)
        return p.width==0u && p.policy==ProxyPolicy::NestedUnported;
    if(p.kind==Kind::Vector && (p.width!=12u ||
        p.policy!=ProxyPolicy::SourceVector))return false;
    if(p.kind==Kind::Float && (p.width!=4u ||
        p.policy!=ProxyPolicy::SourceFloat))return false;
    if(p.kind==Kind::Int && p.width!=1u && p.width!=2u && p.width!=4u)
        return false;
    return p.objectOffset<1200u &&
           p.width<=1200u-p.objectOffset;
}
inline constexpr std::uint32_t OriginalRecordVA(std::size_t i) noexcept {
    return kArrayVA+static_cast<std::uint32_t>(i*kRecvPropBytes);
}
inline constexpr bool CanPublishRetailBaseEntityRecvTable() noexcept {
    return false;
}
static_assert(kFields.size()==24u);
static_assert(kArrayVA+kProperties*kRecvPropBytes==kGuardVA);
static_assert(OriginalRecordVA(23u)==0x24338210u);
static_assert(Valid(kFields[0])&&Valid(kFields[1])&&
              Valid(kFields[2])&&Valid(kFields[3])&&
              Valid(kFields[4])&&Valid(kFields[5])&&
              Valid(kFields[6])&&Valid(kFields[7])&&
              Valid(kFields[8])&&Valid(kFields[9])&&
              Valid(kFields[10])&&Valid(kFields[11])&&
              Valid(kFields[12])&&Valid(kFields[13])&&
              Valid(kFields[14])&&Valid(kFields[15])&&
              Valid(kFields[16])&&Valid(kFields[17])&&
              Valid(kFields[18])&&Valid(kFields[19])&&
              Valid(kFields[20])&&Valid(kFields[21])&&
              Valid(kFields[22])&&Valid(kFields[23]));
static_assert(!CanPublishRetailBaseEntityRecvTable());
}  // namespace
