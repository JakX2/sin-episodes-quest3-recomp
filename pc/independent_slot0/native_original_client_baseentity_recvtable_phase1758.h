#pragma once
// Phase1758: host-owned original DT_BaseEntity source 24x60B layout.
//
// The original 2006 PE32 748-byte initializer constructs an array of
// 24 RecvProp records and the DT_BaseEntity table. This fixture builds
// the same 60B record and 20B table GEOMETRY in a separate DLL.
// Simple SOURCE-AUTHENTICATED float/vector CDECL proxies are executable.
// Custom entity setters, nested datatables (AnimTimeMustBeFirst,
// m_Collision, predictable_id), EHANDLE fixups, moveparent,
// simulated/animated side effects, decoder and game table registration
// are NULL/BLOCKED. No original executable or retail engine callback.
//
// WorldRecvs[0] may reference this table in a fixture-only inheritance
// test. That is not equivalent to a fully initialized Source datatable;
// production ClientClass.recvTable must remain NULL.
#include "sin_compat/original_client_baseentity_recvtable_phase1758.hpp"
#include "native_original_client_world_recvprops_phase1756.h"
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>

namespace sin_independent::native_original_client_baseentity_recvtable_phase1758 {
namespace src=sin_compat::original_client_baseentity_recvtable_phase1758;
namespace rx=sin_independent::native_original_client_world_recvprops_phase1756;
struct HostBaseEntityReceiveProperties final {
    std::array<rx::NativeRecvProp,src::kProperties> records{};
    rx::NativeRecvTable table{};
    bool built=false;
    void Build() noexcept {
        if(built)return;
        for(std::size_t i=0u;i<src::kProperties;++i) {
            const auto& spec=src::kFields[i];
            if(!src::Valid(spec))std::abort();
            auto& dst=records[i];
            dst=rx::NativeRecvProp{};
            dst.name=spec.name;
            dst.type=static_cast<rx::RecvType>(
                static_cast<std::uint32_t>(spec.kind));
            dst.fieldOffset=spec.objectOffset==src::kUnmapped?
                0:static_cast<std::int32_t>(spec.objectOffset);
            dst.elementStride=-1;
            dst.elements=1;
            // Do not guess CBaseEntity's custom setters or datatable
            // pointers, even when their network type is DPT_Int.
            // These are host-only safe source primitive copies.
            if(spec.policy==src::ProxyPolicy::SourceVector)
                dst.valueProxy=&rx::SourceVectorToVector;
            else if(spec.policy==src::ProxyPolicy::SourceFloat)
                dst.valueProxy=&rx::SourceFloatToFloat;
        }
        table=rx::NativeRecvTable{};
        table.props=records.data();
        table.count=static_cast<std::int32_t>(records.size());
        table.tableName=src::kTableName;
        built=true;
    }
};
static_assert(sizeof(rx::NativeRecvProp)==60u);
static_assert(sizeof(rx::NativeRecvTable)==20u);
inline constexpr bool CanPublishRetailBaseEntityTable() noexcept {
    return false;
}
static_assert(!CanPublishRetailBaseEntityTable());
}
