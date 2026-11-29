// Phase1827: native MSVC x86 actual dictionary virtual+0x24
// bridge from Phase1826's 11 original static getter tokens to
// Phase1827 original source array insert/capacity host model,
// followed by six Phase1825 shared 23B AutoGameSystem appends.
//
// All objects host-owned. Original source VAs are opaque tokens,
// NEVER dereferenced or used as executable original code.
#include "sin_compat/original_server_static_getters_phase1826.hpp"
#include "sin_compat/original_dictionary_vector_phase1827.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <unordered_map>
#include <vector>
namespace source=sin_compat::original_server_static_getters_phase1826;
namespace dict=sin_compat::original_dictionary_vector_phase1827;
namespace systems=sin_compat::original_server_autogamesystem_phase660;

struct HostAllocator final:dict::HostAllocator {
    std::size_t requests=0u;
    std::uint32_t lastCapacity=0u;
    bool ReserveHostSourceElementSlots(
        std::uint32_t capacity) noexcept override {
        ++requests;lastCapacity=capacity;return true;
    }
};
struct DictProvider final {
    explicit DictProvider(dict::HostDictionaryArray& host)
        :table(&host){}
    virtual void Unsupported0() noexcept {}
    virtual void Unsupported1() noexcept {}
    virtual void Unsupported2() noexcept {}
    virtual void Unsupported3() noexcept {}
    virtual void Unsupported4() noexcept {}
    virtual void Unsupported5() noexcept {}
    virtual void Unsupported6() noexcept {}
    virtual void Unsupported7() noexcept {}
    virtual void Unsupported8() noexcept {}
    virtual void AddOriginalStaticObject(void* object) noexcept {
        const auto token=source::events::PointerToken(object);
        const auto inserted=table->AppendSourceObject(token);
        if(inserted.status!=dict::Status::Completed)
            failed=true;
        ++calls;
    }
    dict::HostDictionaryArray* table;
    std::size_t calls=0u;
    bool failed=false;
};
static_assert(sizeof(void*)==4u);
static_assert(sizeof(DictProvider)==16u);

struct AutoHost final:systems::IHost {
    std::unordered_map<std::uint32_t,std::uint32_t> words{
        {systems::kPendingHeadVA,0u},
        {systems::kCountVA,1u},
        {systems::kArrayVA,0x50010000u},
        {systems::kCapacityVA,7u},
        {0x50010000u,0x50020000u}
    };
    std::uint8_t initialized=0u;
    std::size_t sourceInserts=0u,autoCalls=0u;
    bool read_u8(std::uint32_t va,std::uint8_t& value) override {
        if(va!=systems::kInitFlagVA)return false;
        value=initialized;return true;
    }
    bool write_u8(std::uint32_t va,std::uint8_t value) override {
        if(va!=systems::kInitFlagVA)return false;
        initialized=value;return true;
    }
    bool read_u32(std::uint32_t va,std::uint32_t& value) override {
        const auto it=words.find(va);
        if(it==words.end())return false;
        value=it->second;return true;
    }
    bool write_u32(std::uint32_t va,std::uint32_t value) override {
        words[va]=value;return true;
    }
    bool grow_original_221f51a0(std::uint32_t,std::uint32_t) override {
        assert(false);return false;
    }
    bool insert_original_221f54f0(std::uint32_t owner,
        std::uint32_t index,std::uint32_t token) override {
        assert(owner==systems::kArrayVA);
        assert(index==words[systems::kCountVA] &&
               index<7u);
        words[words[systems::kArrayVA]+index*4u]=token;
        words[systems::kCountVA]=index+1u;
        ++sourceInserts;
        return true;
    }
    bool warn_duplicate_original(std::uint32_t) override {
        assert(false);return false;
    }
    bool virtual_init_slot_zero(
        std::uint32_t object,bool& al) override {
        (void)object;
        ++autoCalls;al=true;return true;
    }
};
static void TestFivePlusSix() {
    HostAllocator allocator{};
    dict::HostDictionaryArray dictionary(allocator);
    DictProvider provider(dictionary);
    AutoHost autogame{};
    const auto trace=source::RegisterOriginalStaticObjects(
        &provider,autogame,true);
    assert(trace.code==source::Code::SelectedSourceRegistered &&
           trace.originalGetterCallsModeled==11u &&
           trace.dictionaryVirtualCalls==5u &&
           trace.sourceArrayAppends==6u &&
           !trace.originalStaticConstructorsProven &&
           !trace.realGameModuleInitSuccess);
    assert(!provider.failed && provider.calls==5u);
    assert(dictionary.Size()==5u &&
           dictionary.Snapshot().capacity==8u &&
           dictionary.Snapshot().count==5u &&
           allocator.requests==1u &&
           allocator.lastCapacity==8u);
    for(std::size_t i=0u;i<5u;++i)
        assert(dictionary.Read(i)==source::kOriginalGetters[i].sourceReturnedObjectVA);
    assert(autogame.words[systems::kCountVA]==7u &&
           autogame.sourceInserts==6u);
    for(std::uint32_t i=0u;i<6u;++i)
        assert(autogame.words[0x50010000u+4u*(i+1u)]==
               source::kOriginalGetters[i+5u].sourceReturnedObjectVA);
    systems::AutoGameSystems initialized(autogame);
    const auto result=initialized.initialize_all();
    assert(result.code==systems::Code::Completed &&
           result.virtual_init_calls==7u &&
           autogame.autoCalls==7u &&
           autogame.initialized==1u);
    assert(!source::CanPublishRetailModules());
}
int main() {
    static_assert(dict::kOriginalWrapperBytes==16u &&
                  dict::kOriginalInnerAppendBytes==46u &&
                  source::kOriginalDictVirtualSlot==9u);
    TestFivePlusSix();
    for(std::size_t i=0u;i<127u;++i)TestFivePlusSix();
    // Require explicit synthetic object initialization and a
    // real fake provider. Without either we must not call vtables
    // or mutate either synthetic array.
    {
        HostAllocator allocator{};
        dict::HostDictionaryArray dictionary(allocator);
        DictProvider provider(dictionary);
        AutoHost autoHost{};
        const auto result=source::RegisterOriginalStaticObjects(
            &provider,autoHost,false);
        assert(result.code==source::Code::MissingConstructedObjects &&
               provider.calls==0u && dictionary.Size()==0u &&
               autoHost.sourceInserts==0u);
    }
    {
        AutoHost autoHost{};
        const auto result=source::RegisterOriginalStaticObjects(
            nullptr,autoHost,true);
        assert(result.code==source::Code::MissingNativeDictionaryProvider &&
               autoHost.sourceInserts==0u);
    }
    std::puts("PASS Phase1827 original dictionary provider actual native x86 virtual+0x24 fills five static-object tokens into source-shaped 8-capacity vector; six Phase660 array appends and seven virtual inits, 128 test runs, original DLL OFF");
}
