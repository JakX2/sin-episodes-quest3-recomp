#include "sin_compat/original_client_renderable_growth_phase1752.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <vector>
namespace g=sin_compat::original_client_renderable_growth_phase1752;
namespace b=g::base;
int main() {
    auto p=g::GrowPolicy(0u,0,1u);
    assert(p.status==g::Status::Grown&&p.after==4u);
    assert(g::GrowPolicy(4u,0,1u).after==8u);
    assert(g::GrowPolicy(4u,0,5u).after==16u);
    assert(g::GrowPolicy(4u,2,5u).after==10u);
    assert(g::GrowPolicy(0u,2,5u).after==6u);
    assert(g::GrowPolicy(0u,-1).status==g::Status::SkippedFixedStorage);
    assert(g::GrowPolicy(65534u,0,1u).status==g::Status::RefusedIndexOverflow);
    assert(g::GrowPolicy(65536u,0,1u).status==g::Status::RefusedIndexOverflow);
    g::DynamicList d{};
    std::vector<std::uint16_t> indices;
    for(std::uint32_t i=1u;i<=2048u;++i) {
        const auto r=g::Append(d,0x1000u+i);
        assert(r.status==b::Status::Inserted);
        indices.push_back(r.index);
        assert(g::Check(d));
    }
    assert(d.count==2048u&&d.capacity==2048u&&d.highwater==2048u);
    for(std::uint32_t i=1u;i<=2048u;i+=2u) {
        assert(g::Remove(d,indices[i-1u],0x1000u+i).status==b::Status::Removed);
        assert(g::Check(d));
    }
    assert(d.count==1024u&&d.free==2046u);
    for(std::uint32_t i=1u;i<=1024u;++i) {
        const auto r=g::Append(d,0x400000u+i);
        assert(r.status==b::Status::Inserted);
        assert(g::Check(d));
    }
    assert(d.count==2048u&&d.highwater==2048u&&d.free==b::kInvalid);
    assert(g::Remove(d,0u,0xFFFFu).status==b::Status::RefusedWrongToken);
    assert(g::Check(d));
    g::DynamicList fixed{-1};
    assert(g::Append(fixed,0x9u).status==b::Status::RefusedCapacity);
    assert(g::Check(fixed));
    g::DynamicList grown{2};
    for(std::uint32_t i=1u;i<=7u;++i)
        assert(g::Append(grown,i).status==b::Status::Inserted);
    assert(grown.capacity==8u&&grown.highwater==7u);
    assert(!g::CanPublishRetailAllocators());
    std::puts("PASS Phase1752 source 116B growth: real host allocation/reallocation "
              "4-node seed, doubling/configured increments, 2048 live "
              "8B nodes, index freelist reuse, native uint16 ceiling "
              "refusal, fixed-memory guard; original CRT BLOCKED");
}
