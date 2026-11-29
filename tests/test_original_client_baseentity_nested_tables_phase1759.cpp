#include "sin_compat/original_client_baseentity_nested_tables_phase1759.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace n=sin_compat::original_client_baseentity_nested_tables_phase1759;
int main() {
    assert(n::kTables.size()==3u);
    assert(std::strcmp(n::kTables[0].name,"DT_AnimTimeMustBeFirst")==0);
    assert(std::strcmp(n::kTables[1].name,"DT_PredictableId")==0);
    assert(std::strcmp(n::kTables[2].name,"DT_CollisionProperty")==0);
    assert(n::kTables[0].count==n::kAnimFields.size());
    assert(n::kTables[1].count==n::kPredictionFields.size());
    assert(n::kTables[2].count==n::kCollisionFields.size());
    assert(n::kTables[0].baseSlot==0u);
    assert(n::kTables[1].baseSlot==21u);
    assert(n::kTables[2].baseSlot==19u);
    for(const auto& t:n::kTables)
        assert(n::Valid(t) && t.arrayVA+t.count*60u==t.guardVA);
    for(const auto& f:n::kAnimFields)assert(n::Valid(f));
    for(const auto& f:n::kPredictionFields)assert(n::Valid(f));
    for(const auto& f:n::kCollisionFields)assert(n::Valid(f));
    assert(std::strcmp(n::kAnimFields[0].name,"m_flAnimTime")==0);
    assert(n::kPredictionFields[0].offset==0xA4u);
    assert(n::kPredictionFields[1].offset==0x458u);
    assert(n::kCollisionFields[0].offset==8u);
    assert(n::kCollisionFields[1].offset==0x14u);
    assert(n::kCollisionFields[2].offset==n::kUnmapped);
    assert(n::kCollisionFields[3].offset==n::kUnmapped);
    assert(n::kCollisionFields[4].offset==0x28u);
    assert(n::kCollisionFields[5].offset==0x30u);
    assert(n::kCollisionFields[6].offset==0x34u);
    assert(n::kCollisionFields[7].offset==0x40u);
    auto malformed=n::kCollisionFields[0];
    malformed.width=15u;
    assert(!n::Valid(malformed));
    malformed=n::kAnimFields[0];
    malformed.customProxyRequired=false;
    assert(!n::Valid(malformed));
    assert(!n::CanPublishRetailNestedTables());
    std::puts("PASS Phase1759 original CBaseEntity three native nested "
              "table geometries 1+2+8 source properties, exact source "
              "animation/prediction/collision names, field type and "
              "offsets; custom setters and retail decoder BLOCKED");
    return 0;
}
