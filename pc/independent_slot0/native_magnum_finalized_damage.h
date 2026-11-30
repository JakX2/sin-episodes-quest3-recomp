#pragma once
// Port-side final health seam, NOT a reconstruction of MultiDamage.
#include "native_magnum_resolved_hits.h"
#include "sin_compat/original_alive_damage.hpp"

namespace sin_port::magnum_owned {
struct FinalizedDamage {
    a::MapEntityRef victim{};
    combat::DamageClass damage_class=combat::DamageClass::Unknown;
    float amount=0;
    std::uint64_t delivery_id=0;
};
class FinalDamageSink {
public:
    virtual ~FinalDamageSink()=default;
    virtual bool visit(const FinalizedDamage& damage)=0;
};
class IResolvedDamageHost : public combat::IOriginalBulletTargetHost,
                            public combat::IOriginalCombatDamageHost {
public:
    virtual bool is_live(sin_compat::EntityRef entity) const override=0;
    // Host owns the intervening engine/game rules, accumulation, armor,
    // class modifiers and the real order of their calls. Only supply the
    // final common-health argument for this firing operation, not a raw
    // hit amount. No second application of that health stage by the host.
    // Delivery IDs are unique, strictly increasing within this operation.
    // Both sinks and all payloads are synchronous borrows. Stop on false.
    virtual bool fire(a::MapEntityRef owner,const a::MagnumFireRecord& record,
                      HitSink& hits,FinalDamageSink& damage)=0;
};
struct FinalDamageReport {
    HitReport hits{};
    bool completed=false,failed=false;
    std::uint64_t last_delivery=0;
    std::size_t events=0,applied=0,skipped=0,health_writes=0,death_dispatches=0;
    combat::DamageResult last{};
};
namespace damage_detail {
struct FinalSink final : FinalDamageSink {
    IResolvedDamageHost& host;
    const a::MapEntityRef owner,weapon;
    const std::int32_t shots;
    FinalDamageReport& report;
    bool busy=false;
    FinalSink(IResolvedDamageHost& h,a::MapEntityRef o,const a::MagnumFireRecord& record,FinalDamageReport& r):
        host(h),owner(o),weapon(record.weapon),shots(record.shots),report(r){}
    bool fail() noexcept {report.failed=true;return false;}
    bool visit(const FinalizedDamage& d) override {
        if(report.failed||report.hits.failed)return fail();
        if(busy)return fail();
        struct Guard {bool& busy;explicit Guard(bool& b):busy(b){busy=true;}~Guard(){busy=false;}} guard(busy);
        const auto invalid=(std::numeric_limits<std::uint32_t>::max)();
        // Copy before callbacks. The host supplies authoritative finalized
        // amounts and timing; do not infer them from TraceAttack counts.
        const auto damage=d;
        if(shots<=0||damage.victim.epoch!=owner.epoch||damage.victim.index==invalid||
           damage.victim.generation==invalid||!std::isfinite(damage.amount)||
           !damage.delivery_id||damage.delivery_id<=report.last_delivery||
           !combat::verified_damage_route(damage.damage_class).count)return fail();
        try {
            if(!host.is_live({owner.index,owner.generation})||
               !host.is_live({weapon.index,weapon.generation})||report.failed)return fail();
            // Consume before health callbacks; no replay after an uncertain
            // result. Multiple distinct deliveries to one victim are valid.
            report.last_delivery=damage.delivery_id;
            ++report.events;
            report.last=combat::apply_common_alive_damage(host,
                {damage.victim.index,damage.victim.generation},damage.amount,damage.damage_class);
            if(report.last.health_written)++report.health_writes;
            if(report.last.killed_dispatch_succeeded)++report.death_dispatches;
            using Status=combat::DamageStatus;
            switch(report.last.status){
                case Status::Applied:++report.applied;break;
                case Status::StaleVictim:case Status::AlreadyDead:++report.skipped;break;
                default:return fail();
            }
            return !report.failed;
        } catch(...) {return fail();}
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
inline bool dispatch_resolved_damage(IResolvedDamageHost& host,a::MapEntityRef owner,
    const a::MagnumFireRecord& record,FinalDamageReport& report) {
    report={};
    damage_detail::FinalSink damage(host,owner,record,report);
    damage_detail::FireProxy proxy(host,damage);
    if(!dispatch_resolved_hits(proxy,owner,record,report.hits)||report.failed){report.failed=true;return false;}
    report.completed=true;return true;
}
} // namespace sin_port::magnum_owned
