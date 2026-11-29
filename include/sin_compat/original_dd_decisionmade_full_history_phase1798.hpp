#pragma once
// Phase1798: original SiN 2006 PE32 0x222BB270 (371B) full
// DDDecisionMade history replay. Host-only typed plan, NOT bf_write.
// Source sends -2.0f hard clear, oldest historical entries ascending,
// -1.0f soft alias clear, newest active-count entries DESCENDING.
// Source archive +0x9C / size +0xA8; active pointers at +0x94/+0x98.
#include "sin_compat/original_dd_decisionmade_record_lifetime_phase1796.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>
#include <vector>

namespace sin_compat::original_dd_decisionmade_full_history_phase1798 {
namespace dd=original_dd_decisionmade_record_lifetime_phase1796;
inline constexpr std::uint32_t kSourceFullHistorySenderVA=0x222BB270u;
inline constexpr std::uint32_t kSourceOriginalWriterVA=0x222B9770u;
inline constexpr std::uint32_t kSourceGateControllerVA=0x22592120u;
inline constexpr std::uint32_t kSourceGateFieldOffset=0x2Cu;
inline constexpr std::uint32_t kSourceServerFirstActiveOffset=0x94u;
inline constexpr std::uint32_t kSourceServerSecondActiveOffset=0x98u;
inline constexpr std::uint32_t kSourceServerRecordArrayOffset=0x9Cu;
inline constexpr std::uint32_t kSourceServerRecordCountOffset=0xA8u;
inline constexpr std::uint32_t kHardResetFloatBits=0xC0000000u; // -2.0f
inline constexpr std::uint32_t kSoftResetFloatBits=0xBF800000u; // -1.0f

struct ServerSnapshot final {
    bool sourceControllerEnabled=false;
    bool sourceRecipientExists=false;
    // These are host observations of non-null original record pointers
    // at +0x94 and +0x98. Only their COUNT changes source loop bounds.
    std::array<bool,2u> activeSlotsPresent{{false,false}};
    // Source original +0x9C is an array of 32-bit record pointers,
    // +0xA8 its logical count. Null elements are source-allowed and
    // skipped by the two writing loops. Values are safe host copies.
    std::vector<std::optional<dd::Record>> orderedHistory;
};
enum class FrameKind:std::uint8_t {HardReset,SoftReset,OrdinaryRecord};
struct Frame final {
    FrameKind kind=FrameKind::SoftReset;
    std::uint32_t typedPayloadBits=dd::kShortPayloadBits;
    dd::Record record{};
};
struct Batch final {
    std::vector<Frame> frames;
    std::size_t activeSlotsFound=0u;
    std::size_t olderRecordSlots=0u;
    std::size_t ordinaryFrames=0u;
    std::uint32_t aggregateTypedPayloadBits=0u;
    bool sourceGateSkipped=false;
};

inline bool TryPlan(const ServerSnapshot& src,Batch& result,
                    std::size_t maxRecords=dd::kMaxHostRecords) {
    if(maxRecords>dd::kMaxHostRecords ||
       src.orderedHistory.size()>maxRecords)return false;
    Batch candidate{};
    if(!src.sourceControllerEnabled || !src.sourceRecipientExists) {
        candidate.sourceGateSkipped=true;
        result=std::move(candidate);
        return true;
    }
    const auto active=static_cast<std::size_t>(src.activeSlotsPresent[0u])+
                      static_cast<std::size_t>(src.activeSlotsPresent[1u]);
    // Original x86 does NOT prove a guard for active > record count.
    // Its last loop would walk earlier memory if invariants break.
    if(active>src.orderedHistory.size())return false;
    for(const auto& record:src.orderedHistory)
        if(record.has_value() && record->firstFloat<0.0f)
            return false; // host safety: original ordinary writer has no guard
    try {
        candidate.activeSlotsFound=active;
        const auto older=src.orderedHistory.size()-active;
        candidate.olderRecordSlots=older;
        candidate.frames.push_back({FrameKind::HardReset,
                                    dd::kShortPayloadBits,{}});
        candidate.aggregateTypedPayloadBits=dd::kShortPayloadBits;
        // Source ESI starts at zero; EBP=count-activeCount. NULL
        // pointer list entries still occupy an index and are skipped.
        for(std::size_t i=0u;i<older;++i) {
            if(!src.orderedHistory[i].has_value())continue;
            candidate.frames.push_back({FrameKind::OrdinaryRecord,
                                        dd::kOrdinaryPayloadBits,
                                        *src.orderedHistory[i]});
            ++candidate.ordinaryFrames;
            candidate.aggregateTypedPayloadBits+=dd::kOrdinaryPayloadBits;
        }
        candidate.frames.push_back({FrameKind::SoftReset,
                                    dd::kShortPayloadBits,{}});
        candidate.aggregateTypedPayloadBits+=dd::kShortPayloadBits;
        // Original source ESI=count-1, EBP=ESI-activeCount;
        // process last one/two elements in reverse source order.
        for(std::size_t i=src.orderedHistory.size();i>older;) {
            --i;
            if(!src.orderedHistory[i].has_value())continue;
            candidate.frames.push_back({FrameKind::OrdinaryRecord,
                                        dd::kOrdinaryPayloadBits,
                                        *src.orderedHistory[i]});
            ++candidate.ordinaryFrames;
            candidate.aggregateTypedPayloadBits+=dd::kOrdinaryPayloadBits;
        }
        result=std::move(candidate);
        return true;
    } catch(...) {
        return false;
    }
}
inline constexpr bool CanPublishRetailNetworking() noexcept {return false;}
static_assert(dd::kOrdinaryPayloadBits==208u &&
              dd::kShortPayloadBits==32u &&
              !CanPublishRetailNetworking());
} // namespace
