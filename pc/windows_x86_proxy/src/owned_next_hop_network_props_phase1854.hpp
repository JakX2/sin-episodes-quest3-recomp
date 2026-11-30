#pragma once
/*
 * Phase1854: source-independent TESTED BUILDING BLOCK for PRIVATE,
 * second-hop Source networking property copies.
 *
 * The original Windows Phase1852 owner trace found four raw external
 * nested table links each in 696 client and 681 server privately
 * copied immediate auxiliary props, and two raw server external array
 * descriptor links. Phase1853 surveys their fixed-size headers.
 *
 * This template reconstructs the NEXT shallow layer in a new private
 * Phase1851 Image layout, using only the verified root/first images
 * and a caller-provided read-only guarded source memory reader. It
 * relocates ONLY new property/table name pointers and the owned
 * table-header property-array pointer. Original callback/vtable/
 * matching RecvProp, deeper table/array links and all serializer
 * behavior remain borrowed. Nothing is engine-published or executed.
 *
 * Deliberately NOT yet invoked from the original-game proxy:
 * Phase1853 owner gameplay evidence must first validate next-hop
 * Source header counts before exposing this capture path to users.
 */
#include "next_hop_aux_network_survey_phase1853.hpp"
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace sin_phase1854 {
namespace root=sin_phase1846;
namespace aux=sin_phase1851;
namespace dep=sin_phase1852;
namespace guard=sin_phase1850;
using Status=aux::Status;

template<bool Server,typename RootImage,typename First,typename Next>
inline Status Build(const RootImage& roots,std::uint32_t rootBase,
                    const First& first,std::uint32_t firstBase,
                    std::uint32_t nextBase,
                    sin_phase1839::ReadFn read,void* context,
                    Next& out) noexcept {
    out.ready=false;
    out.tables=0u;
    out.childCount=0u;
    out.arrayCount=0u;
    out.failureTable=static_cast<std::uint32_t>(aux::kMaxTables);
    out.failureSlot=aux::kMaxTableProps;
    if(read==nullptr)return Status::BadInput;
    if constexpr(Server) {
        if(!root::ValidateServer(roots,rootBase) ||
           !aux::ValidateServer(first,firstBase))
            return Status::BadSnapshot;
    } else {
        if(!root::ValidateClient(roots,rootBase) ||
           !aux::ValidateClient(first,firstBase))
            return Status::BadSnapshot;
    }
    std::uint32_t end=0u;
    if(nextBase<0x10000u ||
       !sin_phase1841::Relocated(
           nextBase,sizeof(out),sizeof(out)-1u,end))
        return Status::BadAddress;

    constexpr std::size_t kPropSize=Server?
        root::kSendSize:root::kRecvSize;
    constexpr std::size_t kTableNameOffset=Server?
        offsetof(sin_phase1842::SendTable32,name):
        offsetof(sin_phase1842::RecvTable32,name);
    constexpr std::size_t kTablePropsOffset=0u;
    constexpr std::size_t kTableCountOffset=4u;
    std::size_t tables=0u,arrays=0u,children=0u;
    std::uint32_t seenTables[aux::kMaxTables]{};
    std::uint32_t seenArrays[aux::kMaxExternalArrays]{};

    /* The only external reads occur inside ReadPropName,
     * CaptureProp or one fixed 20B Source table header read.
     * Raw source pointer words are never logged or exported.
     */
    const auto observe=[&](const std::uint8_t* bytes,
                           std::size_t size)->Status {
        if(size!=kPropSize)return Status::InvalidProp;
        std::uint32_t table=0u,array=0u;
        const auto readWord=[&](std::size_t offset)->std::uint32_t {
            std::uint32_t result=0u;
            if(offset+sizeof(result)<=size)
                std::memcpy(&result,bytes+offset,sizeof(result));
            return result;
        };
        table=readWord(Server?
            offsetof(sin_phase1848_abi::SendProp32,dataTable):
            offsetof(sin_phase1849::RecvProp32,dataTable));
        array=readWord(offsetof(sin_phase1849::RecvProp32,arrayProp));
        if(table!=0u && dep::ClassifyTable(
           table,roots.sourceRootTable,first)==
               dep::TableTarget::External) {
            bool exists=false;
            for(std::size_t i=0u;i<tables;++i)
                if(seenTables[i]==table)exists=true;
            if(!exists) {
                if(tables>=aux::kMaxTables)return Status::Capacity;
                out.failureTable=static_cast<std::uint32_t>(tables);
                out.failureSlot=aux::kMaxTableProps;
                out.first[tables]=static_cast<std::uint16_t>(children);
                if(!guard::GoodPointer(table) ||
                   !read(context,table,out.headers[tables],
                         sizeof(out.headers[tables])))
                    return Status::Unreadable;
                const auto props=readWordFromHeader(
                    out.headers[tables],kTablePropsOffset);
                const auto count=readWordFromHeader(
                    out.headers[tables],kTableCountOffset);
                const auto namePtr=readWordFromHeader(
                    out.headers[tables],kTableNameOffset);
                if(count>aux::kMaxTableProps ||
                   (count>0u && !guard::GoodPointer(props)) ||
                   children+count>aux::kMaxChildProps ||
                   !root::ReadPropName(
                       read,context,namePtr,out.tableNames[tables]))
                    return Status::InvalidHeader;
                /* Ensure the last original child record address
                 * cannot wrap around 32-bit PE source space.
                 */
                std::uint32_t last=props;
                if(count!=0u &&
                   !sin_phase1839::TryAdd(
                     props,static_cast<std::uint32_t>(
                          (count-1u)*kPropSize),last))
                    return Status::BadAddress;
                std::uint32_t ownTableName=0u,ownProps=0u;
                if(!sin_phase1841::Relocated(
                  nextBase,sizeof(out),offsetof(Next,tableNames)+
                    tables*root::kPropNameBytes,ownTableName))
                    return Status::BadAddress;
                if(count!=0u &&
                   !sin_phase1841::Relocated(
                     nextBase,sizeof(out),offsetof(Next,children)+
                       children*kPropSize,ownProps))
                    return Status::BadAddress;
                std::memcpy(out.headers[tables]+kTableNameOffset,
                            &ownTableName,sizeof(ownTableName));
                std::memcpy(out.headers[tables]+kTablePropsOffset,
                            &ownProps,sizeof(ownProps));
                for(std::uint32_t p=0u;p<count;++p) {
                    out.failureSlot=p;
                    std::uint32_t originalChild=0u,ownName=0u;
                    if(!sin_phase1839::TryAdd(
                        props,static_cast<std::uint32_t>(p*kPropSize),
                        originalChild) ||
                       !sin_phase1841::Relocated(
                        nextBase,sizeof(out),
                        offsetof(Next,childNames)+
                         children*root::kPropNameBytes,ownName))
                        return Status::BadAddress;
                    const auto captured=root::CaptureProp(
                        read,context,originalChild,ownName,
                        out.children[children],out.childNames[children],
                        0xffu);
                    if(captured!=root::Status::Ok)
                        return captured==root::Status::ReadFailed?
                            Status::Unreadable:Status::InvalidProp;
                    ++children;
                }
                out.sourceAuxTables[tables]=table;
                out.sourceAuxProps[tables]=props;
                seenTables[tables++]=table;
                out.tables=static_cast<std::uint32_t>(tables);
                out.childCount=static_cast<std::uint32_t>(children);
            }
        }
        if(array!=0u && dep::ClassifyArray(
          array,roots.sourceRootProps,roots.first,first)==
              dep::ArrayTarget::External) {
            bool exists=false;
            for(std::size_t i=0u;i<arrays;++i)
                if(seenArrays[i]==array)exists=true;
            if(!exists) {
                if(arrays>=aux::kMaxExternalArrays)
                    return Status::Capacity;
                std::uint32_t ownName=0u;
                if(!sin_phase1841::Relocated(
                      nextBase,sizeof(out),offsetof(Next,arrayNames)+
                      arrays*root::kPropNameBytes,ownName))
                    return Status::BadAddress;
                const auto captured=root::CaptureProp(
                    read,context,array,ownName,out.arrays[arrays],
                    out.arrayNames[arrays],0xffu);
                if(captured!=root::Status::Ok)
                    return captured==root::Status::ReadFailed?
                        Status::Unreadable:Status::InvalidProp;
                out.sourceAuxArrays[arrays]=array;
                seenArrays[arrays++]=array;
                out.arrayCount=static_cast<std::uint32_t>(arrays);
            }
        }
        return Status::Ok;
    };
    for(std::size_t i=0u;i<first.childCount;++i) {
        const auto result=observe(first.children[i],
                                  sizeof(first.children[i]));
        if(result!=Status::Ok)return result;
    }
    for(std::size_t i=0u;i<first.arrayCount;++i) {
        const auto result=observe(first.arrays[i],
                                  sizeof(first.arrays[i]));
        if(result!=Status::Ok)return result;
    }
    out.first[tables]=static_cast<std::uint16_t>(children);
    out.tables=static_cast<std::uint32_t>(tables);
    out.childCount=static_cast<std::uint32_t>(children);
    out.arrayCount=static_cast<std::uint32_t>(arrays);
    out.failureTable=static_cast<std::uint32_t>(aux::kMaxTables);
    out.failureSlot=aux::kMaxTableProps;
    out.ready=true;
    return Status::Ok;
}
/* ReadWord in Phase1846 is typed for fixed-size byte arrays;
 * this stable local overload supports the header array format.
 */
template<std::size_t N>
inline std::uint32_t readWordFromHeader(
   const std::uint8_t (&record)[N],std::size_t offset) noexcept {
    return root::ReadWord(record,offset);
}
inline Status BuildClient(const root::ClientPropImage& roots,
                          std::uint32_t rootBase,
                          const aux::ClientImage& first,
                          std::uint32_t firstBase,std::uint32_t nextBase,
                          sin_phase1839::ReadFn read,void* context,
                          aux::ClientImage& out) noexcept {
    return Build<false>(roots,rootBase,first,firstBase,
                        nextBase,read,context,out);
}
inline Status BuildServer(const root::ServerPropImage& roots,
                          std::uint32_t rootBase,
                          const aux::ServerImage& first,
                          std::uint32_t firstBase,std::uint32_t nextBase,
                          sin_phase1839::ReadFn read,void* context,
                          aux::ServerImage& out) noexcept {
    return Build<true>(roots,rootBase,first,firstBase,
                       nextBase,read,context,out);
}
} // namespace sin_phase1854
