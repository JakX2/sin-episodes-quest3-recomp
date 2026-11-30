#pragma once
/*
 * Phase1848: 2004/2006-era Source SendProp x86 ABI, metadata only.
 *
 * Source reference (open Valve SDK, not proprietary SiN bytes):
 * https://github.com/Source-SDK-Archives/source-sdk-2004/blob/master/src_mod/public/dt_send.h
 *
 * Source SendProp has a virtual destructor, so a compiler-generated
 * 32-bit vptr is the first word. It has a pointer to matching RecvProp
 * before m_Type, and the property variable name is near the end.
 * In this 76-byte Source-era layout the excluded/parent-array name
 * occupies one union field at +40, unlike later separate fields.
 * This is not the 60-byte RecvProp layout (name +0, type +4).
 *
 * The backing vptr, matched RecvProp, Send/Recv proxies, nested table,
 * array property, and extra-data pointers are borrowed original DLL
 * process addresses. This ABI record NEVER becomes engine-published
 * or independently usable networking. No original DLL binary bytes
 * are included here.
 */
#include <cstddef>
#include <cstdint>
namespace sin_phase1848_abi {
struct SendProp32 final {
    std::uint32_t vptr;                 // +0, virtual destructor
    std::uint32_t matchingRecvProp;     // +4, runtime precalc pointer
    std::uint32_t sendType;             // +8, SendPropType enum
    std::int32_t bits;                  // +12
    std::uint32_t lowFloatBits;         // +16
    std::uint32_t highFloatBits;        // +20
    std::uint32_t arrayProp;            // +24
    std::uint32_t arrayLengthProxy;     // +28
    std::int32_t numElements;           // +32
    std::int32_t elementStride;         // +36
    std::uint32_t excludeOrParentName;  // +40, 2004 union
    std::uint32_t varName;              // +44
    std::uint32_t highLowMultiplierBits;// +48
    std::uint32_t flags;                // +52
    std::uint32_t valueProxy;           // +56
    std::uint32_t dataTableProxy;       // +60
    std::uint32_t dataTable;            // +64
    std::int32_t offset;                // +68
    std::uint32_t extraData;            // +72
};
static_assert(sizeof(SendProp32)==76u && alignof(SendProp32)==4u,
              "early Source PE32 SendProp must be 76 bytes");
static_assert(offsetof(SendProp32,vptr)==0u &&
              offsetof(SendProp32,matchingRecvProp)==4u &&
              offsetof(SendProp32,sendType)==8u &&
              offsetof(SendProp32,excludeOrParentName)==40u &&
              offsetof(SendProp32,varName)==44u &&
              offsetof(SendProp32,flags)==52u &&
              offsetof(SendProp32,valueProxy)==56u &&
              offsetof(SendProp32,dataTableProxy)==60u &&
              offsetof(SendProp32,dataTable)==64u &&
              offsetof(SendProp32,offset)==68u &&
              offsetof(SendProp32,extraData)==72u,
              "early Source PE32 SendProp field offsets changed");
inline constexpr std::size_t kTypeOffset=offsetof(SendProp32,sendType);
inline constexpr std::size_t kNameOffset=offsetof(SendProp32,varName);
inline constexpr std::size_t kVptrOffset=offsetof(SendProp32,vptr);
inline constexpr std::uint32_t kMaxSendType=7u;
/* Source 2004 had 0..5; a 2006-era branch may additionally use
 * VectorXY=3 and Int64=7. No assertion that a particular 6/7 enum
 * occurs in the owner's proprietary DLL is made.
 */
} // namespace sin_phase1848_abi
