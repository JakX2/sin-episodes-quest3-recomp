#include "sin_magnum_core.h"
#include "original_ammo_definitions.h"
#include <cmath>
#include <limits>

namespace sin_port::magnum_core {
namespace {
struct OutputScope {
    bool& active;bool prior;
    explicit OutputScope(bool& value) noexcept:active(value),prior(value){active=true;}
    ~OutputScope(){active=prior;}
};
struct AmmoScope {
    bool& active;
    explicit AmmoScope(bool& value) noexcept:active(value){active=true;}
    ~AmmoScope(){active=false;}
};
struct AmmoWindow {
    AmmoAccess& access;AmmoAccess prior;
    AmmoWindow(AmmoAccess& value,abi::MapEntityRef owner,std::uint32_t op) noexcept:access(value),prior(value){access={owner,op};}
    ~AmmoWindow(){access=prior;}
};
struct MagnumImpactWindow {
    const void*& target;const void* prior;
    MagnumImpactWindow(const void*& value,const void* identity) noexcept:target(value),prior(value){target=identity;}
    ~MagnumImpactWindow(){target=prior;}
};
bool same_ammo_owner(abi::MapEntityRef a,abi::MapEntityRef b) noexcept {
    return a.epoch==b.epoch&&a.index==b.index&&a.generation==b.generation;
}
bool finite_vector(const abi::NpcSpread& v) noexcept {
    return std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z);
}
bool valid_launch_ref(abi::MapEntityRef e,std::uint32_t epoch) noexcept {
    return e.epoch==epoch&&e.index!=(std::numeric_limits<std::uint32_t>::max)()&&
        e.generation!=(std::numeric_limits<std::uint32_t>::max)();
}
}

