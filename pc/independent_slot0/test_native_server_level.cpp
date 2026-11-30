#include "native_server_level.h"
#include "native_server_restore_completion.h"
#include "native_server_client_active.h"
#include "native_server_game_frame.h"
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstring>
#include <limits>
#include <string>
#include <memory>
#include <cstdio>
using namespace sin_port::native_level;
template<class T>void put(void* a,unsigned off,T v){std::memcpy(static_cast<unsigned char*>(a)+off,&v,sizeof(v));}
static void checkpoint(const char* label) noexcept {
    std::fprintf(stderr,"level-test: %s\n",label);
    std::fflush(stderr);
}
struct Fixture{
    // Startup contains ~34 KiB of math arrays plus registry state. This
    // test retains many independent fixtures in main's scope; do not put
    // every copy on the default PE32 thread stack.
    std::unique_ptr<Startup> startup_storage=std::make_unique<Startup>();
    Startup& startup=*startup_storage;
    bool transition=false,finalize=true,load=false,autosave=true,activation_value=false;
    int kind=-1;const char* map="SE1_docks01";unsigned words[4]{1,2,3,4},storage=0,system=0,manager=0;
    State state{};std::string seq;unsigned events=0;void* mutate_hooks=nullptr;
    alignas(4) unsigned char actor[0x3b0]{},removed[0xbc]{},player[0xa0]{};
    Fixture(const Fixture&)=delete;
    Fixture& operator=(const Fixture&)=delete;
    Fixture(Fixture&&)=delete;
    Fixture& operator=(Fixture&&)=delete;
    Fixture(){startup.game_init_complete=true;startup.registry.count=1;startup.registry.systems[0]=&system;
        state.startup=&startup;state.transition=&transition;state.restore_finalize=&finalize;state.load_kind=&kind;state.current_map=&map;state.map_pair_words=words;
        state.transition_vector=&storage;state.transition_capacity=8;state.transition_count=3;state.transition_cache=&storage;
        put(actor,0,sin_port::native_resupply::resupply_vtable);put(removed,0xb8,2u);put(player,0x9c,43);}
    Bindings bind(){
        Bindings b{};b.context=this;
        b.scope=[](void* p,const char* n,bool enter) noexcept ->int{assert(!std::strcmp(n,"CServerGameDLL::LevelInit"));static_cast<Fixture*>(p)->seq+=enter?'[':']';return 1;};
        b.pre_level=[](void* p) noexcept ->int{static_cast<Fixture*>(p)->seq+='P';return 1;};
        b.chapter=[](void* p,const char* map) noexcept ->int{assert(!std::strcmp(map,"SE1_docks01"));static_cast<Fixture*>(p)->seq+='C';return 1;};
        b.filename=[](void*,char* name,unsigned cap) noexcept ->int{assert(cap==260);std::memcpy(name,"save.sav",9);return 1;};
        b.map_event=[](void* p,int d,const char* map,const char* file) noexcept ->int{auto& f=*static_cast<Fixture*>(p);assert(!std::strcmp(map,f.map));assert(d==7?!*file:!std::strcmp(file,"save.sav"));++f.events;f.seq+='E';return 1;};
        b.transition_warning=[](void* p) noexcept ->int{static_cast<Fixture*>(p)->seq+='W';return 1;};
        b.cleanup=[](void* p) noexcept ->int{static_cast<Fixture*>(p)->seq+='D';return 1;};
        b.release=[](void* p,void* a) noexcept ->int{auto& f=*static_cast<Fixture*>(p);assert(a==&f.storage);f.seq+='F';return 1;};
        b.load_saved=[](void* p,const char* map,bool yes,bool* loaded) noexcept ->int{auto& f=*static_cast<Fixture*>(p);assert(!std::strcmp(map,f.map)&&yes&&f.transition);*loaded=f.load;f.seq+='L';return 1;};
        b.parse_entities=[](void* p,const char* text,void* filter,bool activate) noexcept ->int{assert(!std::strcmp(text,"entities")&&!filter&&!activate);static_cast<Fixture*>(p)->seq+='N';return 1;};
        b.restore_transition=[](void* p,const char* old,const char* mark) noexcept ->int{assert(!std::strcmp(old,"SE1_intro03")&&!std::strcmp(mark,"landmark"));static_cast<Fixture*>(p)->seq+='R';return 1;};
        b.finalize_restore=[](void* p) noexcept ->int{static_cast<Fixture*>(p)->seq+='X';return 1;};
        b.autosave_enabled=[](void* p,bool* yes) noexcept ->int{*yes=static_cast<Fixture*>(p)->autosave;return 1;};
        b.find_autosave=[](void* p,void** a) noexcept ->int{*a=static_cast<Fixture*>(p)->actor;return 1;};
        b.queue_direct=[](void* p,void* a,const char* input,float delay,void* activator,void* caller,int id) noexcept ->int{auto& f=*static_cast<Fixture*>(p);assert(a==f.actor&&!activator&&!caller&&!id);if(!std::strcmp(input,"Save")){assert(delay==1);f.seq+='S';}else{assert(!std::strcmp(input,"Kill")&&delay==1.1f);f.seq+='K';}return 1;};
        b.post_level=[](void* p) noexcept ->int{static_cast<Fixture*>(p)->seq+='T';return 1;};
        b.motd=[](void* p) noexcept ->int{static_cast<Fixture*>(p)->seq+='M';return 1;};
        b.delete_queue_count=[](void*,unsigned* n) noexcept ->int{*n=1;return 1;};
        b.delete_warning=[](void* p) noexcept ->int{static_cast<Fixture*>(p)->seq+='w';return 1;};
        b.next_entity=[](void* p,void* prev,void** next) noexcept ->int{auto& f=*static_cast<Fixture*>(p);*next=!prev?f.actor:prev==f.actor?f.removed:nullptr;return 1;};
        b.extent=[](void* p,void* a,unsigned* n) noexcept ->int{auto& f=*static_cast<Fixture*>(p);*n=a==f.actor?sizeof(f.actor):a==f.removed?sizeof(f.removed):sizeof(f.player);return 1;};
        b.entity_scope=[](void* p,bool enter) noexcept ->int{static_cast<Fixture*>(p)->seq+=enter?'(':')';return 1;};
        b.activate=[](void* p,void* a) noexcept ->int{auto& f=*static_cast<Fixture*>(p);assert(a==f.actor);f.seq+='A';return 1;};
        b.system_activate=[](void* p,void* a) noexcept ->int{auto& f=*static_cast<Fixture*>(p);assert(a==&f.system);f.seq+='Y';return 1;};
        b.set_activation_flag=[](void* p,int n) noexcept ->int{assert(!n);static_cast<Fixture*>(p)->seq+='Z';return 1;};
        b.local_player=[](void* p,void** a) noexcept ->int{*a=static_cast<Fixture*>(p)->player;return 1;};
        b.health_event=[](void* p,void* a,int d,int hp) noexcept ->int{auto& f=*static_cast<Fixture*>(p);assert(a==f.player&&d==21&&hp==43);f.seq+='H';return 1;};
        b.activation_cvar=[](void* p,bool* v) noexcept ->int{*v=static_cast<Fixture*>(p)->activation_value;return 1;};
        b.activation_cvar_set=[](void* p,int n) noexcept ->int{assert(!n);static_cast<Fixture*>(p)->seq+='V';return 1;};
        b.manager_activate=[](void* p) noexcept ->int{static_cast<Fixture*>(p)->seq+='G';return 1;};
        return b;
    }
};
static_assert(sizeof(Fixture)<4096,"Level fixture must not embed the startup math tables");
int main(int argc,char** argv){
    checkpoint("entered main");
    assert(argc==3);auto client=LoadLibraryA(argv[1]),server=LoadLibraryA(argv[2]);assert(client&&server);
    auto get=reinterpret_cast<GetApi>(GetProcAddress(server,export_name));assert(get&&!GetProcAddress(client,export_name));const auto* api=get(1,sizeof(Api));assert(api);
    checkpoint("loaded DLLs and level API");
    Fixture f;auto b=f.bind();Result o{};LevelArgs a{f.map,"entities",nullptr,nullptr,false,false};
    assert(api->level_init(&f.state,&a,&b,&o)&&o.completed&&o.descriptor==1&&o.parsed&&!o.load_called&&f.seq=="[PCENTMD]"&&!f.finalize&&f.words[1]==0xffffffffu);
    f.seq.clear();
    assert(api->server_activate(&f.state,&b,&o)&&o.completed&&o.visited==2&&o.skipped==1&&o.activated==1&&o.systems==1&&o.health_event&&f.seq=="w(A)(Y)ZEHVG");
    assert(!api->server_activate(&f.state,&b,&o));
    Fixture saved;saved.transition=true;saved.load=true;b=saved.bind();a={saved.map,"entities","SE1_intro03","landmark",true,false};
    assert(api->level_init(&saved.state,&a,&b,&o)&&o.descriptor==4&&o.load_success&&!o.parsed&&o.restored&&o.finalized&&o.queued==2&&saved.seq=="[PCEWDFLRXSKTMD]");
    assert(api->server_activate(&saved.state,&b,&o)&&o.activation_skipped&&!saved.state.activation_attempted);
    // Phase1857: exercise the *native completion routine*, not a manually
    // cleared flag. All three native subsystems share saved.transition.
    const auto finish_restore=reinterpret_cast<sin_port::native_restore_completion::Invoke>(
        GetProcAddress(server,sin_port::native_restore_completion::export_name));
    assert(finish_restore&&!GetProcAddress(client,sin_port::native_restore_completion::export_name));
    namespace rc=sin_port::native_restore_completion;
    namespace nf=sin_port::native_game_frame;
    const auto frame_get=reinterpret_cast<nf::GetApi>(GetProcAddress(server,nf::export_name));
    assert(frame_get&&!GetProcAddress(client,nf::export_name));
    const auto* frame_api=frame_get(1,sizeof(nf::Api));assert(frame_api);

    // Gated GameFrame must do no work while still restoring.
    struct FrameObserver {bool* transition;std::string sequence;};
    FrameObserver frame_observer{&saved.transition,{}};
    nf::Globals frame_globals{0,0,0,10,.125f,1,80,.125f};
    bool frame_skip=false,frame_profile=false;int frame_double=0,frame_think=0;unsigned frame_depth=0;
    nf::State frame_state{&frame_globals,&saved.transition,&frame_skip,&frame_double,
        &frame_think,&frame_profile,&frame_depth};
    nf::Bindings frame_bind{};frame_bind.context=&frame_observer;
    frame_bind.scope=[](void* p,const char* name,bool enter) noexcept ->int{
        auto& f=*static_cast<FrameObserver*>(p);
        if(!std::strcmp(name,"CServerGameDLL::GameFrame"))f.sequence+=enter?'[':']';
        else if(!std::strcmp(name,"Physics_RunThinkFunctions"))f.sequence+=enter?'(':')';
        else if(!std::strcmp(name,"ServiceEventQueue()"))f.sequence+=enter?'{':'}';
        else assert(false);
        return 1;
    };
    frame_bind.cleanup=[](void* p) noexcept ->int{auto& f=*static_cast<FrameObserver*>(p);assert(!*f.transition);f.sequence+='c';return 1;};
    frame_bind.pre_systems=[](void* p) noexcept ->int{static_cast<FrameObserver*>(p)->sequence+='S';return 1;};
    frame_bind.pre_actors=[](void* p) noexcept ->int{static_cast<FrameObserver*>(p)->sequence+='P';return 1;};
    frame_bind.manager=[](void* p) noexcept ->int{static_cast<FrameObserver*>(p)->sequence+='M';return 1;};
    frame_bind.engine_begin=[](void* p) noexcept ->int{static_cast<FrameObserver*>(p)->sequence+='B';return 1;};
    frame_bind.post_systems=[](void* p) noexcept ->int{static_cast<FrameObserver*>(p)->sequence+='s';return 1;};
    frame_bind.event_service=[](void* p) noexcept ->int{static_cast<FrameObserver*>(p)->sequence+='Q';return 1;};
    frame_bind.post_cleanup=[](void* p) noexcept ->int{static_cast<FrameObserver*>(p)->sequence+='z';return 1;};
    frame_bind.frame_tail=[](void* p) noexcept ->int{static_cast<FrameObserver*>(p)->sequence+='T';return 1;};
    nf::Result frame_out{};
    assert(frame_api->run(false,&frame_state,&frame_bind,&frame_out)&&frame_out.completed&&
           frame_out.transition&&frame_observer.sequence=="[]");
    frame_observer.sequence.clear();

    // LevelInit reset old owned storage; model a fresh handle supplied by the
    // independent save loader after the loaded level's entities were restored.
    saved.storage=0x2000u;
    saved.state.transition_vector=&saved.storage;
    saved.state.transition_cache=&saved.storage;
    saved.state.transition_count=saved.state.transition_capacity=1;
    saved.state.transition_grow=0;
    sin_independent::EntityHandleEntry restored_entries[1]{};
    restored_entries[0].serial=2;
    restored_entries[0].entity=reinterpret_cast<CBaseEntity*>(saved.actor);
    rc::Bindings restored{};
    restored.context=&saved;restored.entries=restored_entries;restored.entry_count=1;
    restored.restore_entity=[](void* p,void* entity) noexcept ->int{
        auto& f=*static_cast<Fixture*>(p);assert(f.transition&&entity==f.actor);
        f.seq+='r';return 1;
    };
    restored.restore_system=[](void* p,void* system) noexcept ->int{
        auto& f=*static_cast<Fixture*>(p);assert(f.transition&&system==&f.system);
        f.seq+='o';return 1;
    };
    b.cleanup=[](void* p) noexcept ->int{
        auto& f=*static_cast<Fixture*>(p);assert(!f.transition);
        f.seq+='D';return 1;
    };
    b.activate=[](void* p,void* entity) noexcept ->int{
        auto& f=*static_cast<Fixture*>(p);assert(!f.transition&&entity==f.actor);
        f.seq+='A';return 1;
    };
    b.system_activate=[](void* p,void* sys) noexcept ->int{
        auto& f=*static_cast<Fixture*>(p);assert(!f.transition&&sys==&f.system);
        f.seq+='Y';return 1;
    };
    saved.seq.clear();
    rc::Result restored_out{};
    assert(finish_restore(&saved.state,&b,&restored,&restored_out)&&restored_out.completed&&
           restored_out.entities_restored==1&&restored_out.systems_restored==1&&
           restored_out.handles_seen==1&&!restored_out.handles_skipped&&
           restored_out.vector_released&&restored_out.flag_cleared&&restored_out.cleanup_called&&
           restored_out.activation.completed&&restored_out.activation.activated==1&&
           restored_out.scopes_entered==2&&restored_out.scopes_closed==2&&
           !saved.transition&&saved.state.activated&&saved.state.transition_count==0&&
           !saved.state.transition_vector&&saved.state.transition_capacity==0&&
           saved.seq=="(r)F(o)Dw(A)(Y)ZEHVG");
    // No duplicate restoration or second activation on repeated inactive finish.
    saved.seq.clear();
    assert(finish_restore(&saved.state,&b,&restored,&restored_out)&&restored_out.inactive&&
           restored_out.completed&&saved.seq.empty());
    // GameFrame now resumes with exactly the same live owned transition bit.
    assert(frame_api->run(false,&frame_state,&frame_bind,&frame_out)&&frame_out.completed&&
           !frame_out.transition&&frame_out.pre_systems&&frame_out.pre_actors&&
           frame_out.event_called&&frame_out.tail&&frame_out.cleanup_calls==3&&
           frame_observer.sequence=="[cSPMB(c)s{Q}czT]");
    // Reverse traversal must consume *live* handle entries. The last valid
    // entry mutates the first entry before it is encountered, invalidating it.
    Fixture mutating;mutating.transition=true;mutating.state.level_ready=true;
    unsigned live_handles[6]{0x5000u,0x6000u,0xffffffffu,0x7002u,0x6001u,0x5000u};
    mutating.state.transition_vector=live_handles;
    mutating.state.transition_cache=live_handles;
    mutating.state.transition_count=mutating.state.transition_capacity=6;
    mutating.state.transition_grow=-1; // externally managed: no release
    sin_independent::EntityHandleEntry live_entries[3]{};
    live_entries[0].serial=5;live_entries[0].entity=reinterpret_cast<CBaseEntity*>(mutating.actor);
    live_entries[1].serial=6;live_entries[1].entity=reinterpret_cast<CBaseEntity*>(mutating.removed);
    live_entries[2].serial=7; // null pointer, must be skipped
    struct RestoreObserver {Fixture* fixture;unsigned* handles;unsigned calls=0;bool fail=false;};
    RestoreObserver mutating_observer{&mutating,live_handles};
    rc::Bindings mutating_bind{};mutating_bind.context=&mutating_observer;
    mutating_bind.entries=live_entries;mutating_bind.entry_count=3;
    mutating_bind.restore_entity=[](void* p,void* entity) noexcept ->int{
        auto& m=*static_cast<RestoreObserver*>(p);
        assert(m.fixture->transition&&entity==m.fixture->actor);
        ++m.calls;m.fixture->seq+='r';
        if(m.handles)m.handles[0]=0x6000u; // not a snapshot: make first entry stale
        return m.fail?0:1;
    };
    mutating_bind.restore_system=[](void* p,void* system) noexcept ->int{
        auto& m=*static_cast<RestoreObserver*>(p);
        assert(m.fixture->transition&&system==&m.fixture->system);
        m.fixture->seq+='o';return 1;
    };
    b=mutating.bind();rc::Result mutating_out{};
    assert(finish_restore(&mutating.state,&b,&mutating_bind,&mutating_out)&&
           mutating_out.handles_seen==6&&mutating_out.handles_skipped==5&&
           mutating_out.entities_restored==1&&mutating_observer.calls==1&&
           live_handles[0]==0x6000u&&mutating_out.systems_restored==1&&
           !mutating_out.vector_released&&mutating.state.transition_vector==live_handles&&
           mutating.state.transition_cache==live_handles&&mutating.state.transition_capacity==6&&
           !mutating.state.transition_count&&!mutating.transition&&
           mutating.seq=="(r)(o)Dw(A)(Y)ZEHVG");

    // Identical valid saved handles are not silently deduplicated.
    Fixture duplicated;duplicated.transition=true;duplicated.state.level_ready=true;
    unsigned duplicate_handles[2]{0x5000u,0x5000u};
    duplicated.state.transition_vector=duplicate_handles;
    duplicated.state.transition_cache=duplicate_handles;
    duplicated.state.transition_count=duplicated.state.transition_capacity=2;
    duplicated.state.transition_grow=-1;
    sin_independent::EntityHandleEntry duplicated_entries[1]{};
    duplicated_entries[0].serial=5;
    duplicated_entries[0].entity=reinterpret_cast<CBaseEntity*>(duplicated.actor);
    RestoreObserver duplicated_observer{&duplicated,nullptr};
    rc::Bindings duplicated_bind=mutating_bind;
    duplicated_bind.context=&duplicated_observer;
    duplicated_bind.entries=duplicated_entries;
    duplicated_bind.entry_count=1;
    b=duplicated.bind();rc::Result duplicated_out{};
    assert(finish_restore(&duplicated.state,&b,&duplicated_bind,&duplicated_out)&&
           duplicated_out.handles_seen==2&&duplicated_out.entities_restored==2&&
           duplicated_observer.calls==2&&!duplicated_out.handles_skipped&&
           duplicated_out.systems_restored==1&&
           duplicated.seq=="(r)(r)(o)Dw(A)(Y)ZEHVG");

    // The entity callback can append an owned game system. The snapshot for
    // OnRestore must be taken only AFTER entity restoration, not at entry.
    Fixture appended;appended.transition=true;appended.state.level_ready=true;
    appended.storage=0x5000u;
    appended.state.transition_vector=&appended.storage;
    appended.state.transition_cache=&appended.storage;
    appended.state.transition_count=appended.state.transition_capacity=1;
    appended.state.transition_grow=-1;
    sin_independent::EntityHandleEntry appended_entries[1]{};
    appended_entries[0].serial=5;
    appended_entries[0].entity=reinterpret_cast<CBaseEntity*>(appended.actor);
    rc::Bindings appended_bind{};
    appended_bind.context=&appended;appended_bind.entries=appended_entries;
    appended_bind.entry_count=1;
    appended_bind.restore_entity=[](void* p,void* entity) noexcept ->int{
        auto& f=*static_cast<Fixture*>(p);
        assert(f.transition&&entity==f.actor&&f.startup.registry.count==1);
        f.seq+='r';
        f.startup.registry.systems[1]=&f.manager;
        f.startup.registry.count=2;
        return 1;
    };
    appended_bind.restore_system=[](void* p,void* system) noexcept ->int{
        auto& f=*static_cast<Fixture*>(p);
        assert(f.transition&&f.startup.registry.count==2);
        if(system==&f.system)f.seq+='o';
        else if(system==&f.manager)f.seq+='p';
        else assert(false);
        return 1;
    };
    b=appended.bind();
    b.system_activate=[](void* p,void* system) noexcept ->int{
        auto& f=*static_cast<Fixture*>(p);
        assert(!f.transition);
        if(system==&f.system)f.seq+='Y';
        else if(system==&f.manager)f.seq+='y';
        else assert(false);
        return 1;
    };
    rc::Result appended_out{};
    assert(finish_restore(&appended.state,&b,&appended_bind,&appended_out)&&
           appended_out.completed&&appended_out.entities_restored==1&&
           appended_out.systems_restored==2&&appended_out.activation.systems==2&&
           appended_out.scopes_entered==3&&appended_out.scopes_closed==3&&
           appended.seq=="(r)(o)(p)Dw(A)(Y)(y)ZEHVG");

    // A vector-release callback can likewise add a system. The count must
    // be captured after release, and the callback order remains observable.
    Fixture release_added;release_added.transition=true;release_added.state.level_ready=true;
    release_added.state.transition_vector=&release_added.storage;
    release_added.state.transition_cache=&release_added.storage;
    release_added.state.transition_count=0;release_added.state.transition_capacity=1;
    release_added.state.transition_grow=0;
    rc::Bindings release_added_bind=appended_bind;
    release_added_bind.context=&release_added;
    release_added_bind.entries=nullptr;release_added_bind.entry_count=0;
    release_added_bind.restore_entity=[](void*,void*) noexcept ->int{
        assert(false);return 0;
    };
    b=release_added.bind();
    b.release=[](void* p,void* addr) noexcept ->int{
        auto& f=*static_cast<Fixture*>(p);assert(addr==&f.storage&&f.transition);
        f.seq+='F';
        f.startup.registry.systems[1]=&f.manager;
        f.startup.registry.count=2;
        return 1;
    };
    b.system_activate=[](void* p,void* system) noexcept ->int{
        auto& f=*static_cast<Fixture*>(p);assert(!f.transition);
        if(system==&f.system)f.seq+='Y';
        else if(system==&f.manager)f.seq+='y';
        else assert(false);
        return 1;
    };
    rc::Result release_added_out{};
    assert(finish_restore(&release_added.state,&b,&release_added_bind,&release_added_out)&&
           release_added_out.completed&&release_added_out.vector_released&&
           release_added_out.systems_restored==2&&release_added_out.activation.systems==2&&
           release_added.seq=="F(o)(p)Dw(A)(Y)(y)ZEHVG");

    // A restoration callback failure is not a successful load; its engine
    // scope is still closed, state stays active, and repeated delivery fails.
    Fixture rejected;rejected.transition=true;rejected.state.level_ready=true;
    rejected.storage=0x5000u;rejected.state.transition_vector=&rejected.storage;
    rejected.state.transition_capacity=rejected.state.transition_count=1;
    rejected.state.transition_grow=-1;
    sin_independent::EntityHandleEntry reject_entries[1]{};
    reject_entries[0].serial=5;reject_entries[0].entity=reinterpret_cast<CBaseEntity*>(rejected.actor);
    RestoreObserver rejected_observer{&rejected,nullptr,0,true};
    rc::Bindings reject_bind=mutating_bind;reject_bind.context=&rejected_observer;
    reject_bind.entries=reject_entries;reject_bind.entry_count=1;
    b=rejected.bind();rc::Result rejected_out{};
    assert(!finish_restore(&rejected.state,&b,&reject_bind,&rejected_out)&&
           rejected_out.aborted&&rejected_out.scopes_entered==1&&
           rejected_out.scopes_closed==1&&rejected_out.entities_restored==0&&
           rejected.transition&&rejected.state.failed&&!rejected.state.activated&&
           rejected.seq=="(r)");
    assert(!finish_restore(&rejected.state,&b,&reject_bind,&rejected_out)&&
           rejected.seq=="(r)"&&rejected.transition);

    // Empty restored-entity list still notifies game systems, clears the flag
    // and activates; non-null callbacks are required even when count is zero.
    Fixture empty;empty.transition=true;empty.state.level_ready=true;
    empty.state.transition_vector=nullptr;empty.state.transition_cache=nullptr;
    empty.state.transition_count=empty.state.transition_capacity=0;
    empty.state.transition_grow=-1;
    rc::Bindings empty_bind{};empty_bind.context=&empty;
    empty_bind.restore_entity=[](void*,void*) noexcept ->int{assert(false);return 0;};
    empty_bind.restore_system=[](void* p,void* sys) noexcept ->int{
        auto& f=*static_cast<Fixture*>(p);assert(f.transition&&sys==&f.system);
        f.seq+='o';return 1;
    };
    b=empty.bind();rc::Result empty_out{};
    assert(finish_restore(&empty.state,&b,&empty_bind,&empty_out)&&
           empty_out.completed&&empty_out.handles_seen==0&&
           empty_out.entities_restored==0&&empty_out.systems_restored==1&&
           empty_out.flag_cleared&&!empty.transition&&
           empty.seq=="(o)Dw(A)(Y)ZEHVG");
    // Active restore must refuse missing bindings without false clearing.
    Fixture precondition;precondition.transition=true;
    precondition.state.level_ready=true;b=precondition.bind();
    rc::Result refused_out{};
    assert(!finish_restore(&precondition.state,&b,nullptr,&refused_out)&&
           precondition.transition&&!precondition.state.failed&&precondition.seq.empty());

    // Owned-vector release failure is partial state. Do not notify systems,
    // clear the flag, activate, or attempt an automatic retry.
    Fixture release_failure;release_failure.transition=true;release_failure.state.level_ready=true;
    release_failure.storage=0x5000u;
    release_failure.state.transition_vector=&release_failure.storage;
    release_failure.state.transition_capacity=release_failure.state.transition_count=1;
    release_failure.state.transition_grow=0;
    sin_independent::EntityHandleEntry release_entries[1]{};
    release_entries[0].serial=5;release_entries[0].entity=reinterpret_cast<CBaseEntity*>(release_failure.actor);
    RestoreObserver release_observer{&release_failure,nullptr};
    rc::Bindings release_bind=mutating_bind;release_bind.context=&release_observer;
    release_bind.entries=release_entries;release_bind.entry_count=1;
    b=release_failure.bind();
    b.release=[](void* p,void* addr) noexcept ->int{
        auto& f=*static_cast<Fixture*>(p);assert(addr==&f.storage);f.seq+='!';return 0;
    };
    rc::Result release_out{};
    assert(!finish_restore(&release_failure.state,&b,&release_bind,&release_out)&&
           release_out.aborted&&release_out.entities_restored==1&&!release_out.systems_restored&&
           !release_out.flag_cleared&&!release_out.cleanup_called&&
           release_failure.transition&&release_failure.state.failed&&!release_failure.state.activated&&
           release_failure.seq=="(r)!");
    // Cleanup fails AFTER the completion helper clears the restore bit.
    // Previously a second invocation incorrectly returned inactive-success.
    Fixture cleanup_failed;cleanup_failed.transition=true;
    cleanup_failed.state.level_ready=true;
    cleanup_failed.state.transition_vector=nullptr;
    cleanup_failed.state.transition_cache=nullptr;
    cleanup_failed.state.transition_count=cleanup_failed.state.transition_capacity=0;
    cleanup_failed.state.transition_grow=-1;
    rc::Bindings empty_failed{};
    empty_failed.context=&cleanup_failed;
    empty_failed.restore_entity=[](void*,void*) noexcept ->int{assert(false);return 0;};
    empty_failed.restore_system=[](void* p,void* system) noexcept ->int{
        auto& f=*static_cast<Fixture*>(p);
        assert(f.transition&&system==&f.system);
        f.seq+='o';return 1;
    };
    b=cleanup_failed.bind();
    b.cleanup=[](void* p) noexcept ->int{
        auto& f=*static_cast<Fixture*>(p);assert(!f.transition);
        f.seq+='!';return 0;
    };
    rc::Result cleanup_failed_out{};
    assert(!finish_restore(&cleanup_failed.state,&b,&empty_failed,&cleanup_failed_out)&&
           cleanup_failed_out.aborted&&cleanup_failed_out.flag_cleared&&
           !cleanup_failed_out.cleanup_called&&!cleanup_failed_out.completed&&
           cleanup_failed.state.failed&&!cleanup_failed.transition&&
           !cleanup_failed.state.activation_attempted&&cleanup_failed.seq=="(o)!");
    assert(!finish_restore(&cleanup_failed.state,&b,&empty_failed,&cleanup_failed_out)&&
           !cleanup_failed_out.completed&&!cleanup_failed_out.inactive&&
           cleanup_failed.seq=="(o)!"&&!cleanup_failed.state.activated);

    // Activation failure also happens after flag-clear and successful
    // completion cleanup. A second call must not claim success or retry.
    Fixture activation_failed;activation_failed.transition=true;
    activation_failed.state.level_ready=true;
    activation_failed.state.transition_vector=nullptr;
    activation_failed.state.transition_cache=nullptr;
    activation_failed.state.transition_count=activation_failed.state.transition_capacity=0;
    activation_failed.state.transition_grow=-1;
    rc::Bindings activation_failed_bind=empty_failed;
    activation_failed_bind.context=&activation_failed;
    b=activation_failed.bind();
    b.delete_queue_count=[](void* p,unsigned*) noexcept ->int{
        auto& f=*static_cast<Fixture*>(p);assert(!f.transition);
        f.seq+='!';return 0;
    };
    rc::Result activation_failed_out{};
    assert(!finish_restore(&activation_failed.state,&b,&activation_failed_bind,&activation_failed_out)&&
           activation_failed_out.aborted&&activation_failed_out.flag_cleared&&
           activation_failed_out.cleanup_called&&!activation_failed_out.completed&&
           activation_failed.state.failed&&activation_failed.state.activation_attempted&&
           !activation_failed.transition&&!activation_failed.state.activated&&
           activation_failed.seq=="(o)D!");
    assert(!finish_restore(&activation_failed.state,&b,&activation_failed_bind,&activation_failed_out)&&
           !activation_failed_out.inactive&&!activation_failed_out.completed&&
           activation_failed.seq=="(o)D!"&&!activation_failed.state.activated);

    // Busy owners must not report successful inactive completion.
    Fixture busy_inactive;
    busy_inactive.state.busy=true;
    b=busy_inactive.bind();
    rc::Result busy_inactive_out{};
    assert(!finish_restore(&busy_inactive.state,&b,&empty_failed,&busy_inactive_out)&&
           !busy_inactive_out.inactive&&!busy_inactive_out.completed&&
           busy_inactive.seq.empty());

    // The verified ServerGameClients003 slot2 is ClientActive(edict*,bool).
    // Compose its independently owned choreography around the same complete
    // restore owner; DO NOT install this test-only export as a retail vtable.
    namespace ca=sin_port::native_client_active;
    const auto client_active=reinterpret_cast<ca::Invoke>(
        GetProcAddress(server,ca::export_name));
    assert(client_active&&!GetProcAddress(client,ca::export_name));
    checkpoint("restore completion cases passed; ClientActive cases begin");
    Fixture outer;outer.transition=true;outer.load=true;
    b=outer.bind();a={outer.map,"entities","SE1_intro03","landmark",true,false};
    assert(api->level_init(&outer.state,&a,&b,&o)&&o.completed&&outer.transition);
    outer.storage=0x5000u;
    outer.state.transition_vector=&outer.storage;
    outer.state.transition_cache=&outer.storage;
    outer.state.transition_count=outer.state.transition_capacity=1;
    outer.state.transition_grow=0;
    sin_independent::EntityHandleEntry outer_entries[1]{};
    outer_entries[0].serial=5;
    outer_entries[0].entity=reinterpret_cast<CBaseEntity*>(outer.actor);
    rc::Bindings outer_restore{};
    outer_restore.context=&outer;outer_restore.entries=outer_entries;
    outer_restore.entry_count=1;
    outer_restore.restore_entity=[](void* p,void* entity) noexcept ->int{
        auto& f=*static_cast<Fixture*>(p);
        assert(f.transition&&entity==f.actor);f.seq+='r';return 1;
    };
    outer_restore.restore_system=[](void* p,void* system) noexcept ->int{
        auto& f=*static_cast<Fixture*>(p);
        assert(f.transition&&system==&f.system);f.seq+='o';return 1;
    };
    ca::Bindings outer_bind{};
    outer_bind.context=&outer;outer_bind.restore=&outer_restore;
    outer_bind.base_client_active=[](void* p,void* edict,bool loaded_game) noexcept ->int{
        auto& f=*static_cast<Fixture*>(p);
        assert(f.state.level_ready&&edict==f.player);
        assert(loaded_game?f.transition:!f.transition);
        f.seq+='b';return 1;
    };
    outer_bind.sort_simulation_thinks=[](void* p) noexcept ->int{
        auto& f=*static_cast<Fixture*>(p);
        assert(!f.transition&&f.state.activated);
        f.seq+='t';return 1;
    };
    outer_bind.resolve_player=[](void* p,void* edict,void** player) noexcept ->int{
        auto& f=*static_cast<Fixture*>(p);
        f.seq+='p';
        assert(!f.transition);
        *player=edict==f.player?f.actor:nullptr;
        return 1;
    };
    outer_bind.refresh_looping_sounds=[](void* p,void* player) noexcept ->int{
        auto& f=*static_cast<Fixture*>(p);
        assert(!f.transition&&f.state.activated&&player==f.actor);
        f.seq+='l';return 1;
    };
    outer_bind.scene_client_active=[](void* p,void* player) noexcept ->int{
        auto& f=*static_cast<Fixture*>(p);
        assert(!f.transition&&player==f.actor);
        f.seq+='s';return 1;
    };
    ca::State outer_state{};
    ca::Result outer_result{};
    outer.seq.clear();
    assert(client_active(&outer_state,&outer.state,&b,outer.player,true,&outer_bind,&outer_result)&&
           outer_result.completed&&outer_result.base_called&&outer_result.restore_called&&
           outer_result.restore.completed&&outer_result.restore.flag_cleared&&
           outer_result.restore.activation.activated==1&&outer_result.sorted&&
           outer_result.player_resolved&&outer_result.sound_checked&&
           outer_result.scene_notified&&outer_result.player==outer.actor&&
           outer_state.successful_calls==1&&!outer_state.busy&&!outer_state.failed&&
           !outer.transition&&outer.state.activated&&
           outer.seq=="b(r)F(o)Dw(A)(Y)ZEHVGtpls");
    // ClientActive is allowed per-client even after restoration. The inner
    // restore must be inactive and must NOT re-run server activation.
    outer.seq.clear();
    assert(client_active(&outer_state,&outer.state,&b,outer.player,false,&outer_bind,&outer_result)&&
           outer_result.completed&&outer_result.restore.inactive&&
           outer_state.successful_calls==2&&outer.seq=="btpls");
    // Native SimThink sorting operates on independently owned 16-bit list
    // indices and inverse positions. No foreign engine list is touched.
    namespace st=sin_port::native_simthink;
    const auto native_sort=reinterpret_cast<st::Invoke>(
        GetProcAddress(server,st::export_name));
    assert(native_sort&&!GetProcAddress(client,st::export_name));
    std::uint16_t active_order[4]{3u,0u,2u,1u};
    std::uint16_t inverse_order[4]{0xffffu,0xffffu,0xffffu,0xffffu};
    struct ThinkTimes {
        float by_index[4]{5.f,1.f,10.f,3.f};
        unsigned queried=0;
        bool fail=false;
        std::uint16_t* mutate_indices=nullptr;
        st::State* mutate_descriptor=nullptr;
        std::uint16_t* mutate_inverse=nullptr;
    } think_times;
    st::Bindings think_bind{};
    think_bind.context=&think_times;
    think_bind.next_think_time=[](void* p,std::uint16_t index,float* next) noexcept ->int{
        auto& f=*static_cast<ThinkTimes*>(p);
        assert(index<4u && next);
        ++f.queried;
        if(f.mutate_indices)f.mutate_indices[0]=3u;
        if(f.mutate_descriptor)++f.mutate_descriptor->count;
        if(f.mutate_inverse)f.mutate_inverse[2]=8u;
        if(f.fail)return 0;
        *next=f.by_index[index];
        return 1;
    };
    st::State sorted_order{active_order,4u,4u,inverse_order,4u};
    st::Result sort_result{};
    assert(native_sort(&sorted_order,&think_bind,&sort_result)&&
           sort_result.completed&&sort_result.visited==4u&&sort_result.sorted&&
           sort_result.reversed==4u&&!sort_result.equal_time_pairs&&
           think_times.queried==4u&&
           active_order[0]==1u&&active_order[1]==3u&&
           active_order[2]==0u&&active_order[3]==2u&&
           inverse_order[0]==2u&&inverse_order[1]==0u&&
           inverse_order[2]==3u&&inverse_order[3]==1u);
    // ClientActive uses this same loaded DLL's native sort as one
    // coherent stage, not a second unrelated callback or a fake stub.
    active_order[0]=3u;active_order[1]=0u;
    active_order[2]=2u;active_order[3]=1u;
    for(auto& position:inverse_order)position=0xffffu;
    const auto foreign_sort=outer_bind.sort_simulation_thinks;
    outer_bind.sort_simulation_thinks=nullptr;
    outer_bind.native_sort_state=&sorted_order;
    outer_bind.native_sort_bindings=&think_bind;
    outer.seq.clear();
    assert(client_active(&outer_state,&outer.state,&b,outer.player,false,&outer_bind,&outer_result)&&
           outer_result.completed&&outer_result.restore.inactive&&
           outer_result.native_sort_used&&outer_result.sorted&&
           outer_result.sort.completed&&outer_result.sort.reversed==4u&&
           outer_state.successful_calls==3u&&
           active_order[0]==1u&&active_order[1]==3u&&
           active_order[2]==0u&&active_order[3]==2u&&
           outer.seq=="bpls");
    // Disallow mixing two independent sorting owners in one call.
    ca::Bindings confused_sort=outer_bind;
    confused_sort.sort_simulation_thinks=foreign_sort;
    ca::State sort_refusal{};
    ca::Result sort_refusal_result{};
    outer.seq.clear();
    assert(!client_active(&sort_refusal,&outer.state,&b,outer.player,false,
                          &confused_sort,&sort_refusal_result)&&
           !sort_refusal.failed&&outer.seq.empty());
    outer_bind.sort_simulation_thinks=foreign_sort;
    outer_bind.native_sort_state=nullptr;
    outer_bind.native_sort_bindings=nullptr;

    // Duplicate/out-of-range index and invalid timestamps must refuse
    // *without modifying* either live list or the inverse map.
    std::uint16_t reject_order[3]{2u,2u,1u};
    std::uint16_t reject_inverse[4]{9u,9u,9u,9u};
    st::State reject_sort{reject_order,3u,3u,reject_inverse,4u};
    st::Result reject_sort_result{};
    const auto queries_before=think_times.queried;
    assert(!native_sort(&reject_sort,&think_bind,&reject_sort_result)&&
           !reject_sort_result.completed&&think_times.queried==queries_before&&
           reject_order[0]==2u&&reject_order[1]==2u&&
           reject_inverse[0]==9u&&reject_inverse[2]==9u);
    reject_order[1]=4u;
    assert(!native_sort(&reject_sort,&think_bind,&reject_sort_result)&&
           !reject_sort_result.completed&&reject_inverse[0]==9u);
    reject_order[1]=0u;
    think_times.fail=true;
    assert(!native_sort(&reject_sort,&think_bind,&reject_sort_result)&&
           !reject_sort_result.completed&&reject_order[0]==2u&&
           reject_order[1]==0u&&reject_inverse[0]==9u);
    think_times.fail=false;
    think_times.by_index[0]=std::numeric_limits<float>::quiet_NaN();
    assert(!native_sort(&reject_sort,&think_bind,&reject_sort_result)&&
           !reject_sort_result.completed&&reject_inverse[0]==9u);
    think_times.by_index[0]=5.f;
    // If a host callback changes the live active-index list, refuse
    // stale-sort commit. Do not write to the inverse-position map.
    think_times.mutate_indices=reject_order;
    assert(!native_sort(&reject_sort,&think_bind,&reject_sort_result)&&
           !reject_sort_result.completed&&reject_order[0]==3u&&
           reject_order[1]==0u&&reject_inverse[0]==9u);
    think_times.mutate_indices=nullptr;
    reject_order[0]=2u;
    // Callback mutation of the list descriptor must NOT drive longer
    // loops or writes than the originally validated owned allocation.
    think_times.mutate_descriptor=&reject_sort;
    const auto queries_before_descriptor=think_times.queried;
    assert(!native_sort(&reject_sort,&think_bind,&reject_sort_result)&&
           !reject_sort_result.completed&&reject_sort.count==4u&&
           think_times.queried==queries_before_descriptor+1u&&!reject_sort.busy&&
           reject_order[0]==2u&&reject_order[1]==0u&&
           reject_order[2]==1u&&reject_inverse[0]==9u);
    think_times.mutate_descriptor=nullptr;
    reject_sort.count=3u;
    // Inverse mapping is owner state too. A callback that mutates a
    // visited slot cannot be overwritten by the sorted-index commit.
    think_times.mutate_inverse=reject_inverse;
    assert(!native_sort(&reject_sort,&think_bind,&reject_sort_result)&&
           !reject_sort_result.completed&&reject_inverse[2]==8u&&
           reject_inverse[0]==9u&&reject_order[0]==2u&&
           reject_order[1]==0u&&reject_order[2]==1u);
    think_times.mutate_inverse=nullptr;
    reject_inverse[2]=9u;
    // Mutating just a pointer field must also abort before live writes.
    std::uint16_t moved_order[3]{3u,3u,3u};
    st::Bindings pointer_mutator=think_bind;
    struct PointerMutation {st::State* state;std::uint16_t* target;};
    PointerMutation changed_pointer{&reject_sort,moved_order};
    pointer_mutator.context=&changed_pointer;
    pointer_mutator.next_think_time=[](void* p,std::uint16_t,float* next) noexcept ->int{
        auto& m=*static_cast<PointerMutation*>(p);
        m.state->active_indices=m.target;*next=1.f;return 1;
    };
    assert(!native_sort(&reject_sort,&pointer_mutator,&reject_sort_result)&&
           !reject_sort_result.completed&&
           reject_sort.active_indices==moved_order&&
           moved_order[0]==3u&&moved_order[1]==3u&&
           reject_order[0]==2u&&reject_order[1]==0u&&
           reject_inverse[0]==9u);
    reject_sort.active_indices=reject_order;
    // Equal-time sorting is deterministic here but not claimed
    // byte-identical to the original CRT qsort tie permutation.
    think_times.by_index[2]=5.f;
    assert(native_sort(&reject_sort,&think_bind,&reject_sort_result)&&
           reject_sort_result.completed&&reject_sort_result.equal_time_pairs==1u&&
           reject_sort_result.tie_order_not_original_verified&&
           reject_order[0]==1u&&reject_order[1]==2u&&reject_order[2]==0u&&
           reject_inverse[0]==2u&&reject_inverse[1]==0u&&
           reject_inverse[2]==1u);
    think_times.by_index[2]=10.f;

    // Empty and singleton sorted lists do not need a time resolver.
    std::uint16_t single_order[1]{2u};
    std::uint16_t single_inverse[4]{9u,9u,9u,9u};
    st::State empty_sort{nullptr,0u,0u,nullptr,0u};
    assert(native_sort(&empty_sort,nullptr,&sort_result)&&
           sort_result.completed&&!sort_result.visited&&!sort_result.reversed);
    st::State singleton_sort{single_order,1u,1u,single_inverse,4u};
    assert(native_sort(&singleton_sort,nullptr,&sort_result)&&
           sort_result.completed&&sort_result.visited==1u&&
           single_inverse[2]==0u&&single_order[0]==2u);
    // A next-think time resolver is permitted to re-enter host code, but
    // must not recursively sort the same owned active/inverse list. The
    // busy guard is restored on successful and failed calls.
    struct RecursiveTime {
        st::State* state;
        st::Invoke invoke;
        const st::Bindings* hooks;
        unsigned queries=0;
        bool nested_refused=false;
        bool reject_clock=false;
    };
    std::uint16_t recurse_order[2]{0u,1u};
    std::uint16_t recurse_inverse[2]{9u,9u};
    st::State recurse_state{recurse_order,2u,2u,recurse_inverse,2u};
    RecursiveTime recursive{&recurse_state,native_sort,nullptr};
    st::Bindings recursive_hooks{};
    recursive_hooks.context=&recursive;
    recursive_hooks.next_think_time=[](void* context,std::uint16_t index,float* next) noexcept ->int{
        auto& f=*static_cast<RecursiveTime*>(context);
        ++f.queries;
        if(!f.nested_refused) {
            st::Result nested{};
            f.nested_refused=!f.invoke(f.state,f.hooks,&nested)&&
                              !nested.completed&&f.state->busy;
        }
        if(f.reject_clock)return 0;
        *next=index==0u?5.f:1.f;
        return 1;
    };
    recursive.hooks=&recursive_hooks;
    recurse_state.busy=true;
    st::Result recurse_out{};
    assert(!native_sort(&recurse_state,&recursive_hooks,&recurse_out)&&
           !recurse_out.completed&&recurse_order[0]==0u&&
           recurse_inverse[0]==9u&&recurse_state.busy);
    recurse_state.busy=false;
    assert(native_sort(&recurse_state,&recursive_hooks,&recurse_out)&&
           recurse_out.completed&&recursive.nested_refused&&
           recursive.queries==2u&&!recurse_state.busy&&
           recurse_order[0]==1u&&recurse_order[1]==0u&&
           recurse_inverse[0]==1u&&recurse_inverse[1]==0u);
    recursive.reject_clock=true;
    assert(!native_sort(&recurse_state,&recursive_hooks,&recurse_out)&&
           !recurse_out.completed&&!recurse_state.busy);
    recursive.reject_clock=false;
    assert(native_sort(&recurse_state,&recursive_hooks,&recurse_out)&&
           recurse_out.completed&&!recurse_state.busy);
    // The admitted clock function and context remain valid for the
    // current sort even if the owner unregisters them during a callback.
    std::uint16_t clock_order[2]{1u,0u};
    std::uint16_t clock_inverse[2]{1u,0u};
    st::State clock_state{clock_order,2u,2u,clock_inverse,2u};
    struct ClockUnregister {st::Bindings* hooks;unsigned queries=0;};
    st::Bindings clock_hooks{};
    ClockUnregister clock_owner{&clock_hooks};
    clock_hooks.context=&clock_owner;
    clock_hooks.next_think_time=[](void* context,std::uint16_t index,float* next) noexcept ->int{
        auto& f=*static_cast<ClockUnregister*>(context);
        ++f.queries;
        f.hooks->next_think_time=nullptr;
        f.hooks->context=nullptr;
        *next=static_cast<float>(index);
        return 1;
    };
    st::Result clock_result{};
    assert(native_sort(&clock_state,&clock_hooks,&clock_result)&&
           clock_result.completed&&clock_owner.queries==2u&&!clock_state.busy&&
           clock_order[0]==0u&&clock_order[1]==1u&&
           clock_inverse[0]==0u&&clock_inverse[1]==1u);
    assert(!native_sort(&clock_state,&clock_hooks,&clock_result)&&
           !clock_result.completed&&clock_owner.queries==2u&&!clock_state.busy);
    // Independent player identity lookup must use host-owned edict/unknown
    // relationships, never dereference the original Source edict vtable.
    namespace cp=sin_port::native_client_player;
    const auto native_player=reinterpret_cast<cp::Invoke>(
        GetProcAddress(server,cp::export_name));
    assert(native_player&&!GetProcAddress(client,cp::export_name));
    cp::Entry player_entries[2]{
        {outer.player,&outer.manager,outer.actor},
        {&outer.system,nullptr,outer.actor}
    };
    cp::Registry player_registry{player_entries,2u};
    cp::Result player_result{};
    assert(native_player(&player_registry,outer.player,nullptr,&player_result)&&
           player_result.completed&&player_result.entry_found&&
           player_result.unknown_present&&!player_result.fallback_called&&
           player_result.player==outer.actor);
    assert(native_player(&player_registry,&outer.system,nullptr,&player_result)&&
           player_result.completed&&player_result.entry_found&&
           !player_result.unknown_present&&!player_result.player);
    assert(!native_player(&player_registry,&outer.startup,nullptr,&player_result)&&
           !player_result.completed&&!player_result.player);
    cp::Entry duplicate_players[2]{player_entries[0],player_entries[0]};
    cp::Registry duplicate_registry{duplicate_players,2u};
    assert(!native_player(&duplicate_registry,outer.player,nullptr,&player_result)&&
           !player_result.completed);
    cp::Registry malformed_registry{nullptr,1u};
    assert(!native_player(&malformed_registry,outer.player,nullptr,&player_result)&&
           !player_result.completed);
    assert(!native_player(nullptr,outer.player,nullptr,&player_result)&&
           !player_result.completed);
    cp::Registry too_many_registry{player_entries,cp::maximum_entries+1u};
    assert(!native_player(&too_many_registry,outer.player,nullptr,&player_result)&&
           !player_result.completed);
    assert(!native_player(&player_registry,nullptr,nullptr,&player_result)&&
           !player_result.completed);
    cp::Bindings player_fallback{};
    player_fallback.context=&outer;
    player_fallback.null_edict=[](void* p,void** found) noexcept ->int{
        auto& f=*static_cast<Fixture*>(p);
        assert(found);f.seq+='n';*found=f.player;return 1;
    };
    outer.seq.clear();
    assert(native_player(&player_registry,nullptr,&player_fallback,&player_result)&&
           player_result.completed&&player_result.fallback_called&&
           player_result.entry_found&&player_result.player==outer.actor&&
           outer.seq=="n");
    player_fallback.null_edict=[](void*,void** found) noexcept ->int{
        *found=nullptr;return 1;
    };
    assert(native_player(&player_registry,nullptr,&player_fallback,&player_result)&&
           player_result.completed&&player_result.fallback_called&&
           !player_result.entry_found&&!player_result.player);
    player_fallback.null_edict=[](void*,void**) noexcept ->int{return 0;};
    assert(!native_player(&player_registry,nullptr,&player_fallback,&player_result)&&
           !player_result.completed);

    // The host fallback can synchronously re-enter the owner registry.
    // Count or backing-pointer replacement must refuse without reading
    // potentially invalid metadata or using an unverified player.
    cp::Registry changing_registry{player_entries,2u};
    struct PlayerMutation {cp::Registry* registry;void* edict;const cp::Entry* replacement;};
    PlayerMutation player_mutation{&changing_registry,outer.player,duplicate_players};
    cp::Bindings mutating_fallback{};
    mutating_fallback.context=&player_mutation;
    mutating_fallback.null_edict=[](void* context,void** found) noexcept ->int{
        auto& m=*static_cast<PlayerMutation*>(context);
        m.registry->count=cp::maximum_entries+1u;
        *found=m.edict;return 1;
    };
    assert(!native_player(&changing_registry,nullptr,&mutating_fallback,&player_result)&&
           !player_result.completed);
    changing_registry.count=2u;
    mutating_fallback.null_edict=[](void* context,void** found) noexcept ->int{
        auto& m=*static_cast<PlayerMutation*>(context);
        m.registry->entries=m.replacement;*found=m.edict;return 1;
    };
    assert(!native_player(&changing_registry,nullptr,&mutating_fallback,&player_result)&&
           !player_result.completed);
    changing_registry.entries=player_entries;

    // Re-enter the actual independently loaded ClientActive export with
    // the native player identity graph as the ONLY player resolver.
    cp::Bindings known_player_fallback{};
    known_player_fallback.context=&outer;
    known_player_fallback.null_edict=[](void* p,void** found) noexcept ->int{
        *found=static_cast<Fixture*>(p)->player;return 1;
    };
    const auto foreign_player=outer_bind.resolve_player;
    outer_bind.resolve_player=nullptr;
    outer_bind.native_players=&player_registry;
    outer_bind.native_player_bindings=&known_player_fallback;
    outer.seq.clear();
    assert(client_active(&outer_state,&outer.state,&b,outer.player,false,
                         &outer_bind,&outer_result)&&
           outer_result.completed&&outer_result.native_player_used&&
           outer_result.player_resolved&&outer_result.player==outer.actor&&
           outer_result.player_lookup.entry_found&&
           outer_result.player_lookup.unknown_present&&
           outer_state.successful_calls==4u&&outer.seq=="btls");
    ca::Bindings two_owners=outer_bind;
    two_owners.resolve_player=foreign_player;
    ca::State two_owners_state{};
    outer.seq.clear();
    assert(!client_active(&two_owners_state,&outer.state,&b,outer.player,false,
                          &two_owners,&outer_result)&&
           !two_owners_state.failed&&outer.seq.empty());
    outer_bind.resolve_player=foreign_player;
    outer_bind.native_players=nullptr;
    outer_bind.native_player_bindings=nullptr;

    // The base ClientActive callback may modify the caller's hook table,
    // such as unregistering original engine services during savegame load.
    // Previously a valid admission could then call a null later-stage
    // hook. The invocation must use its validated entry-time snapshot.
    ca::Bindings mutable_call=outer_bind;
    outer.mutate_hooks=&mutable_call;
    mutable_call.base_client_active=[](void* context,void* edict,bool loaded_game) noexcept ->int{
        auto& f=*static_cast<Fixture*>(context);
        assert(f.mutate_hooks&&edict==f.player&&!loaded_game);
        auto& hooks=*static_cast<ca::Bindings*>(f.mutate_hooks);
        f.seq+='b';
        hooks.sort_simulation_thinks=nullptr;
        hooks.resolve_player=nullptr;
        hooks.refresh_looping_sounds=nullptr;
        hooks.scene_client_active=nullptr;
        hooks.restore=nullptr;
        return 1;
    };
    outer.seq.clear();
    ca::Result snapshot_result{};
    assert(client_active(&outer_state,&outer.state,&b,outer.player,false,
                         &mutable_call,&snapshot_result)&&
           snapshot_result.completed&&snapshot_result.restore.inactive&&
           snapshot_result.sorted&&snapshot_result.player_resolved&&
           snapshot_result.sound_checked&&snapshot_result.scene_notified&&
           snapshot_result.player==outer.actor&&
           outer_state.successful_calls==5u&&outer.seq=="btpls");
    outer.mutate_hooks=nullptr;
    outer.seq.clear();
    assert(!client_active(&outer_state,&outer.state,&b,outer.player,false,
                          &mutable_call,&snapshot_result)&&
           !outer_state.failed&&outer.seq.empty());

    // The source interface permits a null edict; the actual engine path
    // may resolve player zero. Preserve a host-chosen null player instead
    // of manufacturing an actor in the test adapter.
    outer_bind.base_client_active=[](void* p,void* edict,bool loaded_game) noexcept ->int{
        auto& f=*static_cast<Fixture*>(p);
        assert(!f.transition&&!edict&&!loaded_game);f.seq+='b';return 1;
    };
    outer_bind.resolve_player=[](void* p,void* edict,void** player) noexcept ->int{
        assert(!edict);static_cast<Fixture*>(p)->seq+='p';*player=nullptr;return 1;
    };
    outer_bind.refresh_looping_sounds=[](void* p,void* player) noexcept ->int{
        assert(!player);static_cast<Fixture*>(p)->seq+='l';return 1;
    };
    outer_bind.scene_client_active=[](void* p,void* player) noexcept ->int{
        assert(!player);static_cast<Fixture*>(p)->seq+='s';return 1;
    };
    outer.seq.clear();
    assert(client_active(&outer_state,&outer.state,&b,nullptr,false,&outer_bind,&outer_result)&&
           outer_result.completed&&outer_result.restore.inactive&&
           !outer_result.player&&outer_state.successful_calls==6&&
           outer.seq=="btpls");

    // All required owner-leaf bindings are fail-closed, even outside a
    // restore, and a partial base failure prevents automatic replay.
    Fixture outer_rejected;outer_rejected.state.level_ready=true;
    ca::State outer_refused{};
    ca::Bindings missing_outer=outer_bind;missing_outer.context=&outer_rejected;
    missing_outer.scene_client_active=nullptr;
    auto rb=outer_rejected.bind();
    ca::Result refused_outer{};
    assert(!client_active(&outer_refused,&outer_rejected.state,&rb,outer_rejected.player,false,
                          &missing_outer,&refused_outer)&&
           !outer_refused.failed&&outer_rejected.seq.empty());
    missing_outer.scene_client_active=outer_bind.scene_client_active;
    missing_outer.base_client_active=[](void* p,void*,bool) noexcept ->int{
        auto& f=*static_cast<Fixture*>(p);f.seq+='!';return 0;
    };
    assert(!client_active(&outer_refused,&outer_rejected.state,&rb,outer_rejected.player,
                          false,&missing_outer,&refused_outer)&&
           refused_outer.aborted&&outer_refused.failed&&outer_rejected.state.failed&&
           outer_rejected.seq=="!");
    assert(!client_active(&outer_refused,&outer_rejected.state,&rb,outer_rejected.player,
                          false,&missing_outer,&refused_outer)&&outer_rejected.seq=="!");

    // Post-restoration failures also remain terminal: the flag may
    // already be clear and the restore routine may already have finished.
    Fixture post_outer;post_outer.transition=false;
    post_outer.state.level_ready=true;post_outer.state.activated=true;
    auto pb=post_outer.bind();
    ca::Bindings post_outer_bind=outer_bind;
    post_outer_bind.context=&post_outer;
    post_outer_bind.restore=&empty_failed;
    post_outer_bind.base_client_active=[](void* p,void*,bool) noexcept ->int{
        static_cast<Fixture*>(p)->seq+='b';return 1;
    };
    post_outer_bind.sort_simulation_thinks=[](void* p) noexcept ->int{
        static_cast<Fixture*>(p)->seq+='!';return 0;
    };
    ca::State post_outer_state{};ca::Result post_outer_result{};
    assert(!client_active(&post_outer_state,&post_outer.state,&pb,post_outer.player,
                          false,&post_outer_bind,&post_outer_result)&&
           post_outer_result.aborted&&post_outer_result.restore.inactive&&
           post_outer_state.failed&&post_outer.state.failed&&post_outer.seq=="b!");
    assert(!client_active(&post_outer_state,&post_outer.state,&pb,post_outer.player,
                          false,&post_outer_bind,&post_outer_result)&&post_outer.seq=="b!");

    // Connect the owned player activation leaf to real loaded-DLL restore
    // completion and the same owned identity graph used for later notices.
    // The test callbacks remain owner models, not retail player methods.
    checkpoint("owned base ClientActive integration begins");
    Fixture integrated;integrated.transition=true;integrated.load=true;
    auto ib=integrated.bind();
    a={integrated.map,"entities","SE1_intro03","landmark",true,false};
    assert(api->level_init(&integrated.state,&a,&ib,&o)&&o.completed&&integrated.transition);
    integrated.storage=0x5000u;
    integrated.state.transition_vector=&integrated.storage;
    integrated.state.transition_cache=&integrated.storage;
    integrated.state.transition_count=integrated.state.transition_capacity=1;
    integrated.state.transition_grow=0;
    sin_independent::EntityHandleEntry integrated_entries[1]{};
    integrated_entries[0].serial=5;
    integrated_entries[0].entity=reinterpret_cast<CBaseEntity*>(integrated.actor);
    auto integrated_restore=outer_restore;
    integrated_restore.context=&integrated;
    integrated_restore.entries=integrated_entries;
    // Unregister the caller's scope/system callbacks from inside the
    // entity callback. The admitted restore operation must still close
    // its scope, notify the system and activate using its stable table.
    struct RestoreMutation {sin_port::native_level::Bindings* owner;rc::Bindings* restore;};
    RestoreMutation restore_mutation{&ib,&integrated_restore};
    integrated.mutate_hooks=&restore_mutation;
    const auto saved_scope=ib.entity_scope;
    const auto saved_system_restore=integrated_restore.restore_system;
    integrated_restore.restore_entity=[](void* p,void* entity) noexcept ->int{
        auto& f=*static_cast<Fixture*>(p);
        assert(f.transition&&entity==f.actor&&f.mutate_hooks);
        auto& m=*static_cast<RestoreMutation*>(f.mutate_hooks);
        m.owner->entity_scope=nullptr;
        m.restore->restore_system=nullptr;
        f.seq+='r';return 1;
    };
    cp::Entry integrated_player{integrated.player,&integrated.manager,integrated.actor};
    cp::Registry integrated_registry{&integrated_player,1u};
    cp::Bindings integrated_lookup{&integrated,[](void* p,void** found) noexcept ->int{
        auto& f=*static_cast<Fixture*>(p);f.seq+='n';*found=f.player;return 1;
    }};
    ca::BaseOperations integrated_base{&integrated,
        [](void* p,void* entity,void** player) noexcept ->int{
            auto& f=*static_cast<Fixture*>(p);
            assert(entity==f.actor&&f.state.level_ready);f.seq+='c';*player=f.actor;return 1;
        },
        [](void* p,void* player) noexcept ->int{
            auto& f=*static_cast<Fixture*>(p);
            assert(player==f.actor);f.seq+='a';return 1;
        },
        nullptr};
    ca::Bindings integrated_bind{};
    integrated_bind.context=&integrated;
    integrated_bind.native_base=&integrated_base;
    integrated_bind.native_players=&integrated_registry;
    integrated_bind.native_player_bindings=&integrated_lookup;
    integrated_bind.restore=&integrated_restore;
    integrated_bind.sort_simulation_thinks=[](void* p) noexcept ->int{
        auto& f=*static_cast<Fixture*>(p);assert(!f.transition&&f.state.activated);
        f.seq+='t';return 1;
    };
    integrated_bind.refresh_looping_sounds=[](void* p,void* player) noexcept ->int{
        auto& f=*static_cast<Fixture*>(p);assert(player==f.actor&&!f.transition);
        f.seq+='l';return 1;
    };
    integrated_bind.scene_client_active=[](void* p,void* player) noexcept ->int{
        auto& f=*static_cast<Fixture*>(p);assert(player==f.actor&&!f.transition);
        f.seq+='s';return 1;
    };
    ca::State integrated_state{};ca::Result integrated_result{};
    integrated.seq.clear();
    // Reject mixed base ownership and a missing fresh-game callback
    // before invoking any callback or consuming the pending restore.
    integrated_bind.base_client_active=[](void*,void*,bool) noexcept ->int{return 0;};
    assert(!client_active(&integrated_state,&integrated.state,&ib,integrated.player,true,
                          &integrated_bind,&integrated_result)&&
           integrated.seq.empty()&&integrated.transition&&!integrated_state.failed);
    integrated_bind.base_client_active=nullptr;
    assert(!client_active(&integrated_state,&integrated.state,&ib,integrated.player,false,
                          &integrated_bind,&integrated_result)&&
           integrated.seq.empty()&&integrated.transition&&!integrated_state.failed);
    checkpoint("owned base admission refusal cases passed");
    // A restored game must skip the additional player operation.
    assert(client_active(&integrated_state,&integrated.state,&ib,integrated.player,true,
                         &integrated_bind,&integrated_result)&&
           integrated_result.native_base_used&&integrated_result.base.completed&&
           integrated_result.base.activated&&!integrated_result.base.fresh_game_called&&
           integrated_result.restore.flag_cleared&&integrated_result.native_player_used&&
           integrated_result.player==integrated.actor&&integrated.state.activated&&
           integrated.seq=="ca(r)F(o)Dw(A)(Y)ZEHVGtls"&&
           !ib.entity_scope&&!integrated_restore.restore_system&&
           integrated_result.restore.scopes_entered==2u&&
           integrated_result.restore.scopes_closed==2u);
    checkpoint("saved-game activation and callback unregistration passed");
    ib.entity_scope=saved_scope;
    integrated_restore.restore_system=saved_system_restore;
    integrated_restore.restore_entity=outer_restore.restore_entity;
    integrated.mutate_hooks=nullptr;
    integrated_base.fresh_game=[](void* p,void* player) noexcept ->int{
        auto& f=*static_cast<Fixture*>(p);assert(player==f.actor);f.seq+='f';return 1;
    };
    integrated.seq.clear();
    // The native base and post-restore resolver both use the same
    // fallback binding, but do separate lookups in lifecycle order.
    assert(client_active(&integrated_state,&integrated.state,&ib,nullptr,false,
                         &integrated_bind,&integrated_result)&&
           integrated_result.base.fresh_game_called&&integrated_result.restore.inactive&&
           integrated_result.base.lookup.fallback_called&&integrated_result.player_lookup.fallback_called&&
           integrated_state.successful_calls==2u&&integrated.seq=="ncaftnls");
    integrated.seq.clear();
    integrated_base.fresh_game=[](void* p,void*) noexcept ->int{
        static_cast<Fixture*>(p)->seq+='!';return 0;
    };
    assert(!client_active(&integrated_state,&integrated.state,&ib,integrated.player,false,
                          &integrated_bind,&integrated_result)&&
           integrated_result.native_base_used&&integrated_result.base.activated&&
           integrated_result.base.aborted&&!integrated_result.restore_called&&
           integrated_state.failed&&integrated_state.base.failed&&integrated.state.failed&&
           integrated.seq=="ca!");
    assert(!client_active(&integrated_state,&integrated.state,&ib,integrated.player,false,
                          &integrated_bind,&integrated_result)&&integrated.seq=="ca!");

    checkpoint("owned base ClientActive integration passed");
    Fixture missing;b=missing.bind();a={missing.map,"entities",nullptr,nullptr,true,false};
    assert(api->level_init(&missing.state,&a,&b,&o)&&o.descriptor==2&&o.load_called&&!o.load_success&&o.parsed&&!o.restored&&!o.queued);
    Fixture background;b=background.bind();a={background.map,"entities",nullptr,nullptr,false,true};
    assert(api->level_init(&background.state,&a,&b,&o)&&o.descriptor==3);
    background.seq.clear();assert(api->server_activate(&background.state,&b,&o)&&!o.map_event&&background.seq=="w(A)(Y)ZHVG");
    // All twenty authenticated map prefix rows and original case-sensitive
    // localization substring gate. No artificial chapter unlock.
    unsigned game_calls=0;
    ChapterBindings cb{};cb.context=&game_calls;
    cb.game_argument=[](void* p,const char* name,const char* fallback,const char** game) noexcept ->int{
        assert(!std::strcmp(name,"-game")&&!std::strcmp(fallback,"se1"));++*static_cast<unsigned*>(p);*game=fallback;return 1;
    };
    cb.current=[](void*,const char**) noexcept ->int{assert(false);return 0;};
    cb.set=[](void*,const char*) noexcept ->int{assert(false);return 0;};
    ChapterResult cr{};
    for(unsigned i=0;i<20;++i)assert(api->unlock_chapter(chapters[i].map,&cb,&cr)&&cr.completed&&cr.matched&&cr.match_index==i&&!cr.prefix_found&&!cr.changed);
    assert(game_calls==20);
    assert(api->unlock_chapter("se1_U4LAB03_variant",&cb,&cr)&&cr.matched&&cr.match_index==10&&!cr.prefix_found);
    assert(api->unlock_chapter("unknown",&cb,&cr)&&!cr.matched&&game_calls==21);
    // Actual interface slot2 and slot3, controlled synchronous bindings.
    auto level=reinterpret_cast<InvokeLevel>(GetProcAddress(server,level_export));
    auto activate=reinterpret_cast<InvokeActivate>(GetProcAddress(server,activate_export));
    assert(level&&activate&&!GetProcAddress(client,level_export)&&!GetProcAddress(client,activate_export));
    Fixture actual;actual.startup.game_init_complete=false;b=actual.bind();a={actual.map,"entities",nullptr,nullptr,false,false};
    assert(!level(&actual.state,&a,&b,&o)&&actual.seq.empty());
    actual.startup.game_init_complete=true;b.chapter=nullptr;b.native_chapter=&cb;
    assert(level(&actual.state,&a,&b,&o)&&o.completed&&o.chapter_result.matched&&o.chapter_result.match_index==3&&actual.seq=="[PENTMD]");
    actual.seq.clear();assert(activate(&actual.state,nullptr,64,1,&b,&o)&&o.completed&&actual.seq=="w(A)(Y)ZEHVG");
    assert(!activate(&actual.state,nullptr,64,1,&b,&o));
    // Real direct-target queue records from the LevelInit restore branch.
    // Reuse the native service; never broadcast Save/Kill to matching names.
    using namespace sin_port::native_weapon_tables;
    struct QueueFixture {
        alignas(4) unsigned char root[0x38]{},rows[2][0x38]{};
        unsigned alloc=0,delivered=0,released=0,locks=0;void* target=nullptr;
    } qf;
    Fixture queued;queued.load=true;qf.target=queued.actor;
    put(queued.actor,0x378,0x2000u);
    sin_independent::EntityHandleEntry entries[1]{};entries[0].serial=2;entries[0].entity=reinterpret_cast<CBaseEntity*>(queued.actor);
    ServerEntityNamedEventQueueBindings qb{};qb.context=&qf;
    qb.allocate=[](void* p,unsigned* token,void** row,unsigned* bytes) noexcept ->int{auto& q=*static_cast<QueueFixture*>(p);assert(q.alloc<2);*token=11+q.alloc;*row=q.rows[q.alloc++];*bytes=0x38;return 1;};
    qb.resolve=[](void* p,unsigned token,void** row,unsigned* bytes) noexcept ->int{auto& q=*static_cast<QueueFixture*>(p);assert(token==11||token==12);*row=q.rows[token-11];*bytes=0x38;return 1;};
    qb.string_nonempty=[](void*,unsigned token,bool* yes) noexcept ->int{assert(token==31||token==32);*yes=true;return 1;};
    float now=10.f;DirectQueue dq{qf.root,sizeof(qf.root),10,&now,entries,1,&qb,[](void*,const char* n,unsigned* token) noexcept ->int{*token=!std::strcmp(n,"Save")?31:32;return 1;},nullptr};
    b=queued.bind();b.queue_direct=nullptr;b.native_queue=&dq;a={queued.map,"entities","SE1_intro03","landmark",true,false};
    assert(level(&queued.state,&a,&b,&o)&&o.completed&&o.queued==2&&o.save_event.inserted&&o.kill_event.inserted&&o.save_event.fire_time==11.f&&o.kill_event.fire_time==11.1f&&qf.alloc==2);
    auto word=[](const void* row,unsigned off){unsigned v=0;std::memcpy(&v,static_cast<const unsigned char*>(row)+off,4);return v;};
    assert(word(qf.root,0x30)==11&&word(qf.rows[0],4)==0&&word(qf.rows[0],0x18)==0x2000&&word(qf.rows[0],8)==31&&word(qf.rows[0],0x30)==12&&word(qf.rows[1],0x34)==11);
    auto service_get=reinterpret_cast<GetServerEntityEventServiceApi>(GetProcAddress(server,server_entity_event_service_export));assert(service_get);
    auto* service=service_get(1,sizeof(ServerEntityEventServiceApi));assert(service);
    ServerEntityEventServiceBindings sb{};sb.context=&qf;sb.entities.entries=entries;sb.entities.count=1;sb.resolve=qb.resolve;
    sb.lock=[](void* p,bool enter) noexcept ->int{auto& q=*static_cast<QueueFixture*>(p);if(enter)++q.locks;else --q.locks;return 1;};
    sb.accept=[](void* p,void* target,unsigned input,void* activator,void* caller,const void* variant,unsigned id) noexcept ->int{
        auto& q=*static_cast<QueueFixture*>(p);assert(q.locks==1&&target==q.target&&input==31+q.delivered&&!activator&&!caller&&!id);
        unsigned type=1;std::memcpy(&type,static_cast<const unsigned char*>(variant)+0x10,4);assert(!type);++q.delivered;return 1;
    };
    sb.release=[](void* p,unsigned token,void* row) noexcept ->int{auto& q=*static_cast<QueueFixture*>(p);assert(token==11+q.released&&row==q.rows[q.released]);++q.released;return 1;};
    ServerEntityEventServiceResult sr{};int steps=0;
    assert(service->service(qf.root,sizeof(qf.root),10,10.99f,false,&steps,&sb,&sr)&&sr.future_stopped&&!qf.delivered);
    assert(service->service(qf.root,sizeof(qf.root),10,11.f,false,&steps,&sb,&sr)&&sr.direct==1&&qf.delivered==1&&qf.released==1&&sr.future_stopped&&!qf.locks);
    assert(service->service(qf.root,sizeof(qf.root),10,11.1f,false,&steps,&sb,&sr)&&sr.completed&&sr.direct==1&&qf.delivered==2&&qf.released==2&&!word(qf.root,0x30)&&!qf.locks);
    // Repeat actual LevelInit saved-level path with native Save AND
    // inherited Kill, no foreign AcceptInput callback.
    Fixture native_saved;native_saved.load=true;qf={};qf.target=native_saved.actor;
    namespace navmap=sin_port::native_map;
    put(native_saved.actor,0,navmap::autosave_vtable);put(native_saved.actor,0x378,0x2000u);
    put(native_saved.actor,0x20c,0xffffffffu);native_saved.actor[0x394]=1;native_saved.actor[0x1f0]=1;
    entries[0].entity=reinterpret_cast<CBaseEntity*>(native_saved.actor);now=10.f;
    b=native_saved.bind();b.queue_direct=nullptr;b.native_queue=&dq;a={native_saved.map,"entities","SE1_intro03","landmark",true,false};
    assert(level(&native_saved.state,&a,&b,&o)&&o.queued==2&&qf.alloc==2);
    struct SaveFixture {QueueFixture* queue;void* actor;void* attachment=nullptr;unsigned char gate=0;std::string calls;} sf{&qf,native_saved.actor};
    navmap::AutosaveBindings behavior{};behavior.context=&sf;
    behavior.new_level_unit=[](void* p) noexcept ->int{auto& f=*static_cast<SaveFixture*>(p);assert(f.queue->locks==1);f.calls+='N';return 1;};
    behavior.difficulty_gate=[](void* p,unsigned char* gate) noexcept ->int{auto& f=*static_cast<SaveFixture*>(p);assert(f.queue->locks==1);f.calls+='G';*gate=f.gate;return 1;};
    behavior.server_command=[](void* p,const char* command) noexcept ->int{auto& f=*static_cast<SaveFixture*>(p);assert(f.queue->locks==1&&!std::strcmp(command,"autosave\n"));f.calls+='S';return 1;};
    behavior.attachment_notice=[](void* p,void* attachment,void* actor) noexcept ->int{auto& f=*static_cast<SaveFixture*>(p);assert(attachment==f.attachment&&actor==f.actor);f.calls+='A';return 1;};
    behavior.clear_attachment=[](void* p,void* actor) noexcept ->int{auto& f=*static_cast<SaveFixture*>(p);assert(actor==f.actor);f.calls+='C';put(actor,0x20c,0xffffffffu);return 1;};
    behavior.remove=[](void* p,void* actor) noexcept ->int{auto& f=*static_cast<SaveFixture*>(p);assert(actor==f.actor);f.calls+='K';put(actor,0xb8,1u);return 1;};
    ServerNpcActivePostAnimationBindings storage{};
    ServerEntityAcceptInputBindings input{};input.storage=&storage;input.logic_autosave=&behavior;
    input.string_text=[](void*,unsigned token,const char** text,unsigned* bytes) noexcept ->int{
        *text=token==31||token==0x22420850?"Save":token==32||token==0x2240b624?"Kill":nullptr;
        if(!*text)return 0;*bytes=static_cast<unsigned>(std::strlen(*text)+1);return 1;
    };
    ServerEntitySearchBindings search{};search.context=&sf;
    search.extent=[](void* p,void* a,unsigned* bytes) noexcept ->int{auto& f=*static_cast<SaveFixture*>(p);*bytes=a==f.actor?navmap::autosave_extent:0;return *bytes!=0;};
    sb.native_input=&input;sb.native_search=&search;sb.accept=nullptr;sb.live_now=&now;
    now=10.99f;
    assert(service->service(qf.root,sizeof(qf.root),10,now,false,&steps,&sb,&sr)&&sr.future_stopped&&sf.calls.empty());
    now=11.f;
    assert(service->service(qf.root,sizeof(qf.root),10,now,false,&steps,&sb,&sr)&&sr.direct==1&&sr.native_inputs==1&&sr.future_stopped&&sf.calls=="NGS"&&qf.released==1&&native_saved.actor[0x200]&&!word(native_saved.actor,0xb8));
    now=11.1f;
    assert(service->service(qf.root,sizeof(qf.root),10,now,false,&steps,&sb,&sr)&&sr.direct==1&&sr.native_inputs==1&&sf.calls=="NGSK"&&qf.released==2&&word(native_saved.actor,0xb8)==1&&!word(qf.root,0x30)&&!qf.locks);
    // Actual inherited base row78 with a live attachment, then stale
    // serial. Owner receives the exact virtual effects before removal.
    alignas(4) unsigned char attachment[4]{};
    sf.attachment=attachment;sin_independent::EntityHandleEntry attached[2]{};
    attached[0]=entries[0];attached[1].serial=3;attached[1].entity=reinterpret_cast<CBaseEntity*>(attachment);
    input.entities.entries=attached;input.entities.count=2;
    auto accept_get=reinterpret_cast<GetServerEntityAcceptInputApi>(GetProcAddress(server,server_entity_accept_input_export));assert(accept_get);
    auto* accept=accept_get(1,sizeof(ServerEntityAcceptInputApi));assert(accept);
    unsigned payload[5]{0,0,0,0xffffffffu,0};ServerEntityAcceptInputResult accepted{};
    put(native_saved.actor,0x20c,0x3001u);put(native_saved.actor,0xb8,0);
    assert(accept->run(native_saved.actor,sizeof(native_saved.actor),navmap::autosave_vtable,32,nullptr,nullptr,payload,sizeof(payload),0,&input,&accepted)&&accepted.native_handler&&accepted.map==0x224f0350&&accepted.row==78&&sf.calls=="NGSKACK"&&word(native_saved.actor,0x20c)==0xffffffffu);
    put(native_saved.actor,0x20c,0x4001u);put(native_saved.actor,0xb8,0);
    assert(accept->run(native_saved.actor,sizeof(native_saved.actor),navmap::autosave_vtable,32,nullptr,nullptr,payload,sizeof(payload),0,&input,&accepted)&&accepted.native_handler&&sf.calls=="NGSKACKK"&&word(native_saved.actor,0x20c)==0x4001u);
    // Native map pipeline is reachable from actual LevelInit slot2,
    // with no hosted parse_entities callback.
    namespace nm=sin_port::native_map;
    checkpoint("level and event queue cases passed; map pipeline begins");
    Fixture pipeline_level;auto lb=pipeline_level.bind();lb.parse_entities=nullptr;
    nm::Bindings mp{};mp.context=&pipeline_level;
    mp.create=[](void* p,const char* cls,void** a) noexcept ->int{auto& f=*static_cast<Fixture*>(p);assert(!std::strcmp(cls,"item_dynamic_resupply"));*a=f.actor;return 1;};
    mp.clear_factory_global=[](void*) noexcept ->int{return 1;};
    mp.key_value=[](void*,void*,const char*,const char*) noexcept ->int{return 1;};
    nm::SpawnBindings ms{};ms.context=&pipeline_level;ms.extent=lb.extent;
    ms.classname=[](void*,void*,const char** cls) noexcept ->int{*cls="item_dynamic_resupply";return 1;};
    ms.scope=[](void*,const char*,bool) noexcept ->int{return 1;};
    ms.debug_enabled=[](void*,bool* yes) noexcept ->int{*yes=false;return 1;};
    ms.spawn=[](void* p,void* a,int* code) noexcept ->int{auto& f=*static_cast<Fixture*>(p);assert(a==f.actor);f.seq+='N';*code=0;return 1;};
    nm::PipelineBindings pipeline{};pipeline.context=&pipeline_level;pipeline.parse=&mp;pipeline.spawn=&ms;
    pipeline.scope=[](void*,const char*,bool) noexcept ->int{return 1;};
    pipeline.classify=[](void*,void*,nm::Category* category) noexcept ->int{*category=nm::Category::Ordinary;return 1;};
    const char lump[]="{ classname item_dynamic_resupply }";
    lb.native_map_pipeline=&pipeline;lb.entity_text_bytes=sizeof(lump);
    a={pipeline_level.map,lump,nullptr,nullptr,false,false};
    assert(level(&pipeline_level.state,&a,&lb,&o)&&o.completed&&o.parsed&&o.map_pipeline.completed&&o.map_pipeline.parse.created==1&&o.map_pipeline.spawn.spawned==1&&!o.map_pipeline.spawn.activated&&pipeline_level.seq=="[PCENTMD]");
    // Real slot2/3: native factory and keys, DispatchSpawn and
    // activation through the live registry; no hosted sequence leaf.
    {
        const auto level_seq=reinterpret_cast<InvokeLevelWithSequences>(GetProcAddress(server,scripted_sequence_level_export));
        const auto activate_seq=reinterpret_cast<InvokeActivateWithSequences>(GetProcAddress(server,scripted_sequence_activate_export));
        assert(level_seq&&activate_seq&&!GetProcAddress(client,scripted_sequence_level_export)&&!GetProcAddress(client,scripted_sequence_activate_export));
        struct SequenceLevel : Fixture {
            alignas(4) unsigned char scripts[2][nm::scripted_sequence_extent]{},npc[0x974]{};
            sin_independent::EntityHandleEntry registry[3]{};
            float now=10.f,interval=.125f;
            unsigned allocations=0,constructs=0,initializes=0,clears=0,solid=0,notifications=0,dispatch_enters=0,dispatch_leaves=0,base=0,foreign=0,listener_count=1,listened=0;
            void* listeners[1]{&listener_count};
        } sl;
        auto seq_extent=[](void* p,void* entity,unsigned* n) noexcept ->int{
            auto& q=*static_cast<SequenceLevel*>(p);
            *n=entity==q.scripts[0]||entity==q.scripts[1]?nm::scripted_sequence_extent:entity==q.npc?sizeof(q.npc):0;return *n!=0;
        };
        auto token_text=[](void*,unsigned token,const char** text,unsigned* n) noexcept ->int{
            *text=token==21?"scripted_sequence":token==22?"first":token==23?"second":token==24?"guard":token==25?"missing":token==26?"npc_sintek_grunt":nullptr;
            if(!*text)return 0;*n=static_cast<unsigned>(std::strlen(*text)+1);return 1;
        };
        nm::RelayFactoryBindings owner{};owner.context=&sl;
        owner.allocate=[](void* p,unsigned n,void** a,unsigned* bytes) noexcept ->int{
            auto& q=*static_cast<SequenceLevel*>(p);assert(n==nm::scripted_sequence_extent&&q.allocations<2);
            *a=q.scripts[q.allocations++];*bytes=n;return 1;
        };
        owner.base_construct=[](void* p,void* a,int arg) noexcept ->int{
            auto& q=*static_cast<SequenceLevel*>(p);assert(!arg&&a==q.scripts[q.constructs]);
            put(a,0x378,((3u+q.constructs)<<12)|q.constructs);put(a,0xb8,0x400000u);put(a,0x74,-1);++q.constructs;return 1;
        };
        owner.initialize=[](void* p,void* a,const char* cls) noexcept ->int{
            auto& q=*static_cast<SequenceLevel*>(p);assert(!std::strcmp(cls,"scripted_sequence")&&a==q.scripts[q.initializes]);
            auto& entry=q.registry[q.initializes];entry.entity=reinterpret_cast<CBaseEntity*>(a);entry.serial=3+q.initializes;++q.initializes;return 1;
        };
        for(unsigned i=0;i<3;++i){
            if(i)sl.registry[i].previous=&sl.registry[i-1];if(i<2)sl.registry[i].next=&sl.registry[i+1];
        }
        sl.registry[2].entity=reinterpret_cast<CBaseEntity*>(sl.npc);sl.registry[2].serial=5;
        put(sl.npc,0,0x224954a4u);put(sl.npc,0x378,0x5002u);put(sl.npc,0xc0,24u);put(sl.npc,0xc,26u);put(sl.npc,0x970,0xffffffffu);
        auto map_get=reinterpret_cast<nm::GetApi>(GetProcAddress(server,nm::export_name));assert(map_get);
        const auto* map_api=map_get(1,sizeof(nm::Api));assert(map_api);
        nm::FactoryDictionary dictionary{};assert(map_api->register_factories(&dictionary));
        nm::FactoryBindings factories{};factories.context=&sl;factories.dictionary=&dictionary;
        factories.foreign_create=[](void*,const char*,void**,unsigned*) noexcept ->int{assert(false);return 0;};
        nm::KeyBindings key{};key.context=&sl;key.extent=seq_extent;
        key.intern=[](void*,const char* value,unsigned* token) noexcept ->int{
            const char* names[]{"scripted_sequence","first","second","guard","missing","npc_sintek_grunt"};
            for(unsigned i=0;i<6;++i)if(!std::strcmp(value,names[i])){*token=21+i;return 1;}return 0;
        };
        key.foreign=[](void*,void*,const char*,const char*,bool*) noexcept ->int{assert(false);return 0;};
        nm::Bindings parse{};parse.context=&sl;parse.native_factory=&factories;parse.native_keys=&key;
        parse.clear_factory_global=[](void* p) noexcept ->int{++static_cast<SequenceLevel*>(p)->clears;return 1;};
        nm::DispatchBindings dispatch{};dispatch.context=&sl;dispatch.entries=sl.registry;dispatch.entry_count=3;dispatch.current_map=&sl.map;
        dispatch.scope=[](void* p,bool enter) noexcept ->int{
            auto& q=*static_cast<SequenceLevel*>(p);if(enter)++q.dispatch_enters;else ++q.dispatch_leaves;return 1;
        };
        dispatch.listeners=sl.listeners;dispatch.listener_count=&sl.listener_count;dispatch.listener_capacity=1;
        dispatch.notify=[](void* p,void* listener,void* actor) noexcept ->int{
            auto& q=*static_cast<SequenceLevel*>(p);assert(listener==q.listeners[0]&&(actor==q.scripts[0]||actor==q.scripts[1])&&q.dispatch_enters==q.dispatch_leaves+1);++q.listened;return 1;
        };
        nm::SpawnBindings spawn{};spawn.context=&sl;spawn.extent=seq_extent;spawn.native_dispatch=&dispatch;
        spawn.classname=[](void*,void*,const char** cls) noexcept ->int{*cls="scripted_sequence";return 1;};
        spawn.scope=[](void*,const char*,bool) noexcept ->int{return 1;};
        spawn.debug_enabled=[](void*,bool* yes) noexcept ->int{*yes=false;return 1;};
        spawn.virtual_spawn=[](void*,void*) noexcept ->int{assert(false);return 0;};
        nm::PipelineBindings pipe{};pipe.context=&sl;pipe.parse=&parse;pipe.spawn=&spawn;
        pipe.scope=[](void*,const char*,bool) noexcept ->int{return 1;};
        pipe.classify=[](void*,void*,nm::Category* category) noexcept ->int{*category=nm::Category::Ordinary;return 1;};
        ServerNpcOuterCadenceBindings cadence{};cadence.context=&sl;
        cadence.notify_think_flags=[](void* p,void* a) noexcept ->int{
            auto& q=*static_cast<SequenceLevel*>(p);assert(a==q.scripts[0]);++q.notifications;return 1;
        };
        nm::ScriptedSequenceControlBindings control{};control.context=&sl;control.extent=seq_extent;
        control.now=&sl.now;control.interval=&sl.interval;control.cadence=&cadence;control.entries=sl.registry;control.entry_count=3;
        nm::ScriptedSequenceSpawnBindings seq_spawn{&control,&sl};
        seq_spawn.solid_type=[](void* p,void* a,int n) noexcept ->int{
            auto& q=*static_cast<SequenceLevel*>(p);assert(!n&&(a==q.scripts[0]+0xfc||a==q.scripts[1]+0xfc));++q.solid;return 1;
        };
        nm::ScriptedSequenceMapBindings map_route{&owner,&seq_spawn,nullptr};
        auto level_b=sl.bind();level_b.parse_entities=nullptr;level_b.native_map_pipeline=&pipe;
        const char sequence_lump[]="{ classname scripted_sequence targetname first m_iszEntity guard m_iszNextScript second spawnflags 16 } { classname scripted_sequence targetname second m_iszEntity guard m_iszNextScript missing }";
        level_b.entity_text_bytes=sizeof(sequence_lump);
        LevelArgs la{sl.map,sequence_lump,nullptr,nullptr,false,false};
        auto invalid=spawn;invalid.native_dispatch=nullptr;pipe.spawn=&invalid;
        assert(!level_seq(&sl.state,&la,&level_b,&o,nullptr,&map_route)&&!sl.allocations&&!sl.state.level_ready&&sl.seq.empty());
        pipe.spawn=&spawn;
        assert(level_seq(&sl.state,&la,&level_b,&o,nullptr,&map_route)&&o.completed&&o.parsed&&o.map_pipeline.parse.native_creates==2&&o.map_pipeline.spawn.native_dispatches==2&&o.map_pipeline.spawn.native_spawns==2&&!o.map_pipeline.spawn.activated);
        assert(dictionary.count==12&&sl.allocations==2&&sl.constructs==2&&sl.initializes==2&&sl.clears==2&&sl.solid==2&&sl.notifications==1&&sl.dispatch_enters==2&&sl.dispatch_leaves==2&&sl.listened==2);
        assert(word(sl.scripts[0],0x74)==88&&word(sl.scripts[0],8)==0x221afc90u&&sl.scripts[0][0x3c0]&&word(sl.scripts[0],0x3d4)==0xffffffffu&&word(sl.scripts[1],0x74)==0xffffffffu);
        ServerEntitySearchBindings seq_search{};seq_search.context=&sl;seq_search.head=sl.registry;seq_search.extent=seq_extent;seq_search.string_text=token_text;
        nm::ScriptedSequenceActivateBindings seq_activate{&control,&seq_search,&sl};
        seq_activate.base_activate=[](void* p,void* actor) noexcept ->int{
            auto& q=*static_cast<SequenceLevel*>(p);assert(q.state.level_ready&&actor==q.scripts[q.base]&&q.solid==2);++q.base;return 1;
        };
        ScriptedSequenceActivationRoute route{&seq_activate,nullptr,nullptr};ScriptedSequenceActivationSummary summary{};
        level_b.next_entity=[](void* p,void* previous,void** a) noexcept ->int{
            auto& q=*static_cast<SequenceLevel*>(static_cast<Fixture*>(p));
            *a=!previous?q.scripts[0]:previous==q.scripts[0]?q.scripts[1]:previous==q.scripts[1]?q.npc:nullptr;return 1;
        };
        level_b.extent=[](void* p,void* actor,unsigned* n) noexcept ->int{
            auto& q=*static_cast<SequenceLevel*>(static_cast<Fixture*>(p));
            *n=actor==q.scripts[0]||actor==q.scripts[1]?nm::scripted_sequence_extent:actor==q.npc?sizeof(q.npc):actor==q.player?sizeof(q.player):0;return *n!=0;
        };
        level_b.activate=[](void* p,void* actor) noexcept ->int{
            auto& q=*static_cast<SequenceLevel*>(static_cast<Fixture*>(p));assert(actor==q.npc&&q.base==2);++q.foreign;return 1;
        };
        sl.transition=true;
        assert(activate_seq(&sl.state,nullptr,64,1,&level_b,&o,nullptr,&route,&summary)&&o.activation_skipped&&!summary.attempted&&!sl.base);
        sl.transition=false;
        assert(activate_seq(&sl.state,nullptr,64,1,&level_b,&o,nullptr,&route,&summary)&&o.completed&&o.visited==3&&o.activated==3&&summary.attempted==2&&summary.completed==2&&summary.npc_found==2&&summary.next_found==1&&summary.next_name_cleared==1&&sl.base==2&&sl.foreign==1);
        assert(word(sl.scripts[0],0x3d4)==0x4001u&&word(sl.scripts[1],0x3d4)==0xffffffffu&&!word(sl.scripts[1],0x3a4)&&word(sl.npc,0x970)==0xffffffffu);
        assert(!activate_seq(&sl.state,nullptr,64,1,&level_b,&o,nullptr,&route,&summary)&&!summary.attempted);
    }
    checkpoint("all level test cases passed");
    FreeLibrary(server);FreeLibrary(client);
    checkpoint("DLL unload passed");
}
