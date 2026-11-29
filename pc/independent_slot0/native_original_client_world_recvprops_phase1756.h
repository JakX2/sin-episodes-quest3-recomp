#pragma once
// Phase1756: original source CWorld DT_World typed native RecvProp layout.
//
// This builds nine genuine 60B PE32 RecvProp-shaped records and a
// 20B RecvTable-shaped owner for a separately compiled host-only DLL.
// Eight leaf properties receive local executable CDECL proxies whose
// observable bytes match complete original 2006 PE32 14B/26B/14B
// source float/vector/int8 proxy methods. They only operate on
// controlled CWorld memory supplied by the test. The baseclass
// RecvProp has the correct source type 5 and name but its original
// DATA TABLE pointer and proxy remain NULL (NOT implemented).
//
// Never register this ReceiveTable with the retail engine, publish it
// via a game ClientClass, or pass its pointers to unknown engine code.
// ClientClass.recvTable remains null even after this host construction.
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include "sin_compat/original_client_recvprop_layout_phase1756.hpp"
#if !defined(_MSC_VER) || !defined(_M_IX86)
#error Phase1756 native RecvProp fixture must compile with MSVC Win32
#endif
namespace sin_independent::native_original_client_world_recvprops_phase1756 {
namespace source=sin_compat::original_client_recvprop_layout_phase1756;
enum class RecvType:std::uint32_t {
    Int=0u, Float=1u, Vector=2u, DataTable=5u
};
struct NativeRecvProp;
struct NativeRecvTable;
union NativeValue final {
    std::uint32_t integer;
    float scalar;
    float vector[3];
    constexpr NativeValue() noexcept:integer(0u) {}
};
struct NativeProxyData final {
    const NativeRecvProp* prop=nullptr;
    NativeValue value{};
    std::int32_t element=0;
    std::int32_t objectId=0;
};
using VarProxy=void(__cdecl *)(const NativeProxyData*,void*,void*) noexcept;
using TableProxy=void(__cdecl *)(const NativeRecvProp*,void**,void*,int) noexcept;
using ArrayLengthProxy=void(__cdecl *)(void*,int,int) noexcept;
struct NativeRecvProp final {
    const char* name=nullptr;              // +0x00
    RecvType type=RecvType::Int;           // +0x04
    std::uint32_t flags=0u;               // +0x08
    std::uint32_t stringBufferSize=0u;    // +0x0C
    std::uint8_t insideArray=0u;          // +0x10
    std::uint8_t reserved[3]{};           // +0x11..+0x13
    const void* extraData=nullptr;         // +0x14
    NativeRecvProp* arrayProp=nullptr;     // +0x18
    ArrayLengthProxy arrayLength=nullptr;  // +0x1C
    VarProxy valueProxy=nullptr;           // +0x20
    TableProxy tableProxy=nullptr;         // +0x24
    NativeRecvTable* dataTable=nullptr;    // +0x28
    std::int32_t fieldOffset=0;            // +0x2C
    std::int32_t elementStride=-1;         // +0x30
    std::int32_t elements=1;               // +0x34
    const char* parentArrayName=nullptr;   // +0x38
};
struct NativeRecvTable final {
    NativeRecvProp* props=nullptr;         // +0x00
    std::int32_t count=0;                  // +0x04
    void* decoder=nullptr;                 // +0x08
    const char* tableName=nullptr;         // +0x0C
    std::uint8_t initialized=0u;          // +0x10
    std::uint8_t inMainList=0u;            // +0x11
    std::uint8_t reserved[2]{};           // +0x12
};
static_assert(sizeof(NativeRecvProp)==60u);
static_assert(sizeof(NativeRecvTable)==20u);
static_assert(sizeof(NativeValue)==12u);
static_assert(sizeof(NativeProxyData)==24u);
static_assert(offsetof(NativeProxyData,value)==4u);
static_assert(offsetof(NativeRecvProp,type)==4u);
static_assert(offsetof(NativeRecvProp,insideArray)==0x10u);
static_assert(offsetof(NativeRecvProp,valueProxy)==0x20u);
static_assert(offsetof(NativeRecvProp,tableProxy)==0x24u);
static_assert(offsetof(NativeRecvProp,dataTable)==0x28u);
static_assert(offsetof(NativeRecvProp,fieldOffset)==0x2Cu);
static_assert(offsetof(NativeRecvProp,elementStride)==0x30u);
static_assert(offsetof(NativeRecvProp,elements)==0x34u);
static_assert(offsetof(NativeRecvProp,parentArrayName)==0x38u);
static_assert(offsetof(NativeRecvTable,tableName)==0xCu);
static_assert(offsetof(NativeRecvTable,initialized)==0x10u);

// Original 0x24126C40: MOV ECX,[pData+4]; MOV [pOut],ECX; RET.
inline void __cdecl SourceFloatToFloat(
    const NativeProxyData* data,void*,void* out) noexcept {
    if(!data || !out)std::abort();
    std::memcpy(out,&data->value,sizeof(std::uint32_t));
}
// Original 0x24126C50: copy [pData+4], +8, +0xC to three DWORDs.
inline void __cdecl SourceVectorToVector(
    const NativeProxyData* data,void*,void* out) noexcept {
    if(!data || !out)std::abort();
    std::memcpy(out,&data->value,3u*sizeof(std::uint32_t));
}
// Original 0x24126C70: copy exactly one BYTE from [pData+4].
inline void __cdecl SourceInt32ToInt8(
    const NativeProxyData* data,void*,void* out) noexcept {
    if(!data || !out)std::abort();
    std::memcpy(out,&data->value,1u);
}
struct HostWorldReceiveProperties final {
    std::array<NativeRecvProp,source::kWorldPropertyCount> records{};
    NativeRecvTable table{};
    bool built=false;
    void Build() noexcept {
        if(built)return;
        for(std::size_t i=0u;i<source::kWorldFields.size();++i) {
            const auto& spec=source::kWorldFields[i];
            if(!source::ValidField(spec))std::abort();
            auto& record=records[i];
            record=NativeRecvProp{};
            record.name=spec.name;
            record.type=static_cast<RecvType>(
                static_cast<std::uint32_t>(spec.type));
            record.fieldOffset=spec.type==source::Type::DataTable?
                0:static_cast<std::int32_t>(spec.offset);
            record.elementStride=-1;
            record.elements=1;
            switch(spec.type) {
                case source::Type::DataTable:
                    // The original baseclass RecvTable is NOT available.
                    // Deliberately leave tableProxy/dataTable null.
                    break;
                case source::Type::Float:
                    record.valueProxy=&SourceFloatToFloat;
                    break;
                case source::Type::Vector:
                    record.valueProxy=&SourceVectorToVector;
                    break;
                case source::Type::Int:
                    if(spec.width!=1u)std::abort();
                    record.valueProxy=&SourceInt32ToInt8;
                    break;
            }
        }
        // Complete source 34B 0x24126A30 RecvTable constructor:
        // props ptr, 9 count, decoder null, DT_World name, flags 0/0.
        table=NativeRecvTable{};
        table.props=records.data();
        table.count=static_cast<std::int32_t>(records.size());
        table.tableName="DT_World";
        built=true;
    }
};
inline constexpr bool CanPublishRetailWorldRecvTable() noexcept{return false;}
static_assert(!CanPublishRetailWorldRecvTable());
} // namespace
