/*
 * Phase1843: original-free simulated PE32 runtime/client class list
 * publication. Exercise ALL 191 active native class nodes and borrowed
 * callback+RecvTable pointer words, plus real source table-name/count
 * witnesses and poisoned original metadata. No retail bytes or calls.
 */
#include "../src/published_client_classes_phase1843.hpp"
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
constexpr std::size_t kNameWidth=sin_phase1839::kNameBytes;
struct FakeMemory { std::uint8_t bytes[kBytes]{}; };
static FakeMemory fake;
static sin_phase1839::Snapshot source{};
static sin_phase1843::ClientPublishedImage published{};
bool Read(void* context,std::uint32_t address,void* output,std::size_t bytes) {
    auto* f=static_cast<FakeMemory*>(context);
    if(f==nullptr || output==nullptr || address<kBase ||
       bytes>kBytes || address-kBase>kBytes-bytes)return false;
    std::memcpy(output,f->bytes+(address-kBase),bytes);
    return true;
}
void Write(std::uint32_t address,const void* ptr,std::size_t bytes) {
    std::memcpy(fake.bytes+(address-kBase),ptr,bytes);
}
void Setup() {
    fake=FakeMemory{};
    source=sin_phase1839::Snapshot{};
    source.count=sin_phase1841::kClients;
    source.sourceManifestMatches=true;
    for(std::size_t i=0u;i<sin_phase1841::kClients;++i) {
        const char* className=sin_phase1839_test_manifest::kClientNames[i];
        const char* tableName=sin_phase1842_catalog::kRecvRoots[i].name;
        std::memcpy(source.rows[i].name,className,std::strlen(className)+1u);
        source.rows[i].classId=-1;
        const std::uint32_t nodeAddress=kBase+kNodes+
            static_cast<std::uint32_t>(i*sizeof(sin_phase1841::ClientClass32));
        const std::uint32_t tableAddress=kBase+kTables+
            static_cast<std::uint32_t>(i*sizeof(sin_phase1842::RecvTable32));
        const std::uint32_t classNameAddress=kBase+kNames+
            static_cast<std::uint32_t>(i*kNameWidth);
        const std::uint32_t tableNameAddress=kBase+kTableNames+
            static_cast<std::uint32_t>(i*kNameWidth);
        sin_phase1841::ClientClass32 node{};
        node.creator=(i%2u)==0u?0x10100000u+static_cast<std::uint32_t>(i*32u):0u;
        node.eventCreator=(i%2u)==1u?0x10200000u+static_cast<std::uint32_t>(i*32u):0u;
        node.networkName=classNameAddress;
        node.recvTable=tableAddress;
        node.classId=-1;
        node.next=i+1u<sin_phase1841::kClients?
            nodeAddress+sizeof(node):0u;
        sin_phase1842::RecvTable32 table{};
        table.propCount=sin_phase1842_catalog::kRecvRoots[i].declaredProps;
        table.props=table.propCount>0?0x10300000u:0u;
        table.name=tableNameAddress;
        Write(nodeAddress,&node,sizeof(node));
        Write(tableAddress,&table,sizeof(table));
        Write(classNameAddress,className,std::strlen(className)+1u);
        Write(tableNameAddress,tableName,std::strlen(tableName)+1u);
    }
    source.orderedNameHash=sin_phase1841::HashNames(source);
}
bool Check(bool condition,const char* why) {
    if(!condition)std::fprintf(stderr,"FAIL Phase1843: %s\n",why);
    return condition;
}
}
int main() {
    Setup();
    if(!Check(sin_phase1841::SourceSnapshot(source,false),
              "191-class source metadata fingerprint invalid"))return 1;
    const auto sourceClone=fake;
    if(!Check(sin_phase1843::BuildClient(
         source,kBase+kNodes,kOwned,Read,&fake,published)==
           sin_phase1843::Status::Ok &&
         sin_phase1843::ValidateClient(published,kOwned),
         "191 client nodes with authentic network roots not accepted"))return 2;
    if(!Check(published.borrowedRecvTables==191u &&
              published.originalHead==kBase+kNodes &&
              published.nodes[0].networkName!=
                (kBase+kNames) &&
              published.nodes[0].recvTable==kBase+kTables &&
              published.nodes[0].creator!=0u &&
              published.nodes[1].creator==0u &&
              published.nodes[1].eventCreator!=0u &&
              published.nodes[190].next==0u,
              "owned class list retained original nodes or invalid creators"))return 3;
    for(std::size_t i=0u;i<sin_phase1841::kClients;++i) {
        const auto& d=published.nodes[i];
        const auto expectedNext=i+1u<sin_phase1841::kClients?
            kOwned+offsetof(sin_phase1843::ClientPublishedImage,nodes)+
              static_cast<std::uint32_t>((i+1u)*sizeof(d)):0u;
        if(!Check(d.next==expectedNext &&
                  d.recvTable==kBase+kTables+
                    static_cast<std::uint32_t>(i*sizeof(sin_phase1842::RecvTable32)) &&
                  std::strcmp(published.names[i],source.rows[i].name)==0,
                  "owned chain does not cover all 191 original classes"))
            return 4;
    }
    if(!Check(std::memcmp(fake.bytes,sourceClone.bytes,sizeof(fake.bytes))==0,
              "unexpected original class memory mutation"))return 5;
    // Simulate the real engine writing a class ID to the OWNED node.
    published.nodes[0].classId=77;
    if(!Check(sin_phase1843::ValidateClient(published,kOwned) &&
              std::memcmp(fake.bytes,sourceClone.bytes,sizeof(fake.bytes))==0,
              "engine class ID write leaked into original nodes"))return 6;

    // Bad table count. Reject publication, leave original memory alone.
    Setup();
    auto root=sin_phase1842::RecvTable32{};
    const std::uint32_t tableAddr=kBase+kTables;
    if(!Read(&fake,tableAddr,&root,sizeof(root)))return 7;
    ++root.propCount;
    Write(tableAddr,&root,sizeof(root));
    if(!Check(sin_phase1843::BuildClient(
         source,kBase+kNodes,kOwned,Read,&fake,published)==
           sin_phase1843::Status::RecvTableMismatch && !published.ready,
           "mutated RecvTable prop count published"))return 8;
    Setup();
    root=sin_phase1842::RecvTable32{};
    if(!Read(&fake,tableAddr,&root,sizeof(root)))return 9;
    root.name=kBase+kNames; // authentic class name, wrong DT_* name
    Write(tableAddr,&root,sizeof(root));
    if(!Check(sin_phase1843::BuildClient(
         source,kBase+kNodes,kOwned,Read,&fake,published)==
           sin_phase1843::Status::RecvTableMismatch,
           "forged table name published"))return 10;
    Setup();
    sin_phase1841::ClientClass32 node{};
    if(!Read(&fake,kBase+kNodes,&node,sizeof(node)))return 11;
    // Some authentic client classes are abstract: NULL callbacks
    // are not enough to invalidate an otherwise verified source node.
    node.creator=0u;
    node.eventCreator=0u;
    Write(kBase+kNodes,&node,sizeof(node));
    if(!Check(sin_phase1843::BuildClient(
         source,kBase+kNodes,kOwned,Read,&fake,published)==
           sin_phase1843::Status::Ok &&
         published.nodes[0].creator==0u &&
         published.nodes[0].eventCreator==0u,
           "nullable original abstract creator fields not retained"))return 12;
    // A genuinely missing network root DOES invalidate a class.
    node.recvTable=0u;
    Write(kBase+kNodes,&node,sizeof(node));
    if(!Check(sin_phase1843::BuildClient(
         source,kBase+kNodes,kOwned,Read,&fake,published)==
           sin_phase1843::Status::ClassMismatch && !published.ready,
           "class without original RecvTable published"))return 13;
    Setup();
    source.rows[0].name[0]='X';
    if(!Check(sin_phase1843::BuildClient(
         source,kBase+kNodes,kOwned,Read,&fake,published)==
           sin_phase1843::Status::BadSnapshot,
           "forged class catalog published"))return 13;
    Setup();
    if(!Check(sin_phase1843::BuildClient(
         source,kBase+kNodes,kOwned,nullptr,&fake,published)==
           sin_phase1843::Status::BadAddress,
           "missing read callback published"))return 14;
    std::puts("PASS Phase1843 original-free active 191-client-class borrowed-table handoff, event-only creators, owned class-ID mutation and malformed-source rejection");
    return 0;
}
