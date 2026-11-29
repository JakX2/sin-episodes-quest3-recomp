#pragma once
// Phase1791: original 2006 PE32 client.dll 211 static RecvTable constructor
// identities in EXACT original VClient011.slot5 class-list ordinal order,
// followed by twenty independently enumerated auxiliary table source VAs.
// Authenticated unchanged original client.dll SHA-256:
// 6535f13e3c5d8f0205b5d198a3124d3b99971404de30c3fdacaf0f8728e1841d
// Full canonical comma-separated manifest SHA-256 (with final LF):
// 1bb6abd724e80af96a5df03d537e018b75224974f9bf6357b80d609a54051512
// Source constructor calls=214; distinct original RecvTables=211;
// source static RecvProp slots=1110. These are names/VA LABELS, not
// original PE32 pointers or executable/network-ready RecvTables.
#include "sin_compat/original_client_native32_recvtable_manifest.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace sin_compat::original_client_static_table_names_phase1791 {
namespace source=original_client_native32_recvtable_manifest;
struct Entry final {
    std::uint32_t originalTableVA=0u;
    std::string_view name{};
    std::uint8_t propertyCount=0u;
    std::uint32_t originalPropArrayVA=0u;
};
inline constexpr std::array<Entry,source::kStaticTables> kOriginalTables{{
    {0x2437f720u,"DT_WeaponMelee",1u,0x2437f504u}, // 0
    {0x2437f6e8u,"DT_WeaponNPCPistol",1u,0x2437f454u}, // 1
    {0x2437f6b0u,"DT_WeaponChaingun",1u,0x2437f3a4u}, // 2
    {0x2437f678u,"DT_WeaponGrenade",1u,0x2437f2f4u}, // 3
    {0x2437f640u,"DT_WeaponRocketLauncher",1u,0x2437f244u}, // 4
    {0x2437f608u,"DT_WeaponScatterGun",1u,0x2437f194u}, // 5
    {0x2437f5d0u,"DT_WeaponSniperRifle",1u,0x2437f0e4u}, // 6
    {0x2437f598u,"DT_WeaponAssaultRifle",1u,0x2437f034u}, // 7
    {0x2437f560u,"DT_WeaponMagnum",1u,0x2437ef84u}, // 8
    {0x2437eef0u,"DT_QuadShockwave",2u,0x2437ee74u}, // 9
    {0x2437ee20u,"DT_WeaponCrowbar",1u,0x2437e99cu}, // 10
    {0x2437ede8u,"DT_Weapon_SLAM",1u,0x2437e8ecu}, // 11
    {0x2437edb0u,"DT_WeaponCrossbow",1u,0x2437e83cu}, // 12
    {0x2437ed78u,"DT_Weapon357",1u,0x2437e78cu}, // 13
    {0x2437ed40u,"DT_WeaponSMG1",1u,0x2437e6dcu}, // 14
    {0x2437ed08u,"DT_WeaponShotgun",1u,0x2437e62cu}, // 15
    {0x2437ecd0u,"DT_WeaponPistol",1u,0x2437e57cu}, // 16
    {0x2437ec98u,"DT_WeaponRPG",1u,0x2437e4ccu}, // 17
    {0x2437ec60u,"DT_WeaponFrag",1u,0x2437e41cu}, // 18
    {0x2437ec28u,"DT_WeaponAR2",1u,0x2437e36cu}, // 19
    {0x2437ebf0u,"DT_WeaponCitizenSuitcase",1u,0x2437e2bcu}, // 20
    {0x2437ebb8u,"DT_WeaponCitizenPackage",1u,0x2437e20cu}, // 21
    {0x2437eb80u,"DT_WeaponSMG",1u,0x2437e15cu}, // 22
    {0x2437eb48u,"DT_WeaponCubemap",1u,0x2437e0acu}, // 23
    {0x2437eb10u,"DT_WeaponGaussGun",1u,0x2437dffcu}, // 24
    {0x2437ead8u,"DT_WeaponAnnabelle",1u,0x2437df4cu}, // 25
    {0x2437eaa0u,"DT_Flaregun",1u,0x2437de9cu}, // 26
    {0x2437ea68u,"DT_WeaponBugBait",1u,0x2437ddecu}, // 27
    {0x2437ea30u,"DT_WeaponBinoculars",1u,0x2437dd3cu}, // 28
    {0x2437e9f8u,"DT_WeaponCycler",1u,0x2437dc8cu}, // 29
    {0x2437dc04u,"DT_WaterBullet",1u,0x2437dbc4u}, // 30
    {0x2437db64u,"DT_PropSinVehicle",2u,0x2437d9fcu}, // 31
    {0x2437d9a4u,"DT_PropVehiclePrisonerPod",2u,0x2437d8d4u}, // 32
    {0x2437d878u,"DT_PropCrane",3u,0x2437d76cu}, // 33
    {0x2437d714u,"DT_PropCannon",2u,0x2437d644u}, // 34
    {0x2437d5ecu,"DT_PropAirboat",6u,0x2437d20cu}, // 35
    {0x2437d1a8u,"DT_TEConcussiveExplosion",5u,0x2437d02cu}, // 36
    {0x2437cfd4u,"DT_ScriptIntro",17u,0x2437cbd4u}, // 37
    {0x2437cb80u,"DT_RotorWashEmitter",2u,0x2437caecu}, // 38
    {0x2437ca94u,"DT_CPropPhone",1u,0x2437ca54u}, // 39
    {0x2437c9fcu,"DT_CPropKeypad",3u,0x2437c944u}, // 40
    {0x2437c8ecu,"DT_PlasmaBeamNode",3u,0x2437c81cu}, // 41
    {0x2437c7c4u,"DT_NPC_Manhack",5u,0x2437c624u}, // 42
    {0x2437c5d0u,"DT_NPC_Hydra",35u,0x2437bd94u}, // 43
    {0x2437bd3cu,"DT_NPC_Hologram",3u,0x2437bc84u}, // 44
    {0x2437bc2cu,"DT_NPC_GruntBase",3u,0x2437bb74u}, // 45
    {0x2437bb1cu,"DT_NPC_EliteGrunt",1u,0x2437badcu}, // 46
    {0x2437ba84u,"DTKeypad",3u,0x2437b9ccu}, // 47
    {0x2437b978u,"DT_InfoTeleporterCountdown",5u,0x2437b80cu}, // 48
    {0x2437b450u,"DT_MortarShell",4u,0x2437b35cu}, // 49
    {0x2437b304u,"DT_ExtinguisherJet",5u,0x2437b1bcu}, // 50
    {0x2437b164u,"DT_EnvStarfield",3u,0x2437b004u}, // 51
    {0x2437afacu,"DT_EnvHeadcrabCanister",3u,0x2437aef4u}, // 52
    {0x2437aea0u,"DT_Corpse",2u,0x2437ae24u}, // 53
    {0x2437add0u,"DT_CitadelEnergyCore",6u,0x2437ac64u}, // 54
    {0x2437abe8u,"DT_HL2_Player",6u,0x2437aa4cu}, // 55
    {0x2437abb8u,"DT_PlayerHand",1u,0x2437a9ccu}, // 56
    {0x2437a974u,"DT_BaseHLBludgeonWeapon",1u,0x2437a8d4u}, // 57
    {0x2437a944u,"DT_HLSelectFireMachineGun",1u,0x2437a854u}, // 58
    {0x2437a914u,"DT_HLMachineGun",1u,0x2437a7d4u}, // 59
    {0x2437a770u,"DT_BaseHelicopter",2u,0x2437a6f4u}, // 60
    {0x2437a69cu,"DT_AssassinSmoke",1u,0x2437a65cu}, // 61
    {0x2437a608u,"DT_AR2Explosion",2u,0x2437a584u}, // 62
    {0x2437a52cu,"DT_TEAntlionDust",3u,0x2437a424u}, // 63
    {0x2437a3ccu,"DT_SE1Proxy",2u,0x24379b34u}, // 64
    {0x24379044u,"DT_BaseHLCombatWeapon",1u,0x243793fcu}, // 65
    {0x243763a4u,"DT_HandleTest",3u,0x243762ecu}, // 66
    {0x24376190u,"DT_SpriteTrail",10u,0x24375e8cu}, // 67
    {0x24375e24u,"DT_Sprite",11u,0x24375b6cu}, // 68
    {0x24375070u,"DT_Ragdoll_Attached",5u,0x24374c7cu}, // 69
    {0x24375040u,"DT_Ragdoll",11u,0x243749a4u}, // 70
    {0x24362084u,"DT_GameRulesProxy",0u,0x24362120u}, // 71
    {0x24361950u,"DT_InfoLadderDismount",1u,0x2436188cu}, // 72
    {0x24361918u,"DT_FuncLadder",5u,0x2436171cu}, // 73
    {0x2436107cu,"DT_DetailController",2u,0x243610d4u}, // 74
    {0x2433f3fcu,"DT_World",9u,0x2433f454u}, // 75
    {0x2433f3bcu,"DT_WaterLODControl",3u,0x2433f304u}, // 76
    {0x2433f2b0u,"DT_VGuiScreen",7u,0x2433f0dcu}, // 77
    {0x2433f07cu,"DT_PropJeep",2u,0x2433eeccu}, // 78
    {0x2433ed10u,"DT_ProxyToggle",2u,0x2433ee0cu}, // 79
    {0x2433ecc4u,"DT_Tesla",3u,0x2433ec0cu}, // 80
    {0x2433eba4u,"DT_Team",5u,0x2433ea74u}, // 81
    {0x2433ea20u,"DT_TEBeamFollow",2u,0x2433e93cu}, // 82
    {0x2433e8e8u,"DT_Sun",4u,0x2433e7f4u}, // 83
    {0x2433e754u,"DT_SpotlightEnd",3u,0x2433e69cu}, // 84
    {0x2433e490u,"DT_ShadowControl",4u,0x2433e39cu}, // 85
    {0x2433d9fcu,"DT_RopeKeyframe",17u,0x2433df5cu}, // 86
    {0x2433d87cu,"DT_RagdollManager",1u,0x2433d83cu}, // 87
    {0x2433d7e4u,"DT_PhysicsPropMultiplayer",3u,0x2433d69cu}, // 88
    {0x2433d7b4u,"DT_PhysBoxMultiplayer",3u,0x2433d5a4u}, // 89
    {0x2433d784u,"DT_BasePropDoor",1u,0x2433d524u}, // 90
    {0x2433d754u,"DT_DynamicProp",2u,0x2433d46cu}, // 91
    {0x2433d410u,"DT_PointCamera",10u,0x2433d1b4u}, // 92
    {0x2433cf6cu,"DT_PlayerResource",7u,0x2433cfc4u}, // 93
    {0x2433cf50u,"DT_Plasma",8u,0x2433cd6cu}, // 94
    {0x2433cb8cu,"DT_PhysMagnet",1u,0x2433cb4cu}, // 95
    {0x2433ca68u,"DT_PhysicsProp",2u,0x2433c9ecu}, // 96
    {0x2433c998u,"DT_PhysBox",2u,0x2433c91cu}, // 97
    {0x2433c8b8u,"DT_MaterialModifyControl",4u,0x2433c7c4u}, // 98
    {0x2433c76cu,"DT_LightGlow",11u,0x2433c4d4u}, // 99
    {0x2433c454u,"DT_FuncTrackTrain",1u,0x2433c414u}, // 100
    {0x2433c3c0u,"DT_FuncSmokeVolume",12u,0x2433c0ecu}, // 101
    {0x2433c094u,"DT_FuncOccluder",3u,0x2433bfdcu}, // 102
    {0x2433bf84u,"DT_FuncMonitor",1u,0x2433bf44u}, // 103
    {0x2433beecu,"DT_Func_LOD",2u,0x2433bdccu}, // 104
    {0x2433bd78u,"DT_TEDust",4u,0x2433bc24u}, // 105
    {0x2433bd18u,"DT_Func_Dust",11u,0x2433b94cu}, // 106
    {0x2433b8e8u,"DT_FuncConveyor",2u,0x2433b86cu}, // 107
    {0x2433b80cu,"DT_BreakableSurface",10u,0x2433b574u}, // 108
    {0x2433b51cu,"DT_FuncAreaPortalWindow",5u,0x2433b3ecu}, // 109
    {0x2433b394u,"DT_EntityFlame",5u,0x2433b1d4u}, // 110
    {0x2433b364u,"DT_FireSmoke",6u,0x2433b02cu}, // 111
    {0x2433afd8u,"DT_EnvScreenOverlay",8u,0x2433adf4u}, // 112
    {0x2433ada0u,"DT_EnvParticleScript",2u,0x2433ad24u}, // 113
    {0x2433acd0u,"DT_EntityParticleTrail",4u,0x2433abdcu}, // 114
    {0x2433ab84u,"DT_EntityDissolve",9u,0x2433a94cu}, // 115
    {0x2433a8f8u,"DT_DynamicLight",8u,0x2433a714u}, // 116
    {0x2433a6c0u,"DT_BreakableProp",4u,0x2433a5ccu}, // 117
    {0x24338ebcu,"DT_BasePlayer",15u,0x24338fa4u}, // 118
    {0x24338a24u,"DT_BaseFlex",7u,0x24338ae4u}, // 119
    {0x24337974u,"DT_BaseEntity",24u,0x24337cacu}, // 120
    {0x24337760u,"DT_BaseDoor",2u,0x243376e4u}, // 121
    {0x2433768cu,"DT_BaseCombatCharacter",3u,0x243375bcu}, // 122
    {0x243374acu,"DT_BaseAnimatingOverlay",2u,0x2433730cu}, // 123
    {0x2433641cu,"DT_BoneFollower",3u,0x24336a24u}, // 124
    {0x243362a8u,"DT_BaseAnimating",18u,0x243365acu}, // 125
    {0x2433624cu,"DT_InfoLightingRelative",2u,0x24336474u}, // 126
    {0x24336184u,"DT_AI_BaseNPC",7u,0x24335fdcu}, // 127
    {0x2432d13cu,"DT_Beam",26u,0x2432caecu}, // 128
    {0x2432c9bcu,"DT_BaseViewModel",16u,0x2432c5dcu}, // 129
    {0x2432c460u,"DT_BaseParticleEntity",1u,0x2432c3ecu}, // 130
    {0x2432c390u,"DT_BaseGrenade",8u,0x2432c1acu}, // 131
    {0x2432b994u,"DT_BaseCombatWeapon",7u,0x2432b79cu}, // 132
    {0x2432b130u,"DT_TestTraceline",6u,0x2432afc4u}, // 133
    {0x2432af70u,"DT_TEWorldDecal",3u,0x2432ae7cu}, // 134
    {0x2432ae24u,"DT_TESpriteSpray",8u,0x2432abecu}, // 135
    {0x2432ab94u,"DT_TESprite",5u,0x2432aa24u}, // 136
    {0x2432a9d0u,"DT_TESparks",4u,0x2432a894u}, // 137
    {0x2432a83cu,"DT_TESmoke",5u,0x2432a6ccu}, // 138
    {0x2432a678u,"DT_TEShowLine",2u,0x2432a5bcu}, // 139
    {0x2432a568u,"DT_TEProjectedDecal",5u,0x2432a3ecu}, // 140
    {0x2432a398u,"DT_TEPlayerDecal",4u,0x2432a264u}, // 141
    {0x2432a20cu,"DT_TEPhysicsProp",8u,0x24329fd4u}, // 142
    {0x24329f80u,"DT_TEParticleSystem",4u,0x24329e8cu}, // 143
    {0x24329e34u,"DT_TEMuzzleFlash",5u,0x24329cbcu}, // 144
    {0x24329bd0u,"DT_TELargeFunnel",3u,0x24329adcu}, // 145
    {0x24329a84u,"DT_TEKillPlayerAttachments",2u,0x243299dcu}, // 146
    {0x24329984u,"DT_TEImpact",5u,0x2432980cu}, // 147
    {0x243297b4u,"DT_TEGlowSprite",6u,0x24329604u}, // 148
    {0x243295acu,"DT_TEShatterSurface",15u,0x243291acu}, // 149
    {0x24329154u,"DT_TEFootprintDecal",6u,0x24328f8cu}, // 150
    {0x24328f34u,"DT_TEFizz",5u,0x24328dccu}, // 151
    {0x24328d74u,"DT_TEExplosion",9u,0x24328aecu}, // 152
    {0x24328a94u,"DT_TEEnergySplash",3u,0x24328994u}, // 153
    {0x24328884u,"DT_TEEffectDispatch",2u,0x243288dcu}, // 154
    {0x243287d4u,"DT_TEDynamicLight",9u,0x24328564u}, // 155
    {0x24328510u,"DT_TEDecal",6u,0x24328354u}, // 156
    {0x243282fcu,"DT_TEBubbleTrail",7u,0x24328104u}, // 157
    {0x243280acu,"DT_TEBubbles",7u,0x24327eb4u}, // 158
    {0x24327e60u,"DT_TEBSPDecal",4u,0x24327d2cu}, // 159
    {0x24327cd4u,"DT_TEBreakModel",12u,0x24327994u}, // 160
    {0x24327940u,"DT_TEBloodStream",7u,0x24327744u}, // 161
    {0x243276ecu,"DT_TEBloodSprite",9u,0x2432746cu}, // 162
    {0x24327414u,"DT_TEBeamSpline",3u,0x2432726cu}, // 163
    {0x24327218u,"DT_TEBeamRingPoint",4u,0x243270acu}, // 164
    {0x24327054u,"DT_TEBeamRing",3u,0x24326f2cu}, // 165
    {0x24326ed4u,"DT_TEBeamPoints",3u,0x24326d9cu}, // 166
    {0x24326d44u,"DT_TEBeamLaser",3u,0x24326c1cu}, // 167
    {0x24326bc4u,"DT_TEBeamEnts",3u,0x24326a9cu}, // 168
    {0x24326a44u,"DT_TEBeamEntPoint",5u,0x2432688cu}, // 169
    {0x24326834u,"DT_BaseBeam",15u,0x243264acu}, // 170
    {0x24326454u,"DT_TEArmorRicochet",1u,0x24326374u}, // 171
    {0x243263f8u,"DT_TEMetalSparks",2u,0x243262bcu}, // 172
    {0x2432625cu,"DT_SteamJet",13u,0x24325f34u}, // 173
    {0x24325ee0u,"DT_SmokeStack",18u,0x24325aa4u}, // 174
    {0x24325a50u,"DT_ShockwaveTrail",19u,0x243254dcu}, // 175
    {0x24325a20u,"DT_FireTrail",3u,0x243253e4u}, // 176
    {0x243259f0u,"DT_SporeTrail",8u,0x243251c4u}, // 177
    {0x243259b4u,"DT_SporeExplosion",6u,0x2432501cu}, // 178
    {0x24325984u,"DT_RocketTrail",16u,0x24324c1cu}, // 179
    {0x24325954u,"DT_SmokeTrail",19u,0x24324764u}, // 180
    {0x243246c0u,"DT_PropVehicleDriveable",13u,0x24324334u}, // 181
    {0x243242dcu,"DT_ParticleSmokeGrenade",5u,0x243241acu}, // 182
    {0x24324158u,"DT_ParticleFire",2u,0x243240c4u}, // 183
    {0x2432406cu,"DT_MovieExplosion",1u,0x2432402cu}, // 184
    {0x24323fd4u,"DT_TEGaussExplosion",3u,0x24323ec4u}, // 185
    {0x24323e6cu,"DT_QuadraticBeam",5u,0x243237d4u}, // 186
    {0x24323e3cu,"DT_Embers",5u,0x24323664u}, // 187
    {0x24323e0cu,"DT_EnvWind",2u,0x243235acu}, // 188
    {0x24323c00u,"DT_Precipitation",4u,0x243231a4u}, // 189
    {0x24323110u,"DT_BaseTempEntity",0u,0x24323164u}, // 190
    {0x24323ddcu,"DT_EnvWindShared",11u,0x243232d4u}, // 191
    {0x2432b964u,"DT_LocalActiveWeaponData",4u,0x2432b4fcu}, // 192
    {0x2432b97cu,"DT_LocalWeaponData",5u,0x2432b62cu}, // 193
    {0x2432d124u,"DT_BeamPredictableId",2u,0x2432ca14u}, // 194
    {0x24336278u,"DT_ServerAnimationData",1u,0x2433652cu}, // 195
    {0x24337464u,"DT_Animationlayer",5u,0x2433719cu}, // 196
    {0x2433747cu,"DT_OverlayVars",1u,0x24337424u}, // 197
    {0x24337674u,"DT_BCCLocalPlayerExclusive",2u,0x24337504u}, // 198
    {0x24337944u,"DT_AnimTimeMustBeFirst",1u,0x24337a74u}, // 199
    {0x2433795cu,"DT_PredictableId",2u,0x24337af4u}, // 200
    {0x24338e5cu,"DT_PlayerState",1u,0x24338f24u}, // 201
    {0x24338e74u,"DT_Local",49u,0x2433936cu}, // 202
    {0x24338e8cu,"DT_LocalPlayerExclusive",27u,0x24339f2cu}, // 203
    {0x2433ece0u,"DT_ProxyToggle_ProxiedData",1u,0x2433ed8cu}, // 204
    {0x2435878cu,"DT_CollisionProperty",8u,0x24358584u}, // 205
    {0x24360f28u,"DT_EffectData",20u,0x24360a74u}, // 206
    {0x24361044u,"DT_EntityParticleTrailInfo",3u,0x24360f8cu}, // 207
    {0x24379860u,"DT_EnvHeadcrabCanisterShared",15u,0x243794b4u}, // 208
    {0x2437a398u,"DT_SE1GameRules",0u,0x24379af0u}, // 209
    {0x2437b7b4u,"DT_HL2Local",13u,0x2437b4a4u}, // 210
}};

