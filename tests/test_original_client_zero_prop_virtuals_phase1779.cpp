#include "sin_compat/original_client_zero_prop_creators_phase1778.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <vector>
namespace source=sin_compat::original_client_zero_prop_creators_phase1778;

int main() {
    static_assert(source::kTempSourceVirtualMethodVA==0x24053B20u);
    static_assert(source::kRulesSourceVirtualMethodVA==0x240C8FE0u);
    static_assert(source::kTempSecondaryListGlobalVA==0x2432310Cu);
    source::HostCreatorModel model;
    std::uint32_t returned=0u;
    std::vector<source::TraceEvent> observed;
    auto observer=[&](const source::TraceEvent& entry) {
        if(entry.stage==source::Stage::DispatchVirtual) {
            if(entry.callByteOffset==source::kTempSourceVCallByteOffset) {
                // Both original Source owners: initial head published,
                // original secondary head not advanced until virtual body.
                assert(model.TempHead()==entry.rawObjectToken);
                assert(model.TempSecondaryHead()==
                       (model.TempCount()==1u?0u:0x50000000u));
            } else {
                assert(entry.callByteOffset==source::kRulesSourceVCallByteOffset);
                assert(model.RulesSingleton()==entry.rawObjectToken);
            }
        }
        if(entry.stage==source::Stage::ReturnSubobject &&
           entry.callByteOffset==0u &&
           entry.rawObjectToken>=0x50000000u &&
           entry.rawObjectToken<0x60000000u)
            assert(model.TempSecondaryHead()==entry.rawObjectToken);
        observed.push_back(entry);
    };
    assert(model.TempHead()==0u && model.TempSecondaryHead()==0u);
    assert(model.TryCreateTemp(true,0x10u,0x20u,returned,observer));
    assert(returned==0x50000004u && model.TempHead()==0x50000000u);
    assert(model.TempSecondaryHead()==0x50000000u);
    assert(model.TempAt(0u)->words.previous==0u);
    assert(model.TempAt(0u)->words.trailing==0u);
    assert(model.TryCreateTemp(true,0x30u,0x40u,returned,observer));
    assert(returned==0x50000014u && model.TempHead()==0x50000010u);
    assert(model.TempSecondaryHead()==0x50000010u);
    assert(model.TempAt(1u)->words.previous==0x50000000u);
    assert(model.TempAt(1u)->words.trailing==0x50000000u);
    assert(model.TempAt(0u)->words.previous==0u);
    assert(model.TempAt(0u)->words.trailing==0u);
    assert(observed.size()==10u);
    // Source 75B GameRules method writes its first argument to +0x50
    // AFTER several real engine calls (which remain intentionally OFF).
    assert(model.TryCreateGameRules(true,0xCAFED00Du,0xDEADBEEFu,returned,observer));
    assert(returned==0x60000008u);
    assert(model.RulesAt(0u)->words.words[0x50u/4u]==0xCAFED00Du);
    assert(model.TryCreateGameRules(true,0x11112222u,0x33334444u,returned,observer));
    assert(returned==0x60000488u);
    assert(model.RulesAt(1u)->words.words[0x50u/4u]==0x11112222u);
    assert(model.RulesAt(0u)->words.words[0x50u/4u]==0xCAFED00Du);
    const auto primary=model.TempHead(),secondary=model.TempSecondaryHead();
    const auto rules=model.RulesSingleton();
    const auto n=observed.size();
    assert(!model.TryCreateTemp(false,5u,6u,returned,observer));
    assert(!model.TryCreateGameRules(false,7u,8u,returned,observer));
    assert(model.TempHead()==primary && model.TempSecondaryHead()==secondary);
    assert(model.RulesSingleton()==rules && observed.size()==n);
    assert(!source::CanPublishRetailCreator());
    std::puts("PASS Phase1779 original CBaseTempEntity +0x30 second source "
              "list plus CGameRulesProxy +0x94 final +0x50 write; "
              "original engine service subcalls remain BLOCKED");
}
