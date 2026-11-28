#pragma once
// Phase1754: original 2006 PE32 CWorld ClientClass descriptor (24B).
//
// Authenticated original .data at 0x242FA3BC, six DWORDs:
//   +0x00  0x240FC920   ClientClass cdecl CWorld creator (40B)
//   +0x04  0            no event creator
//   +0x08  0x242965F4   "CWorld" network name
//   +0x0C  0x2433F3FC   original RecvTable (unported)
//   +0x10  0            next class link, before runtime registration
//   +0x14  0            initial class ID (before runtime registration)
//
// This native host diagnostic uses module-owned creator and name pointers,
// but deliberately NULLS m_pRecvTable because the original global and
// RecvTable layout/initialization have not been reconstructed. Never
// publish it through the real CHLClient interface or to the retail game.
// For source fingerprints only, kOriginalWords holds inert old VAs.
// No original DLL bytes are copied into this fixture.
#include <cstddef>
#include <cstdint>
#if !defined(_MSC_VER) || !defined(_M_IX86)
#error Phase1754 native ClientClass descriptor requires MSVC x86
#endif
namespace sin_independent::native_original_client_class_descriptor_phase1754 {
inline constexpr std::uint32_t kOriginalDescriptorVA=0x242FA3BCu;
inline constexpr std::uint32_t kOriginalNameVA=0x242965F4u;
inline constexpr std::uint32_t kOriginalTableVA=0x2433F3FCu;
inline constexpr std::uint32_t kOriginalCreatorVA=0x240FC920u;
inline constexpr std::size_t kSourceDescriptorBytes=24u;
inline constexpr std::uint32_t kOriginalWords[6u]{
    kOriginalCreatorVA,0u,kOriginalNameVA,kOriginalTableVA,0u,0u
};
inline constexpr char kSourceNetworkName[]="CWorld";
using WorldCreator=void*(__cdecl *)(std::uint32_t,std::uint32_t) noexcept;
struct ClientClassRecord final {
    WorldCreator create=nullptr;
    void* createEvent=nullptr;
    const char* networkName=nullptr;
    void* recvTable=nullptr;
    ClientClassRecord* next=nullptr;
    std::int32_t classId=0;
};
static_assert(sizeof(void*)==4u);
static_assert(sizeof(ClientClassRecord)==kSourceDescriptorBytes);
static_assert(offsetof(ClientClassRecord,create)==0u);
static_assert(offsetof(ClientClassRecord,createEvent)==4u);
static_assert(offsetof(ClientClassRecord,networkName)==8u);
static_assert(offsetof(ClientClassRecord,recvTable)==12u);
static_assert(offsetof(ClientClassRecord,next)==16u);
static_assert(offsetof(ClientClassRecord,classId)==20u);
inline ClientClassRecord MakeDiagnosticDescriptor(WorldCreator creator) noexcept {
    return ClientClassRecord{creator,nullptr,kSourceNetworkName,
                             nullptr,nullptr,0};
}
inline constexpr bool CanPublishRetailClientClass() noexcept{return false;}
static_assert(!CanPublishRetailClientClass());
}