constexpr bool SourceIdentityValid() noexcept {
    if(kOriginalTables.size()!=source::kStaticTables)return false;
    for(std::size_t i=0u;i<kOriginalTables.size();++i) {
        const auto& row=kOriginalTables[i];
        if(row.name.empty() || row.name.size()>127u ||
           row.propertyCount!=source::kCounts[i] ||
           row.originalTableVA<0x24300000u || row.originalTableVA>0x2438F320u ||
           row.originalPropArrayVA<0x24300000u ||
           row.originalPropArrayVA>0x2438F320u)return false;
        // Source name order is independently FNV-pinned below. Avoid
        // a quadratic constexpr uniqueness pass that exceeds typical
        // MSVC Win32 /constexpr:steps budgets; native tests assert unique
        // names and original VAs at runtime as well.
        if(i>=192u &&
           row.originalTableVA<=kOriginalTables[i-1u].originalTableVA)
            return false; // original 20 auxiliary objects are VA-sorted
    }
    return kOriginalTables[0].name=="DT_WeaponMelee" &&
           kOriginalTables[190].name=="DT_BaseTempEntity" &&
           kOriginalTables[196].name=="DT_Animationlayer" &&
           kOriginalTables[197].name=="DT_OverlayVars" &&
           kOriginalTables[210].name=="DT_HL2Local";
}
// FNV-1a on all 211 exact ASCII names in original class+aux order,
// with a newline separator after every name. This catches name and
// ordinal drift at compile time in O(total source name bytes).
constexpr std::uint64_t NameOrderFingerprint() noexcept {
    std::uint64_t h=14695981039346656037ull;
    for(const auto& row:kOriginalTables) {
        for(const auto ch:row.name) {
            h^=static_cast<std::uint8_t>(ch);
            h*=1099511628211ull;
        }
        h^=10u;
        h*=1099511628211ull;
    }
    return h;
}
static_assert(NameOrderFingerprint()==0x1c3e4831cbe19d5dull,
              "211 original source RecvTable names/order fingerprint drift");
inline constexpr bool CanPublishRetailNetworking() noexcept {return false;}
static_assert(SourceIdentityValid(), "211 original source table/name ordinal mismatch");
static_assert(!CanPublishRetailNetworking());
} // namespace sin_compat::original_client_static_table_names_phase1791
