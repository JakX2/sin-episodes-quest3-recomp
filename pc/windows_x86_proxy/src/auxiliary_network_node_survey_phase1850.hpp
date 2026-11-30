#pragma once
/*
 * Phase1850: PRIVATE, ONE-HOP, READ-ONLY auxiliary Source networking
 * table and array property survey. NEVER publishes network state.
 *
 * Phase1849 owner Windows evidence (PID 4344):
 *   client raw nested-table fields: 171 known root, 31 external
 *   server raw nested-table fields: 140 known root, 30 external
 *   server raw array-property fields: 11 external
 *
 * These are raw pointer-word occurrences, NOT proven active wire
 * edges or distinct auxiliary object counts. This survey deduplicates
 * external pointer targets and reads only their first fixed-size
 * Source header/descriptor and a strictly bounded name. It does NOT
 * recurse through auxiliary tables or call any original functions.
 *
 * Source-era open reference:
 * Source-SDK-Archives/source-sdk-2004 src_mod/public/dt_recv.h,dt_send.h
 * RecvTable32: 20B props+0 count+4 decoder+8 name+12 flags+16
 * SendTable32: 20B props+0 count+4 name+8 precalc+12 flags+16
 * RecvProp32:  60B type+4 name+0
 * SendProp32:  76B vptr+0 type+8 name+44
 *
 * All pointer values remain on the PRIVATE C++ stack, never in the
 * Report and never logged or exported. An injected read-only callback
 * must guard each access (the production callback uses VirtualQuery).
 */
#include "network_prop_dependency_inventory_phase1849.hpp"
#include <cstddef>
#include <cstdint>

