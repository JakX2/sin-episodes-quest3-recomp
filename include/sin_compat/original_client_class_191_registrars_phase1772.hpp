#pragma once
// Phase1772: source-authenticated 191 DIRECT class head registrars in the
// original 2006 PE32 client.dll. Exactly 66 complete 21B preinitialized
// descriptor prepends and 125 complete 61B inline descriptor constructors.
// The 1582-entry CRT startup table proves their relative invocation order.
// This models ONLY inert 32-bit test-owned source-style list addresses.
// Original generic constructor/indirect calls, engine lifetime and actual
// retail VClient011.slot5 remain unverified and DISABLED.
#include "sin_compat/original_client_class_head_phase1771.hpp"
#include <array>
#include <cstddef>
#include <cstdint>

namespace sin_compat::original_client_class_191_registrars_phase1772 {
namespace previous=original_client_class_head_phase1771;
inline constexpr std::size_t kSimplePrependCount=66u;
inline constexpr std::size_t kInlineConstructorCount=125u;
inline constexpr std::size_t kAuthenticatedDirectRegistrars=
    kSimplePrependCount+kInlineConstructorCount;
inline constexpr std::uint32_t kClassHeadGlobalVA=0x2433FD90u;
inline constexpr std::uint32_t kStartupCRTTableVA=0x242F3000u;
inline constexpr std::uint32_t kStartupCRTTableStopVA=0x242F48BCu;
enum class Family:std::uint8_t {StaticSimple21,InlineConstructor61};
struct Registration final {
    Family family=Family::StaticSimple21;
    std::uint16_t crtOrdinal=0u;
    std::uint32_t sourceAddress=0u; // inert 32B value, not executable
    std::uint32_t creator=0u;
    std::uint32_t eventCreator=0u;
    std::uint32_t networkName=0u;
    std::uint32_t recvTable=0u;
};
inline constexpr bool Valid(const Registration& r) noexcept {
    return r.crtOrdinal>0u &&
           r.crtOrdinal<=previous::kOriginalCRTInitializers &&
           r.sourceAddress!=0u && r.networkName!=0u &&
           r.recvTable!=0u && (r.creator!=0u || r.eventCreator!=0u);
}
template<std::size_t N>
struct HostDirectClassList final {
    std::array<previous::ClientClassRecord,N> records{};
    std::array<Registration,N> specs{};
    std::array<bool,N> installed{};
    std::uint32_t head=0u;
    std::uint16_t lastOrdinal=0u;
    std::size_t registered=0u;
    bool TryRegister(std::size_t index) noexcept {
        if(index>=N || installed[index])return false;
        const auto& spec=specs[index];
        if(!Valid(spec) || spec.crtOrdinal<=lastOrdinal)return false;
        for(std::size_t j=0u;j<N;++j)
            if(j!=index && specs[j].sourceAddress==spec.sourceAddress)
                return false;
        auto& current=records[index];
        if(spec.family==Family::InlineConstructor61) {
            // Source 61B family populates all pointer fields and prepends
            // on this original CRT entry, preserving preexisting classId.
            previous::SourceConstructorShape(current,spec.sourceAddress,
                spec.creator,spec.eventCreator,spec.networkName,
                spec.recvTable,head);
        } else {
            // Source 21B family only writes next and global head. Its
            // original static descriptor has fields initialized already.
            if(current.creator!=spec.creator ||
               current.eventCreator!=spec.eventCreator ||
               current.networkName!=spec.networkName ||
               current.recvTable!=spec.recvTable)return false;
            current.next=head;
            head=spec.sourceAddress;
        }
        installed[index]=true;
        ++registered;
        lastOrdinal=spec.crtOrdinal;
        return true;
    }
    std::uint32_t GetAllClassesHostOnly() const noexcept {return head;}
};
inline constexpr bool CanPublishRetail191ClassHead() noexcept {
    return false;
}
static_assert(sizeof(previous::ClientClassRecord)==24u);
static_assert(kAuthenticatedDirectRegistrars==191u);
static_assert(!CanPublishRetail191ClassHead());
}