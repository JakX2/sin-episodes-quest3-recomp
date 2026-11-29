// Phase1826: all FIVE original dictionary singleton getter results
// travel through actual synthetic native x86 THISCALL virtual+0x24;
// all SIX system singleton getter results reach existing Phase660
// array insert through complete Phase1825 23B wrapper semantics.
// Every original object VA is an INERT integer token. The mocked
// registry DOES NOT DEREFERENCE its source token arguments.
#include "sin_compat/original_server_static_getters_phase1826.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <unordered_map>
#include <vector>
namespace source=sin_compat::original_server_static_getters_phase1826;
namespace systems=sin_compat::original_server_autogamesystem_phase660;

struct Host final:systems::IHost {
    std::unordered_map<std::uint32_t,std::uint32_t> words{
        {systems::kPendingHeadVA,0u},
        {systems::kCountVA,1u},
        {systems::kArrayVA,0x50010000u},
        {systems::kCapacityVA,7u},
        {0x50010000u,0x50020000u}
    };
    std::uint8_t initialized=0u;
    std::size_t inserts=0u,autoCalls=0u;
    std::size_t failAt=static_cast<std::size_t>(-1);
    std::vector<std::uint32_t> inserted{};
    std::vector<std::uint32_t> initOrder{};
    bool read_u8(std::uint32_t va,std::uint8_t& value) override {
        if(va!=systems::kInitFlagVA)return false;
        value=initialized;return true;
    }
    bool write_u8(std::uint32_t va,std::uint8_t value) override {
        if(va!=systems::kInitFlagVA)return false;
        initialized=value;return true;
    }
    bool read_u32(std::uint32_t va,std::uint32_t& value) override {
        const auto f=words.find(va);
        if(f==words.end())return false;
        value=f->second;return true;
    }
    bool write_u32(std::uint32_t va,std::uint32_t value) override {
        words[va]=value;return true;
    }
    bool grow_original_221f51a0(std::uint32_t,std::uint32_t) override {
        assert(false);return false;
    }
    bool insert_original_221f54f0(
        std::uint32_t owner,std::uint32_t index,
        std::uint32_t object) override {
        assert(owner==systems::kArrayVA);
        const auto at=inserts++;
        if(at==failAt)return false;
        assert(index==words[systems::kCountVA] &&
               index<7u);
        words[words[systems::kArrayVA]+index*4u]=object;
        words[systems::kCountVA]=index+1u;
        inserted.push_back(object);
        return true;
    }
    bool warn_duplicate_original(std::uint32_t) override {
        assert(false);return false;
    }
    bool virtual_init_slot_zero(
        std::uint32_t token,bool& al) override {
        ++autoCalls;
        initOrder.push_back(token);
        al=true;return true;
    }
};
struct Registry final {
    explicit Registry(std::vector<std::uint32_t>& log)
        :calls(&log){}
    virtual void Unsupported0() noexcept {}
    virtual void Unsupported1() noexcept {}
    virtual void Unsupported2() noexcept {}
    virtual void Unsupported3() noexcept {}
    virtual void Unsupported4() noexcept {}
    virtual void Unsupported5() noexcept {}
    virtual void Unsupported6() noexcept {}
    virtual void Unsupported7() noexcept {}
    virtual void Unsupported8() noexcept {}
    virtual void RegisterSourceObject(void* opaque) noexcept {
        // The entire original x86 pointer is an OPAQUE token!
        // This synthetic vtable+0x24 callback never dereferences.
        assert(opaque!=nullptr);
        calls->push_back(source::events::PointerToken(opaque));
    }
    std::vector<std::uint32_t>* calls;
};
static_assert(sizeof(void*)==4u);
static_assert(sizeof(Registry)==8u);
static_assert(source::kDictionaryCount==5u &&
              source::kArrayCount==6u);
static_assert(source::kOriginalGetterBytes==6u);
static_assert(source::kOriginalDictVirtualByteOffset==0x24u);

