// Portable fixture only: the map/campaign lifetime and type lookup below
// stand in for the full independent server. Rules are linked from the
// same compiled sin_magnum_core library as the independent Windows DLL.
#include "server_fixed_difficulty_service.h"
#include "sin_magnum_core.h"
#include <cmath>
#include <limits>
#include <map>
#include <cstring>
namespace abi=sin_port::fixed_service;
namespace core=sin_port::magnum_core;
namespace {
struct MapEntity {std::uint32_t generation=0;bool spawned=false,weapon_resync=false,magnum_uncertain=false;};
std::map<std::uint32_t,MapEntity> entities;
std::uint32_t epoch=0;
bool campaign=false,reading_engine_skill=false;
bool active_level(std::uint32_t e) noexcept{return e!=0&&e==epoch;}
MapEntity* find_magnum(abi::MapEntityRef r) noexcept{auto it=entities.find(r.index);return active_level(r.epoch)&&it!=entities.end()&&it->second.generation==r.generation&&it->second.spawned?&it->second:nullptr;}
core::AmmoAccess ammo_access{};
bool ammo_active=false;
const void* magnum_impact_target=nullptr;
core::Runtime runtime() noexcept{return {reading_engine_skill,ammo_access,ammo_active,magnum_impact_target};}
int SIN_FIXED_CALL combat_ammo(abi::MapEntityRef owner,const abi::AmmoRequest* input,
    const abi::AmmoHost* host,void* context,abi::AmmoReport* out) noexcept {
    return core::combat_ammo(runtime(),active_level(owner.epoch),owner,input,host,context,out);
}
int SIN_FIXED_CALL magnum_secondary(abi::MapEntityRef ref,const abi::MagnumSecondaryObservation* input,
    const abi::MagnumSecondaryHost* host,void* context,abi::MagnumSecondaryReport* out) noexcept {
    if(!out)return 0;
    auto* e=find_magnum(ref);
    return core::magnum_secondary(runtime(),{e,e?&e->magnum_uncertain:nullptr,e&&e->weapon_resync},ref,input,host,context,out);
}
int SIN_FIXED_CALL magnum_primary(abi::MapEntityRef ref,const core::PrimaryObservation* input,
        const core::PrimaryHost* host,void* context,core::PrimaryReport* out) noexcept {
    if(!out)return 0;
    auto* e=find_magnum(ref);
    const core::WeaponAccess weapon{e,e?&e->magnum_uncertain:nullptr,e&&e->weapon_resync};
    return core::magnum_primary(runtime(),weapon,ref,input,host,context,out);
}
const core::PrimaryApi magnum_primary_api{core::primary_version,sizeof(core::PrimaryApi),&magnum_primary};
const abi::CombatAmmoApi ammo_api{abi::ammo_version,sizeof(abi::CombatAmmoApi),&combat_ammo};
const abi::MagnumSecondaryApi magnum_secondary_api{abi::magnum_secondary_version,sizeof(abi::MagnumSecondaryApi),&magnum_secondary};
const abi::CombatDamageApi combat_api{abi::combat_version,sizeof(abi::CombatDamageApi),nullptr,nullptr,&core::common_health_stage};
const abi::Api campaign_api{1,sizeof(abi::Api),14,
    [](int) noexcept ->int{campaign=true;return 1;},
    []() noexcept ->int{campaign=false;return 1;},
    nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr};
const abi::MapEntityApi map_api{1,sizeof(abi::MapEntityApi),
    [](const char*) noexcept ->std::uint32_t{if(!campaign)return 0;epoch=1;entities.clear();return epoch;},
    [](std::uint32_t e) noexcept ->int{if(!active_level(e))return 0;epoch=0;entities.clear();return 1;},
    [](abi::MapEntityRef r,const char* name) noexcept ->int{if(!active_level(r.epoch)||std::strcmp(name,"weapon_magnum"))return 0;entities[r.index]={r.generation};return abi::MapApplied;},
    nullptr,
    [](abi::MapEntityRef r) noexcept ->int{auto it=entities.find(r.index);if(it==entities.end()||it->second.generation!=r.generation)return 0;it->second.spawned=true;return abi::MapApplied;},
    nullptr,nullptr,nullptr};
}
extern "C" const abi::Api* SiN_GetFixedDifficultyApi(std::uint32_t v,std::uint32_t s) noexcept{return v==1&&s==sizeof(abi::Api)?&campaign_api:nullptr;}
extern "C" const abi::MapEntityApi* SiN_GetMapEntityApi(std::uint32_t v,std::uint32_t s) noexcept{return v==1&&s==sizeof(abi::MapEntityApi)?&map_api:nullptr;}
extern "C" const abi::MagnumSecondaryApi* SiN_GetMagnumSecondaryApi(std::uint32_t v,std::uint32_t s) noexcept{return v==1&&s==sizeof(abi::MagnumSecondaryApi)?&magnum_secondary_api:nullptr;}
extern "C" const abi::CombatAmmoApi* SiN_GetCombatAmmoApi(std::uint32_t v,std::uint32_t s) noexcept{return v==1&&s==sizeof(abi::CombatAmmoApi)?&ammo_api:nullptr;}
extern "C" const abi::CombatDamageApi* SiN_GetCombatDamageApi(std::uint32_t v,std::uint32_t s) noexcept{return v==abi::combat_version&&s==sizeof(abi::CombatDamageApi)?&combat_api:nullptr;}

extern "C" const core::PrimaryApi* SiN_GetMagnumPrimaryApi(std::uint32_t v,std::uint32_t s) noexcept{return v==core::primary_version&&s==sizeof(core::PrimaryApi)?&magnum_primary_api:nullptr;}