int SIN_FIXED_CALL common_health_stage(const abi::CommonDamageInput* input,
        abi::CommonDamageOutput* out) noexcept {
    if(!input||!out)return abi::CommonDamageRejected;
    const auto in=*input;
    if(!std::isfinite(in.amount)||in.amount<0.f||
       !std::isfinite(in.fraction)||in.fraction<0.f||in.fraction>1.f)
        return abi::CommonDamageRejected;
    abi::CommonDamageOutput result{in.health,0,in.fraction,0,0};
    if(in.take_damage==1){*out=result;return abi::CommonDamageEventsOnly;}
    const double amount=static_cast<double>(in.amount);
    const float remainder=static_cast<float>(amount-std::floor(amount));
    double whole=amount-static_cast<double>(remainder);
    const double combined=static_cast<double>(in.fraction)+static_cast<double>(remainder);
    double carry=combined;
    if(combined>=1.0){whole+=1.0;carry-=1.0;}
    if(whole<0.0||whole>static_cast<double>((std::numeric_limits<std::int32_t>::max)()))
        return abi::CommonDamageRejected;
    const auto reduction=static_cast<std::int32_t>(whole);
    const auto health=static_cast<std::int64_t>(in.health)-reduction;
    if(health<(std::numeric_limits<std::int32_t>::min)())return abi::CommonDamageRejected;
    result.health=static_cast<std::int32_t>(health);
    result.integer_damage=reduction;
    result.fraction=static_cast<float>(carry);
    result.fraction_write=1;
    result.health_changed=reduction!=0?1u:0u;
    *out=result;
    return reduction?abi::CommonDamageReduced:abi::CommonDamageFractionOnly;
}
int combat_ammo(Runtime runtime,bool level_active,abi::MapEntityRef owner,const abi::AmmoRequest* input,
        const abi::AmmoHost* host,void* context,abi::AmmoReport* out) noexcept {
    if(!out)return 0;
    abi::AmmoReport report{};
    const auto finish=[&](std::uint32_t code) noexcept {report.code=code;*out=report;return 1;};
    if(!input||runtime.ammo_active||!level_active||
       owner.index==(std::numeric_limits<std::uint32_t>::max)()||
       owner.generation==(std::numeric_limits<std::uint32_t>::max)()||
       (runtime.output_active&&(!same_ammo_owner(owner,runtime.ammo_access.owner)||
         input->operation!=runtime.ammo_access.operation)))return finish(abi::AmmoRejected);
    const auto in=*input;
    if(in.operation>abi::AmmoClear)return finish(abi::AmmoRejected);
    if(in.operation==abi::AmmoGetCount&&in.index==-1)return finish(abi::AmmoRead);
    if(in.operation==abi::AmmoRemove&&in.amount<=0)return finish(abi::AmmoUnchanged);
    if(in.operation!=abi::AmmoClear&&(in.index<0||in.index>=static_cast<std::int32_t>(abi::ammo_slots)))
        return finish(abi::AmmoRejected);
    if(!host||host->version!=abi::ammo_version||host->size!=sizeof(*host)||!host->live||
       !host->read||
       (in.operation!=abi::AmmoGetCount&&(!host->notify||!host->store)))return finish(abi::AmmoRejected);
    const auto cb=*host;
    OutputScope scope(runtime.output_active);
    AmmoScope ammo_scope(runtime.ammo_active);
    const auto call=[&](auto fn,auto... args){
        ++report.attempted;
        if(!fn(context,args...))throw 1;
        ++report.delivered;
    };
    const auto read=[&](std::int32_t index){
        std::int32_t v=0;call(cb.read,owner,index,&v);return v;
    };
    const auto set=[&](std::int32_t index,std::int32_t old,std::int32_t value){
        report.value=value;
        if(old==value)return;
        call(cb.notify,owner);
        call(cb.store,owner,index,value);
        ++report.changed_slots;
    };
    try {
        ++report.attempted;
        if(!cb.live(context,owner))return finish(abi::AmmoRejected);
        ++report.delivered;
        if(in.operation==abi::AmmoGetCount||in.operation==abi::AmmoRemove){
            std::int32_t max=sin_port::original_ammo::original_max_carry(in.index);
            if(cb.max_count)call(cb.max_count,in.index,&max);
            if(max==-2){
                report.infinite=1;
                if(in.operation==abi::AmmoGetCount){report.value=999;return finish(abi::AmmoRead);}
                return finish(abi::AmmoUnchanged);
            }
            const auto old=read(in.index);
            if(in.operation==abi::AmmoGetCount){report.value=old;return finish(abi::AmmoRead);}
            // Native subtract wraps as a DWORD, then clamps using signed
            // JLE. Explicit unsigned arithmetic avoids C++ signed UB.
            const auto raw=static_cast<std::uint32_t>(old)-static_cast<std::uint32_t>(in.amount);
            const auto value=(raw&0x80000000u)?0:static_cast<std::int32_t>(raw);
            set(in.index,old,value);
        }else if(in.operation==abi::AmmoSet){
            set(in.index,read(in.index),in.amount);
        }else{
            for(std::int32_t i=0;i<static_cast<std::int32_t>(abi::ammo_slots);++i)set(i,read(i),0);
        }
    }catch(...){return finish(abi::AmmoUncertain);}
    return finish(report.changed_slots?abi::AmmoChanged:abi::AmmoUnchanged);
}
int magnum_secondary(Runtime runtime,WeaponAccess weapon,abi::MapEntityRef ref,const abi::MagnumSecondaryObservation* input,
        const abi::MagnumSecondaryHost* host,void* context,abi::MagnumSecondaryReport* out) noexcept {
    if(!out)return 0;
    abi::MagnumSecondaryReport report{};
    const auto finish=[&](std::uint32_t code) noexcept {
        report.code=code;report.needs_resync=weapon.uncertain&&*weapon.uncertain?1u:0u;
        *out=report;return 1;
    };
    if(runtime.output_active||!weapon.identity||!weapon.uncertain||weapon.resync||*weapon.uncertain||!input||
       input->owner_present>1||!host||host->version!=abi::magnum_secondary_version||
       host->size!=sizeof(*host)||!host->query||!host->effect||!host->fire)
        return finish(abi::MagSecondaryRejected);
    const auto in=*input;
    if(in.owner_present&&(!valid_launch_ref(in.owner,ref.epoch)||in.owner.index==ref.index))
        return finish(abi::MagSecondaryRejected);
    const auto cb=*host;
    OutputScope scope(runtime.output_active);
    const auto q=[&](std::uint32_t op,std::uint32_t arg=0u){
        abi::MagnumSecondaryValue v{};
        ++report.queries_attempted;
        AmmoWindow window(runtime.ammo_access,in.owner,op==abi::MagSecondaryReserveCount?abi::AmmoGetCount:0xffffffffu);
        if(!cb.query(context,ref,in.owner,op,arg,&v))throw 1;
        ++report.queries_delivered;return v;
    };
    const auto boolean=[&](std::uint32_t op){
        const auto v=q(op).integer;
        if(v!=0&&v!=1)throw 1;
        return v!=0;
    };
    const auto real=[&](std::uint32_t op,std::uint32_t arg=0u){
        const float v=q(op,arg).real;
        if(!std::isfinite(v))throw 1;
        return v;
    };
    const auto vector=[&](std::uint32_t op,std::uint32_t arg=0u){
        const auto v=q(op,arg).vector;
        if(!finite_vector(v))throw 1;
        return v;
    };
    const auto effect=[&](std::uint32_t op,std::int32_t word=0,float f=0.f,
                          abi::NpcSpread v={},std::int32_t extra=0){
        const abi::MagnumSecondaryValue value{word,f,v};
        ++report.effects_attempted;
        AmmoWindow window(runtime.ammo_access,in.owner,op==abi::MagSecondaryDebitReserve?abi::AmmoRemove:0xffffffffu);
        if(!cb.effect(context,ref,in.owner,op,&value,extra))throw 1;
        ++report.effects_delivered;
    };
    const auto deadline=[&](float interval){
        const float value=static_cast<float>(static_cast<double>(interval)+real(abi::MagSecondaryClock));
        if(!std::isfinite(value))throw 1;
        return value;
    };
    try {
        if(boolean(abi::MagSecondaryUsesClip)&&q(abi::MagSecondaryReadClip).integer==0){
            effect(abi::MagSecondaryEmpty);return finish(abi::MagSecondaryEmptyClip);
        }
        // Retail dereferences the owner later even on the fallback
        // branch. Refuse a missing live owner rather than emulate a crash.
        if(!in.owner_present)return finish(abi::MagSecondaryRejected);
        const bool direct=boolean(abi::MagSecondaryOwnerCapable);
        effect(abi::MagSecondaryEvent,3,0.f,{},0);
        effect(abi::MagSecondaryActivity,q(abi::MagSecondarySelection).integer);
        const float interval=real(abi::MagSecondaryInterval,in.timing_arg);
        effect(abi::MagSecondaryPrimaryTimer,0,deadline(interval));
        effect(abi::MagSecondarySecondaryTimer,0,deadline(interval));
        if(direct){
            effect(abi::MagSecondaryOwnerFire);
            effect(abi::MagSecondaryOwnerAnimation,5);
        }
        auto& record=report.record;
        record.shots=1;record.weapon=ref;record.tracer_frequency=1;
        record.distance=56755.83984375f;record.force_scale=1.f;
        record.origin=vector(abi::MagSecondaryOrigin);
        record.direction=direct?vector(abi::MagSecondaryDirectVector,0x3db27eb6u):
            vector(abi::MagSecondaryFallbackVector);
        if(direct){
            if(boolean(abi::MagSecondaryUsesClip)){
                const auto clip=q(abi::MagSecondaryReadClip).integer;
                // Original signed minimum, even if the host reports
                // negative values. The original subtract helper owns
                // wrap/dirty notification, not this record.
                record.shots=clip<1?clip:1;
                effect(abi::MagSecondaryDebitClip,record.shots);
            }else{
                auto type=q(abi::MagSecondaryAmmoType).integer;
                const auto count=q(abi::MagSecondaryReserveCount,static_cast<std::uint32_t>(type)).integer;
                if(record.shots>=count){
                    type=q(abi::MagSecondaryAmmoType).integer;
                    record.shots=q(abi::MagSecondaryReserveCount,static_cast<std::uint32_t>(type)).integer;
                }
                type=q(abi::MagSecondaryAmmoType).integer;
                effect(abi::MagSecondaryDebitReserve,record.shots,0.f,{},type);
            }
        }
        record.ammo_type=q(abi::MagSecondaryAmmoType).integer;
        record.spread=vector(abi::MagSecondarySpread);
        if(direct&&!boolean(abi::MagSecondaryZoomed)){
            if(static_cast<std::uint32_t>(q(abi::MagSecondaryOwnerFlags).integer)&0x800u)
                effect(abi::MagSecondaryOwnerFlagHelper);
            const auto v=vector(abi::MagSecondaryAuxVector);
            // Exact f32 stores of the game's auxiliary point. This
            // field is not assigned a guessed source-level name.
            record.aux_position={
                static_cast<float>(record.origin.x+static_cast<float>(v.x*4.f)),
                static_cast<float>(record.origin.y+static_cast<float>(v.y*4.f)),
                static_cast<float>(record.origin.z+static_cast<float>(v.z*4.f))};
            if(!finite_vector(record.aux_position))throw 1;
            record.aux_enabled=1;
        }
        {
            MagnumImpactWindow window(runtime.impact_target,weapon.identity);
            report.fire_attempted=1;
            if(!cb.fire(context,in.owner,&record))throw 1;
            report.fire_delivered=1;
            if(*weapon.uncertain)throw 1;
        }
        if(direct){
            effect(abi::MagSecondaryFeedback,6);
            auto angles=vector(abi::MagSecondaryOwnerAngles);
            const auto r1=q(abi::MagSecondaryRandomInt).integer;
            const auto r2=q(abi::MagSecondaryRandomInt).integer;
            if(r1< -1||r1>1||r2< -1||r2>1)throw 1;
            angles.x+=static_cast<float>(r1);angles.y+=static_cast<float>(r2);angles.z=0.f;
            if(!finite_vector(angles))throw 1;
            effect(abi::MagSecondaryAngleHelper,0,0.f,angles);
            const auto punch=real(abi::MagSecondaryRandomFloat);
            if(punch< -2.f||punch>2.f)throw 1;
            effect(abi::MagSecondaryPunch,0,0.f,{-8.f,punch,0.f});
        }
    }catch(...){*weapon.uncertain=true;return finish(abi::MagSecondaryUncertain);}
    return finish(abi::MagSecondaryCompleted);
}

