#pragma once
// Port-side bridge from the recovered Magnum fire record to the recovered
// target-filter/TraceAttack boundary. The engine owns collision, spread,
// penetration, damage-info construction and MultiDamage finalization.
#include "native_magnum_owned_state.h"
#include "sin_compat/original_bullet_target_dispatch.hpp"
#include <cstddef>

namespace sin_port::magnum_owned {
namespace combat=sin_compat::combat;
struct ResolvedHit {
    a::MapEntityRef target{};
    combat::BulletTargetClass target_class=combat::BulletTargetClass::Unknown;
    combat::DamageInfoView damage{};
};
class HitSink {
public:
    virtual ~HitSink()=default;
    virtual bool visit(const ResolvedHit& hit)=0;
};
class IResolvedFireHost : public combat::IOriginalBulletTargetHost {
public:
    // Same live map epoch for all identities. Pin the owner/weapon lifetime;
    // resolve every target through the current generation. The sink and
    // damage payload are synchronous borrows; never retain either.
    // Stop on a false visit. Do not separately dispatch these TraceAttacks.
    // Zero shots must not emit target candidates. Misses emit no candidates.
    virtual bool trace(a::MapEntityRef owner,const a::MagnumFireRecord& record,
                       HitSink& sink)=0;
};
struct HitReport {
    bool trace_attempted=false,trace_returned=false,completed=false,failed=false;
    std::size_t candidates=0,dispatched=0,rejected=0,stale=0;
    combat::BulletTargetDispatchResult last{};
};
// No assumptions about the number of hits per shot or resulting health.
// A false return after dispatch is uncertain, not a rollback; the existing
// Magnum attack path will latch the weapon and shared inventory on failure.
inline bool dispatch_resolved_hits(IResolvedFireHost& host,a::MapEntityRef owner,
    const a::MagnumFireRecord& record,HitReport& out) {
    out={};
    try {
    const auto invalid=(std::numeric_limits<std::uint32_t>::max)();
    const auto valid=[&](a::MapEntityRef ref){return ref.epoch==owner.epoch&&
        ref.index!=invalid&&ref.generation!=invalid;};
    if(!owner.epoch||!valid(owner)||!valid(record.weapon)||
       owner.index==record.weapon.index||record.shots<0||
       !host.is_live({owner.index,owner.generation})||
       !host.is_live({record.weapon.index,record.weapon.generation}))return false;
    struct Sink final : HitSink {
        IResolvedFireHost& host;
        const a::MapEntityRef owner,weapon;
        const std::int32_t shots;
        HitReport& out;
        bool busy=false;
        Sink(IResolvedFireHost& h,a::MapEntityRef o,const a::MagnumFireRecord& r,HitReport& result):
            host(h),owner(o),weapon(r.weapon),shots(r.shots),out(result){}
        bool visit(const ResolvedHit& hit) override {
            if(out.failed)return false;
            const auto fail=[&](){out.failed=true;return false;};
            if(busy)return fail();
            struct Guard {bool& busy;explicit Guard(bool& b):busy(b){busy=true;}~Guard(){busy=false;}} guard(busy);
            const auto invalid=(std::numeric_limits<std::uint32_t>::max)();
            if(!shots||hit.target.epoch!=owner.epoch||hit.target.index==invalid||
               hit.target.generation==invalid||!hit.damage.host_payload||
               !host.is_live({owner.index,owner.generation})||
               !host.is_live({weapon.index,weapon.generation}))return fail();
            if(out.failed)return false;
            ++out.candidates;
            out.last=combat::dispatch_original_bullet_target_hit(host,
                {hit.target.index,hit.target.generation},hit.target_class,hit.damage);
            using Status=combat::BulletTargetDispatchStatus;
            switch(out.last.status){
                case Status::TraceAttackDispatched:++out.dispatched;break;
                case Status::RejectedByExactDamageType:case Status::RejectedByDamageFilter:++out.rejected;break;
                case Status::StaleTarget:++out.stale;break;
                default:return fail();
            }
            return !out.failed;
        }
    } sink(host,owner,record,out);
    out.trace_attempted=true;
    out.trace_returned=host.trace(owner,record,sink);
    if(!out.trace_returned||out.failed){out.failed=true;return false;}
    out.completed=true;return true;
    } catch(...) {out.failed=true;return false;}
}
} // namespace sin_port::magnum_owned
