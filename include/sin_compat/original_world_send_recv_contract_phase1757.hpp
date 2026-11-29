#pragma once
// Phase1757: ORIGINAL 2006 PE32 client.dll/server.dll CWorld network
// field inventory, based on the SHA-pinned untouched DLL pair.
//
// This is a source-visible MAPPING for the networking reimplementation,
// not a live game Serialize/Deserialize or Source engine table.
// Client's original DT_World 9x60B RecvProp builder 0x240FC980.
// Server's original DT_WORLD 9x76B SendProp builder 0x221D6B60.
// The table names differ in ASCII case in the original binaries;
// DO NOT silently alter them or assert engine comparison semantics.
// Actual names and matching behavior must be validated in a real
// engine session before producing a game-facing network table.
//
// Server-side CWorld object layout differs from client-side CWorld:
// the source offsets below MUST NOT be conflated across modules.
// Baseclass is a datatable, not an ordinary primitive field.
// The original client typed recv proxies are Phase1756; server SendProp
// serializer/proxy initialization remains unported.
#include <array>
#include <cstddef>
#include <cstdint>
namespace sin_compat::original_world_send_recv_contract_phase1757 {
inline constexpr char kClientTableName[]="DT_World";
inline constexpr char kServerTableName[]="DT_WORLD";
inline constexpr std::size_t kProperties=9u;
inline constexpr std::size_t kRecvPropBytes=60u;
inline constexpr std::size_t kSendPropBytes=76u;
inline constexpr std::uint32_t kUnmapped=0xFFFFFFFFu;
inline constexpr std::uint32_t kServerOriginalStaticInitVA=0x221D6B60u;
inline constexpr std::size_t kServerOriginalStaticInitBytes=422u;
inline constexpr std::uint32_t kServerPropertyArrayVA=0x2257012Cu;
inline constexpr std::uint32_t kServerOneTimeGuardVA=0x225703D8u;
inline constexpr std::uint32_t kServerSendTableVA=0x225700C4u;
inline constexpr std::uint32_t kServerNameGlobalVA=0x2250D770u;
inline constexpr std::uint32_t kClientOriginalStaticInitVA=0x240FC980u;
inline constexpr std::uint32_t kClientPropertyArrayVA=0x2433F454u;
inline constexpr std::uint32_t kClientOneTimeGuardVA=0x2433F670u;
inline constexpr std::uint32_t kClientRecvTableVA=0x2433F3FCu;
enum class NetworkKind:std::uint32_t {
    Int=0u, Float=1u, Vector=2u, DataTable=5u
};
struct FieldPair final {
    const char* name;
    NetworkKind kind;
    std::uint32_t serverOffset;
    std::uint32_t clientOffset;
    std::uint32_t width;
    std::uint32_t serverSendPropVA;
    std::uint32_t clientRecvPropVA;
};
inline constexpr std::array<FieldPair,kProperties> kWorldFields{{
    {"baseclass",NetworkKind::DataTable,kUnmapped,kUnmapped,0u,
     0x2257012Cu,0x2433F454u},
    {"m_flWaveHeight",NetworkKind::Float,0x398u,0x480u,4u,
     0x22570178u,0x2433F490u},
    {"m_WorldMins",NetworkKind::Vector,0x39Cu,0x484u,12u,
     0x225701C4u,0x2433F4CCu},
    {"m_WorldMaxs",NetworkKind::Vector,0x3A8u,0x490u,12u,
     0x22570210u,0x2433F508u},
    {"m_bStartDark",NetworkKind::Int,0x3C4u,0x49Cu,1u,
     0x2257025Cu,0x2433F544u},
    {"m_flMaxOccludeeArea",NetworkKind::Float,0x3B4u,0x4A0u,4u,
     0x225702A8u,0x2433F580u},
    {"m_flMinOccluderArea",NetworkKind::Float,0x3B8u,0x4A4u,4u,
     0x225702F4u,0x2433F5BCu},
    {"m_flMaxPropScreenSpaceWidth",NetworkKind::Float,0x3C0u,0x4ACu,4u,
     0x22570340u,0x2433F5F8u},
    {"m_flMinPropScreenSpaceWidth",NetworkKind::Float,0x3BCu,0x4A8u,4u,
     0x2257038Cu,0x2433F634u},
}};
inline constexpr bool ValidField(const FieldPair& p) noexcept {
    if(p.kind==NetworkKind::DataTable)
        return p.width==0u &&
               p.serverOffset==kUnmapped && p.clientOffset==kUnmapped;
    if(p.kind==NetworkKind::Float && p.width!=4u)return false;
    if(p.kind==NetworkKind::Vector && p.width!=12u)return false;
    if(p.kind==NetworkKind::Int && p.width!=1u)return false;
    return p.serverOffset!=kUnmapped && p.clientOffset!=kUnmapped &&
           p.serverOffset<0x400u && p.width<=0x400u-p.serverOffset &&
           p.clientOffset<1200u && p.width<=1200u-p.clientOffset;
}
inline constexpr bool SameASCII(const char* a,const char* b) noexcept {
    for(std::size_t i=0;;++i) {
        if(a[i]!=b[i])return false;
        if(!a[i])return true;
    }
}
inline constexpr char LowerASCII(char c) noexcept {
    return c>='A'&&c<='Z'?static_cast<char>(c+('a'-'A')):c;
}
inline constexpr bool EqualCaseFoldedASCII(
        const char* a,const char* b) noexcept {
    for(std::size_t i=0;;++i) {
        if(LowerASCII(a[i])!=LowerASCII(b[i]))return false;
        if(!a[i])return !b[i];
    }
}
inline constexpr bool CanPublishRetailSendOrRecvTable() noexcept {
    return false;
}
static_assert(kWorldFields.size()==9u);
static_assert(kWorldFields.back().serverSendPropVA+kSendPropBytes==
              kServerOneTimeGuardVA);
static_assert(kWorldFields.back().clientRecvPropVA+kRecvPropBytes==
              kClientOneTimeGuardVA);
static_assert(!SameASCII(kClientTableName,kServerTableName));
static_assert(EqualCaseFoldedASCII(kClientTableName,kServerTableName));
static_assert(ValidField(kWorldFields[0])&&ValidField(kWorldFields[1])&&
              ValidField(kWorldFields[2])&&ValidField(kWorldFields[3])&&
              ValidField(kWorldFields[4])&&ValidField(kWorldFields[5])&&
              ValidField(kWorldFields[6])&&ValidField(kWorldFields[7])&&
              ValidField(kWorldFields[8]));
static_assert(!CanPublishRetailSendOrRecvTable());
} // namespace
