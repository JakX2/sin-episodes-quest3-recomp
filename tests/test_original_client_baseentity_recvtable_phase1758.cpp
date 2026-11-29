#include "sin_compat/original_client_baseentity_recvtable_phase1758.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace be=sin_compat::original_client_baseentity_recvtable_phase1758;
int main() {
    assert(be::kFields.size()==24u);
    assert(std::strcmp(be::kTableName,"DT_BaseEntity")==0);
    assert(be::kArrayVA+be::kProperties*be::kRecvPropBytes==be::kGuardVA);
    assert(be::OriginalRecordVA(0u)==0x24337CACu);
    assert(be::OriginalRecordVA(23u)==0x24338210u);
    const char* names[]{
        "AnimTimeMustBeFirst","m_flSimulationTime","m_vecOrigin",
        "m_angRotation","m_nModelIndex","m_fEffects","m_nRenderMode",
        "m_nRenderFX","m_clrRender","m_iTeamNum","m_CollisionGroup",
        "m_flElasticity","m_flShadowCastDistance","m_hOwnerEntity",
        "m_hEffectEntity","moveparent","m_iParentAttachment",
        "movetype","movecollide","m_Collision",
        "m_iTextureFrameIndex","predictable_id",
        "m_bSimulatedEveryTick","m_bAnimatedEveryTick"
    };
    for(std::size_t i=0u;i<be::kFields.size();++i) {
        const auto& p=be::kFields[i];
        assert(be::Valid(p));
        assert(std::strcmp(p.name,names[i])==0);
        assert(be::OriginalRecordVA(i)==be::kArrayVA+i*60u);
        assert(p.sourceNameVA>=0x24276000u);
        if(p.objectOffset!=be::kUnmapped)
            assert(p.objectOffset<1200u);
    }
    assert(be::kFields[0u].kind==be::Kind::DataTable);
    assert(be::kFields[19u].kind==be::Kind::DataTable);
    assert(be::kFields[21u].kind==be::Kind::DataTable);
    assert(be::kFields[2u].kind==be::Kind::Vector);
    assert(be::kFields[3u].kind==be::Kind::Vector);
    assert(be::kFields[11u].kind==be::Kind::Float);
    assert(be::kFields[12u].kind==be::Kind::Float);
    assert(be::kFields[13u].policy==be::ProxyPolicy::CustomUnported);
    assert(be::kFields[14u].policy==be::ProxyPolicy::CustomUnported);
    assert(be::kFields[17u].objectOffset==be::kUnmapped);
    assert(be::kFields[18u].objectOffset==be::kUnmapped);
    assert(be::kFields[22u].objectOffset==0x470u);
    assert(be::kFields[23u].objectOffset==0x471u);
    be::Property forged=be::kFields[2u];
    forged.width=13u;
    assert(!be::Valid(forged));
    forged=be::kFields[11u];
    forged.objectOffset=1199u;
    assert(!be::Valid(forged));
    assert(!be::CanPublishRetailBaseEntityRecvTable());
    std::puts("PASS Phase1758 original 748B DT_BaseEntity source: "
              "24*60B ordered property records, complete name/type/field "
              "inventory and 20B parent inheritance geometry; "
              "nested datatables, EHANDLE fixups, custom setters, "
              "runtime decoder and retail table BLOCKED");
    return 0;
}
