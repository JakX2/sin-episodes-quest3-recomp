#pragma once
// Original 2006 PE32 client.dll RecvProp source reconstruction, Phase1756.
//
// Complete original source C++ receive-property builders:
//   RecvPropVector    0x24126A60   109 bytes
//   RecvPropDataTable 0x24126B50   113 bytes
//   RecvPropFloat     0x24126D80   106 bytes
//   RecvPropInt       0x24126DF0   146 bytes
// Each generates a 60-byte (15 DWORD) RecvProp with type, flags,
// field offset, proxy callback pointer, elementStride=-1,
// elements=1. The source 342B DT_World static initializer at
// 0x240FC980 uses nine such builders in the original property order.
//
// This portable representation has 32-bit TOKENS for names/proxies,
// never original VA pointers or game entities. The native Win32 layout
// and executable CDECL receive proxies are in
// pc/independent_slot0/native_original_client_world_recvprops_phase1756.h.
// The source code does not guarantee initial m_StringBufferSize bytes
// for types without strings; we zero them explicitly for deterministic
// fixture safety. The original source DATA TABLE baseclass proxy and
// RecvTable memory remain unimplemented and MUST NOT be published.
#include <array>
#include <cstddef>
#include <cstdint>

namespace sin_compat::original_client_recvprop_layout_phase1756 {
inline constexpr std::size_t kWordCount=15u;
inline constexpr std::size_t kByteCount=60u;
inline constexpr std::size_t kWorldPropertyCount=9u;
inline constexpr std::uint32_t kUnmappedField=0xFFFFFFFFu;
inline constexpr std::uint32_t kSourceVectorVA=0x24126A60u;
inline constexpr std::uint32_t kSourceDataTableVA=0x24126B50u;
inline constexpr std::uint32_t kSourceFloatVA=0x24126D80u;
inline constexpr std::uint32_t kSourceIntVA=0x24126DF0u;
inline constexpr std::uint32_t kSourceFloatProxyVA=0x24126C40u;
inline constexpr std::uint32_t kSourceVectorProxyVA=0x24126C50u;
inline constexpr std::uint32_t kSourceInt8ProxyVA=0x24126C70u;

enum class Type:std::uint32_t {
    Int=0u, Float=1u, Vector=2u, DataTable=5u
};
enum Word:std::size_t {
    Name=0u, RecvType=1u, Flags=2u, StringBufferSize=3u,
    InsideArray=4u, ExtraData=5u, ArrayProp=6u,
    ArrayLengthProxy=7u, ValueProxy=8u, DataTableProxy=9u,
    DataTable=10u, FieldOffset=11u, ElementStride=12u,
    Elements=13u, ParentArrayPropName=14u
};
struct RawRecord final {
    std::array<std::uint32_t,kWordCount> words{};
};
static_assert(sizeof(RawRecord)==kByteCount);
struct FieldSpec final {
    const char* name;
    Type type;
    std::uint32_t offset;
    std::uint32_t width;
    std::uint32_t sourceNameVA;
    std::uint32_t sourceRecordVA;
};
inline constexpr std::array<FieldSpec,kWorldPropertyCount> kWorldFields{{
    {"baseclass",Type::DataTable,kUnmappedField,0u,0x2427643Cu,0x2433F454u},
    {"m_flWaveHeight",Type::Float,0x480u,4u,0x24288970u,0x2433F490u},
    {"m_WorldMins",Type::Vector,0x484u,12u,0x24296264u,0x2433F4CCu},
    {"m_WorldMaxs",Type::Vector,0x490u,12u,0x24296258u,0x2433F508u},
    {"m_bStartDark",Type::Int,0x49Cu,1u,0x24296248u,0x2433F544u},
    {"m_flMaxOccludeeArea",Type::Float,0x4A0u,4u,0x24296234u,0x2433F580u},
    {"m_flMinOccluderArea",Type::Float,0x4A4u,4u,0x24296220u,0x2433F5BCu},
    {"m_flMaxPropScreenSpaceWidth",Type::Float,0x4ACu,4u,0x24296204u,0x2433F5F8u},
    {"m_flMinPropScreenSpaceWidth",Type::Float,0x4A8u,4u,0x242961E8u,0x2433F634u},
}};
inline constexpr bool ValidField(const FieldSpec& field) noexcept {
    if(field.type==Type::DataTable)
        return field.width==0u && field.offset==kUnmappedField;
    if(field.type==Type::Float && field.width!=4u)return false;
    if(field.type==Type::Vector && field.width!=12u)return false;
    if(field.type==Type::Int && field.width!=1u &&
       field.width!=2u && field.width!=4u)return false;
    return field.offset<1200u && field.width<=1200u-field.offset;
}
inline constexpr RawRecord BuildRecord(const FieldSpec& field,
                                       std::uint32_t nameToken,
                                       std::uint32_t proxyToken) noexcept {
    RawRecord result{};
    result.words[Name]=nameToken;
    result.words[RecvType]=static_cast<std::uint32_t>(field.type);
    result.words[Flags]=0u;
    result.words[ValueProxy]=proxyToken;
    result.words[FieldOffset]=
        field.type==Type::DataTable?0u:field.offset;
    result.words[ElementStride]=0xFFFFFFFFu;
    result.words[Elements]=1u;
    return result;
}
inline constexpr bool CanPublishRetailRecvProp() noexcept {return false;}
static_assert(kWorldFields.size()==9u);
static_assert(kWorldFields.back().sourceRecordVA+60u==0x2433F670u);
static_assert(ValidField(kWorldFields[0]) &&
              ValidField(kWorldFields[1]) &&
              ValidField(kWorldFields[2]) &&
              ValidField(kWorldFields[3]) &&
              ValidField(kWorldFields[4]) &&
              ValidField(kWorldFields[5]) &&
              ValidField(kWorldFields[6]) &&
              ValidField(kWorldFields[7]) &&
              ValidField(kWorldFields[8]));
static_assert(!CanPublishRetailRecvProp());
} // namespace
