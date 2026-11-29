#include "sin_compat/original_dd_decisionmade_record_lifetime_phase1796.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <utility>
#include <vector>

namespace dd=sin_compat::original_dd_decisionmade_record_lifetime_phase1796;
struct Token final {
    enum class Kind : std::uint8_t {Float,Signed16};
    Kind kind;
    float value=0.0f;
    std::int16_t integer=0;
};
struct ScriptedReader final : dd::TypedReader {
    std::vector<Token> tokens;
    std::size_t next=0u;
    bool ReadFloat32(float& out) noexcept override {
        if(next>=tokens.size() || tokens[next].kind!=Token::Kind::Float)
            return false;
        out=tokens[next++].value;
        return true;
    }
    bool ReadSigned16(std::int16_t& out) noexcept override {
        if(next>=tokens.size() || tokens[next].kind!=Token::Kind::Signed16)
            return false;
        out=tokens[next++].integer;
        return true;
    }
};
static ScriptedReader Ordinary(float value) {
    ScriptedReader out;
    out.tokens={{Token::Kind::Float,value,0},
        {Token::Kind::Signed16,0,-32768},
        {Token::Kind::Signed16,0,32767},
        {Token::Kind::Signed16,0,-1234},
        {Token::Kind::Float,1.25f,0},
        {Token::Kind::Float,2.50f,0},
        {Token::Kind::Float,-3.75f,0},
        {Token::Kind::Float,4.125f,0}};
    return out;
}
static ScriptedReader Short(float value) {
    ScriptedReader out;
    out.tokens.push_back({Token::Kind::Float,value,0});
    return out;
}
static void ApplyOrdinary(dd::State& state,float value,
                          std::size_t slot,std::size_t record) {
    auto reader=Ordinary(value);
    dd::Outcome result{};
    assert(dd::TryApply(reader,state,result));
    assert(result.branch==dd::Branch::OrdinaryRecord &&
           result.declaredBitsRead==208u && reader.next==8u &&
           result.chosenAliasSlot==slot &&
           result.appendedRecordIndex==record &&
           state.records.size()==record+1u &&
           state.active[slot].has_value() && *state.active[slot]==record);
    assert(state.records.back().signed16Field2==-32768 &&
           state.records.back().signed16Field3==32767 &&
           state.records.back().signed16Field4==-1234 &&
           state.records.back().floatField5==1.25f &&
           state.records.back().floatField6==2.50f &&
           state.records.back().floatField7==-3.75f &&
           state.records.back().floatField8==4.125f);
}
static void TryShort(dd::State& state,float value,dd::Branch branch,
                     std::size_t count,bool stale0,bool stale1) {
    auto r=Short(value);
    dd::Outcome out{};
    assert(dd::TryApply(r,state,out));
    assert(out.branch==branch && r.next==1u &&
           out.declaredBitsRead==32u &&
           out.retainedRecords==count && state.records.size()==count &&
           !state.active[0u].has_value() &&
           !state.active[1u].has_value() &&
           out.sourceAliasBytesPotentiallyStale[0u]==stale0 &&
           out.sourceAliasBytesPotentiallyStale[1u]==stale1);
}
int main() {
    static_assert(sizeof(dd::Record)==32u &&
                  dd::kOrdinaryPayloadBits==5u*32u+3u*16u);
    dd::State state{};
    state.recordFlagB8=1u;
    ApplyOrdinary(state,0.0f,0u,0u);
    assert(state.recordFlagB8==0u);
    ApplyOrdinary(state,0.5f,1u,1u);
    ApplyOrdinary(state,-0.0f,0u,2u); // both active, reuse slot 0
    assert(!state.active[1u].has_value());
    // Native 2-slot selection evicts aliases, NOT the owned records.
    assert(state.records.size()==3u);
    TryShort(state,-0.5f,dd::Branch::ClearTwoAliases,3u,false,false);
    ApplyOrdinary(state,1.0f,0u,3u);
    TryShort(state,-1.0f,dd::Branch::ClearTwoAliases,4u,false,false);
    ApplyOrdinary(state,1.0f,0u,4u);
    ApplyOrdinary(state,1.0f,1u,5u);
    // Original hard-clear frees all stored 32B objects but has NO
    // byte writes at +0x9C/+0xA0. Host sanitizes both references.
    TryShort(state,-1.0001f,dd::Branch::ClearOwnedList,0u,true,true);
    assert(state.CheckInvariants());
    ApplyOrdinary(state,std::numeric_limits<float>::quiet_NaN(),0u,0u);
    assert(std::isnan(state.records[0u].firstFloat));
    TryShort(state,-std::numeric_limits<float>::infinity(),
             dd::Branch::ClearOwnedList,0u,true,false);
    ApplyOrdinary(state,std::numeric_limits<float>::infinity(),0u,0u);
    assert(state.records.size()==1u);

    // Host-only all-or-nothing receipt. The original C++ reader has no
    // such guarantee; this is a deliberate safety gate for a port.
    dd::State pre=state;
    dd::Outcome sentinel{};
    sentinel.declaredBitsRead=999u;
    sentinel.retainedRecords=777u;
    for(std::size_t n=0u;n<8u;++n) {
        auto truncated=Ordinary(42.0f);
        truncated.tokens.resize(n);
        dd::Outcome result=sentinel;
        assert(!dd::TryApply(truncated,state,result));
        assert(state.records.size()==pre.records.size() &&
               state.active==pre.active &&
               state.recordFlagB8==pre.recordFlagB8 &&
               result.declaredBitsRead==999u &&
               result.retainedRecords==777u);
    }
    for(std::size_t n=0u;n<8u;++n) {
        auto wrongType=Ordinary(42.0f);
        wrongType.tokens[n].kind=n>=1u&&n<=3u?
            Token::Kind::Float:Token::Kind::Signed16;
        dd::Outcome result=sentinel;
        assert(!dd::TryApply(wrongType,state,result));
        assert(state.records.size()==pre.records.size() &&
               state.active==pre.active &&
               result.declaredBitsRead==999u);
    }
    {
        auto capped=Ordinary(42.0f);
        dd::Outcome result=sentinel;
        assert(!dd::TryApply(capped,state,result,1u));
        assert(state.records.size()==pre.records.size() &&
               state.active==pre.active &&
               result.declaredBitsRead==999u);
    }
    {
        auto impossible=Short(-2.0f);
        dd::Outcome result=sentinel;
        dd::State corrupt=state;
        corrupt.active[1u]=99999u;
        assert(!dd::TryApply(impossible,corrupt,result));
        assert(impossible.next==0u &&
               corrupt.active[1u]==99999u &&
               result.declaredBitsRead==999u);
    }
    {
        dd::State empty{};
        empty.recordFlagB8=5u;
        TryShort(empty,-0.01f,dd::Branch::ClearTwoAliases,
                 0u,false,false);
        assert(empty.recordFlagB8==5u);
        TryShort(empty,-2.0f,dd::Branch::ClearOwnedList,
                 0u,false,false);
        assert(empty.recordFlagB8==5u);
    }
    {
        dd::State overflow{};
        auto reader=Ordinary(0.0f);
        dd::Outcome result=sentinel;
        assert(!dd::TryApply(reader,overflow,result,dd::kMaxHostRecords+1u));
        assert(reader.next==0u && overflow.records.empty() &&
               result.declaredBitsRead==999u);
    }
    // A soft clear does not free any owned record. A subsequent ordinary
    // message appends at the old list count, not at index zero.
    {
        dd::State retained{};
        ApplyOrdinary(retained,0.0f,0u,0u);
        ApplyOrdinary(retained,0.0f,1u,1u);
        TryShort(retained,-0.25f,dd::Branch::ClearTwoAliases,
                 2u,false,false);
        ApplyOrdinary(retained,0.0f,0u,2u);
        assert(retained.records.size()==3u);
    }
    // Deterministic stress of mixed positive, short, malformed and
    // capacity-refused events. Only original *typed* order is modeled;
    // this does not assert an original Source engine bitstream layout.
    {
        std::uint32_t rng=0x1796ACEDu;
        auto next=[&]()->std::uint32_t {
            rng^=rng<<13u;rng^=rng>>17u;rng^=rng<<5u;
            return rng;
        };
        dd::State fuzz{};
        std::size_t ordinary=0u,soft=0u,hard=0u,rejected=0u;
        for(std::size_t i=0u;i<5000u;++i) {
            const auto operation=next()%7u;
            const auto beforeCount=fuzz.records.size();
            const auto beforeSlots=fuzz.active;
            const auto beforeFlag=fuzz.recordFlagB8;
            dd::Outcome result{};
            result.declaredBitsRead=999u;
            if(operation==0u || operation==3u) {
                const float value=operation==3u?
                    std::numeric_limits<float>::quiet_NaN():
                    static_cast<float>(next()%1000u)/100.0f;
                auto reader=Ordinary(value);
                const bool ok=dd::TryApply(reader,fuzz,result,128u);
                if(beforeCount>=128u) {
                    assert(!ok && fuzz.records.size()==beforeCount &&
                           fuzz.active==beforeSlots &&
                           result.declaredBitsRead==999u);
                    ++rejected;
                } else {
                    assert(ok && fuzz.records.size()==beforeCount+1u &&
                           result.branch==dd::Branch::OrdinaryRecord);
                    std::size_t slot=0u;
                    if(beforeSlots[0u]) {
                        if(!beforeSlots[1u])slot=1u;
                    }
                    assert(result.chosenAliasSlot==slot &&
                           fuzz.active[slot]==beforeCount &&
                           fuzz.recordFlagB8==0u);
                    ++ordinary;
                }
            } else if(operation==1u) {
                auto reader=Short(-0.25f);
                assert(dd::TryApply(reader,fuzz,result) &&
                       result.branch==dd::Branch::ClearTwoAliases &&
                       fuzz.records.size()==beforeCount &&
                       !fuzz.active[0u] && !fuzz.active[1u] &&
                       fuzz.recordFlagB8==beforeFlag);
                ++soft;
            } else if(operation==2u) {
                auto reader=Short(-2.0f);
                assert(dd::TryApply(reader,fuzz,result) &&
                       result.branch==dd::Branch::ClearOwnedList &&
                       fuzz.records.empty() &&
                       !fuzz.active[0u] && !fuzz.active[1u] &&
                       result.sourceAliasBytesPotentiallyStale[0u]==
                           beforeSlots[0u].has_value() &&
                       result.sourceAliasBytesPotentiallyStale[1u]==
                           beforeSlots[1u].has_value());
                ++hard;
            } else {
                auto reader=Ordinary(3.0f);
                if(operation==4u)reader.tokens.resize(next()%8u);
                else if(operation==5u)reader.tokens[next()%8u].kind=
                    Token::Kind::Float;
                else reader.tokens[next()%8u].kind=
                    Token::Kind::Signed16;
                // Wrong-kind changes can preserve the original kind,
                // so impose a deliberately incorrect type at slot 0.
                if(operation!=4u)reader.tokens[0u].kind=
                    Token::Kind::Signed16;
                assert(!dd::TryApply(reader,fuzz,result) &&
                       fuzz.records.size()==beforeCount &&
                       fuzz.active==beforeSlots &&
                       fuzz.recordFlagB8==beforeFlag &&
                       result.declaredBitsRead==999u);
                ++rejected;
            }
            assert(fuzz.CheckInvariants());
        }
        assert(ordinary>100u && soft>100u && hard>100u &&
               rejected>100u);
    }
    std::puts("PASS Phase1796 original typed DDDecisionMade: 32B record, f32+s16x3+f32x4=208b, two active aliases, soft/hard clears, stale-source-pointer protection, NaN and boundary, truncated/wrong-type/capacity refusal, retail OFF");
    return 0;
}
