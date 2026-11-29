#pragma once
// Phase1804: two exact original SiN Episodes PE32 DLLs contain
// identical ordered 39 user-message registration calls, all authenticated.
// Sequence index is NOT a proven original runtime numeric message ID.
#include "sin_compat/original_dddecisionmade_paired_registration_phase1803.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <utility>
namespace sin_compat::original_paired_usermessage_manifest_phase1804 {
namespace reg=original_dddecisionmade_paired_registration_phase1803;
inline constexpr std::uint32_t kServerOriginalRegistrationFunctionVA=0x222CFC20u;
inline constexpr std::uint32_t kClientOriginalRegistrationFunctionVA=0x2420F670u;
inline constexpr std::size_t kOriginalFunctionBytes=703u;
inline constexpr std::size_t kOriginalCallBytes=18u;
inline constexpr std::size_t kCount=39u;
inline constexpr std::size_t kDDIndex=35u;
struct Declaration final {
    const char* name;
    std::int32_t declaredLength;
};
// Authenticated names and lengths from both original DLLs. The
// native 2006 methods are called in exactly this order, with
// a single alternate PUSH argument order at index 20 (ArenaMode).
inline constexpr std::array<Declaration,kCount> kDeclarations{{
    {"Train",1},
    {"HudText",-1},
    {"SayText",-1},
    {"TextMsg",-1},
    {"HudMsg",-1},
    {"ResetHUD",1},
    {"GameTitle",0},
    {"ItemPickup",-1},
    {"ShowMenu",-1},
    {"Shake",13},
    {"Fade",10},
    {"VGUIMenu",-1},
    {"Damage",18},
    {"VoiceMask",9},
    {"RequestState",0},
    {"CloseCaption",6},
    {"HintText",-1},
    {"SquadMemberDied",0},
    {"AmmoDenied",2},
    {"AmmoPickup",4},
    {"ArenaMode",1},
    {"ArenaUpdate",12},
    {"DynamicDecision",2},
    {"CreditsMsg",1},
    {"HUDCamera",2},
    {"NewGameInfo",-1},
    {"Cheating",1},
    {"StaticStat",-1},
    {"DynamicStat",-1},
    {"GamePlayVarValue",6},
    {"Progression",4},
    {"DDInfo",-1},
    {"DDAdvisorScores",-1},
    {"DDAdvisorChannels",-1},
    {"DDAdvisorsUpdate",-1},
    {"DDDecisionMade",-1},
    {"DDDecisionsPerf",-1},
    {"DDSuccessModifiers",-1},
    {"PoliceRadioMessage",-1}

}};

// Create an EMPTY host-owned pair with an explicitly chosen starting
// dynamic ID. This is a deterministic TEST FIXTURE, not an assertion
// that original engine registration begins at ID zero or any offset.
// Stage and commit only when all 78 binds succeed.
inline bool TryInstallHostPair(std::uint32_t firstHostId,
                               reg::NamedRegistry& server,
                               reg::NamedRegistry& client) {
    if(firstHostId>reg::kMaxWireIds-kCount)return false;
    try {
        reg::NamedRegistry proposedServer{};
        reg::NamedRegistry proposedClient{};
        for(std::size_t i=0u;i<kCount;++i) {
            const auto& original=kDeclarations[i];
            const auto id=firstHostId+static_cast<std::uint32_t>(i);
            if(!proposedServer.TryBind(id,original.name,
                                       original.declaredLength) ||
               !proposedClient.TryBind(id,original.name,
                                       original.declaredLength))return false;
        }
        server=std::move(proposedServer);
        client=std::move(proposedClient);
        return true;
    } catch(...) {return false;}
}
inline bool HostPairMatches(const reg::NamedRegistry& server,
                             const reg::NamedRegistry& client,
                             std::uint32_t firstHostId) noexcept {
    if(firstHostId>reg::kMaxWireIds-kCount)return false;
    for(std::size_t i=0u;i<kCount;++i) {
        const auto id=firstHostId+static_cast<std::uint32_t>(i);
        const auto* s=server.FindById(id);
        const auto* c=client.FindById(id);
        if(!s || !c || s->name!=kDeclarations[i].name ||
           c->name!=kDeclarations[i].name ||
           s->declaredLength!=kDeclarations[i].declaredLength ||
           c->declaredLength!=kDeclarations[i].declaredLength)return false;
    }
    return true;
}
inline constexpr bool CanPublishRetailNetworking() noexcept {return false;}
static_assert(kCount==39u && kDDIndex==35u);
static_assert(kDeclarations[kDDIndex].declaredLength==-1);
static_assert(kOriginalCallBytes*kCount+1u==kOriginalFunctionBytes);
static_assert(!CanPublishRetailNetworking());
} // namespace