namespace sin_phase1850 {
namespace p=sin_phase1849;
namespace prop=sin_phase1846;
static constexpr std::size_t kMaxUniqueExternal=256u;
static constexpr std::uint32_t kMaxAuxTableProps=1024u;

struct Report final {
    std::uint32_t scanned;
    std::uint32_t externalTableEdges;
    std::uint32_t externalTableUnique;
    std::uint32_t externalTableRepeated;
    std::uint32_t externalTableHeadersValid;
    std::uint32_t externalTableHeadersRejected;
    std::uint32_t externalTableDeclaredProps;
    std::uint32_t externalTableMaxProps;
    std::uint32_t externalArrayEdges;
    std::uint32_t externalArrayUnique;
    std::uint32_t externalArrayRepeated;
    std::uint32_t externalArrayDescriptorsValid;
    std::uint32_t externalArrayDescriptorsRejected;
    std::uint32_t type5TableEdges;
    std::uint32_t type4ArrayEdges;
    std::uint32_t externalTableTypes[8];
    std::uint32_t externalArrayTypes[8];
    bool ready;
};

template<std::size_t Count>
inline bool RecordUnique(std::uint32_t ptr,
                         std::uint32_t (&addresses)[Count],
                         std::size_t& size) noexcept {
    for(std::size_t i=0u;i<size;++i)
        if(addresses[i]==ptr)return false;
    if(size>=Count)return false;
    addresses[size++]=ptr;
    return true;
}
inline bool GoodPointer(std::uint32_t address) noexcept {
    return address>=0x10000u && (address&3u)==0u;
}
/* Inspect only an original auxiliary TABLE HEADER, never copy or
 * dereference its child property's array. A count of 0 is accepted
 * for legitimate empty Source tables.
 */
template<bool IsServer>
inline bool ReadAuxTable(
    sin_phase1839::ReadFn read,void* context,
    std::uint32_t address,std::uint32_t& declared) noexcept {
    declared=0u;
    if(read==nullptr || !GoodPointer(address))return false;
    std::uint32_t props=0u,namePtr=0u;
    std::int32_t count=-1;
    if constexpr(IsServer) {
        sin_phase1842::SendTable32 t{};
        if(!read(context,address,&t,sizeof(t)))return false;
        props=t.props;namePtr=t.name;count=t.propCount;
    } else {
        sin_phase1842::RecvTable32 t{};
        if(!read(context,address,&t,sizeof(t)))return false;
        props=t.props;namePtr=t.name;count=t.propCount;
    }
    if(count<0 || static_cast<std::uint32_t>(count)>kMaxAuxTableProps ||
       (count>0 && !GoodPointer(props)))return false;
    if(count>0) {
        std::uint32_t last=0u;
        constexpr auto kStride=IsServer?prop::kSendSize:prop::kRecvSize;
        if(!sin_phase1839::TryAdd(
             props,static_cast<std::uint32_t>(
                 (static_cast<std::uint32_t>(count)-1u)*kStride),
             last))
            return false;
    }
    char name[prop::kPropNameBytes]{};
    if(!prop::ReadPropName(read,context,namePtr,name))
        return false;
    declared=static_cast<std::uint32_t>(count);
    return true;
}
/* Inspect exactly one external array descriptor at the original
 * pointer address. No original callbacks, arrays or nested links.
 */
template<bool IsServer>
inline bool ReadAuxArrayProp(
    sin_phase1839::ReadFn read,void* context,
    std::uint32_t address) noexcept {
    if(read==nullptr || !GoodPointer(address))return false;
    constexpr auto kSize=IsServer?prop::kSendSize:prop::kRecvSize;
    std::uint8_t raw[kSize]{};
    if(!read(context,address,raw,sizeof(raw)))return false;
    std::uint32_t type=0u,namePtr=0u;
    if constexpr(IsServer) {
        type=prop::ReadWord(raw,sin_phase1848_abi::kTypeOffset);
        namePtr=prop::ReadWord(raw,sin_phase1848_abi::kNameOffset);
        if(!GoodPointer(prop::ReadWord(raw,0u)))return false;
    } else {
        type=prop::ReadWord(raw,offsetof(p::RecvProp32,type));
        namePtr=prop::ReadWord(raw,offsetof(p::RecvProp32,name));
    }
    if(type>(IsServer?7u:5u))return false;
    char name[prop::kPropNameBytes]{};
    return prop::ReadPropName(read,context,namePtr,name);
}
template<bool IsServer,typename Image>
inline bool Survey(const Image& source,std::uint32_t base,
                   sin_phase1839::ReadFn read,void* context,
                   Report& out) noexcept {
    out=Report{};
    if(read==nullptr)return false;
    if constexpr(IsServer) {
        if(!prop::ValidateServer(source,base))return false;
    } else {
        if(!prop::ValidateClient(source,base))return false;
    }
    /* PRIVATE local unique-address sets; Report has zero pointer words.
     * Raw source addresses will never reach diagnostics or artifacts.
     */
    std::uint32_t seenTables[kMaxUniqueExternal]{};
    std::uint32_t seenArrays[kMaxUniqueExternal]{};
    std::size_t numTables=0u,numArrays=0u;
    constexpr auto count=IsServer?prop::kSendProps:prop::kRecvProps;
    for(std::size_t i=0u;i<count;++i) {
        const auto& record=source.data[i];
        const auto type=prop::ReadWord(
            record,IsServer?sin_phase1848_abi::kTypeOffset:
                            offsetof(p::RecvProp32,type));
        if(type>7u)return false;
        const auto table=prop::ReadWord(
            record,IsServer?
             offsetof(sin_phase1848_abi::SendProp32,dataTable):
             offsetof(p::RecvProp32,dataTable));
        const auto array=prop::ReadWord(
            record,offsetof(p::RecvProp32,arrayProp));
        if(table!=0u && p::ClassifyTable(
             table,source.sourceRootTable)==p::Target::UnknownExternal) {
            ++out.externalTableEdges;
            ++out.externalTableTypes[type];
            if(type==5u)++out.type5TableEdges;
            /* Strictly cap unique headers. Duplicate external pointers
             * are not counted as distinct objects or reread.
             */
            if(numTables>=kMaxUniqueExternal) {
                bool duplicate=false;
                for(std::size_t n=0u;n<numTables;++n)
                    if(seenTables[n]==table)duplicate=true;
                if(!duplicate)return false;
                ++out.externalTableRepeated;
            } else if(RecordUnique(table,seenTables,numTables)) {
                ++out.externalTableUnique;
                std::uint32_t declared=0u;
                if(ReadAuxTable<IsServer>(read,context,table,declared)) {
                    ++out.externalTableHeadersValid;
                    out.externalTableDeclaredProps+=declared;
                    if(declared>out.externalTableMaxProps)
                        out.externalTableMaxProps=declared;
                } else ++out.externalTableHeadersRejected;
            } else ++out.externalTableRepeated;
        }
        if(array!=0u && p::ClassifyProp(
             array,source.sourceRootProps,source.first,
             static_cast<std::uint32_t>(
                 IsServer?prop::kSendSize:prop::kRecvSize))==
                         p::Target::UnknownExternal) {
            ++out.externalArrayEdges;
            ++out.externalArrayTypes[type];
            if(type==4u)++out.type4ArrayEdges;
            if(numArrays>=kMaxUniqueExternal) {
                bool duplicate=false;
                for(std::size_t n=0u;n<numArrays;++n)
                    if(seenArrays[n]==array)duplicate=true;
                if(!duplicate)return false;
                ++out.externalArrayRepeated;
            } else if(RecordUnique(array,seenArrays,numArrays)) {
                ++out.externalArrayUnique;
                if(ReadAuxArrayProp<IsServer>(read,context,array))
                    ++out.externalArrayDescriptorsValid;
                else ++out.externalArrayDescriptorsRejected;
            } else ++out.externalArrayRepeated;
        }
    }
    out.scanned=static_cast<std::uint32_t>(count);
    if(out.externalTableHeadersValid+out.externalTableHeadersRejected !=
       out.externalTableUnique ||
       out.externalTableUnique+out.externalTableRepeated !=
       out.externalTableEdges ||
       out.externalArrayDescriptorsValid+out.externalArrayDescriptorsRejected !=
       out.externalArrayUnique ||
       out.externalArrayUnique+out.externalArrayRepeated !=
       out.externalArrayEdges)return false;
    out.ready=true;
    return true;
}
inline bool SurveyClient(const prop::ClientPropImage& source,
                         std::uint32_t base,sin_phase1839::ReadFn read,
                         void* context,Report& out) noexcept {
    return Survey<false>(source,base,read,context,out);
}
inline bool SurveyServer(const prop::ServerPropImage& source,
                         std::uint32_t base,sin_phase1839::ReadFn read,
                         void* context,Report& out) noexcept {
    return Survey<true>(source,base,read,context,out);
}
} // namespace sin_phase1850
