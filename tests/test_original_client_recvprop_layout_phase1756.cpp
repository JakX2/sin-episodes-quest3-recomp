#include "sin_compat/original_client_recvprop_layout_phase1756.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
namespace rx=sin_compat::original_client_recvprop_layout_phase1756;
static_assert(sizeof(rx::RawRecord)==60u);
static_assert(rx::BuildRecord(rx::kWorldFields[1],0x11111111u,
                              0x22222222u).words[rx::RecvType]==1u);
int main() {
    constexpr std::uint32_t kName=0xABCD1234u;
    constexpr std::uint32_t kProxy=0xBEEF4321u;
    constexpr std::uint32_t types[9]{5u,1u,2u,2u,0u,1u,1u,1u,1u};
    for(std::size_t i=0u;i<rx::kWorldFields.size();++i) {
        const auto& spec=rx::kWorldFields[i];
        assert(rx::ValidField(spec));
        assert(spec.sourceRecordVA==0x2433F454u+i*60u);
        assert(spec.name&&std::strlen(spec.name)>0u);
        const auto data=rx::BuildRecord(spec,kName,
                                       i==0u?0u:kProxy);
        assert(data.words[rx::Name]==kName);
        assert(data.words[rx::RecvType]==types[i]);
        assert(data.words[rx::Flags]==0u);
        assert(data.words[rx::StringBufferSize]==0u);
        assert(data.words[rx::InsideArray]==0u);
        assert(data.words[rx::ExtraData]==0u);
        assert(data.words[rx::ArrayProp]==0u);
        assert(data.words[rx::ArrayLengthProxy]==0u);
        assert(data.words[rx::ValueProxy]==(i==0u?0u:kProxy));
        assert(data.words[rx::DataTableProxy]==0u);
        assert(data.words[rx::DataTable]==0u);
        assert(data.words[rx::FieldOffset]==
               (i==0u?0u:spec.offset));
        assert(data.words[rx::ElementStride]==0xFFFFFFFFu);
        assert(data.words[rx::Elements]==1u);
        assert(data.words[rx::ParentArrayPropName]==0u);
    }
    const auto& dark=rx::kWorldFields[4u];
    assert(dark.type==rx::Type::Int&&dark.width==1u);
    assert(rx::kWorldFields[2u].width==12u);
    assert(rx::kWorldFields[3u].width==12u);
    assert(rx::kWorldFields[7u].offset==0x4ACu);
    assert(rx::kWorldFields[8u].offset==0x4A8u);
    rx::FieldSpec malformed{"bad",rx::Type::Vector,1199u,12u,0u,0u};
    assert(!rx::ValidField(malformed));
    malformed={"bad",rx::Type::Float,0x480u,8u,0u,0u};
    assert(!rx::ValidField(malformed));
    malformed={"bad",rx::Type::Int,0x49Cu,3u,0u,0u};
    assert(!rx::ValidField(malformed));
    malformed={"bad",rx::Type::DataTable,0x100u,0u,0u,0u};
    assert(!rx::ValidField(malformed));
    assert(!rx::CanPublishRetailRecvProp());
    std::puts("PASS Phase1756 portable source RecvProp: nine 60B "
              "15-DWORD typed records, DPT_DataTable/Float/Vector/Int "
              "field types, original world offsets/sizes, 1-element "
              "stride=-1, deterministic null extras and exact "
              "source return ABI metadata; retail RecvTable BLOCKED");
    return 0;
}
