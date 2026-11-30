// Standalone owner-model test. No retail game or engine DLL is involved.
#include "native_server_base_client_active.h"
#include <cassert>
#include <cstdio>
#include <cstring>
namespace ba=sin_port::native_base_client_active;
namespace cp=sin_port::native_client_player;
extern "C" int __cdecl SiN_InvokeIndependentClientPlayerResolve(
    const cp::Registry*,void*,const cp::Bindings*,cp::Result*) noexcept;
struct Fixture {
    int edict=0,unknown=0,entity=0,player=0;
    cp::Entry entry{&edict,&unknown,&entity};
    cp::Registry registry{&entry,1};
    ba::State state{};
    char sequence[8]{};
    unsigned n=0;
    char fail=0,mutate=0;
    bool null_player=false,unregister=false,recurse=false,nested_refused=false;
    cp::Bindings lookup{this,[](void* p,void** out) noexcept ->int {
        auto& f=*static_cast<Fixture*>(p);f.mark('L');
        *out=f.null_player?nullptr:&f.edict;return f.fail!='L';
    }};
    ba::Bindings hooks{this,&registry,&lookup,SiN_InvokeIndependentClientPlayerResolve,
        [](void* p,void* base,void** out) noexcept ->int {
            auto& f=*static_cast<Fixture*>(p);f.mark('C');assert(base==&f.entity);
            *out=f.null_player?nullptr:&f.player;return f.fail!='C';
        },
        [](void* p,void* player) noexcept ->int {
            auto& f=*static_cast<Fixture*>(p);f.mark('A');assert(player==&f.player);
            if(f.unregister){f.hooks.fresh_game=nullptr;f.hooks.context=nullptr;}
            if(f.recurse){ba::Result nested{};f.nested_refused=
                !ba::invoke(&f.state,&f.hooks,&f.edict,false,&nested)&&
                !nested.completed&&f.state.busy;}
            return f.fail!='A';
        },
        [](void* p,void* player) noexcept ->int {
            auto& f=*static_cast<Fixture*>(p);f.mark('F');assert(player==&f.player);
            return f.fail!='F';
        }};
    void mark(char c) noexcept {assert(n<sizeof(sequence)-1);sequence[n++]=c;
        if(mutate==c)++registry.count;}
    bool run(bool loaded=false,bool fallback=false) noexcept {
        return ba::invoke(&state,&hooks,fallback?nullptr:&edict,loaded,&result)!=0;
    }
    bool seq(const char* expected) const noexcept {return !std::strcmp(sequence,expected);}
    ba::Result result{};
};
int main(){
    {Fixture f;assert(f.run()&&f.seq("CAF")&&f.result.completed&&
        f.result.converted&&f.result.activated&&f.result.fresh_game_called&&!f.state.busy);}
    {Fixture f;f.hooks.fresh_game=nullptr;assert(f.run(true)&&f.seq("CA")&&
        !f.result.fresh_game_called);}
    {Fixture f;assert(f.run(false,true)&&f.seq("LCAF")&&f.result.lookup.fallback_called);}
    {Fixture f;f.hooks.fresh_game=nullptr;assert(!f.run()&&f.seq("")&&!f.state.failed);}
    {Fixture f;f.entry.server_unknown=nullptr;assert(!f.run()&&f.seq("")&&f.state.failed);}
    {Fixture f;f.null_player=true;assert(!f.run()&&f.seq("C")&&f.state.failed);}
    {Fixture f;f.null_player=true;assert(!f.run(false,true)&&f.seq("L")&&f.state.failed);}
    {Fixture f;f.fail='L';assert(!f.run(false,true)&&f.seq("L")&&f.state.failed);}
    {Fixture f;f.fail='C';assert(!f.run()&&f.seq("C")&&!f.result.converted&&f.state.failed);}
    {Fixture f;f.fail='A';assert(!f.run()&&f.seq("CA")&&!f.result.activated&&f.state.failed);
        f.fail=0;assert(!f.run()&&f.seq("CA")&&!f.state.busy);}
    {Fixture f;f.fail='F';assert(!f.run()&&f.seq("CAF")&&f.result.activated&&
        !f.result.fresh_game_called&&f.state.failed);}
    {Fixture f;f.unregister=true;assert(f.run()&&f.seq("CAF"));assert(!f.run()&&f.seq("CAF"));}
    {Fixture f;f.recurse=true;assert(f.run()&&f.seq("CAF")&&f.nested_refused);}
    {Fixture f;f.mutate='C';assert(!f.run()&&f.seq("C")&&f.state.failed);}
    {Fixture f;f.mutate='A';assert(!f.run()&&f.seq("CA")&&f.result.activated&&f.state.failed);}
    {Fixture f;f.mutate='F';assert(!f.run()&&f.seq("CAF")&&f.result.fresh_game_called&&f.state.failed);}
    {Fixture f;f.mutate='L';assert(!f.run(false,true)&&f.seq("L")&&f.state.failed);}
    {Fixture f;assert(f.run(true)&&f.run(true)&&f.seq("CACA")&&!f.state.failed);}
    std::puts("18 independent base activation cases passed");
}