// Original shared CBaseCombatWeapon::PrimaryAttack, inherited by Magnum
// slot226. See SHA-authenticated 2026-12-07 report. Callback order differs
// from stock SDK 2013 (one event before catch-up loop, helper before fire).
int magnum_primary(Runtime runtime,WeaponAccess weapon,abi::MapEntityRef ref,
    const PrimaryObservation* input,const PrimaryHost* host,void* context,PrimaryReport* out) noexcept {
    if(!out)return 0;
    PrimaryReport report{};
    const auto finish=[&](PrimaryCode code) noexcept {
        report.code=code;report.needs_resync=weapon.uncertain&&*weapon.uncertain?1u:0u;
        *out=report;return 1;
    };
    if(runtime.output_active||!weapon.identity||!weapon.uncertain||weapon.resync||*weapon.uncertain||
       !input||input->owner_present>1||!host||host->version!=primary_version||
       host->size!=sizeof(*host)||!host->query||!host->effect||!host->fire)
        return finish(PrimaryRejected);
    const auto in=*input;const auto cb=*host;
    if(in.owner_present&&(!valid_launch_ref(in.owner,ref.epoch)||in.owner.index==ref.index))
        return finish(PrimaryRejected);
    OutputScope scope(runtime.output_active);
    const auto query=[&](PrimaryQuery op,std::uint32_t arg=0u){
        abi::MagnumSecondaryValue v{};++report.queries_attempted;
        AmmoWindow window(runtime.ammo_access,in.owner,op==PrimaryReserveCount?abi::AmmoGetCount:0xffffffffu);
        if(!cb.query(context,ref,in.owner,op,arg,&v))throw 1;
        ++report.queries_delivered;return v;
    };
    const auto integer=[&](PrimaryQuery op,std::uint32_t arg=0u){return query(op,arg).integer;};
    const auto boolean=[&](PrimaryQuery op){
        const auto v=integer(op);if(v!=0&&v!=1)throw 1;return v!=0;
    };
    const auto real=[&](PrimaryQuery op){
        const float v=query(op).real;if(!std::isfinite(v))throw 1;return v;
    };
    const auto vector=[&](PrimaryQuery op,std::uint32_t arg=0u){
        const auto v=query(op,arg).vector;if(!finite_vector(v))throw 1;return v;
    };
    const auto effect=[&](PrimaryEffect op,std::int32_t word=0,float value=0.f,std::int32_t extra=0){
        const abi::MagnumSecondaryValue v{word,value,{}};++report.effects_attempted;
        AmmoWindow window(runtime.ammo_access,in.owner,op==PrimaryDebitReserve?abi::AmmoRemove:0xffffffffu);
        if(!cb.effect(context,ref,in.owner,op,&v,extra))throw 1;
        ++report.effects_delivered;
    };
    try {
        if(boolean(PrimaryUsesClip)&&integer(PrimaryReadClip)==0){
            effect(PrimaryEmpty);return finish(PrimaryEmptyClip);
        }
        if(!in.owner_present||!boolean(PrimaryOwnerCapable))return finish(PrimaryNoPlayer);
        effect(PrimaryEvent,1);effect(PrimaryOwnerFire);
        effect(PrimaryActivity,integer(PrimarySelection));effect(PrimaryOwnerAnimation,5);
        auto& rec=report.record;rec.weapon=ref;
        rec.origin=vector(PrimaryOrigin);rec.direction=vector(PrimaryDirection,0x3db27eb6u);
        const float interval=real(PrimaryInterval);
        // Original permits zero rate (one due step). Negative rates and
        // stalled f32 deadlines could loop forever; fail-stop port guard.
        if(interval<0.f)throw 1;
        float deadline=real(PrimaryDeadline);
        while(deadline<=real(PrimaryClock)){
            if(report.cadence_steps>=4096u)throw 1;
            const double extended=static_cast<double>(deadline)+static_cast<double>(interval);
            const float next=static_cast<float>(extended);
            if(!std::isfinite(next))throw 1;
            // Original compares in x87 before the f32 store.
            if(extended!=static_cast<double>(deadline))effect(PrimaryWriteDeadline,0,next);
            ++report.cadence_steps;++rec.shots;
            if(interval==0.f)break;
            if(next<=deadline)throw 1;
            deadline=real(PrimaryDeadline);
            if(deadline<next)throw 1;
        }
        if(boolean(PrimaryUsesClip)){
            const auto clip=integer(PrimaryReadClip);
            if(rec.shots>=clip)rec.shots=clip;
            effect(PrimaryDebitClip,rec.shots);
        }else{
            auto type=integer(PrimaryAmmoType);
            const auto count=integer(PrimaryReserveCount,static_cast<std::uint32_t>(type));
            if(rec.shots>=count){
                type=integer(PrimaryAmmoType);
                rec.shots=integer(PrimaryReserveCount,static_cast<std::uint32_t>(type));
            }
            type=integer(PrimaryAmmoType);
            effect(PrimaryDebitReserve,rec.shots,0.f,type);
        }
        rec.ammo_type=integer(PrimaryAmmoType);rec.distance=56755.83984375f;
        rec.tracer_frequency=2;rec.force_scale=1.f;rec.spread=vector(PrimarySpread);
        effect(PrimaryPreFireHelper,5);
        {
            MagnumImpactWindow window(runtime.impact_target,weapon.identity);
            report.fire_attempted=1;
            if(!cb.fire(context,in.owner,&rec))throw 1;
            report.fire_delivered=1;if(*weapon.uncertain)throw 1;
        }
        // Original tests raw primary clip even for clipless weapons.
        if(integer(PrimaryReadClip)==0){
            const auto type=integer(PrimaryAmmoType);
            if(integer(PrimaryReserveCount,static_cast<std::uint32_t>(type))<=0)
                effect(PrimaryOutOfAmmo);
        }
        effect(PrimaryViewKick);
    }catch(...){*weapon.uncertain=true;return finish(PrimaryUncertain);}
    return finish(PrimaryCompleted);
}

} // namespace sin_port::magnum_core