static void CheckOne() {
    Host host{};
    std::vector<std::uint32_t> dictionary{};
    Registry registerProvider(dictionary);
    const auto r=source::RegisterOriginalStaticObjects(
        &registerProvider,host,true);
    assert(r.code==source::Code::SelectedSourceRegistered &&
           r.originalGetterCallsModeled==11u &&
           r.dictionaryVirtualCalls==5u &&
           r.sourceArrayAppends==6u &&
           r.failedSourceVA==0u &&
           r.syntheticObjectConstructionAsserted &&
           !r.originalStaticConstructorsProven &&
           !r.realGameModuleInitSuccess);
    assert(dictionary.size()==5u);
    for(std::size_t i=0u;i<5u;++i)
        assert(dictionary[i]==source::kOriginalGetters[i].sourceReturnedObjectVA);
    assert(host.inserted.size()==6u &&
           host.words[systems::kCountVA]==7u);
    for(std::size_t i=0u;i<6u;++i) {
        const auto object=source::kOriginalGetters[i+5u].sourceReturnedObjectVA;
        assert(host.inserted[i]==object &&
               host.words[0x50010000u+static_cast<std::uint32_t>(4u*(i+1u))]==object);
    }
    systems::AutoGameSystems autoSystems(host);
    const auto init=autoSystems.initialize_all();
    assert(init.code==systems::Code::Completed &&
           init.virtual_init_calls==7u &&
           host.autoCalls==7u &&
           host.initialized==1u);
    assert(host.initOrder[0u]==0x50020000u);
    for(std::size_t i=0u;i<6u;++i)
        assert(host.initOrder[i+1u]==source::kOriginalGetters[5u+i].sourceReturnedObjectVA);
}
int main() {
    assert(!source::CanPublishRetailModules());
    static_assert(source::kOriginalGetters[0u].sourceReturnedObjectVA==0x2251BA84u);
    static_assert(source::kOriginalGetters[10u].sourceReturnedObjectVA==0x22507558u);
    CheckOne();
    // Multiple independent synthetic process instances, each with
    // fresh registration arrays, must preserve source return addresses.
    for(std::size_t trial=0u;trial<255u;++trial)CheckOne();
    // No implicit assumption that original static constructors ran.
    {
        Host host{};
        std::vector<std::uint32_t> dictionary{};
        Registry provider(dictionary);
        const auto r=source::RegisterOriginalStaticObjects(
            &provider,host,false);
        assert(r.code==source::Code::MissingConstructedObjects &&
               r.originalGetterCallsModeled==0u &&
               r.dictionaryVirtualCalls==0u &&
               r.sourceArrayAppends==0u &&
               dictionary.empty() && host.inserts==0u);
    }
    {
        Host host{};
        const auto r=source::RegisterOriginalStaticObjects(nullptr,host,true);
        assert(r.code==source::Code::MissingNativeDictionaryProvider &&
               r.dictionaryVirtualCalls==0u &&
               r.sourceArrayAppends==0u &&
               host.inserts==0u);
    }
    for(std::size_t fail=0u;fail<6u;++fail) {
        Host host{};
        host.failAt=fail;
        std::vector<std::uint32_t> dictionary{};
        Registry provider(dictionary);
        const auto r=source::RegisterOriginalStaticObjects(
            &provider,host,true);
        assert(r.code==source::Code::ArrayAppendRejected &&
               r.originalGetterCallsModeled==11u &&
               r.dictionaryVirtualCalls==5u &&
               r.sourceArrayAppends==fail &&
               r.failedSourceVA==source::array::kSourceAppendCallsites[fail] &&
               dictionary.size()==5u &&
               host.inserted.size()==fail &&
               host.words[systems::kCountVA]==1u+fail);
    }
    std::puts("PASS Phase1826 11 entire original 6B static object getters, five native dictionary vtable+0x24 callbacks, six Phase660 original array appends, 256 full 7-AutoGameSystem synthetic test runs, 8 fail-closed cases");
}
