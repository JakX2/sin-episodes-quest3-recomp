#include "sin_compat/original_client_zero_prop_creators_phase1778.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <vector>
namespace source=sin_compat::original_client_zero_prop_creators_phase1778;
static void check(const std::vector<source::TraceEvent>& got,
                  const std::vector<source::Stage>& expected,
                  std::uint32_t token,std::uint32_t result,
                  std::uint32_t virtualOffset,std::uint32_t first,
                  std::uint32_t second) {
    assert(got.size()==expected.size());
    for(std::size_t i=0u;i<got.size();++i) {
        assert(got[i].stage==expected[i]);
        assert(got[i].rawObjectToken==token);
        assert(got[i].opaqueFirst==first && got[i].opaqueSecond==second);
        if(got[i].stage==source::Stage::DispatchVirtual)
            assert(got[i].callByteOffset==virtualOffset);
        else assert(got[i].callByteOffset==0u);
        if(got[i].stage==source::Stage::ReturnSubobject)
            assert(got[i].returnedToken==result);
        else assert(got[i].returnedToken==0u);
    }
}
int main() {
    static_assert(sizeof(source::TempEntityWords)==16u);
    static_assert(sizeof(source::GameRulesWords)==0x480u);
    static_assert(source::kTempSourceReturnSubobjectOffset==4u);
    static_assert(source::kRulesSourceReturnSubobjectOffset==8u);
    source::HostCreatorModel model;
    std::uint32_t output=0xEEEEEEEEu;
    std::vector<source::TraceEvent> log;
    auto observer=[&](const source::TraceEvent& entry) {
        // Source publishes the owner/singleton BEFORE virtual dispatch.
        if(entry.stage==source::Stage::DispatchVirtual) {
            assert((entry.callByteOffset==0x30u &&
                    model.TempHead()==entry.rawObjectToken) ||
                   (entry.callByteOffset==0x94u &&
                    model.RulesSingleton()==entry.rawObjectToken));
        }
        log.push_back(entry);
    };
    assert(!model.TryCreateTemp(false,3u,5u,output,observer));
    assert(!model.TryCreateGameRules(false,7u,9u,output,observer));
    assert(output==0xEEEEEEEEu && log.empty());
    assert(model.TempHead()==0u && model.RulesSingleton()==0u);
    assert(model.TempCount()==0u && model.RulesCount()==0u);

    assert(model.TryCreateTemp(true,0xF123u,0xA123u,output,observer));
    assert(output==0x50000004u && model.TempHead()==0x50000000u);
    check(log,{source::Stage::Allocate,source::Stage::WriteSourceVTables,
               source::Stage::PublishOwner,source::Stage::DispatchVirtual,
               source::Stage::ReturnSubobject},
          0x50000000u,output,0x30u,0xF123u,0xA123u);
    const auto* t=model.TempAt(0u);
    assert(t && t->words.vtable0==source::kTempVtblA &&
           t->words.vtable4==source::kTempVtblB &&
           t->words.previous==0u && t->words.trailing==0u);
    log.clear();
    assert(model.TryCreateTemp(true,17u,18u,output,observer));
    assert(output==0x50000014u && model.TempHead()==0x50000010u);
    assert(model.TempAt(1u)->words.previous==0x50000000u);
    assert(model.TempAt(0u)->words.previous==0u);
    assert(model.TempCount()==2u);
    check(log,{source::Stage::Allocate,source::Stage::WriteSourceVTables,
               source::Stage::PublishOwner,source::Stage::DispatchVirtual,
               source::Stage::ReturnSubobject},
          0x50000010u,output,0x30u,17u,18u);
    log.clear();

    assert(model.TryCreateGameRules(true,11u,13u,output,observer));
    assert(output==0x60000008u &&
           model.RulesSingleton()==0x60000000u && model.RulesCount()==1u);
    check(log,{source::Stage::Allocate,source::Stage::BuildBase,
               source::Stage::WriteSourceVTables,source::Stage::PublishOwner,
               source::Stage::DispatchVirtual,source::Stage::ReturnSubobject},
          0x60000000u,output,0x94u,11u,13u);
    const auto* r=model.RulesAt(0u);
    assert(r && r->words.words[0]==source::kRulesVtbl0 &&
           r->words.words[1]==source::kRulesVtbl4 &&
           r->words.words[2]==source::kRulesVtbl8 &&
           r->words.words[3]==source::kRulesVtblC);
    log.clear();
    assert(model.TryCreateGameRules(true,19u,23u,output,observer));
    assert(output==0x60000488u && model.RulesSingleton()==0x60000480u);
    assert(model.RulesCount()==2u);
    assert(model.RulesAt(0u)->words.words[0]==source::kRulesVtbl0);
    check(log,{source::Stage::Allocate,source::Stage::BuildBase,
               source::Stage::WriteSourceVTables,source::Stage::PublishOwner,
               source::Stage::DispatchVirtual,source::Stage::ReturnSubobject},
          0x60000480u,output,0x94u,19u,23u);
    const auto previousHead=model.TempHead();
    const auto previousSingleton=model.RulesSingleton();
    log.clear();
    assert(!model.TryCreateTemp(false,1u,2u,output,observer));
    assert(!model.TryCreateGameRules(false,3u,4u,output,observer));
    assert(model.TempHead()==previousHead &&
           model.RulesSingleton()==previousSingleton && log.empty());
    assert(!model.TempAt(2u) && !model.RulesAt(2u));
    assert(!source::CanPublishRetailCreator());
    std::puts("PASS Phase1778 original CBaseTempEntity 16B / CGameRulesProxy "
              "0x480B creator source shapes: ordered allocation, original "
              "vtable labels, pre-virtual owner publish, 0x30/0x94 "
              "dispatch and +4/+8 returns; retail BLOCKED");
}
