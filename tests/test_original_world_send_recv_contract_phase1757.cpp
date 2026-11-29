#include "sin_compat/original_world_send_recv_contract_phase1757.hpp"
#include "sin_compat/original_client_recvprop_layout_phase1756.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
namespace c=sin_compat::original_world_send_recv_contract_phase1757;
namespace r=sin_compat::original_client_recvprop_layout_phase1756;
int main() {
    assert(c::kWorldFields.size()==r::kWorldFields.size());
    assert(std::strcmp(c::kServerTableName,"DT_WORLD")==0);
    assert(std::strcmp(c::kClientTableName,"DT_World")==0);
    assert(!c::SameASCII(c::kServerTableName,c::kClientTableName));
    assert(c::EqualCaseFoldedASCII(
        c::kServerTableName,c::kClientTableName));
    constexpr std::uint32_t serverOffsets[9u]{
        c::kUnmapped,0x398u,0x39Cu,0x3A8u,0x3C4u,
        0x3B4u,0x3B8u,0x3C0u,0x3BCu
    };
    for(std::size_t i=0u;i<c::kProperties;++i) {
        const auto& original=c::kWorldFields[i];
        const auto& client=r::kWorldFields[i];
        assert(c::ValidField(original));
        assert(std::strcmp(original.name,client.name)==0);
        assert(static_cast<std::uint32_t>(original.kind)==
               static_cast<std::uint32_t>(client.type));
        assert(original.clientOffset==client.offset);
        assert(original.width==client.width);
        assert(original.serverOffset==serverOffsets[i]);
        assert(original.serverSendPropVA==
               c::kServerPropertyArrayVA+i*c::kSendPropBytes);
        assert(original.clientRecvPropVA==
               c::kClientPropertyArrayVA+i*c::kRecvPropBytes);
        if(i>0u) {
            assert(original.serverOffset!=original.clientOffset);
            assert(original.serverOffset+original.width<=0x400u);
            assert(original.clientOffset+original.width<=1200u);
        } else {
            assert(original.kind==c::NetworkKind::DataTable);
        }
    }
    assert(c::kServerOriginalStaticInitBytes==422u);
    assert(c::kWorldFields.back().serverSendPropVA+
           c::kSendPropBytes==c::kServerOneTimeGuardVA);
    assert(c::kWorldFields.back().clientRecvPropVA+
           c::kRecvPropBytes==c::kClientOneTimeGuardVA);
    assert(!c::CanPublishRetailSendOrRecvTable());
    std::puts("PASS Phase1757 original 2006 PE32 client/server "
              "CWorld network field contract: nine ordered named "
              "properties, client 60B/server 76B record strides, "
              "different host structure offsets, DT_World vs "
              "DT_WORLD ASCII case difference flagged WITHOUT "
              "assuming engine matching rules; original runtime "
              "SendTable/RecvTable publishing remains BLOCKED");
    return 0;
}
