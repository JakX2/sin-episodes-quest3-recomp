/*
 * Phase1839: original-free native metadata registry test. Source-derived
 * class NAME catalogs are in a header; all addresses here are invented
 * 32-bit handles into synthetic test-owned byte arrays, NEVER PE bytes.
 */
#include "../src/class_registry_snapshot_phase1839.hpp"
#include "class_registry_manifest_phase1839.hpp"
#include <algorithm>
/* This executable is intentionally assertion-driven. CI's MSVC Release
 * configuration defines NDEBUG by default: undefine it BEFORE <cassert>
 * so the checks actually run and verified locals are not compiled away.
 */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

using sin_phase1839::Status;
using sin_phase1839::Snapshot;
namespace manifest=sin_phase1839_test_manifest;

struct FakeMemory final {
    static constexpr std::uint32_t kNodesBase=0x10000000u;
    static constexpr std::uint32_t kNamesBase=0x20000000u;
    std::vector<unsigned char> nodes;
    std::vector<unsigned char> names;
    bool denyNames=false;

    bool Read(std::uint32_t addr,void *out,std::size_t bytes) const {
        auto check=[&](std::uint32_t base,
                       const std::vector<unsigned char>& b)->bool {
            if(addr<base)return false;
            std::size_t offset=static_cast<std::size_t>(addr-base);
            if(offset>b.size() || bytes>b.size()-offset)return false;
            std::memcpy(out,b.data()+offset,bytes);
            return true;
        };
        if(check(kNodesBase,nodes))return true;
        if(!denyNames && check(kNamesBase,names))return true;
        return false;
    }
    static bool Reader(void *ctx,std::uint32_t addr,
                       void *out,std::size_t bytes) {
        return static_cast<FakeMemory*>(ctx)->Read(addr,out,bytes);
    }
    void Put32(std::size_t off,std::uint32_t value) {
        assert(off+4<=nodes.size());
        std::memcpy(nodes.data()+off,&value,4u);
    }
    std::uint32_t Read32(std::size_t off) const {
        assert(off+4<=nodes.size());
        std::uint32_t value=0;
        std::memcpy(&value,nodes.data()+off,4u);
        return value;
    }
    void Build(const std::vector<std::string>& classNames,bool server) {
        const std::size_t stride=server?20u:24u;
        assert(classNames.size()<=2000u);
        nodes.assign(stride*classNames.size(),0u);
        names.clear();
        for(std::size_t i=0u;i<classNames.size();++i) {
            assert(classNames[i].size()<sin_phase1839::kNameBytes);
            const auto off=i*stride;
            const auto nameAddress=kNamesBase+
                static_cast<std::uint32_t>(names.size());
            const auto next=(i+1<classNames.size())?
                kNodesBase+static_cast<std::uint32_t>((i+1u)*stride):0u;
            Put32(off+(server?0u:8u),nameAddress);
            Put32(off+(server?8u:16u),next);
            Put32(off+(server?12u:20u),
                  server?static_cast<std::uint32_t>(i):0xFFFFFFFFu);
            names.insert(names.end(),classNames[i].begin(),classNames[i].end());
            names.push_back(0u);
        }
    }
};

static std::vector<std::string> Names(bool server) {
    std::vector<std::string> names;
    if(server) {
        for(const auto *name:manifest::kServerNames)
            names.emplace_back(name);
    } else {
        for(const auto *name:manifest::kClientNames)
            names.emplace_back(name);
    }
    return names;
}

static void TestSourceCatalog(bool server) {
    FakeMemory memory;
    const auto names=Names(server);
    memory.Build(names,server);
    auto result=std::make_unique<Snapshot>();
    const auto status=sin_phase1839::Capture(
        FakeMemory::kNodesBase,server,&FakeMemory::Reader,&memory,*result);
    assert(status==Status::Ok);
    assert(result->count==(server?164u:191u));
    assert(result->sourceManifestMatches);
    assert(result->orderedNameHash==
           (server?sin_phase1839::kSourceServerNameHash:
                   sin_phase1839::kSourceClientNameHash));
    assert(result->serverIdsSequential==server);
    assert(std::strcmp(result->rows[0].name,names.front().c_str())==0);
    assert(std::strcmp(result->rows[result->count-1].name,
                       names.back().c_str())==0);
    for(std::size_t i=0;i<names.size();++i) {
        assert(std::strcmp(result->rows[i].name,names[i].c_str())==0);
        assert(result->rows[i].classId==(server?
           static_cast<std::int32_t>(i):-1));
    }
    // Changing only original engine-assigned class IDs does NOT change
    // the source manifest name fingerprint; report sequential status.
    if(server) {
        memory.Put32(12u,0xFFFFFFFFu);
        assert(sin_phase1839::Capture(FakeMemory::kNodesBase,true,
               &FakeMemory::Reader,&memory,*result)==Status::Ok);
        assert(result->sourceManifestMatches);
        assert(!result->serverIdsSequential);
        assert(result->rows[0].classId==-1);
    }
    // Source-name order or membership change produces a diagnostic
    // MISMATCH, not an engine/gameplay failure.
    memory.Build(names,server);
    const auto saved=memory.Read32(server?0u:8u);
    memory.Put32(server?0u:8u,memory.Read32((server?20u:24u)+(server?0u:8u)));
    memory.Put32((server?20u:24u)+(server?0u:8u),saved);
    assert(sin_phase1839::Capture(FakeMemory::kNodesBase,server,
           &FakeMemory::Reader,&memory,*result)==Status::Ok);
    assert(!result->sourceManifestMatches);
    assert(result->count==names.size());
}

