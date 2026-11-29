#pragma once
// Phase1759: three source-authenticated nested CBaseEntity receive
// tables: DT_AnimTimeMustBeFirst (1), DT_PredictableId (2) and
// DT_CollisionProperty (8), all original 60B RecvProp records.
//
// Original 2006 PE32 client.dll complete source initializers:
//   0x240C4440 length 96B,  table 0x24337944, 1 property;
//   0x240C44A0 length 118B, table 0x2433795C, 2 properties;
//   0x2411B360 length 288B, table 0x2435878C, 8 properties.
// Phase1758's real DT_BaseEntity parent links these tables in native
// source 24-record slots [0], [21], [19] respectively.
//
// These are host-only METADATA. Original specialized received-value
// proxies call into game animation, prediction, collision and physics
// systems; no generic setter can safely replace them. The real engine
// receive decoder remains UNPORTED; no ClientClass.recvTable published.
// All VA constants are inert source labels, not executable pointers.
#include <array>
#include <cstddef>
#include <cstdint>
namespace sin_compat::original_client_baseentity_nested_tables_phase1759 {
inline constexpr std::size_t kPropStride=60u;
inline constexpr std::uint32_t kUnmapped=0xFFFFFFFFu;
enum class Kind:std::uint32_t {Int=0,Float=1,Vector=2};
struct Table final {
    const char* name;
    std::uint32_t nameVA;
    std::uint32_t tableVA;
    std::uint32_t arrayVA;
    std::uint32_t guardVA;
    std::uint32_t initializerVA;
    std::uint32_t initializerSize;
    std::uint32_t count;
    std::uint32_t baseSlot;
};
inline constexpr std::array<Table,3u> kTables{{
    {"DT_AnimTimeMustBeFirst",0x24288C94u,0x24337944u,
     0x24337A74u,0x24337AB0u,0x240C4440u,96u,1u,0u},
    {"DT_PredictableId",0x24288CACu,0x2433795Cu,
     0x24337AF4u,0x24337B6Cu,0x240C44A0u,118u,2u,21u},
    {"DT_CollisionProperty",0x242980F8u,0x2435878Cu,
     0x24358584u,0x24358764u,0x2411B360u,288u,8u,19u},
}};
struct Field final {
    const char* name;
    Kind kind;
    std::uint32_t offset;
    std::uint32_t width;
    std::uint32_t sourceNameVA;
    bool customProxyRequired;
};
inline constexpr std::array<Field,1u> kAnimFields{{
    {"m_flAnimTime",Kind::Int,0x64u,4u,0x24285C88u,true}
}};
inline constexpr std::array<Field,2u> kPredictionFields{{
    {"m_PredictableID",Kind::Int,0xA4u,4u,0x2428616Cu,true},
    {"m_bIsPlayerSimulated",Kind::Int,0x458u,1u,0x24286154u,true}
}};
inline constexpr std::array<Field,8u> kCollisionFields{{
    {"m_vecMins",Kind::Vector,0x08u,12u,0x2427BA14u,true},
    {"m_vecMaxs",Kind::Vector,0x14u,12u,0x2427BA08u,true},
    {"solid",Kind::Int,kUnmapped,0u,0x2429816Cu,true},
    {"solidflags",Kind::Int,kUnmapped,0u,0x24298160u,true},
    {"m_nSurroundType",Kind::Int,0x28u,1u,0x24298150u,true},
    {"m_flTriggerBloat",Kind::Float,0x30u,4u,0x24297FE8u,true},
    {"m_vecSpecifiedSurroundingMins",Kind::Vector,0x34u,12u,0x24298130u,true},
    {"m_vecSpecifiedSurroundingMaxs",Kind::Vector,0x40u,12u,0x24298110u,true}
}};
inline constexpr bool Valid(const Table& t) noexcept {
    return t.name && t.name[0] &&
           t.count>0 && t.count<=8 &&
           t.arrayVA+t.count*kPropStride==t.guardVA &&
           t.initializerSize>0u;
}
inline constexpr bool Valid(const Field& f) noexcept {
    if(!f.name || !f.name[0] || !f.customProxyRequired)return false;
    if(f.offset==kUnmapped)return f.width==0u;
    if(f.kind==Kind::Int && f.width!=1u && f.width!=4u)return false;
    if(f.kind==Kind::Float && f.width!=4u)return false;
    if(f.kind==Kind::Vector && f.width!=12u)return false;
    return f.offset<1200u && f.width<=1200u-f.offset;
}
inline constexpr bool CanPublishRetailNestedTables() noexcept {
    return false;
}
static_assert(kTables[0].baseSlot==0u &&
              kTables[1].baseSlot==21u &&
              kTables[2].baseSlot==19u);
static_assert(Valid(kTables[0])&&Valid(kTables[1])&&Valid(kTables[2]));
static_assert(Valid(kAnimFields[0]) &&
              Valid(kPredictionFields[0])&&Valid(kPredictionFields[1]) &&
              Valid(kCollisionFields[0])&&Valid(kCollisionFields[1])&&
              Valid(kCollisionFields[2])&&Valid(kCollisionFields[3])&&
              Valid(kCollisionFields[4])&&Valid(kCollisionFields[5])&&
              Valid(kCollisionFields[6])&&Valid(kCollisionFields[7]));
static_assert(!CanPublishRetailNestedTables());
}
