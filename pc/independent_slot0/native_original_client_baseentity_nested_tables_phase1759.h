#pragma once
// Phase1759: host-owned original three CBaseEntity nested receive tables.
// Adds three 20B RecvTables and 1+2+8 native 60B RecvProp records
// to the isolated PE32 test DLL. All original custom animation,
// prediction, collision setter proxies and engine-owned tables remain
// UNPORTED and NULL. This only tests original source pointer graph.
#include "sin_compat/original_client_baseentity_nested_tables_phase1759.hpp"
#include "native_original_client_world_recvprops_phase1756.h"
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>

namespace sin_independent::native_original_client_baseentity_nested_tables_phase1759 {
namespace src=sin_compat::original_client_baseentity_nested_tables_phase1759;
namespace rx=sin_independent::native_original_client_world_recvprops_phase1756;

inline void BuildOne(rx::NativeRecvProp& out,
                     const src::Field& source) noexcept {
    if(!src::Valid(source))std::abort();
    out=rx::NativeRecvProp{};
    out.name=source.name;
    out.type=static_cast<rx::RecvType>(
        static_cast<std::uint32_t>(source.kind));
    out.fieldOffset=source.offset==src::kUnmapped?
        0:static_cast<std::int32_t>(source.offset);
    out.elementStride=-1;
    out.elements=1;
    // The true source proxies alter animation, prediction, collision
    // and entity side effects; every one remains deliberately blocked.
    out.valueProxy=nullptr;
    out.tableProxy=nullptr;
    out.dataTable=nullptr;
}
struct HostNestedTables final {
    std::array<rx::NativeRecvProp,1u> anim{};
    std::array<rx::NativeRecvProp,2u> prediction{};
    std::array<rx::NativeRecvProp,8u> collision{};
    std::array<rx::NativeRecvTable,3u> tables{};
    bool built=false;
    void Build() noexcept {
        if(built)return;
        for(std::size_t k=0;k<anim.size();++k)
            BuildOne(anim[k],src::kAnimFields[k]);
        for(std::size_t k=0;k<prediction.size();++k)
            BuildOne(prediction[k],src::kPredictionFields[k]);
        for(std::size_t k=0;k<collision.size();++k)
            BuildOne(collision[k],src::kCollisionFields[k]);
        tables[0]=rx::NativeRecvTable{};
        tables[0].props=anim.data();
        tables[0].count=static_cast<std::int32_t>(anim.size());
        tables[0].tableName=src::kTables[0].name;
        tables[1]=rx::NativeRecvTable{};
        tables[1].props=prediction.data();
        tables[1].count=static_cast<std::int32_t>(prediction.size());
        tables[1].tableName=src::kTables[1].name;
        tables[2]=rx::NativeRecvTable{};
        tables[2].props=collision.data();
        tables[2].count=static_cast<std::int32_t>(collision.size());
        tables[2].tableName=src::kTables[2].name;
        built=true;
    }
};
static_assert(sizeof(rx::NativeRecvProp)==60u);
static_assert(sizeof(rx::NativeRecvTable)==20u);
inline constexpr bool CanPublishRetailNestedTables() noexcept{return false;}
static_assert(!CanPublishRetailNestedTables());
}