static void TestMalformed(bool server) {
    FakeMemory m;
    auto names=Names(server);
    m.Build(names,server);
    auto snapshot=std::make_unique<Snapshot>();
    const std::size_t stride=server?20u:24u;
    const std::size_t nameOffset=server?0u:8u;
    const std::size_t nextOffset=server?8u:16u;
    assert(sin_phase1839::Capture(0u,server,&FakeMemory::Reader,&m,
           *snapshot)==Status::Empty);
    assert(snapshot->count==0u);
    assert(sin_phase1839::Capture(FakeMemory::kNodesBase,server,nullptr,
           &m,*snapshot)==Status::InvalidInput);
    assert(snapshot->count==0u);
    assert(sin_phase1839::Capture(0x99990000u,server,
           &FakeMemory::Reader,&m,*snapshot)==Status::Unreadable);
    assert(snapshot->count==0u);
    assert(sin_phase1839::Capture(FakeMemory::kNodesBase+1u,server,
           &FakeMemory::Reader,&m,*snapshot)==Status::InvalidInput);
    assert(snapshot->count==0u);
    m.Put32(nextOffset,FakeMemory::kNodesBase);
    assert(sin_phase1839::Capture(FakeMemory::kNodesBase,server,
           &FakeMemory::Reader,&m,*snapshot)==Status::DuplicateNode);
    assert(snapshot->count==0u);
    m.Build(names,server);
    m.Put32(nextOffset,FakeMemory::kNodesBase+1u);
    assert(sin_phase1839::Capture(FakeMemory::kNodesBase,server,
           &FakeMemory::Reader,&m,*snapshot)==Status::InvalidInput);
    m.Build(names,server);
    m.Put32(nameOffset,0u);
    assert(sin_phase1839::Capture(FakeMemory::kNodesBase,server,
           &FakeMemory::Reader,&m,*snapshot)==Status::InvalidName);
    m.Build(names,server);
    m.denyNames=true;
    assert(sin_phase1839::Capture(FakeMemory::kNodesBase,server,
           &FakeMemory::Reader,&m,*snapshot)==Status::Unreadable);
    m.denyNames=false;
    m.Build(names,server);
    m.names[0]=0u;
    assert(sin_phase1839::Capture(FakeMemory::kNodesBase,server,
           &FakeMemory::Reader,&m,*snapshot)==Status::InvalidName);
    m.Build(names,server);
    m.names[0]='\n';
    assert(sin_phase1839::Capture(FakeMemory::kNodesBase,server,
           &FakeMemory::Reader,&m,*snapshot)==Status::InvalidName);

    // Copy node 0's name pointer onto node 1: complete traversal must
    // reject duplicate class network names, not publish partial data.
    m.Build(names,server);
    m.Put32(stride+nameOffset,m.Read32(nameOffset));
    assert(sin_phase1839::Capture(FakeMemory::kNodesBase,server,
           &FakeMemory::Reader,&m,*snapshot)==Status::DuplicateName);
    assert(snapshot->count==0u);

    // First name has no terminator within the bounded 48-byte read.
    m.Build(names,server);
    m.names.insert(m.names.end(),64u,'A');
    m.Put32(nameOffset,FakeMemory::kNamesBase+
            static_cast<std::uint32_t>(m.names.size()-64u));
    assert(sin_phase1839::Capture(FakeMemory::kNodesBase,server,
           &FakeMemory::Reader,&m,*snapshot)==Status::InvalidName);
    assert(snapshot->count==0u);

    // Bad next pointer: only the reader (not arbitrary direct memory
    // dereference) may access Source record memory.
    m.Build(names,server);
    m.Put32(nextOffset,0xEEEE0000u);
    assert(sin_phase1839::Capture(FakeMemory::kNodesBase,server,
           &FakeMemory::Reader,&m,*snapshot)==Status::Unreadable);
    assert(snapshot->count==0u);
}

static void TestCapacity(bool server) {
    FakeMemory m;
    auto snapshot=std::make_unique<Snapshot>();
    std::vector<std::string> names;
    const auto cap=server?sin_phase1839::kMaxServerClasses:
                          sin_phase1839::kMaxClasses;
    for(std::size_t i=0;i<cap+1u;++i)
        names.emplace_back("C"+std::to_string(i));
    m.Build(names,server);
    assert(sin_phase1839::Capture(FakeMemory::kNodesBase,server,
           &FakeMemory::Reader,&m,*snapshot)==Status::LimitExceeded);
    assert(snapshot->count==0u);
    names.resize(cap);
    m.Build(names,server);
    assert(sin_phase1839::Capture(FakeMemory::kNodesBase,server,
           &FakeMemory::Reader,&m,*snapshot)==Status::Ok);
    assert(snapshot->count==cap);
    assert(!snapshot->sourceManifestMatches);
}

int main() {
    TestSourceCatalog(false);
    TestSourceCatalog(true);
    TestMalformed(false);
    TestMalformed(true);
    TestCapacity(false);
    TestCapacity(true);
    std::puts("PASS Phase1839 independent pointer-free original ClientClass/ServerClass registry snapshots: source 191/164 ordered names, class IDs, forged memory, malformed links, cycles, duplicate nodes/names, NULL and 1024/512 capacity gates");
    return 0;
}
