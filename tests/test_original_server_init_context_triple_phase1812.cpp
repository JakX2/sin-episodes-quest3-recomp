// Phase1812 original PE32 server context writer/reader:
 // 30B 0x22263C30 and 31B 0x22263C50, distinct engineFactory,
 // original second Init argument, filesystemFactory as 3 x86 DWORDs.
#include "sin_compat/original_server_init_context_triple_phase1812.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
namespace ctx=sin_compat::original_server_init_context_triple_phase1812;
struct Memory final:ctx::HostMemory {
    std::array<std::uint32_t,3u> values{};
    std::array<std::uint32_t,3u> loggedStores{};
    std::array<std::uint32_t,3u> loggedReads{};
    std::size_t stores=0u,reads=0u;
    std::size_t failWriteAt=999u,failReadAt=999u;
    bool valid(std::uint32_t va,std::size_t i) const {
        return i<3u&&ctx::kGlobalLocations[i]==va;
    }
    bool StoreOriginalGlobal(std::uint32_t va,
                             std::uint32_t word) noexcept override {
        const auto i=stores++;
        if(i>=3u||!valid(va,i)||i==failWriteAt)return false;
        values[i]=word;loggedStores[i]=va;
        return true;
    }
    bool ReadOriginalGlobal(std::uint32_t va,
                            std::uint32_t& word) noexcept override {
        const auto i=reads++;
        if(i>=3u||!valid(va,i)||i==failReadAt)return false;
        loggedReads[i]=va;word=values[i];
        return true;
    }
};
static void CheckOne(const ctx::InitContext input) {
    Memory source{};
    const auto written=ctx::TryStore(source,&input);
    assert(written.status==ctx::Status::Complete &&
           written.visited==3u && written.failedGlobalVA==0u);
    assert(source.stores==3u);
    assert(source.values[0u]==input.engineFactoryToken &&
           source.values[1u]==input.secondInitArgumentToken &&
           source.values[2u]==input.filesystemFactoryToken);
    for(std::size_t i=0u;i<3u;++i)
        assert(source.loggedStores[i]==ctx::kGlobalLocations[i]);
    ctx::InitContext output{};
    const auto read=ctx::TryLoad(source,&output);
    assert(read.status==ctx::Status::Complete &&
           read.visited==3u && read.failedGlobalVA==0u);
    assert(source.reads==3u);
    for(std::size_t i=0u;i<3u;++i)
        assert(source.loggedReads[i]==ctx::kGlobalLocations[i]);
    assert(output.engineFactoryToken==input.engineFactoryToken &&
           output.secondInitArgumentToken==input.secondInitArgumentToken &&
           output.filesystemFactoryToken==input.filesystemFactoryToken);
}
int main() {
    static_assert(ctx::kWriterBytes==30u && ctx::kReaderBytes==31u);
    static_assert(sizeof(ctx::InitContext)==3u*sizeof(std::uint32_t));
    assert(!ctx::CanPublishRetailModules());
    CheckOne({0u,0u,0u});
    CheckOne({0xffffffffu,0u,0xdeadbeefu});
    CheckOne({0x10000000u,0x20000000u,0x30000000u});
    // 10,000 independent read/write equivalence trials.
    std::uint32_t seed=0x18121812u;
    for(std::size_t i=0u;i<10000u;++i) {
        seed=seed*1664525u+1013904223u;const auto first=seed;
        seed=seed*1664525u+1013904223u;const auto second=seed;
        seed=seed*1664525u+1013904223u;const auto third=seed;
        CheckOne({first,second,third});
    }
    // Host-only invalid arguments refuse without callback mutation.
    Memory memory{};
    auto empty=ctx::TryStore(memory,nullptr);
    assert(empty.status==ctx::Status::InvalidHostInput &&
           memory.stores==0u);
    empty=ctx::TryLoad(memory,nullptr);
    assert(empty.status==ctx::Status::InvalidHostInput &&
           memory.reads==0u);
    // Retail write order has NO rollback. A host failure at the
    // SECOND original address retains the FIRST committed DWORD.
    memory=Memory{};
    memory.failWriteAt=1u;
    const auto written=ctx::TryStore(memory,
        &(*([]() noexcept -> const ctx::InitContext* {
            static const ctx::InitContext snapshot{11u,22u,33u};
            return &snapshot;
        })()));
    assert(written.status==ctx::Status::HostWriteFailed &&
           written.visited==1u &&
           written.failedGlobalVA==ctx::kSecondInitArgGlobal &&
           memory.values[0u]==11u &&
           memory.values[1u]==0u && memory.values[2u]==0u);
    // A host-only input read failure preserves the caller output.
    memory=Memory{};
    memory.values={101u,202u,303u};
    memory.failReadAt=2u;
    ctx::InitContext out{0xaaaaaaaau,0xbbbbbbbbu,0xccccccccu};
    const auto got=ctx::TryLoad(memory,&out);
    assert(got.status==ctx::Status::HostReadFailed &&
           got.visited==2u &&
           got.failedGlobalVA==ctx::kFilesystemFactoryGlobal);
    assert(out.engineFactoryToken==0xaaaaaaaau &&
           out.secondInitArgumentToken==0xbbbbbbbbu &&
           out.filesystemFactoryToken==0xccccccccu);
    std::puts("PASS Phase1812 exact x86 3-DWORD server factory-context store/retrieve, 10000 reversible cases, partial-write and transactional host-read guards");
}
