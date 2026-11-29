// Phase1825: REAL existing Phase660 native insertion/AutoGameSystem
// behavior bridged to the complete original 23B source array
// append wrapper at 0x221F56E0 (six caller sites).
//
// Every pointer, array, object is SYNTHETIC HOST-OWNED DATA.
// Original server.dll functions and commercial bytes are never
// loaded or executed by this test.
#include "sin_compat/original_server_array_append_phase1825.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <unordered_map>
#include <vector>
namespace app=sin_compat::original_server_array_append_phase1825;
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
    std::size_t countReads=0u,insertCalls=0u,initCalls=0u;
    std::size_t failCountReadAt=static_cast<std::size_t>(-1);
    std::size_t failInsertAt=static_cast<std::size_t>(-1);
    std::vector<std::uint32_t> inserted{};
    std::vector<std::uint32_t> virtualInitOrder{};
    bool read_u8(std::uint32_t va,std::uint8_t& value) override {
        if(va!=systems::kInitFlagVA)return false;
        value=initialized;return true;
    }
    bool write_u8(std::uint32_t va,std::uint8_t value) override {
        if(va!=systems::kInitFlagVA)return false;
        initialized=value;return true;
    }
    bool read_u32(std::uint32_t va,std::uint32_t& value) override {
        if(va==systems::kCountVA) {
            const auto i=countReads++;
            if(i==failCountReadAt)return false;
        }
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
    bool insert_original_221f54f0(std::uint32_t arrayOwner,
        std::uint32_t index,std::uint32_t object) override {
        assert(arrayOwner==app::kOriginalArrayOwnerVA);
        const auto i=insertCalls++;
        if(i==failInsertAt)return false;
        assert(index==words[systems::kCountVA]);
        assert(index<7u);
        const auto arrayBase=words[systems::kArrayVA];
        words[arrayBase+index*4u]=object;
        words[systems::kCountVA]=index+1u;
        inserted.push_back(object);
        return true;
    }
    bool warn_duplicate_original(std::uint32_t) override {
        assert(false);return false;
    }
    bool virtual_init_slot_zero(std::uint32_t object,
                                bool& al) override {
        ++initCalls;
        virtualInitOrder.push_back(object);
        al=true;return true;
    }
};
static std::array<std::uint32_t,app::kSourceCalls> Tokens(std::uint32_t base) {
    return {{
        base+0u*256u,base+1u*256u,base+2u*256u,
        base+3u*256u,base+4u*256u,base+5u*256u
    }};
}
static void CheckOne(std::uint32_t seed) {
    Host host{};
    const auto objects=Tokens(seed);
    const auto result=app::AppendSix(host,objects);
    assert(result.code==app::Code::Completed &&
           result.sourceAppendsCompleted==6u &&
           result.lastOriginalCallsiteVA==0x221E790Fu &&
           result.lastOriginalObjectFactoryVA==0x221B4E50u &&
           result.lastCountRead==6u &&
           result.failedSourceCallsiteVA==0u &&
           result.originalCallerStackDwordsPendingCleanup==0u &&
           !result.completeOriginalStartup);
    assert(host.insertCalls==6u && host.countReads==6u &&
           host.words[systems::kCountVA]==7u &&
           host.inserted.size()==6u);
    for(std::size_t i=0u;i<objects.size();++i) {
        const auto address=0x50010000u+
                           static_cast<std::uint32_t>(4u*(i+1u));
        assert(host.inserted[i]==objects[i] &&
               host.words[address]==objects[i]);
    }
    // Link with and genuinely execute the existing Phase660
    // AutoGameSystems implementation against the same fake
    // seven-entry source array now populated by six wrappers.
    systems::AutoGameSystems autoSystems(host);
    const auto startup=autoSystems.initialize_all();
    assert(startup.code==systems::Code::Completed &&
           startup.virtual_init_calls==7u &&
           startup.initialized_flag_set &&
           host.initialized==1u &&
           host.initCalls==7u);
    assert(host.virtualInitOrder[0u]==0x50020000u);
    for(std::size_t i=0u;i<6u;++i)
        assert(host.virtualInitOrder[i+1u]==objects[i]);
    assert(!app::CanPublishRetailModules());
}
int main() {
    static_assert(app::kOriginalAppendBytes==23u);
    static_assert(app::kSourceCalls==6u);
    static_assert(app::kOriginalCallerCleanupByteCount==24u);
    CheckOne(0x70000000u);
    // 256 additional unique source-pointer compositions, all
    // without original DLLs and without a fake Init success claim.
    std::uint32_t seed=0x18251825u;
    for(std::size_t i=0u;i<256u;++i) {
        seed=seed*1664525u+1013904223u;
        CheckOne(0x10000000u|(seed&0x0fff0000u));
    }
    // At every original source invocation, model can record a
    // host failure and stop without fabricating later object
    // factories or skipping unknown game-system registrations.
    for(std::size_t fail=0u;fail<app::kSourceCalls;++fail) {
        Host reject{};
        reject.failInsertAt=fail;
        const auto result=app::AppendSix(reject,Tokens(0x71000000u));
        assert(result.code==app::Code::OriginalInsertHostRejected &&
               result.sourceAppendsCompleted==fail &&
               result.failedSourceCallsiteVA==app::kSourceAppendCallsites[fail] &&
               result.originalCallerStackDwordsPendingCleanup==fail+1u &&
               reject.inserted.size()==fail &&
               reject.words[systems::kCountVA]==fail+1u);
    }
    // Source first read count is a real external dependency.
    {
        Host fail{};
        fail.failCountReadAt=0u;
        const auto r=app::AppendSix(fail,Tokens(0x72000000u));
        assert(r.code==app::Code::HostCountReadFailed &&
               r.sourceAppendsCompleted==0u &&
               r.failedSourceCallsiteVA==app::kSourceAppendCallsites[0u] &&
               fail.insertCalls==0u);
    }
    // Original code has no NULL-object guard. Preserve rather
    // than invent a non-null source check.
    {
        Host nullable{};
        auto tokens=Tokens(0x73000000u);
        tokens[2u]=0u;
        const auto r=app::AppendSix(nullable,tokens);
        assert(r.code==app::Code::Completed &&
               nullable.inserted[2u]==0u);
    }
    std::puts("PASS Phase1825 complete original 23B array append helper, six original callsites, 257 six-object source batches, 7 Phase660 AutoGameSystem real initializers, seven fail-stop paths; no retail Init success");
}
