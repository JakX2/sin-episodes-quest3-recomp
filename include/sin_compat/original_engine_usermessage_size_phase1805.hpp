#pragma once
// Phase1805: original SiN 2006 PE32 engine.dll UserMessageEnd validation
// asks original server.dll ServerGameDLL003 vtable +0x70 for its
// registered name and signed declared byte count. Host-owned only.
// This is NOT a real 32-bit vtable call or a Source netchannel.
#include "sin_compat/original_paired_usermessage_manifest_phase1804.hpp"
#include "sin_compat/original_engine_usermessage_frame_phase1801.hpp"
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <string>
#include <utility>
#include <vector>

namespace sin_compat::original_engine_usermessage_size_phase1805 {
namespace manifest=original_paired_usermessage_manifest_phase1804;
namespace registration=original_dddecisionmade_paired_registration_phase1803;
namespace svc=original_engine_usermessage_frame_phase1801;

inline constexpr std::uint32_t kEngineSizeCheckVA=0x2016A8C0u;
inline constexpr std::uint32_t kEngineServerInterfaceLoaderVA=0x2015E04Du;
inline constexpr std::uint32_t kEngineServerInterfaceGlobalVA=0x203E4484u;
inline constexpr std::uint32_t kServerGetMessageInfoVA=0x221E7C80u;
inline constexpr std::uint32_t kServerGetMessageInfoVtableOffset=0x70u;
inline constexpr std::uint32_t kServerInterfaceVtableVA=0x22442EFCu;
inline constexpr std::uint32_t kServerGetNameVA=0x220224C0u;
inline constexpr std::uint32_t kServerGetLengthVA=0x22022760u;
inline constexpr std::uint32_t kServerValidIdVA=0x220227A0u;
inline constexpr std::int32_t kVariableLength=-1;
inline constexpr std::size_t kNameBufferBytes=256u;
inline constexpr std::size_t kVariableMaxBytes=255u;
inline constexpr std::size_t kMessageHeaderBits=24u;

// This is a safe host wrapper around original source GetUserMessageInfo.
// Original code can warn on an invalid index then continue; this
// model instead refuses it without touching output arguments.
struct MessageInfo final {
    std::uint32_t id=0u;
    std::int32_t declaredBytes=0;
    std::string name;
};
inline bool TryQueryServer(const registration::NamedRegistry& server,
                           std::uint32_t id,MessageInfo& output) {
    const auto* entry=server.FindById(id);
    if(!entry || entry->name.size()>=kNameBufferBytes)return false;
    try {
        MessageInfo candidate{};
        candidate.id=id;
        candidate.name=entry->name;
        candidate.declaredBytes=entry->declaredLength;
        output=std::move(candidate);
        return true;
    } catch(...) {return false;}
}

// Engine 0x2016A8C0 uses (payloadBits+7)>>3. For length==-1,
// <=255 bytes is allowed. For a fixed declared length, it compares
// the ROUNDED byte length for equality. It does NOT compare the
// exact source payload bit count to fixedSize*8. Invalid or absent
// message IDs are rejected in this safe host counterpart.
//
// Return value is the accepted payload byte count; original
// engine returns -1 on failure. The original source wrapper
// does NOT guarantee atomically staged writes on error.
inline std::int32_t CheckEndBytes(const registration::NamedRegistry& server,
                                  std::uint32_t messageId,
                                  std::size_t payloadBits) noexcept {
    if(payloadBits>static_cast<std::size_t>(std::numeric_limits<std::int32_t>::max())-7u)
        return -1;
    const auto* entry=server.FindById(messageId);
    if(!entry)return -1;
    const auto bytes=(payloadBits+7u)/8u;
    if(bytes>static_cast<std::size_t>(std::numeric_limits<std::int32_t>::max()))
        return -1;
    if(entry->declaredLength==kVariableLength) {
        return bytes<=kVariableMaxBytes?static_cast<std::int32_t>(bytes):-1;
    }
    return entry->declaredLength>=0 &&
           bytes==static_cast<std::size_t>(entry->declaredLength)?
           static_cast<std::int32_t>(bytes):-1;
}

// Exact original engine frame construction after the length check,
// without a synthetic UDP packet or any event delivery. Supports
// non-byte-aligned payloads and preserves original scalar payload
// bits; masks unused upper bits of the final byte defensively.
inline bool TryFinalize(const registration::NamedRegistry& server,
                        std::uint32_t messageId,
                        const std::uint8_t* payload,
                        std::size_t payloadBits,
                        svc::Frame& result) {
    if(CheckEndBytes(server,messageId,payloadBits)<0 ||
       payloadBits>svc::kMaxPayloadBits ||
       (payloadBits!=0u && payload==nullptr))return false;
    try {
        svc::Frame candidate{};
        candidate.messageId=messageId;
        candidate.payloadBits=payloadBits;
        const auto bytes=(payloadBits+7u)/8u;
        if(bytes!=0u)
            candidate.payload.assign(payload,payload+bytes);
        if(payloadBits%8u!=0u && !candidate.payload.empty())
            candidate.payload.back()&=
                static_cast<std::uint8_t>((1u<<(payloadBits%8u))-1u);
        if(!svc::Valid(candidate))return false;
        result=std::move(candidate);
        return true;
    } catch(...) {return false;}
}
inline constexpr bool CanPublishRetailNetworking() noexcept {return false;}
static_assert(kServerGetMessageInfoVtableOffset==0x70u);
static_assert(kVariableLength==-1 && kVariableMaxBytes==255u);
static_assert(kMessageHeaderBits==svc::kHeaderBits);
static_assert(!CanPublishRetailNetworking());
} // namespace
