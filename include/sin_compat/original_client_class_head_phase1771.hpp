#pragma once
// Phase1771: original 2006 PE32 VClient011 vtable slot5 GET-ALL-CLASSES
// and 24-byte ClientClass linked-list record geometry. Source getter at
// 0x240FD990 is exactly MOV EAX,[0x2433FD90]; RET; the list head starts
// in zero-initialized .data virtual tail. The 46B source constructor at
// 0x24053C40 prepends new records using +0x10 next field.
// At least 66 other static startup functions consist of exactly 21B
// LOAD head -> STORE record.next -> STORE head=record -> RET.
// This host model uses inert 32-bit source-style addresses, NOT live
// code/data pointers and not an active client/engine ClientClass chain.
// Source-authenticated 1582-pointer CRT initializer table establishes
// relative execution order of those 66 simple registrations. Other
// interleaved registration families and FINAL class-list order remain
// UNPROVEN; never expose this fixture to the retail engine.
#include <array>
#include <cstddef>
#include <cstdint>

namespace sin_compat::original_client_class_head_phase1771 {
inline constexpr std::uint32_t kVClient011VtableVA=0x24296C6Cu;
inline constexpr std::uint32_t kAllClassesSlotOffset=0x14u;
inline constexpr std::uint32_t kAllClassesGetterVA=0x240FD990u;
inline constexpr std::uint32_t kHeadGlobalVA=0x2433FD90u;
inline constexpr std::uint32_t kClassCtorVA=0x24053C40u;
inline constexpr std::uint32_t kWorldDescriptorVA=0x242FA3BCu;
inline constexpr std::size_t kAuthenticatedSimpleStaticRegistrars=66u;
inline constexpr std::size_t kOriginalCRTInitializers=1582u;
inline constexpr std::uint32_t kOriginalCRTTableStartVA=0x242F3000u;
inline constexpr std::uint32_t kOriginalCRTTableStopVA=0x242F48BCu;
struct ClientClassRecord final {
    std::uint32_t creator=0u;       // +0x00
    std::uint32_t eventCreator=0u;  // +0x04
    std::uint32_t networkName=0u;   // +0x08
    std::uint32_t recvTable=0u;     // +0x0C
    std::uint32_t next=0u;          // +0x10
    std::int32_t classId=0;         // +0x14, constructor does NOT set
};
static_assert(sizeof(ClientClassRecord)==24u);
static_assert(offsetof(ClientClassRecord,recvTable)==12u);
static_assert(offsetof(ClientClassRecord,next)==16u);
static_assert(offsetof(ClientClassRecord,classId)==20u);
// Mirrors 46-byte source ctor 0x24053C40: four supplied pointer fields,
// predecessor link, and new global head. Preserve preexisting classId.
// This is an inert data representation; source VAs must never be invoked.
inline void SourceConstructorShape(ClientClassRecord& record,
                                   std::uint32_t recordAddress,
                                   std::uint32_t creator,
                                   std::uint32_t eventCreator,
                                   std::uint32_t name,
                                   std::uint32_t table,
                                   std::uint32_t& head) noexcept {
    record.creator=creator;
    record.eventCreator=eventCreator;
    record.networkName=name;
    record.recvTable=table;
    record.next=head;
    head=recordAddress;
}
template<std::size_t N>
struct HostStaticClassHead final {
    std::array<ClientClassRecord,N> records{};
    std::array<std::uint32_t,N> sourceAddresses{};
    std::array<bool,N> installed{};
    std::uint32_t head=0u;
    // The original 21B static registration blindly prepends a record.
    // The synthetic host refuses duplicate/NULL/out-of-range addresses
    // because an unowned or repeated descriptor would create a bad list.
    bool TryPrepend(std::size_t i) noexcept {
        if(i>=N || installed[i] || sourceAddresses[i]==0u)
            return false;
        for(std::size_t j=0u;j<N;++j)
            if(j!=i && sourceAddresses[j]==sourceAddresses[i])
                return false;
        records[i].next=head;
        head=sourceAddresses[i];
        installed[i]=true;
        return true;
    }
    // Original VClient011.slot5 getter reads the global without touching
    // descriptors. Never register the returned inert address with engine.
    std::uint32_t GetAllClassesSourceShape() const noexcept {
        return head;
    }
};
inline constexpr bool CanPublishRetailClassHead() noexcept {
    return false;
}
static_assert(!CanPublishRetailClassHead());
}
