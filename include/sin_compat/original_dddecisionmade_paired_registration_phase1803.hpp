#pragma once
// Phase1803: owner-original 2006 PE32 BOTH DLLs register DDDecisionMade
// as variable length (-1). No numeric message ID is hardcoded.
// These are host-owned source-shaped metadata, NEVER original pointers.
#include "sin_compat/original_dddecisionmade_wire_bits_phase1799.hpp"
#include "sin_compat/original_engine_usermessage_frame_phase1801.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>
#include <utility>
#include <vector>

namespace sin_compat::original_dddecisionmade_paired_registration_phase1803 {
namespace wire=original_dddecisionmade_wire_bits_phase1799;
namespace svc=original_engine_usermessage_frame_phase1801;
inline constexpr std::uint32_t kServerRegisterCallsite=0x222CFE96u;
inline constexpr std::uint32_t kClientRegisterCallsite=0x2420F8E6u;
inline constexpr std::uint32_t kServerRegisterVA=0x220229A0u;
inline constexpr std::uint32_t kClientRegisterVA=0x241D0280u;
inline constexpr std::uint32_t kServerRegistryGlobal=0x224DB198u;
inline constexpr std::uint32_t kClientRegistryGlobal=0x243010A8u;
inline constexpr std::uint32_t kServerMessageNameVA=0x2245CA7Cu;
inline constexpr std::uint32_t kClientMessageNameVA=0x242ADFACu;
inline constexpr std::int32_t kVariableLength=-1;
inline constexpr char kMessageName[]="DDDecisionMade";
inline constexpr std::size_t kNativeDescriptorBytes=28u;
inline constexpr std::size_t kNativeRegistrySlotBytes=24u;
inline constexpr std::size_t kMaxWireIds=256u;

// Shape verified from both original 181-byte x86 registration bodies:
// allocate 0x1C, save signed length at +0, name pointer at +4, clear
// five following DWORDs (+8 through +0x18). Tokens are inert DWORDs.
struct NativeDescriptorImage final {
    std::int32_t declaredLength=0;
    std::uint32_t nameToken=0;
    std::array<std::uint32_t,5u> cleared{};
};
struct NativeRegistrySlotImage final {
    std::array<std::uint32_t,5u> otherWords{};
    std::uint32_t descriptorToken=0;
};
static_assert(sizeof(NativeDescriptorImage)==kNativeDescriptorBytes);
static_assert(sizeof(NativeRegistrySlotImage)==kNativeRegistrySlotBytes);

struct Entry final {
    bool present=false;
    std::uint8_t id=0u;
    std::int32_t declaredLength=0;
    std::string name;
};
class NamedRegistry final {
    std::array<Entry,kMaxWireIds> entries_{};
public:
    // The host chooses each ID: original engine registration order
    // and retail numeric DDDecisionMade ID have NOT been established.
    // Reject duplicate name/id defensively; original retail warns on
    // duplicate name but still allocates a descriptor.
    bool TryBind(std::uint32_t id,const char* name,
                 std::int32_t declaredLength) {
        if(id>=kMaxWireIds || !name || !*name || entries_[id].present ||
           declaredLength<kVariableLength || declaredLength>255)return false;
        std::size_t length=0u;
        for(;length<127u && name[length];++length) {
            const unsigned c=static_cast<unsigned char>(name[length]);
            if(c<0x21u || c>0x7Eu)return false;
        }
        if(length==0u || length>=127u)return false;
        for(const auto& item:entries_)
            if(item.present && item.name==name)return false;
        try {
            Entry candidate{};
            candidate.name.assign(name,length);
            candidate.present=true;
            candidate.id=static_cast<std::uint8_t>(id);
            candidate.declaredLength=declaredLength;
            entries_[id]=std::move(candidate);
            return true;
        } catch(...) {return false;}
    }
    const Entry* FindById(std::uint32_t id) const noexcept {
        if(id>=kMaxWireIds || !entries_[id].present)return nullptr;
        return &entries_[id];
    }
    const Entry* FindByName(const char* name) const noexcept {
        if(!name)return nullptr;
        for(const auto& item:entries_)
            if(item.present && item.name==name)return &item;
        return nullptr;
    }
};

// A local compatibility check: both source message registries must
// advertise the same NAME and the original -1 variable-size sentinel,
// and the HOST must explicitly choose compatible IDs. This is not
// evidence that the game DLLs themselves negotiate IDs this way.
inline bool TryBuildDDFrame(const NamedRegistry& server,
                           const NamedRegistry& client,
                           const wire::Message& message,
                           svc::Frame& result) {
    const auto* serverEntry=server.FindByName(kMessageName);
    const auto* clientEntry=client.FindByName(kMessageName);
    if(!serverEntry || !clientEntry ||
       serverEntry->declaredLength!=kVariableLength ||
       clientEntry->declaredLength!=kVariableLength ||
       serverEntry->id!=clientEntry->id)return false;
    wire::Payload payload{};
    if(!wire::TryEncode(message,payload) ||
       (payload.bits!=wire::kControlBits &&
        payload.bits!=wire::kRecordBits))return false;
    try {
        svc::Frame candidate{};
        candidate.messageId=serverEntry->id;
        candidate.payloadBits=payload.bits;
        candidate.payload.assign(payload.storage.data(),
                                 payload.storage.data()+(payload.bits+7u)/8u);
        if(!svc::Valid(candidate))return false;
        result=std::move(candidate);
        return true;
    } catch(...) {return false;}
}
inline constexpr bool CanPublishRetailNetworking() noexcept {return false;}
static_assert(kVariableLength==-1);
static_assert(kNativeDescriptorBytes==7u*sizeof(std::uint32_t));
static_assert(!CanPublishRetailNetworking());
} // namespace
