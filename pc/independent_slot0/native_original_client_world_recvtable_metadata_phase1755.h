#pragma once
// Phase1755: authentic original 2006 PE32 CWorld DT_World static
// nine-property receive-table METADATA, not a live Source RecvTable.
//
// Full source one-time initializer 0x240FC980..0x240FCAD5 (342B)
// constructs a separate 60B baseclass template at 0x2433F418,
// then EXACTLY 9 x 60B RecvProp records at 0x2433F454..0x2433F66F,
// and calls 34B RecvTable ctor 0x24126A30 on 0x2433F3FC with:
//   (properties=0x2433F454, count=9, table name="DT_World").
// Native setter/proxy method pointers and actual dynamic RecvTable
// registration are STILL UNPORTED: m_pRecvTable in the Phase1754
// ClientClass record remains NULL. The fields below are a source
// LABEL/offset map for offline verification, not game network state.
//
// Unknown baseclass subtable offsets are explicitly NOT INVENTED.
// The original 1200-byte CWorld ends at +0x4B0, and the final
// float field at +0x4AC occupies its last four bytes.
#include <array>
#include <cstddef>
#include <cstdint>
#if !defined(_MSC_VER) || !defined(_M_IX86)
#error Phase1755 original RecvTable metadata test requires MSVC x86
#endif
namespace sin_independent::native_original_client_world_recvtable_metadata_phase1755 {
inline constexpr std::uint32_t kStaticInitVA=0x240FC980u;
inline constexpr std::uint32_t kStaticInitBytes=342u;
inline constexpr std::uint32_t kRecvTableCtorVA=0x24126A30u;
inline constexpr std::uint32_t kSourceTableVA=0x2433F3FCu;
inline constexpr std::uint32_t kSourcePropArrayVA=0x2433F454u;
inline constexpr std::uint32_t kSourceOneTimeBitVA=0x2433F670u;
inline constexpr std::uint32_t kSourceRootNameVA=0x242961DCu;
inline constexpr std::size_t kSourcePropCount=9u;
inline constexpr std::size_t kSourcePropStride=60u;
inline constexpr std::uint32_t kNotAFieldOffset=0xFFFFFFFFu;
inline constexpr char kSourceRootName[]="DT_World";
struct InertField final {
    const char* name;
    std::uint32_t ownerFieldOffset;
    std::uint32_t originalNameVA;
    std::uint32_t originalRecvPropVA;
};
static_assert(sizeof(InertField)==16u);
inline constexpr std::array<InertField,kSourcePropCount> kFields{{
    {"baseclass",kNotAFieldOffset,0x2427643Cu,0x2433F454u},
    {"m_flWaveHeight",0x480u,0x24288970u,0x2433F490u},
    {"m_WorldMins",0x484u,0x24296264u,0x2433F4CCu},
    {"m_WorldMaxs",0x490u,0x24296258u,0x2433F508u},
    {"m_bStartDark",0x49Cu,0x24296248u,0x2433F544u},
    {"m_flMaxOccludeeArea",0x4A0u,0x24296234u,0x2433F580u},
    {"m_flMinOccluderArea",0x4A4u,0x24296220u,0x2433F5BCu},
    {"m_flMaxPropScreenSpaceWidth",0x4ACu,0x24296204u,0x2433F5F8u},
    {"m_flMinPropScreenSpaceWidth",0x4A8u,0x242961E8u,0x2433F634u},
}};
struct InertTableMetadata final {
    const char* tableName;
    const InertField* fields;
    std::uint32_t count;
    std::uint32_t sourceTableVA;
    std::uint32_t sourcePropArrayVA;
};
static_assert(sizeof(InertTableMetadata)==20u);
inline InertTableMetadata SourceMetadata() noexcept {
    return {kSourceRootName,kFields.data(),
            static_cast<std::uint32_t>(kSourcePropCount),
            kSourceTableVA,kSourcePropArrayVA};
}
inline constexpr bool CanPublishRetailRecvTable() noexcept {return false;}
static_assert(kFields.back().originalRecvPropVA+60u==kSourceOneTimeBitVA);
static_assert(!CanPublishRetailRecvTable());
}
