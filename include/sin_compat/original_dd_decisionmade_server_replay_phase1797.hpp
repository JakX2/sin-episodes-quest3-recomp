#pragma once
// Phase1797: original server.dll 0x222BA830 (157B) DDDecisionMade
// gated replay sequence. This is a safe typed-message PLAN, not a
// Source engine bf_write*, a network packet, or a call to original DLL.
// First sends a one-float32 (-1.0) soft-reset, then visits two 4B
// record-pointer slots at server object +0x94 / +0x98 in order,
// invoking the source 0x222B9770 ordinary writer for each non-null.
#include "sin_compat/original_dd_decisionmade_record_lifetime_phase1796.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>
#include <vector>

namespace sin_compat::original_dd_decisionmade_server_replay_phase1797 {
namespace dd=original_dd_decisionmade_record_lifetime_phase1796;
inline constexpr std::uint32_t kSourceGatedSenderVA=0x222BA830u;
inline constexpr std::uint32_t kSourceWriterVA=0x222B9770u;
inline constexpr std::uint32_t kServerControllerGlobalVA=0x22592120u;
inline constexpr std::uint32_t kSourceControllerEnabledOffset=0x2Cu;
inline constexpr std::uint32_t kSourceFirstActiveSlotOffset=0x94u;
inline constexpr std::uint32_t kSourceSecondActiveSlotOffset=0x98u;
inline constexpr std::uint32_t kSourceRecipientSelectorVA=0x22288A40u;
inline constexpr std::uint32_t kSourceMessageBeginVA=0x221E86D0u;
inline constexpr std::uint32_t kSourceMessageEndVA=0x221E8720u;
inline constexpr std::uint32_t kShortSentinelBits=0xBF800000u; // -1.0f
inline constexpr std::size_t kMaxSourceActiveSlots=2u;

struct SourceServerView final {
    // These are host observations of source gate conditions, not x86
    // pointers. The source loads [0x22592120]+0x2C and selects a
    // recipient through 0x22288A40, returning early on either gate.
    bool sourceControllerEnabled=false;
    bool sourceRecipientExists=false;
    std::array<std::optional<dd::Record>,kMaxSourceActiveSlots> active{};
};
enum class FrameKind:std::uint8_t {SoftReset,OrdinaryRecord};
struct Frame final {
    FrameKind kind=FrameKind::SoftReset;
    std::uint32_t typedPayloadBits=dd::kShortPayloadBits;
    // Only meaningful when kind==OrdinaryRecord. The source sends a
    // separate named message for each record, not one concatenated blob.
    dd::Record record{};
};
struct OutboundBatch final {
    std::vector<Frame> frames;
    std::size_t ordinaryCount=0u;
    std::uint32_t aggregateTypedPayloadBits=0u;
    bool sourceGateSkipped=false;
};

// Host policy refuses an 'ordinary' writer record whose first float
// would be interpreted by the original CLIENT as a negative control
// value. The original source server writer has no such preflight.
// NaN remains permitted because the original client follows its
// ordinary branch on unordered x87 comparisons.
inline bool TryPlan(const SourceServerView& source,OutboundBatch& output) {
    OutboundBatch candidate{};
    if(!source.sourceControllerEnabled || !source.sourceRecipientExists) {
        candidate.sourceGateSkipped=true;
        output=std::move(candidate);
        return true;
    }
    for(const auto& record:source.active)
        if(record.has_value() && record->firstFloat<0.0f)
            return false;
    try {
        candidate.frames.push_back({FrameKind::SoftReset,
                                    dd::kShortPayloadBits,{}});
        candidate.aggregateTypedPayloadBits=dd::kShortPayloadBits;
        for(const auto& record:source.active) {
            if(!record.has_value())continue;
            candidate.frames.push_back({FrameKind::OrdinaryRecord,
                                        dd::kOrdinaryPayloadBits,*record});
            ++candidate.ordinaryCount;
            candidate.aggregateTypedPayloadBits+=dd::kOrdinaryPayloadBits;
        }
        output=std::move(candidate);
        return true;
    } catch(...) {
        return false;
    }
}
inline constexpr bool CanPublishRetailNetworking() noexcept {return false;}
static_assert(dd::kOrdinaryPayloadBits==208u);
static_assert(dd::kShortPayloadBits==32u);
static_assert(!CanPublishRetailNetworking());
} // namespace
