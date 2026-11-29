#pragma once
// Phase1800: original server.dll 0x221E86D0/0x221E8720
// UserMessageBegin/End source ABI, hosted as entirely synthetic hooks.
// This models ONLY name->id->engine begin->writer->engine end.
// The vtable at +0xAC/+0xB0 belongs to the original 2006 engine,
// which is NOT linked or run here. No transport header is fabricated.
#include "sin_compat/original_dddecisionmade_wire_bits_phase1799.hpp"
#include <cstddef>
#include <cstdint>
#include <limits>

namespace sin_compat::original_dddecisionmade_message_boundary_phase1800 {
namespace wire=original_dddecisionmade_wire_bits_phase1799;
inline constexpr std::uint32_t kBeginVA=0x221E86D0u;
inline constexpr std::uint32_t kEndVA=0x221E8720u;
inline constexpr std::uint32_t kSourceNameLookupVA=0x22022710u;
inline constexpr std::uint32_t kSourceClientDispatchWrapperVA=0x240FDCD0u;
inline constexpr std::uint32_t kSourceServerRegistryGlobal=0x224DB198u;
inline constexpr std::uint32_t kSourceServerEngineGlobal=0x22572198u;
inline constexpr std::uint32_t kSourceServerActiveWriterGlobal=0x225721F8u;
inline constexpr std::uint32_t kSourceEngineBeginVtableOffset=0xACu;
inline constexpr std::uint32_t kSourceEngineEndVtableOffset=0xB0u;
inline constexpr std::uint32_t kSourceClientRegistryGlobal=0x243010A8u;
inline constexpr char kSourceDDMessageName[]="DDDecisionMade";

// Pointer-shaped labels in the original x86 executable become INERT
// host tokens. A host failure gate is not proof of a retail guard.
struct Hooks final {
    void* nameRegistry=nullptr;
    void* engine=nullptr;
    std::int32_t (*lookup)(void*,const char*) noexcept=nullptr;
    std::uint32_t (*begin)(void*,std::uint32_t,std::int32_t) noexcept=nullptr;
    bool (*writePayload)(void*,std::uint32_t,
                         const std::uint8_t*,std::size_t) noexcept=nullptr;
    void (*end)(void*) noexcept=nullptr;
};
struct State final {
    std::uint32_t activeWriter=0u;
    std::uint32_t recipient=0u;
    std::int32_t lastMessageId=-1;
    std::size_t payloadBits=0u;
    std::size_t emittedMessages=0u;
    bool IsActive() const noexcept {return activeWriter!=0u;}
};
inline bool HooksComplete(const Hooks& h) noexcept {
    return h.nameRegistry && h.engine && h.lookup &&
           h.begin && h.writePayload && h.end;
}
inline bool ValidName(const char* name) noexcept {
    if(!name)return false;
    std::size_t i=0u;
    for(;i<128u && name[i]!='\0';++i) {
        const auto c=static_cast<unsigned char>(name[i]);
        if(c<0x21u || c>0x7Eu)return false;
    }
    return i>0u && i<128u;
}

// Original Begin proceeds into engine +0xAC even when name lookup
// returns -1, after emitting a warning. This host safety gate refuses
// absent message names instead; it does not guess the engine's behavior.
inline bool TryBegin(const Hooks& h,std::uint32_t recipient,
                     const char* messageName,State& state) noexcept {
    if(!HooksComplete(h)||!recipient || !ValidName(messageName) ||
       state.IsActive())return false;
    const auto id=h.lookup(h.nameRegistry,messageName);
    if(id<0)return false;
    const auto writer=h.begin(h.engine,recipient,id);
    if(writer==0u)return false;
    state.activeWriter=writer;
    state.recipient=recipient;
    state.lastMessageId=id;
    state.payloadBits=0u;
    return true;
}
inline bool TryWrite(const Hooks& h,const wire::Message& message,
                     State& state) noexcept {
    if(!HooksComplete(h)||!state.IsActive())return false;
    wire::Payload payload{};
    if(!wire::TryEncode(message,payload) ||
       state.payloadBits>std::numeric_limits<std::size_t>::max()-payload.bits)
        return false;
    if(!h.writePayload(h.engine,state.activeWriter,
                       payload.storage.data(),payload.bits))return false;
    state.payloadBits+=payload.bits;
    return true;
}
inline bool TryEnd(const Hooks& h,State& state) noexcept {
    if(!HooksComplete(h)||!state.IsActive() ||
       state.emittedMessages==std::numeric_limits<std::size_t>::max())
        return false;
    // Original calls engine vtable +0xB0 then zeroes the global current
    // bf_write* pointer. The host tracks only its own opaque token.
    h.end(h.engine);
    state.activeWriter=0u;
    state.recipient=0u;
    ++state.emittedMessages;
    return true;
}
inline constexpr bool CanPublishRetailNetworking() noexcept {return false;}
static_assert(kSourceEngineBeginVtableOffset==0xACu &&
              kSourceEngineEndVtableOffset==0xB0u);
static_assert(!CanPublishRetailNetworking());
} // namespace
