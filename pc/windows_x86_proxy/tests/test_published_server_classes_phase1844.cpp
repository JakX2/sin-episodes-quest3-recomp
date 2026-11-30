/*
 * Phase1844 original-free source simulation: ALL 164 native server
 * descriptors, 858 declared SendProps, and pointer ownership. An
 * engine assigning IDs mutates ONLY the owned nodes, not originals.
 */
#include "../src/published_server_classes_phase1844.hpp"
#include "class_registry_manifest_phase1839.hpp"
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace {
constexpr std::uint32_t kBase=0x50000000u;
constexpr std::uint32_t kOwned=0x30000000u;
constexpr std::uint32_t kNodes=0x1000u;
constexpr std::uint32_t kTables=0x3000u;
constexpr std::uint32_t kNames=0x4000u;
constexpr std::uint32_t kTableNames=0x7000u;
constexpr std::size_t kBytes=65536u;
constexpr std::size_t kWidth=sin_phase1839::kNameBytes;
struct FakeMemory { std::uint8_t bytes[kBytes]{}; };
static FakeMemory fake;
static sin_phase1839::Snapshot source{};
static sin_phase1844::ServerPublishedImage published{};
bool Read(void* context,std::uint32_t addr,void* out,std::size_t size) {
    auto* f=static_cast<FakeMemory*>(context);
    if(!f || !out || addr<kBase || size>kBytes ||
       addr-kBase>kBytes-size)return false;
    std::memcpy(out,f->bytes+(addr-kBase),size);
    return true;
}
void Write(std::uint32_t addr,const void* p,std::size_t n) {
    std::memcpy(fake.bytes+(addr-kBase),p,n);
}
void Setup() {
    fake=FakeMemory{};
    source=sin_phase1839::Snapshot{};
    source.count=sin_phase1841::kServers;
    source.sourceManifestMatches=true;
    for(std::size_t i=0;i<sin_phase1841::kServers;++i) {
        const char* className=sin_phase1839_test_manifest::kServerNames[i];
        const char* tableName=sin_phase1842_catalog::kSendRoots[i].name;
        std::memcpy(source.rows[i].name,className,std::strlen(className)+1u);
        source.rows[i].classId=-1;
        const std::uint32_t nodeAddr=kBase+kNodes+
          static_cast<std::uint32_t>(i*sizeof(sin_phase1841::ServerClass32));
        const std::uint32_t tableAddr=kBase+kTables+
          static_cast<std::uint32_t>(i*sizeof(sin_phase1842::SendTable32));
        const std::uint32_t nameAddr=kBase+kNames+
          static_cast<std::uint32_t>(i*kWidth);
        const std::uint32_t tableNameAddr=kBase+kTableNames+
          static_cast<std::uint32_t>(i*kWidth);
        sin_phase1841::ServerClass32 node{};
        node.networkName=nameAddr;
        node.sendTable=tableAddr;
        node.next=i+1u<sin_phase1841::kServers?
          nodeAddr+sizeof(node):0u;
        node.classId=-1; // original getter before AssignClassIds
        node.initialized=i%2u?0u:1u;
        sin_phase1842::SendTable32 table{};
        table.propCount=sin_phase1842_catalog::kSendRoots[i].declaredProps;
        table.props=table.propCount>0?0x10300000u:0u;
        table.name=tableNameAddr;
        Write(nodeAddr,&node,sizeof(node));
        Write(tableAddr,&table,sizeof(table));
        Write(nameAddr,className,std::strlen(className)+1u);
        Write(tableNameAddr,tableName,std::strlen(tableName)+1u);
    }
    source.orderedNameHash=sin_phase1841::HashNames(source);
}
bool Check(bool value,const char* message) {
    if(!value)std::fprintf(stderr,"FAIL Phase1844: %s\n",message);
    return value;
}
}
int main() {
    Setup();
    if(!Check(sin_phase1841::SourceSnapshot(source,true),
              "164 server name order mismatch"))return 1;
    const auto sourceClone=fake;
    if(!Check(sin_phase1844::BuildServer(
              source,kBase+kNodes,kOwned,Read,&fake,published)==
                sin_phase1844::Status::Ok &&
              sin_phase1844::ValidateServer(published,kOwned),
              "server class publication rejected valid 164-node source"))return 2;
    if(!Check(published.borrowedSendTables==164u &&
              published.originalHead==kBase+kNodes &&
              published.nodes[0].networkName!=kBase+kNames &&
              published.nodes[0].sendTable==kBase+kTables &&
              published.nodes[0].classId==-1 &&
              published.nodes[0].initialized==1u &&
              published.nodes[1].initialized==0u &&
              published.nodes[163].next==0u &&
              !sin_phase1844::AssignedSequential(published),
              "owned server node layout or borrowed SendTables wrong"))return 3;
    std::uint32_t totalProps=0u;
    for(std::size_t i=0;i<sin_phase1841::kServers;++i) {
        const auto& d=published.nodes[i];
        const auto next=i+1u<sin_phase1841::kServers?
          kOwned+offsetof(sin_phase1844::ServerPublishedImage,nodes)+
            static_cast<std::uint32_t>((i+1u)*sizeof(d)):0u;
        if(!Check(d.next==next && d.sendTable==kBase+kTables+
              static_cast<std::uint32_t>(i*sizeof(sin_phase1842::SendTable32)) &&
              std::strcmp(published.names[i],source.rows[i].name)==0,
              "server owned class link or name corrupt"))return 4;
        totalProps+=sin_phase1842_catalog::kSendRoots[i].declaredProps;
    }
    if(!Check(totalProps==858u &&
              std::memcmp(fake.bytes,sourceClone.bytes,sizeof(fake.bytes))==0,
              "original source bytes changed during server publication"))return 5;
    for(std::size_t i=0;i<sin_phase1841::kServers;++i)
        published.nodes[i].classId=static_cast<std::int32_t>(i);
    if(!Check(sin_phase1844::AssignedSequential(published) &&
              sin_phase1844::ValidateServer(published,kOwned) &&
              std::memcmp(fake.bytes,sourceClone.bytes,sizeof(fake.bytes))==0,
              "engine class ID assignment mutated originals or failed"))return 6;

    Setup();
    sin_phase1842::SendTable32 root{};
    if(!Read(&fake,kBase+kTables,&root,sizeof(root)))return 7;
    ++root.propCount;
    Write(kBase+kTables,&root,sizeof(root));
    if(!Check(sin_phase1844::BuildServer(
           source,kBase+kNodes,kOwned,Read,&fake,published)==
             sin_phase1844::Status::SendTableMismatch && !published.ready,
             "mutated SendTable count was published"))return 8;
    Setup();
    if(!Read(&fake,kBase+kTables,&root,sizeof(root)))return 9;
    root.name=kBase+kNames;
    Write(kBase+kTables,&root,sizeof(root));
    if(!Check(sin_phase1844::BuildServer(
           source,kBase+kNodes,kOwned,Read,&fake,published)==
             sin_phase1844::Status::SendTableMismatch,
             "forged SendTable name published"))return 10;
    Setup();
    sin_phase1841::ServerClass32 node{};
    if(!Read(&fake,kBase+kNodes,&node,sizeof(node)))return 11;
    node.sendTable=0u;
    Write(kBase+kNodes,&node,sizeof(node));
    if(!Check(sin_phase1844::BuildServer(
           source,kBase+kNodes,kOwned,Read,&fake,published)==
             sin_phase1844::Status::ClassMismatch && !published.ready,
             "null original SendTable was published"))return 12;
    Setup();
    source.rows[0].name[0]='X';
    if(!Check(sin_phase1844::BuildServer(
           source,kBase+kNodes,kOwned,Read,&fake,published)==
             sin_phase1844::Status::BadSnapshot && !published.ready,
             "forged server manifest published"))return 13;
    Setup();
    if(!Check(sin_phase1844::BuildServer(
           source,kBase+kNodes,kOwned,nullptr,&fake,published)==
             sin_phase1844::Status::BadAddress,
             "missing source read callback published"))return 14;
    std::puts("PASS Phase1844 original-free 164 server-owned descriptor native layout, 858 borrowed-prop metadata, engine class IDs isolation, source fallback");
    return 0;
}
