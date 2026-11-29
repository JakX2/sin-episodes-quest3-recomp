#pragma once
// Phase1802: original 2006 PE32 engine SVC_UserMessage receive and
// client.dll callback registration/dispatch, hosted as inert values.
// NEVER execute original pointers or enable Source network transport.
#include "sin_compat/original_engine_usermessage_frame_phase1801.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

namespace sin_compat::original_engine_usermessage_receive_phase1802 {
namespace frame=original_engine_usermessage_frame_phase1801;
inline constexpr std::uint32_t kEngineSVCReadVA=0x200FB9B0u;
inline constexpr std::uint32_t kEngineSVCProcessVA=0x20005260u;
inline constexpr std::uint32_t kEngineClientHandlerVA=0x20123FA0u;
inline constexpr std::uint32_t kClientDispatchWrapperVA=0x240FDCD0u;
inline constexpr std::uint32_t kClientRegistryDispatchVA=0x241D0000u;
inline constexpr std::uint32_t kClientRegistryRegisterVA=0x241CFF70u;
inline constexpr std::uint32_t kClientDDHookRegistrationVA=0x241FAC90u;
inline constexpr std::uint32_t kClientDDCallbackVA=0x241FAC60u;
inline constexpr std::uint32_t kClientDDTypedReaderVA=0x241FAB10u;
inline constexpr std::uint32_t kClientRegistryGlobalVA=0x243010A8u;
inline constexpr std::uint32_t kClientDDLiteralVA=0x242ADFACu;
inline constexpr std::uint32_t kEngineClientDispatchVtableOffset=0x84u;
inline constexpr std::uint32_t kEngineSVCProcessVtableOffset=0x0Cu;
inline constexpr std::uint32_t kEngineClientStateProcessOffset=0x58u;
inline constexpr std::size_t kSourceBfReadCopyBytes=24u;
inline constexpr std::size_t kSourceRegistryEntryBytes=24u;
inline constexpr std::size_t kMaxIds=256u;
inline constexpr std::size_t kMaxHostCallbacksPerId=32u; // host safety only
inline constexpr char kSourceDDName[]="DDDecisionMade";

// Original bf_read is SIX x86 DWORDs. Never reinterpret its pointer
// words on a 64-bit/Android host. Our bounded reader permits callbacks
// to consume only the DECLARED payload bits, which is an added host
// safety guard, not an original x86 callback reader invariant.
class PayloadReader final {
    const std::uint8_t* bytes_=nullptr;
    std::size_t limitBits_=0u;
    std::size_t cursorBits_=0u;
public:
    PayloadReader(const std::uint8_t* p,std::size_t bits) noexcept:
        bytes_(p),limitBits_(bits) {}
    std::size_t Cursor() const noexcept {return cursorBits_;}
    std::size_t Remaining() const noexcept {return limitBits_-cursorBits_;}
    bool ReadUnsigned(unsigned width,std::uint32_t& result) noexcept {
        if(width==0u || width>32u || !bytes_ || width>Remaining())return false;
        const auto candidate=frame::Get(bytes_,cursorBits_,width);
        cursorBits_+=width;
        result=candidate;
        return true;
    }
    bool ReadSigned16(std::int16_t& result) noexcept {
        std::uint32_t bits=0u;
        if(!ReadUnsigned(16u,bits))return false;
        const auto signed32=bits>=0x8000u?static_cast<std::int32_t>(bits)-65536:
                                           static_cast<std::int32_t>(bits);
        result=static_cast<std::int16_t>(signed32);
        return true;
    }
    bool ReadFloat32(float& result) noexcept {
        static_assert(sizeof(float)==sizeof(std::uint32_t),"original f32");
        std::uint32_t bits=0u;
        if(!ReadUnsigned(32u,bits))return false;
        std::memcpy(&result,&bits,sizeof(bits));
        return true;
    }
};
// Original callbacks return void, one CDECL bf_read* argument. Host
// callbacks likewise cannot supply a fake retail success/failure flag.
using CallbackFn=void (*)(void*,PayloadReader&) noexcept;
struct Callback final {
    void* context=nullptr;
    CallbackFn fn=nullptr;
};
struct Slot final {
    bool registered=false;
    bool hasCallbackDescriptor=false;
    std::string name;
    std::vector<Callback> callbacks;
};
class Registry final {
    std::array<Slot,kMaxIds> slots_{};
public:
    // Dynamic registry association supplied by the host. A fixed
    // numeric DDDecisionMade ID is NOT established by the original.
    bool Bind(std::uint32_t id,const char* name,
              bool callbackDescriptor=true) {
        if(id>=kMaxIds || !name || !*name)return false;
        std::size_t len=0u;
        for(;len<127u && name[len];++len) {
            if(static_cast<unsigned char>(name[len])<0x21u ||
               static_cast<unsigned char>(name[len])>0x7eu)return false;
        }
        if(len==0u || len>=127u)return false;
        for(std::size_t i=0u;i<slots_.size();++i)
            if(i!=id && slots_[i].registered && slots_[i].name==name)
                return false;
        auto& dst=slots_[id];
        if(dst.registered)return false;
        try {dst.name.assign(name,len);}
        catch(...) {return false;}
        dst.registered=true;
        dst.hasCallbackDescriptor=callbackDescriptor;
        return true;
    }
    bool Hook(std::uint32_t id,Callback cb) {
        if(id>=kMaxIds || !cb.fn)return false;
        auto& dst=slots_[id];
        if(!dst.registered || !dst.hasCallbackDescriptor ||
           dst.callbacks.size()>=kMaxHostCallbacksPerId)return false;
        try {dst.callbacks.push_back(cb);return true;}
        catch(...) {return false;}
    }
    const Slot* Find(std::uint32_t id) const noexcept {
        if(id>=kMaxIds || !slots_[id].registered)return nullptr;
        return &slots_[id];
    }
};
struct Outcome final {
    std::uint32_t messageId=0u;
    std::size_t payloadBits=0u;
    std::size_t callbacksInvoked=0u;
};

// Model SVC ReadFromBuffer followed by Process, the client-state
// handler, and game DLL callback dispatch. The original engine advances
// its enclosing reader BEFORE dispatching a retained bf_read snapshot.
// Unknown registered IDs still consume valid frames; malformed frames
// cannot alter the outer cursor. Known descriptors with ZERO callbacks
// return true in the original (they pass the callback count test).
// Every callback receives a NEW reader seeded at the payload start.
inline bool TryProcess(const std::vector<std::uint8_t>& networkBytes,
                       std::size_t availableBits,std::size_t& networkCursor,
                       const Registry& registry,Outcome& result) {
    frame::Frame message{};
    std::size_t after=0u;
    if(!frame::TryReadAt(networkBytes,networkCursor,availableBits,
                         message,after))return false;
    networkCursor=after;
    const auto* entry=registry.Find(message.messageId);
    if(!entry || !entry->hasCallbackDescriptor)return false;
    Outcome candidate{};
    candidate.messageId=message.messageId;
    candidate.payloadBits=message.payloadBits;
    for(const auto& cb:entry->callbacks) {
        PayloadReader clone(message.payload.data(),message.payloadBits);
        cb.fn(cb.context,clone);
        ++candidate.callbacksInvoked;
    }
    result=candidate;
    return true;
}
inline constexpr bool CanPublishRetailNetworking() noexcept {return false;}
static_assert(kSourceBfReadCopyBytes==6u*sizeof(std::uint32_t));
static_assert(kSourceRegistryEntryBytes==24u && kMaxIds==(1u<<frame::kIdBits));
static_assert(!CanPublishRetailNetworking());
} // namespace
