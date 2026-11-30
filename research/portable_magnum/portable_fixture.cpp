// Portable fixture only: the map/campaign lifetime and type lookup below
// stand in for the full independent server. Ammo and Magnum functions
// are extracted verbatim from the checked-out project source.
#include "server_fixed_difficulty_service.h"
#include "original_ammo_definitions.h"
#include <cmath>
#include <limits>
#include <map>
#include <cstring>
namespace abi=sin_port::fixed_service;
namespace {
struct MapEntity {std::uint32_t generation=0;bool spawned=false,weapon_resync=false,magnum_uncertain=false;};
std::map<std::uint32_t,MapEntity> entities;
std::uint32_t epoch=0;
bool campaign=false,reading_engine_skill=false;
bool active_level(std::uint32_t e) noexcept{return e!=0&&e==epoch;}
bool valid_launch_ref(abi::MapEntityRef r,std::uint32_t e) noexcept{return r.epoch==e&&r.index!=UINT32_MAX&&r.generation!=UINT32_MAX;}
bool finite_vector(const abi::NpcSpread& v) noexcept{return std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z);}
MapEntity* find_magnum(abi::MapEntityRef r) noexcept{auto it=entities.find(r.index);return active_level(r.epoch)&&it!=entities.end()&&it->second.generation==r.generation&&it->second.spawned?&it->second:nullptr;}
struct OutputScope{bool prior=reading_engine_skill;OutputScope() noexcept{reading_engine_skill=true;}~OutputScope(){reading_engine_skill=prior;}};
MapEntity* magnum_impact_target=nullptr;
struct MagnumImpactWindow{MapEntity* prior=magnum_impact_target;explicit MagnumImpactWindow(MapEntity* e) noexcept{magnum_impact_target=e;}~MagnumImpactWindow(){magnum_impact_target=prior;}};
struct AmmoAccess {abi::MapEntityRef owner{};std::uint32_t operation=0xffffffffu;};
#include "ammo_slice.cpp"
#include "attack_slice.cpp"
#include "common_health_slice.cpp"
const abi::CombatDamageApi combat_api{abi::combat_version,sizeof(abi::CombatDamageApi),nullptr,nullptr,&common_health_stage};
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
