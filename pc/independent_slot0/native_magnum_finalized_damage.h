#pragma once
// Port-side final health seam, NOT a reconstruction of MultiDamage.
#include "native_magnum_resolved_hits.h"
#include "sin_compat/original_alive_damage.hpp" // verified class route only

namespace sin_port::magnum_owned {
struct FinalizedDamage {
    a::MapEntityRef victim{};
    combat::DamageClass damage_class=combat::DamageClass::Unknown;
    float amount=0;
    std::uint64_t delivery_id=0;
};
struct CommonHealthState {
    std::int32_t health=0;
    std::uint32_t take_damage=0,life_state=0;
    float fraction=0;
};
enum class FinalHealthCode {
    Invalid,StaleBeforeWrite,AlreadyDead,ReadFailed,NumericRejected,
    FractionWriteFailed,HealthWriteFailed,StaleAfterWrite,InterruptedAfterWrite,Completed
};
struct FinalHealthResult {
    FinalHealthCode code=FinalHealthCode::Invalid;
    int numeric_code=a::CommonDamageRejected;
    a::CommonDamageOutput numeric{};
    bool fraction_written=false,health_written=false;
};
class FinalDamageSink {
public:
    virtual ~FinalDamageSink()=default;
    virtual bool visit(const FinalizedDamage& damage,FinalHealthResult& result)=0;
};
class IResolvedDamageHost : public combat::IOriginalBulletTargetHost {
public:
    // These are typed, live character-state operations, not PE offsets.
    virtual bool read_common_health(sin_compat::EntityRef,CommonHealthState&)=0;
    virtual bool write_fraction(sin_compat::EntityRef,float)=0;
    virtual bool write_health(sin_compat::EntityRef,std::int32_t)=0;
    // Host owns accumulation, armor/modifiers, all outer life-state and
    // class-specific reactions/death dispatch. Only supply the final
    // common-health argument for this firing operation, not a raw hit.
    // The returned numeric result is available to the outer damage path.
    // Do not separately apply that numeric stage. Delivery IDs are unique,
    // strictly increasing within this operation. Both sinks and payloads
    // are synchronous borrows. Stop on false, retaining committed stores.
    virtual bool fire(a::MapEntityRef owner,const a::MagnumFireRecord& record,
                      HitSink& hits,FinalDamageSink& damage)=0;
};
struct FinalDamageReport {
    HitReport hits{};
    bool completed=false,failed=false;
    std::uint64_t last_delivery=0;
    std::size_t events=0,applied=0,skipped=0,fraction_writes=0,health_writes=0;
    FinalHealthResult last{};
};
namespace damage_detail {
struct FinalSink final : FinalDamageSink {
    IResolvedDamageHost& host;
    const a::CombatDamageApi api;
    const a::MapEntityRef owner,weapon;
    const std::int32_t shots;
    FinalDamageReport& report;
    bool busy=false;
    FinalSink(IResolvedDamageHost& h,const a::CombatDamageApi& a,a::MapEntityRef o,
        const a::MagnumFireRecord& record,FinalDamageReport& r):
        host(h),api(a),owner(o),weapon(record.weapon),shots(record.shots),report(r){}
    bool fail() noexcept {report.failed=true;return false;}
    bool visit(const FinalizedDamage& d,FinalHealthResult& result) override {
        result={};
        if(report.failed||report.hits.failed)return fail();
        if(busy)return fail();
        struct Guard {bool& busy;explicit Guard(bool& b):busy(b){busy=true;}~Guard(){busy=false;}} guard(busy);
        const auto invalid=(std::numeric_limits<std::uint32_t>::max)();
        const auto damage=d;
        if(shots<=0||damage.victim.epoch!=owner.epoch||damage.victim.index==invalid||
           damage.victim.generation==invalid||!std::isfinite(damage.amount)||damage.amount<0.f||
           !damage.delivery_id||damage.delivery_id<=report.last_delivery||
           !combat::verified_damage_route(damage.damage_class).count)return fail();
        const sin_compat::EntityRef victim{damage.victim.index,damage.victim.generation};
        const auto done=[&](FinalHealthCode code,bool success) {
            result.code=code;report.last=result;
            if(!success)return fail();
            if(code==FinalHealthCode::Completed)++report.applied;else ++report.skipped;
            return !report.failed;
        };
        try {
            if(!host.is_live({owner.index,owner.generation})||
               !host.is_live({weapon.index,weapon.generation})||report.failed)return fail();
            report.last_delivery=damage.delivery_id;++report.events;
            if(!host.is_live(victim))return done(FinalHealthCode::StaleBeforeWrite,true);
            CommonHealthState before{};
            if(!host.read_common_health(victim,before))return done(FinalHealthCode::ReadFailed,false);
            if(report.failed)return done(FinalHealthCode::ReadFailed,false);
            if(!host.is_live(victim))return done(FinalHealthCode::StaleBeforeWrite,true);
            if(before.life_state!=0)return done(FinalHealthCode::AlreadyDead,true);
            if(!before.take_damage)return done(FinalHealthCode::NumericRejected,false);
            const a::CommonDamageInput input{before.health,before.take_damage,before.fraction,damage.amount};
            result.numeric_code=api.common_health_stage(&input,&result.numeric);
            if(result.numeric_code!=a::CommonDamageReduced&&result.numeric_code!=a::CommonDamageFractionOnly&&
               result.numeric_code!=a::CommonDamageEventsOnly)return done(FinalHealthCode::NumericRejected,false);
            // Commit the newer recovered per-character carry before health.
            // The numeric API supplies final carry, not intermediate stores.
            if(result.numeric.fraction_write){
                if(!host.write_fraction(victim,result.numeric.fraction))return done(FinalHealthCode::FractionWriteFailed,false);
                result.fraction_written=true;++report.fraction_writes;
                if(!host.is_live(victim))return done(FinalHealthCode::StaleAfterWrite,false);
                if(report.failed)return done(FinalHealthCode::InterruptedAfterWrite,false);
            }
            if(result.numeric.health_changed){
                if(!host.write_health(victim,result.numeric.health))return done(FinalHealthCode::HealthWriteFailed,false);
                result.health_written=true;++report.health_writes;
                if(!host.is_live(victim))return done(FinalHealthCode::StaleAfterWrite,false);
                if(report.failed)return done(FinalHealthCode::InterruptedAfterWrite,false);
            }
            // Outer life-state/death behavior is deliberately not inferred
            // from the numeric output. Host consumes this report at its gate.
            return done(FinalHealthCode::Completed,true);
        } catch(...) {report.last=result;return fail();}
    }
};
struct FireProxy final : IResolvedFireHost {
    IResolvedDamageHost& host;
    FinalSink& damage;
    FireProxy(IResolvedDamageHost& h,FinalSink& d):host(h),damage(d){}
    bool is_live(sin_compat::EntityRef ref) const override {return host.is_live(ref);}
    combat::DamageFilterLookup resolve_damage_filter(sin_compat::EntityRef target,sin_compat::EntityRef& filter) const override {
        return host.resolve_damage_filter(target,filter);
    }
    bool invoke_damage_filter(sin_compat::EntityRef filter,sin_compat::EntityRef target,
        const combat::DamageInfoView& value,bool& passes) override {
        return host.invoke_damage_filter(filter,target,value,passes);
    }
    bool trace_attack(sin_compat::EntityRef target,combat::TraceAttackRoute route,
        const combat::DamageInfoView& value) override {return host.trace_attack(target,route,value);}
    bool trace(a::MapEntityRef owner,const a::MagnumFireRecord& record,HitSink& hits) override {
        struct GuardedHits final : HitSink {
            HitSink& hits;FinalSink& damage;
            GuardedHits(HitSink& h,FinalSink& d):hits(h),damage(d){}
            bool visit(const ResolvedHit& hit) override {
                // A health callback cannot recursively add another hit. A
                // legitimate finalization inside TraceAttack is permitted.
                if(damage.busy||damage.report.failed)return damage.fail();
                if(!hits.visit(hit))return damage.fail();
                return !damage.report.failed;
            }
        } guarded(hits,damage);
        return host.fire(owner,record,guarded,damage)&&!damage.report.failed;
    }
};
}
// Integrates the two recovered leaves without inventing their intervening
// engine logic or forcing finalization to occur after every TraceAttack.
inline bool dispatch_resolved_damage(IResolvedDamageHost& host,const a::CombatDamageApi* api,
    a::MapEntityRef owner,const a::MagnumFireRecord& record,FinalDamageReport& report) {
    report={};
    if(!api||api->version!=a::combat_version||api->size!=sizeof(*api)||!api->common_health_stage){report.failed=true;return false;}
    damage_detail::FinalSink damage(host,*api,owner,record,report);
    damage_detail::FireProxy proxy(host,damage);
    if(!dispatch_resolved_hits(proxy,owner,record,report.hits)||report.failed){report.failed=true;return false;}
    report.completed=true;return true;
}
} // namespace sin_port::magnum_owned
