#pragma once
// Phase1826: complete original 2006 PE32 11 static object getter
// functions (6 bytes each), plus original dictionary register
// virtual slot +0x24 via the real provider's vtable.
//
// All 11 functions are byte-identical in shape: MOV EAX, <source VA>
// followed by RET. Five returned addresses feed dictionary interface
// slot9 via global pointer 0x2251BA80. Six feed Phase1825's shared
// 23B array append helper. Original objects were statically allocated;
// their CONSTRUCTOR states are NOT established by the getter bodies.
//
// Never dereference a source VA on the host. Native x86 synthetic
// provider's slot9 is real THISCALL; all source object addresses are
// passed as opaque integer tokens to the synthetic fixture.
#if !defined(_WIN32) || (!defined(_M_IX86) && !defined(__i386__))
#error Phase1826 native source dictionary ABI requires Win32 x86
#endif
#include "sin_compat/original_server_array_append_phase1825.hpp"
#include "sin_compat/original_server_events_svcheats_phase1820.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace sin_compat::original_server_static_getters_phase1826 {
namespace array=original_server_array_append_phase1825;
namespace events=original_server_events_svcheats_phase1820;
namespace systems=original_server_autogamesystem_phase660;

inline constexpr std::uint32_t kOriginalInitVA=0x221E7640u;
inline constexpr std::size_t kGetterCount=11u;
inline constexpr std::size_t kDictionaryCount=5u;
inline constexpr std::size_t kArrayCount=6u;
inline constexpr std::uint32_t kOriginalGetterBytes=6u;
inline constexpr std::uint32_t kOriginalDictProviderGlobalVA=0x2251BA80u;
inline constexpr std::uint32_t kOriginalDictProviderObjectVA=0x2251BA90u;
inline constexpr std::uint32_t kOriginalDictProviderVtableVA=0x22454CBCu;
inline constexpr std::uint32_t kOriginalDictVirtualMethodVA=0x22278BD0u;
inline constexpr std::uint32_t kOriginalDictVirtualMethodBytes=16u;
inline constexpr std::uint32_t kOriginalDictVirtualByteOffset=0x24u;
inline constexpr std::uint32_t kOriginalDictVirtualSlot=9u;
static_assert(kDictionaryCount+kArrayCount==kGetterCount);
static_assert(kOriginalDictVirtualByteOffset/4u==kOriginalDictVirtualSlot);
struct Getter final {
    std::uint32_t sourceGetterVA;
    std::uint32_t originalCallsiteVA;
    std::uint32_t sourceReturnedObjectVA;
    bool dictionaryObject;
};
inline constexpr std::array<Getter,kGetterCount> kOriginalGetters{{
    {0x22273BE0u,0x221E7868u,0x2251BA84u,true},
    {0x2222ECA0u,0x221E787Fu,0x22575288u,true},
    {0x2209DF20u,0x221E7896u,0x224E250Cu,true},
    {0x221C2F90u,0x221E78ACu,0x2250967Cu,true},
    {0x22091790u,0x221E78C3u,0x224E1E4Cu,true},
    {0x221F3DB0u,0x221E78D2u,0x22572AE0u,false},
    {0x2220D900u,0x221E78DDu,0x22513AE0u,false},
    {0x222F0FA0u,0x221E78E8u,0x22595F58u,false},
    {0x222B67D0u,0x221E78F3u,0x22521864u,false},
    {0x2225F8E0u,0x221E78FEu,0x2257AE9Cu,false},
    {0x221B4E50u,0x221E7909u,0x22507558u,false}
}};
inline constexpr std::array<std::uint32_t,kDictionaryCount>
 kOriginalDictVirtualCalls{{
    0x221E7874u,0x221E788Bu,0x221E78A2u,
    0x221E78B8u,0x221E78CFu
}};
static_assert(kOriginalGetters[5].sourceGetterVA==
              array::kSourceObjectFactories[0]);
static_assert(kOriginalGetters[10].sourceGetterVA==
              array::kSourceObjectFactories[5]);

enum class Code : std::uint8_t {
    MissingConstructedObjects,
    MissingNativeDictionaryProvider,
    ArrayAppendRejected,
    SelectedSourceRegistered
};
struct Result final {
    Code code=Code::MissingConstructedObjects;
    std::size_t originalGetterCallsModeled=0u;
    std::size_t dictionaryVirtualCalls=0u;
    std::size_t sourceArrayAppends=0u;
    std::uint32_t failedSourceVA=kOriginalGetters[0].originalCallsiteVA;
    array::Result appended{};
    bool syntheticObjectConstructionAsserted=false;
    bool originalStaticConstructorsProven=false;
    bool realGameModuleInitSuccess=false;
};
using DictRegistrationFn=void (__thiscall*)(void*,void*);

// Only synthetic test objects may be passed as 'provider'.
// The original 2006 provider is an object pointer loaded from
// 0x2251BA80, whose actual vptr[9] is original VA0x22278BD0.
// Its underlying array insertion is still an external engine
// service, distinct from Phase660 AutoGameSystem insertion.
// The caller's assumption that static objects were constructed
// is NOT inferred from the 6-byte getters, so it must be
// separately asserted for synthetic fixtures.
inline Result RegisterOriginalStaticObjects(
    void* syntheticDictionaryProvider,
    systems::IHost& syntheticAutoSystemArray,
    bool syntheticObjectsConstructed=false) noexcept {
    Result out{};
    if(!syntheticObjectsConstructed)return out;
    out.syntheticObjectConstructionAsserted=true;
    const auto dictionaryVirtual=events::SyntheticSlot<DictRegistrationFn>(
        syntheticDictionaryProvider,kOriginalDictVirtualSlot);
    if(!dictionaryVirtual) {
        out.code=Code::MissingNativeDictionaryProvider;
        out.failedSourceVA=kOriginalDictVirtualCalls[0];
        return out;
    }
    for(std::size_t i=0u;i<kDictionaryCount;++i) {
        const auto& g=kOriginalGetters[i];
        // Returning a source static object's VA is not a host pointer.
        // We pass it to the fixture merely as an OPAQUE token.
        std::uintptr_t token=g.sourceReturnedObjectVA;
        void* opaque=nullptr;
        static_assert(sizeof(opaque)==sizeof(token));
        std::memcpy(&opaque,&token,sizeof(token));
        ++out.originalGetterCallsModeled;
        dictionaryVirtual(syntheticDictionaryProvider,opaque);
        ++out.dictionaryVirtualCalls;
    }
    std::array<std::uint32_t,kArrayCount> tokens{};
    for(std::size_t i=0u;i<kArrayCount;++i) {
        tokens[i]=kOriginalGetters[kDictionaryCount+i].sourceReturnedObjectVA;
        ++out.originalGetterCallsModeled;
    }
    out.appended=array::AppendSix(syntheticAutoSystemArray,tokens);
    out.sourceArrayAppends=out.appended.sourceAppendsCompleted;
    if(out.appended.code!=array::Code::Completed) {
        out.code=Code::ArrayAppendRejected;
        out.failedSourceVA=out.appended.failedSourceCallsiteVA;
        return out;
    }
    out.failedSourceVA=0u;
    out.code=Code::SelectedSourceRegistered;
    return out;
}
inline constexpr bool CanPublishRetailModules() noexcept {return false;}
static_assert(!CanPublishRetailModules());
} // namespace
