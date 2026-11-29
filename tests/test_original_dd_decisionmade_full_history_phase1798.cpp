#include "sin_compat/original_dd_decisionmade_full_history_phase1798.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <optional>
#include <vector>

namespace dd=sin_compat::original_dd_decisionmade_record_lifetime_phase1796;
namespace full=sin_compat::original_dd_decisionmade_full_history_phase1798;
struct TypedToken final {
    enum class Kind:std::uint8_t {F,S};
    Kind kind;
    float f=0.0f;
    std::int16_t i=0;
};
struct Reader final:dd::TypedReader {
    std::vector<TypedToken> tokens;
    std::size_t at=0u;
    bool ReadFloat32(float& result) noexcept override {
        if(at>=tokens.size() || tokens[at].kind!=TypedToken::Kind::F)
            return false;
        result=tokens[at++].f;return true;
    }
    bool ReadSigned16(std::int16_t& result) noexcept override {
        if(at>=tokens.size() || tokens[at].kind!=TypedToken::Kind::S)
            return false;
        result=tokens[at++].i;return true;
    }
};
static Reader ReadFrame(const full::Frame& event) {
    Reader r{};
    if(event.kind!=full::FrameKind::OrdinaryRecord) {
        r.tokens.push_back({TypedToken::Kind::F,
            event.kind==full::FrameKind::HardReset?-2.0f:-1.0f,0});
        return r;
    }
    const auto& d=event.record;
    r.tokens={{TypedToken::Kind::F,d.firstFloat,0},
        {TypedToken::Kind::S,0,static_cast<std::int16_t>(d.signed16Field2)},
        {TypedToken::Kind::S,0,static_cast<std::int16_t>(d.signed16Field3)},
        {TypedToken::Kind::S,0,static_cast<std::int16_t>(d.signed16Field4)},
        {TypedToken::Kind::F,d.floatField5,0},
        {TypedToken::Kind::F,d.floatField6,0},
        {TypedToken::Kind::F,d.floatField7,0},
        {TypedToken::Kind::F,d.floatField8,0}};
    return r;
}
static dd::Record MakeRecord(float first,std::int16_t field) {
    dd::Record result{};
    result.firstFloat=first;
    result.signed16Field2=field;
    result.signed16Field3=static_cast<std::int16_t>(-field);
    result.signed16Field4=7;
    result.floatField5=1.25f;
    result.floatField6=2.5f;
    result.floatField7=-3.75f;
    result.floatField8=4.125f;
    return result;
}
static void Apply(const full::Batch& plan,dd::State& client) {
    for(const auto& f:plan.frames) {
        auto source=ReadFrame(f);
        dd::Outcome result{};
        assert(dd::TryApply(source,client,result));
        assert(source.at==source.tokens.size() &&
               result.declaredBitsRead==f.typedPayloadBits);
        if(f.kind==full::FrameKind::HardReset)
            assert(result.branch==dd::Branch::ClearOwnedList);
        else if(f.kind==full::FrameKind::SoftReset)
            assert(result.branch==dd::Branch::ClearTwoAliases);
        else assert(result.branch==dd::Branch::OrdinaryRecord);
    }
}
static void CheckKinds(const full::Batch& batch,
                       const std::vector<full::FrameKind>& expected) {
    assert(batch.frames.size()==expected.size());
    for(std::size_t i=0u;i<expected.size();++i)
        assert(batch.frames[i].kind==expected[i]);
}
int main() {
    static_assert(sizeof(dd::Record)==32u &&
                  full::kSourceServerRecordArrayOffset==0x9Cu &&
                  full::kSourceServerRecordCountOffset==0xA8u &&
                  full::kHardResetFloatBits==0xC0000000u &&
                  full::kSoftResetFloatBits==0xBF800000u);
    full::ServerSnapshot server{};
    server.orderedHistory={MakeRecord(1.0f,11),MakeRecord(2.0f,22),
                           MakeRecord(3.0f,33),MakeRecord(4.0f,44)};
    server.activeSlotsPresent={true,true};
    full::Batch batch{};
    batch.aggregateTypedPayloadBits=999u;
    assert(full::TryPlan(server,batch));
    assert(batch.sourceGateSkipped && batch.frames.empty());
    server.sourceControllerEnabled=true;
    assert(full::TryPlan(server,batch) && batch.sourceGateSkipped);
    server.sourceRecipientExists=true;
    assert(full::TryPlan(server,batch) && !batch.sourceGateSkipped);
    assert(batch.activeSlotsFound==2u && batch.olderRecordSlots==2u &&
           batch.ordinaryFrames==4u &&
           batch.aggregateTypedPayloadBits==64u+4u*208u);
    CheckKinds(batch,{full::FrameKind::HardReset,
        full::FrameKind::OrdinaryRecord,full::FrameKind::OrdinaryRecord,
        full::FrameKind::SoftReset,
        full::FrameKind::OrdinaryRecord,full::FrameKind::OrdinaryRecord});
    assert(batch.frames[1u].record.signed16Field2==11 &&
           batch.frames[2u].record.signed16Field2==22 &&
           batch.frames[4u].record.signed16Field2==44 &&
           batch.frames[5u].record.signed16Field2==33);
    // Source full-history path first destroys OLD owned client records,
    // then rebuilds older values, soft-resets active aliases and
    // replays latest active records in reverse vector index order.
    dd::State client{};
    client.records.push_back(MakeRecord(99.0f,99));
    client.active={0u,0u};
    Apply(batch,client);
    assert(client.records.size()==4u &&
           client.records[0u].signed16Field2==11 &&
           client.records[1u].signed16Field2==22 &&
           client.records[2u].signed16Field2==44 &&
           client.records[3u].signed16Field2==33 &&
           client.active[0u]==2u && client.active[1u]==3u);
    // Idempotent as a logical source snapshot, unlike the quick -1
    // active-only replay which retains older owned entries.
    Apply(batch,client);
    assert(client.records.size()==4u &&
           client.active[0u]==2u && client.active[1u]==3u);
    server.activeSlotsPresent={true,false};
    assert(full::TryPlan(server,batch));
    assert(batch.olderRecordSlots==3u && batch.activeSlotsFound==1u &&
           batch.frames.size()==6u &&
           batch.frames[1u].record.signed16Field2==11 &&
           batch.frames[2u].record.signed16Field2==22 &&
           batch.frames[3u].record.signed16Field2==33 &&
           batch.frames[5u].record.signed16Field2==44);
    Apply(batch,client);
    assert(client.records.size()==4u && client.active[0u]==3u &&
           !client.active[1u].has_value());
    server.activeSlotsPresent={false,false};
    assert(full::TryPlan(server,batch));
    assert(batch.frames.size()==6u && batch.activeSlotsFound==0u &&
           batch.olderRecordSlots==4u &&
           batch.frames[5u].kind==full::FrameKind::SoftReset);
    Apply(batch,client);
    assert(client.records.size()==4u &&
           !client.active[0u].has_value() &&
           !client.active[1u].has_value());
    server.orderedHistory.clear();
    assert(full::TryPlan(server,batch) && batch.frames.size()==2u &&
           batch.ordinaryFrames==0u && batch.aggregateTypedPayloadBits==64u);
    Apply(batch,client);
    assert(client.records.empty() && !client.active[0u].has_value());
    // Host defensive guard: original x86 source does not prove a
    // protection against active count > vector count.
    batch.aggregateTypedPayloadBits=999u;
    server.activeSlotsPresent={true,false};
    assert(!full::TryPlan(server,batch));
    assert(batch.aggregateTypedPayloadBits==999u && batch.frames.size()==2u);
    server.activeSlotsPresent={false,false};
    server.orderedHistory={MakeRecord(-0.5f,1)};
    assert(!full::TryPlan(server,batch));
    assert(batch.aggregateTypedPayloadBits==999u);
    server.orderedHistory={MakeRecord(std::numeric_limits<float>::quiet_NaN(),1)};
    assert(full::TryPlan(server,batch));
    dd::State nanState{};
    Apply(batch,nanState);
    assert(nanState.records.size()==1u &&
           std::isnan(nanState.records[0u].firstFloat));
    // NULL entries are skipped; source's split boundary still uses
    // the total count including NULL entries, not nonnull count.
    server.orderedHistory={MakeRecord(1.0f,11),std::nullopt,
                           MakeRecord(3.0f,33),std::nullopt};
    server.activeSlotsPresent={true,true};
    assert(full::TryPlan(server,batch) && batch.olderRecordSlots==2u &&
           batch.ordinaryFrames==2u && batch.frames.size()==4u &&
           batch.frames[1u].record.signed16Field2==11 &&
           batch.frames[3u].record.signed16Field2==33);
    Apply(batch,client);
    assert(client.records.size()==2u && client.active[0u]==1u);
    // 2500 source-shaped deterministic randomized histories and
    // pointer occupancy combinations, without network or PE execution.
    std::uint32_t seed=0x17981798u;
    dd::State replay{};
    std::size_t sent=0u;
    for(std::size_t n=0u;n<2500u;++n) {
        seed=seed*1664525u+1013904223u;
        server.sourceControllerEnabled=(seed&1u)!=0u;
        server.sourceRecipientExists=(seed&2u)!=0u;
        const auto total=static_cast<std::size_t>((seed>>4u)&7u);
        server.orderedHistory.clear();
        for(std::size_t j=0u;j<total;++j) {
            if(((seed>>(j+12u))&1u)!=0u)
                server.orderedHistory.push_back(MakeRecord(
                    static_cast<float>((seed>>(j+5u))&15u),
                    static_cast<std::int16_t>(seed>>8u)));
            else server.orderedHistory.push_back(std::nullopt);
        }
        const auto occupancyBits=static_cast<std::uint32_t>((seed>>2u)&3u);
        server.activeSlotsPresent={(occupancyBits&1u)!=0u,
                                   (occupancyBits&2u)!=0u};
        const auto occupied=static_cast<std::size_t>(server.activeSlotsPresent[0u])+
                            static_cast<std::size_t>(server.activeSlotsPresent[1u]);
        if(occupied>total) {
            // Error is checked only when real sender gating succeeds.
            if(server.sourceControllerEnabled&&server.sourceRecipientExists) {
                assert(!full::TryPlan(server,batch));
                continue;
            }
        }
        assert(full::TryPlan(server,batch));
        if(!batch.sourceGateSkipped) {
            assert(batch.frames.size()>=2u &&
                   batch.frames[0u].kind==full::FrameKind::HardReset);
            ++sent;
            Apply(batch,replay);
            assert(replay.CheckInvariants());
        }
    }
    assert(sent>100u &&
           !full::CanPublishRetailNetworking());
    std::puts("PASS Phase1798 original 371B full-history DDDecisionMade -2/older/-1/reverse-newest replay, safe Phase1796 client integration, 2500 source-shaped mixed cases; retail OFF");
}
