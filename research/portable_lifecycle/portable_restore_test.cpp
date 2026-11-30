// Actual independent restore + ClientActive + sort + player lookup sources.
// Only the surrounding native_level types/activation are portable fixtures.
#include "native_server_client_active.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>
namespace ca=sin_port::native_client_active;
namespace cp=sin_port::native_client_player;
namespace nl=sin_port::native_level;
namespace rc=sin_port::native_restore_completion;
namespace st=sin_port::native_simthink;
extern "C" int __cdecl SiN_InvokeIndependentServerClientActive(ca::State*,nl::State*,const nl::Bindings*,void*,bool,const ca::Bindings*,ca::Result*) noexcept;
struct Fixture {
    int edict=0,unknown=0,player=0,system=0,second_system=0;
    std::array<unsigned char,192> entity_a{},entity_b{};
    sin_independent::EntityHandleEntry entries[2]{{reinterpret_cast<CBaseEntity*>(entity_a.data()),5},{reinterpret_cast<CBaseEntity*>(entity_b.data()),6}};
    std::uint32_t handles[2]{0x5000u,0x6001u};
    cp::Entry identity{&edict,&unknown,entity_a.data()};cp::Registry registry{&identity,1};
    nl::Startup startup{};bool transition=true;nl::State level{&startup,&transition};
    ca::State state{};ca::Result result{};std::string seq;
    char failure=0;bool unregister=false,live_handle_change=false,add_system=false;
    unsigned scope_depth=0;
    void mark(char c) {seq+=c;}
    nl::Bindings owner{this,
        [](void* p,bool enter) noexcept ->int{auto& f=*static_cast<Fixture*>(p);f.mark(enter?'(' : ')');
            if(enter){assert(f.scope_depth==0);if(f.failure=='(')return 0;++f.scope_depth;}
            else {assert(f.scope_depth==1);--f.scope_depth;if(f.failure==')')return 0;}return 1;},
        [](void* p,void* entity,unsigned* bytes) noexcept ->int{auto& f=*static_cast<Fixture*>(p);assert(entity==f.entity_a.data()||entity==f.entity_b.data());*bytes=192;return f.failure!='X';},
        [](void* p) noexcept ->int{auto& f=*static_cast<Fixture*>(p);assert(!f.transition&&!f.scope_depth&&f.level.busy);f.mark('D');return f.failure!='D';},
        [](void* p,void* vector) noexcept ->int{auto& f=*static_cast<Fixture*>(p);assert(f.transition&&vector==f.handles&&f.level.transition_count==0);f.mark('V');return f.failure!='V';}};
    rc::Bindings restore{this,entries,2,
        [](void* p,void* entity) noexcept ->int{auto& f=*static_cast<Fixture*>(p);assert(f.transition&&f.scope_depth==1);f.mark(entity==f.entity_b.data()?'b':'a');
            if(f.live_handle_change)f.handles[0]=0xffffffffu;
            if(f.add_system){f.startup.registry.count=2;f.startup.registry.systems[1]=&f.second_system;}
            if(f.unregister){f.owner.entity_scope=nullptr;f.restore.restore_system=nullptr;}
            return f.failure!='E';},
        [](void* p,void* system) noexcept ->int{auto& f=*static_cast<Fixture*>(p);assert(f.transition&&f.scope_depth==1);f.mark(system==&f.system?'o':'q');return f.failure!='O';}};
    cp::Bindings lookup{this,[](void* p,void** found) noexcept ->int{auto& f=*static_cast<Fixture*>(p);f.mark('L');*found=&f.edict;return 1;}};
    ca::BaseOperations base{this,
        [](void* p,void* entity,void** player) noexcept ->int{auto& f=*static_cast<Fixture*>(p);assert(entity==f.entity_a.data());f.mark('C');*player=&f.player;return 1;},
        [](void* p,void* player) noexcept ->int{auto& f=*static_cast<Fixture*>(p);assert(player==&f.player);f.mark('A');return f.failure!='A';},
        [](void* p,void* player) noexcept ->int{auto& f=*static_cast<Fixture*>(p);assert(player==&f.player);f.mark('F');return f.failure!='F';}};
    std::uint16_t active[2]{1,0},inverse[2]{1,0};
    st::State sort{active,2,2,inverse,2};st::Bindings clock{this,[](void* p,std::uint16_t i,float* next) noexcept ->int{auto& f=*static_cast<Fixture*>(p);assert(!f.transition&&f.level.activated);f.mark('t');*next=static_cast<float>(i);return f.failure!='T';}};
    ca::Bindings hooks{};
    Fixture(){startup.registry.count=1;startup.registry.systems[0]=&system;
        level.transition_vector=level.transition_cache=handles;level.transition_count=level.transition_capacity=2;
        hooks.context=this;hooks.restore=&restore;hooks.native_base=&base;hooks.native_players=&registry;hooks.native_player_bindings=&lookup;
        hooks.native_sort_state=&sort;hooks.native_sort_bindings=&clock;
        hooks.refresh_looping_sounds=[](void* p,void* player) noexcept ->int{auto& f=*static_cast<Fixture*>(p);assert(player==f.entity_a.data()&&!f.transition&&f.level.activated);f.mark('S');return f.failure!='S';};
        hooks.scene_client_active=[](void* p,void* player) noexcept ->int{auto& f=*static_cast<Fixture*>(p);assert(player==f.entity_a.data()&&!f.transition&&f.level.activated);f.mark('N');return f.failure!='N';};}
    bool run(bool loaded=true,bool fallback=false){return SiN_InvokeIndependentServerClientActive(&state,&level,&owner,fallback?nullptr:&edict,loaded,&hooks,&result)!=0;}
};
extern "C" const nl::Api* __cdecl SiN_GetServerLevelApi(std::uint32_t version,std::uint32_t size) noexcept {
    static const nl::Api api{[](nl::State* level,const nl::Bindings* owner,nl::Result* out) noexcept ->int{
        auto& f=*static_cast<Fixture*>(owner->context);assert(!f.transition&&!level->busy&&!f.scope_depth);f.mark('G');
        level->activation_attempted=true;if(f.failure=='G'){level->failed=true;return 0;}level->activated=true;out->completed=out->activated=1;return 1;}};
    return version==1&&size==sizeof(nl::Api)?&api:nullptr;
}
int main(int argc,char** argv){
    if(argc==2&&std::strcmp(argv[1],"unregister")==0){Fixture f;f.unregister=true;assert(f.run()&&f.seq=="CA(b)(a)V(o)DGttSN");std::puts("restore callback unregistration case passed");return 0;}
    {Fixture f;assert(f.run()&&f.seq=="CA(b)(a)V(o)DGttSN"&&f.result.completed&&f.result.restore.entities_restored==2&&f.result.restore.systems_restored==1&&f.result.restore.scopes_entered==3&&f.result.restore.scopes_closed==3&&f.result.restore.vector_released&&f.result.restore.flag_cleared&&f.result.restore.activated&&f.result.sort.completed&&f.active[0]==0&&f.inverse[0]==0);f.seq.clear();assert(f.run(false,true)&&f.seq=="LCAFttLSN"&&f.result.restore.inactive&&f.result.base.fresh_game_called&&f.state.successful_calls==2);}
    {Fixture f;f.live_handle_change=true;assert(f.run()&&f.seq=="CA(b)V(o)DGttSN"&&f.result.restore.handles_skipped==1);}
    {Fixture f;std::uint32_t flags=2;std::memcpy(f.entity_b.data()+0xb8,&flags,sizeof(flags));assert(f.run()&&f.seq=="CA(a)V(o)DGttSN"&&f.result.restore.handles_skipped==1);}
    {Fixture f;f.add_system=true;assert(f.run()&&f.seq=="CA(b)(a)V(o)(q)DGttSN"&&f.result.restore.systems_restored==2);}
    {Fixture f;f.level.transition_grow=-1;assert(f.run()&&f.seq=="CA(b)(a)(o)DGttSN"&&!f.result.restore.vector_released&&f.level.transition_vector==f.handles);}
    {Fixture f;f.failure='A';assert(!f.run()&&f.seq=="CA"&&f.transition&&!f.result.restore_called&&f.state.failed&&f.level.failed);}
    {Fixture f;f.failure='E';assert(!f.run()&&f.seq=="CA(b)"&&f.result.restore.aborted&&f.scope_depth==0&&f.transition);}
    {Fixture f;f.failure='V';assert(!f.run()&&f.seq=="CA(b)(a)V"&&f.transition&&f.result.restore.aborted);}
    {Fixture f;f.failure='O';assert(!f.run()&&f.seq=="CA(b)(a)V(o)"&&f.scope_depth==0&&f.transition);}
    {Fixture f;f.failure='D';assert(!f.run()&&f.seq=="CA(b)(a)V(o)D"&&!f.transition&&f.state.failed);auto seq=f.seq;assert(!f.run()&&f.seq==seq);}
    {Fixture f;f.failure='G';assert(!f.run()&&f.seq=="CA(b)(a)V(o)DG"&&!f.result.sorted&&!f.transition&&f.level.activation_attempted);}
    {Fixture f;f.failure='T';assert(!f.run()&&f.seq=="CA(b)(a)V(o)DGt"&&f.result.restore.completed&&!f.result.sorted&&f.active[0]==1);}
    {Fixture f;f.failure='S';assert(!f.run()&&f.seq=="CA(b)(a)V(o)DGttS"&&f.result.sorted&&!f.result.scene_notified);}
    {Fixture f;f.failure='N';assert(!f.run()&&f.seq=="CA(b)(a)V(o)DGttSN"&&f.result.sound_checked&&!f.result.completed);}
    {Fixture f;f.failure='(';assert(!f.run()&&f.seq=="CA("&&f.scope_depth==0&&f.result.restore.scopes_entered==0);}
    {Fixture f;f.failure=')';assert(!f.run()&&f.seq=="CA(b)"&&f.scope_depth==0&&f.result.restore.scopes_closed==0);}
    {Fixture f;f.failure='X';assert(!f.run()&&f.seq=="CA"&&f.result.restore.aborted);}
    std::puts("17 actual-restore connected lifecycle cases passed");
}
