#pragma once
/*
 * Phase1846 original-source client class ROOT RecvProp type manifest.
 *
 * The first 191 static RecvTables in original client order contain
 * 939 props. Their actual DWORD m_RecvType is at native RecvProp+4,
 * descriptor stride 60 bytes. This compact catalog is a deterministic
 * SOURCE-METADATA excerpt of the Phase1700 211-table/1110-slot
 * authenticated file:
 * include/sin_compat/original_client_native32_recvtable_manifest.hpp
 * (original bytes/code NOT embedded; each nibble only type 0..5).
 *
 * All 20 auxiliary tables, 14 generated generic arrays, child proxy
 * functions, callbacks and individual member offsets remain unresolved.
 * NEVER publish this as a working networking schema.
 */
#include <cstddef>
#include <cstdint>
namespace sin_phase1846_types {
inline constexpr std::size_t kRootClientProps=939u;
inline constexpr std::size_t kRootClientTables=191u;
inline constexpr std::size_t kRecvPropBytes=60u;
inline constexpr std::size_t kSendPropBytes=76u;
inline constexpr char kClientRootTypesHex[] =
    "55555555552555555555555555555555505050050500002521005220011000111141051550352050101522222222222"
    "22222222222222222222221501502550350011511250000501550505101105501115555515535225555005111111210"
    "50011111100500225242401011155222011512201111511511000050555330030450020051152010000000001001120"
    "00501501550511001100055555555111000055051533300000002201550031111110550055151120011000000551500"
    "11220055111051100511100534141005150505111111105001011151115550000010000435502111502200000001100"
    "00005050051550555005002000151500000055050000000000404011111111100012020500000100020000145511002"
    "01555000002111052052201000520105002520105252210520052111200511152210500505220052011052222111000"
    "00005220005000050100200022055520000111522000522010152201015200521112200010520000022000000002452"
    "11500522500500500220000111010000005225111111100000511111101102212212512211111111100010150151211"
    "110511111512211111110010151221111111110001015040010000002511102255025221150000555000";
constexpr std::uint8_t Type(std::size_t i) noexcept {
    return static_cast<std::uint8_t>(kClientRootTypesHex[i]-'0');
}
static_assert(sizeof(kClientRootTypesHex)-1u==kRootClientProps,
              "Phase1700 client root type metadata count changed");
constexpr bool Valid() noexcept {
    for(std::size_t i=0u;i<kRootClientProps;++i)
        if(kClientRootTypesHex[i]<'0' || kClientRootTypesHex[i]>'5')
            return false;
    return true;
}
static_assert(Valid(),"Phase1700 client root RecvProp type metadata drift");
} // namespace sin_phase1846_types
