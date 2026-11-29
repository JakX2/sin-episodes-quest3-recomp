#pragma once
// Phase1796: source-authenticated host-only DDDecisionMade typed receive
// and record lifetime. Original SiN 2006 PE32 client 0x241FAB10 (301B),
// server 0x222B9770 (103B), slot finder 0x241F9DF0 (52B),
// list append 0x241FA2A0 (100B), list clear 0x241FA450 (93B).
//
// This models typed reader calls and safe host-owned values; it does NOT
// decode a network bitstream, execute the original x86 callbacks, publish
// a Source engine interface, or reproduce original allocation failure.
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <utility>
#include <vector>

namespace sin_compat::original_dd_decisionmade_record_lifetime_phase1796 {
inline constexpr std::uint32_t kOriginalReaderVA=0x241FAB10u;
inline constexpr std::uint32_t kOriginalWriterVA=0x222B9770u;
inline constexpr std::uint32_t kOriginalAliasSlotFinderVA=0x241F9DF0u;
inline constexpr std::uint32_t kOriginalInsertionVA=0x241FA2A0u;
inline constexpr std::uint32_t kOriginalClearVA=0x241FA450u;
inline constexpr std::uint32_t kOriginalRecordAllocBytes=32u;
inline constexpr std::uint32_t kSourceSignedIntegerBits=16u;
inline constexpr std::uint32_t kSourceFloatBits=32u;
inline constexpr std::uint32_t kOrdinaryPayloadBits=208u;
inline constexpr std::uint32_t kShortPayloadBits=32u;
inline constexpr std::uint32_t kSourceFirstSlotOffset=0x9Cu;
inline constexpr std::uint32_t kSourceSecondSlotOffset=0xA0u;
inline constexpr std::uint32_t kSourceRecordListOffset=0xA4u;
inline constexpr std::uint32_t kSourceRecordListCountOffset=0xB0u;
inline constexpr std::uint32_t kSourceRecordFlagOffset=0xB8u;
inline constexpr std::size_t kMaxHostRecords=4096u; // host safety, NOT source cap

// Eight original 4B native record slots. Three signed-16 wire words are
// sign-extended into 32-bit native record fields by the original reader.
// Field semantics beyond the typed layout are deliberately unnamed.
struct Record final {
    float firstFloat=0.0f;
    std::int32_t signed16Field2=0;
    std::int32_t signed16Field3=0;
    std::int32_t signed16Field4=0;
    float floatField5=0.0f;
    float floatField6=0.0f;
    float floatField7=0.0f;
    float floatField8=0.0f;
};
static_assert(sizeof(Record)==kOriginalRecordAllocBytes,
              "2006 DDDecisionMade native record is eight DWORDs");

// A supplied reader owns all wire-format details. Original helper calls
// provide ordered float32/signed16 values; the bit ordering and
// bitbuffer error state are NOT established by the original caller alone.
class TypedReader {
public:
    virtual ~TypedReader()=default;
    virtual bool ReadFloat32(float& result) noexcept=0;
    virtual bool ReadSigned16(std::int16_t& result) noexcept=0;
};

enum class Branch : std::uint8_t {
    OrdinaryRecord,
    ClearTwoAliases,
    ClearOwnedList
};
struct Outcome final {
    Branch branch=Branch::OrdinaryRecord;
    std::uint32_t declaredBitsRead=0u;
    std::optional<std::size_t> chosenAliasSlot;
    std::optional<std::size_t> appendedRecordIndex;
    std::size_t retainedRecords=0u;
    // Native source branch 0x241FAB44 frees list records but performs
    // NO writes to +0x9C/+0xA0. Indicates potential stale raw aliases.
    std::array<bool,2u> sourceAliasBytesPotentiallyStale{{false,false}};
};
struct State final {
    // Original 32B record objects live in separate heap blocks; host
    // stores them by VALUE and refers by INDEX so vector growth is safe.
    std::vector<Record> records;
    std::array<std::optional<std::size_t>,2u> active{};
    // Original ordinary branch clears the byte at C_DynamicDifficulty+B8.
    // Negative branches never explicitly touch this flag.
    std::uint8_t recordFlagB8=0u;
    bool CheckInvariants() const noexcept {
        if(records.size()>kMaxHostRecords)return false;
        for(const auto& index:active)
            if(index.has_value() && *index>=records.size())return false;
        return true;
    }
};

// Transactional host safety rule: only a complete typed ordinary record
// can change storage; failed reader operations or capacity refusal leave
// State and Outcome unchanged (the supplied reader may have advanced).
// Original x86 code is NOT transactionally safe on malloc failure.
inline bool TryApply(TypedReader& reader,State& state,Outcome& outcome,
                     std::size_t maxRecords=kMaxHostRecords) {
    if(!state.CheckInvariants() || maxRecords>kMaxHostRecords ||
       state.records.size()>maxRecords)return false;
    float first=0.0f;
    if(!reader.ReadFloat32(first))return false;
    try {
        if(first<0.0f) {
            State candidate=state;
            Outcome result{};
            result.declaredBitsRead=kShortPayloadBits;
            if(first< -1.0f) {
                result.branch=Branch::ClearOwnedList;
                for(std::size_t i=0u;i<candidate.active.size();++i)
                    result.sourceAliasBytesPotentiallyStale[i]=
                        candidate.active[i].has_value();
                // Host protection: original leaves native alias DWORDs
                // untouched, which can retain freed pointers. Host MUST
                // invalidate these indexes before any subsequent read.
                candidate.active={};
                candidate.records.clear();
                candidate.records.shrink_to_fit(); // host cleanup only
            } else {
                result.branch=Branch::ClearTwoAliases;
                candidate.active={}; // records are STILL owned
            }
            result.retainedRecords=candidate.records.size();
            state=std::move(candidate);
            outcome=result;
            return true;
        }

        Record item{};
        item.firstFloat=first; // unordered NaN follows original path
        std::int16_t signedValue=0;
        if(!reader.ReadSigned16(signedValue))return false;
        item.signed16Field2=signedValue;
        if(!reader.ReadSigned16(signedValue))return false;
        item.signed16Field3=signedValue;
        if(!reader.ReadSigned16(signedValue))return false;
        item.signed16Field4=signedValue;
        if(!reader.ReadFloat32(item.floatField5) ||
           !reader.ReadFloat32(item.floatField6) ||
           !reader.ReadFloat32(item.floatField7) ||
           !reader.ReadFloat32(item.floatField8))return false;
        if(state.records.size()>=maxRecords)return false;
        State candidate=state;
        Outcome result{};
        result.branch=Branch::OrdinaryRecord;
        result.declaredBitsRead=kOrdinaryPayloadBits;
        // 0x241F9DF0 scans two active pointers. When both nonzero it
        // clears BOTH aliases and reuses slot zero. Old record heap
        // objects remain owned in +0xA4 until explicit hard clear.
        std::size_t slot=0u;
        if(candidate.active[0u].has_value()) {
            if(!candidate.active[1u].has_value())slot=1u;
            else candidate.active={};
        }
        const auto idx=candidate.records.size();
        candidate.records.push_back(item);
        candidate.active[slot]=idx;
        candidate.recordFlagB8=0u;
        result.chosenAliasSlot=slot;
        result.appendedRecordIndex=idx;
        result.retainedRecords=candidate.records.size();
        state=std::move(candidate);
        outcome=result;
        return true;
    } catch(...) {
        return false;
    }
}
inline constexpr bool CanPublishRetailNetworking() noexcept {return false;}
static_assert(!CanPublishRetailNetworking());
} // namespace
