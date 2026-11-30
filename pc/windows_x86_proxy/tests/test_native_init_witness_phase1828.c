/*
 * Phase1828: test ACTUAL native Win32 x86 virtual slot-zero Init
 * interception on INDEPENDENT SYNTHETIC self-owned interface objects.
 *
 * The production bridge requires WHOLE original 2006 PE32 SHA256 and
 * exact static object/vtable/function RVAs. The separate macro-gated
 * test install is compiled ONLY in this EXE to use fake objects.
 * No 2006 game DLL or original game code is included in GitHub CI.
 */
#include "../src/init_witness_phase1828.h"
#include "class_registry_manifest_phase1839.hpp"
#include "../src/published_client_classes_phase1843.hpp"
#include "../src/published_server_classes_phase1844.hpp"
#include "../src/server_classid_mirror_phase1845.hpp"
#include "../src/owned_network_properties_phase1846.hpp"
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#if defined(_WIN64)
#error Native original 2006 Source calling convention cannot be tested as x64
#endif

typedef int (__thiscall *ClientInitCall)(
    void *self,void *engine,void *second,void *globals);
typedef unsigned char (__thiscall *ServerInitCall)(
    void *self,void *engine,void *second,void *filesystem,void *globals);
typedef int (__thiscall *OtherSlotCall)(void *self);
typedef void* (__thiscall *ClientClassGetterCall)(void *self);
typedef void* (__thiscall *ServerClassGetterCall)(void *self);
typedef float (__thiscall *ServerTickIntervalCall)(void *self);
typedef unsigned char (__thiscall *ServerIsRestoringCall)(void *self);

typedef struct SyntheticGameDLL {
    void **vptr;
    unsigned init_calls;
    unsigned other_calls;
    unsigned forced_result;
    void *expected_engine,*expected_second;
    void *expected_filesystem,*expected_globals;
    unsigned arg_mismatches;
} SyntheticGameDLL;

/* Phase1850: Phase1849 root census (8 markers) plus one-hop aux
 * survey (13 markers) exceed the old 16-event synthetic observer.
 * Use bounded static storage so all native marker assertions run,
 * without touching the 1MB Win32 test thread stack.
 */
static char observations[256][72];
static DWORD results[256];
static size_t observed=0;

static void __cdecl Observe(const char *event,DWORD outcome) {
    size_t i;
    if(observed>=sizeof(observations)/sizeof(observations[0]))return;
    for(i=0;i<sizeof(observations[0])-1 &&
             event[i]!=0;++i)
        observations[observed][i]=event[i];
    observations[observed][i]=0;
    results[observed]=outcome;
    ++observed;
}
static void ResetLogs(void) {
    memset(observations,0,sizeof(observations));
    memset(results,0,sizeof(results));
    observed=0;
}

static int __fastcall SyntheticClientInit(
    void *self,void *unused_edx,
    void *engine,void *second,void *globals) {
    SyntheticGameDLL *s=(SyntheticGameDLL*)self;
    (void)unused_edx;
    ++s->init_calls;
    if(engine!=s->expected_engine || second!=s->expected_second ||
       globals!=s->expected_globals)
        ++s->arg_mismatches;
    return (int)s->forced_result;
}
static unsigned char __fastcall SyntheticServerInit(
    void *self,void *unused_edx,
    void *engine,void *second,void *filesystem,void *globals) {
    SyntheticGameDLL *s=(SyntheticGameDLL*)self;
    (void)unused_edx;
    ++s->init_calls;
    if(engine!=s->expected_engine || second!=s->expected_second ||
       filesystem!=s->expected_filesystem ||
       globals!=s->expected_globals)
        ++s->arg_mismatches;
    return (unsigned char)s->forced_result;
}
static int __fastcall SyntheticUnchangedSlot1(
    void *self,void *unused_edx) {
    SyntheticGameDLL *s=(SyntheticGameDLL*)self;
    (void)unused_edx;
    ++s->other_calls;
    return 821;
}
/* Phase1835 original-free stand-in. The authenticated retail function
 * instead returns 0x30 without touching self or memory.
 */
static void* __fastcall SyntheticOriginalClientGetAllClasses(
    void *self,void *unused_edx) {
    SyntheticGameDLL *s=(SyntheticGameDLL*)self;
    (void)unused_edx;
    ++s->other_calls;
    /* Distinct value returned by the fake original implementation:
     * if the rebuilt native getter returns the fake BSS test pointer,
     * it did NOT forward into this old virtual method.
     */
    return s->expected_engine;
}
/* A deliberately DIFFERENT fake original server implementation.
 * If a recompiled server getter incorrectly forwards to source code,
 * the test observes this distinct result and incremented call count.
 */
static void* __fastcall SyntheticOriginalServerGetAllClasses(
    void *self,void *unused_edx) {
    SyntheticGameDLL *s=(SyntheticGameDLL*)self;
    (void)unused_edx;
    ++s->other_calls;
    return s->expected_engine;
}
/* Phase1838 source original-free ICommandLine fakes exercise the
 * REAL Win32 virtual dispatch ABI of CheckParm(slot3) and
 * ParmValue(int)(slot7), including exactly two stack arguments.
 */
typedef struct SyntheticCommandLine {
    void **vptr;
    unsigned check_calls;
    unsigned value_calls;
    unsigned abi_mismatches;
    int has_tickrate;
    int tickrate;
} SyntheticCommandLine;
static SyntheticCommandLine g_synthetic_commandline;
static unsigned g_synthetic_commandline_accessor_calls=0u;
static void* __cdecl SyntheticCommandLineAccessor(void) {
    ++g_synthetic_commandline_accessor_calls;
    return &g_synthetic_commandline;
}
static const char* __fastcall SyntheticCheckParm(
    void *self,void *unused_edx,const char *name,const char **value) {
    SyntheticCommandLine *c=(SyntheticCommandLine*)self;
    (void)unused_edx;
    ++c->check_calls;
    if(self!=&g_synthetic_commandline ||
       strcmp(name,"-tickrate")!=0 || value!=NULL)
        ++c->abi_mismatches;
    return c->has_tickrate?"-tickrate":NULL;
}
static int __fastcall SyntheticParmValueInt(
    void *self,void *unused_edx,const char *name,int fallback) {
    SyntheticCommandLine *c=(SyntheticCommandLine*)self;
    (void)unused_edx;
    ++c->value_calls;
    if(self!=&g_synthetic_commandline ||
       strcmp(name,"-tickrate")!=0 || fallback!=0)
        ++c->abi_mismatches;
    return c->tickrate;
}
static float __fastcall SyntheticOriginalServerTickInterval(
    void *self,void *unused_edx) {
    SyntheticGameDLL *s=(SyntheticGameDLL*)self;
    (void)unused_edx;
    ++s->other_calls;
    return 2.0f; /* DELIBERATELY different from native fallback/override. */
}
static unsigned char __fastcall SyntheticOriginalServerIsRestoring(
    void *self,void *unused_edx) {
    SyntheticGameDLL *s=(SyntheticGameDLL*)self;
    (void)unused_edx;
    ++s->other_calls;
    return 0x7fu; /* Deliberately different from mutable source state. */
}
static int __fastcall SyntheticOriginalClientSlot29(
    void *self,void *unused_edx) {
    SyntheticGameDLL *s=(SyntheticGameDLL*)self;
    (void)unused_edx;
    ++s->other_calls;
    return -29;
}
static void **MakeClientTable(void **table) {
    size_t i;
    int (__fastcall *fn)(void*,void*,void*,void*,void*)=SyntheticClientInit;
    int (__fastcall *other)(void*,void*)=SyntheticUnchangedSlot1;
    for(i=0;i<48u;++i)
        memcpy(&table[i],&other,sizeof(other));
    memcpy(&table[0],&fn,sizeof(fn));
    return table;
}
static void **MakeServerTable(void **table) {
    size_t i;
    unsigned char (__fastcall *fn)(void*,void*,void*,void*,void*,void*)=
        SyntheticServerInit;
    int (__fastcall *other)(void*,void*)=SyntheticUnchangedSlot1;
    for(i=0;i<31u;++i)
        memcpy(&table[i],&other,sizeof(other));
    memcpy(&table[0],&fn,sizeof(fn));
    return table;
}
static ClientInitCall ClientMethod(void **vtable) {
    ClientInitCall fn=NULL;
    memcpy(&fn,&vtable[0],sizeof(fn));
    return fn;
}
static ServerInitCall ServerMethod(void **vtable) {
    ServerInitCall fn=NULL;
    memcpy(&fn,&vtable[0],sizeof(fn));
    return fn;
}
static ClientClassGetterCall ClientGetClassesMethod(void **vtable) {
    ClientClassGetterCall fn=NULL;
    memcpy(&fn,&vtable[5],sizeof(fn));
    return fn;
}
static ServerClassGetterCall ServerGetClassesMethod(void **vtable) {
    ServerClassGetterCall fn=NULL;
    memcpy(&fn,&vtable[10],sizeof(fn));
    return fn;
}
static ServerTickIntervalCall ServerGetTickIntervalMethod(void **vtable) {
    ServerTickIntervalCall fn=NULL;
    memcpy(&fn,&vtable[9],sizeof(fn));
    return fn;
}
static OtherSlotCall OtherMethod(void **vtable) {
    OtherSlotCall fn=NULL;
    memcpy(&fn,&vtable[1],sizeof(fn));
    return fn;
}
static int Check(int condition,const char *label) {
    if(!condition) {
        size_t idx;
        fprintf(stderr,"FAIL Phase1828: %s\n",label);
        /* Original-free synthetic test only. Useful exact event state
         * when a new native hook adds an unexpected source phase.
         * These are invented stand-ins, NOT real game pointers/data.
         */
        fprintf(stderr,"FAKE_SOURCE_EVENT_COUNT: %u\n",(unsigned)observed);
        for(idx=0u;idx<observed && idx<16u;++idx)
            fprintf(stderr,"FAKE_SOURCE_EVENT: %u %s detail=%lu\n",
                    (unsigned)idx,observations[idx],
                    (unsigned long)results[idx]);
        return 0;
    }
    return 1;
}
static int TestClient(void) {
    void *table[48];
    void *original[48];
    SyntheticGameDLL object;
    int result;
    size_t i;
    void *engine=(void*)0x11001000u;
    void *second=(void*)0x12002000u;
    void *globals=(void*)0x13003000u;
    MakeClientTable(table);
    memcpy(original,table,sizeof(table));
    memset(&object,0,sizeof(object));
    object.vptr=table;
    object.expected_engine=engine;
    object.expected_second=second;
    object.expected_globals=globals;
    object.forced_result=1u;
    ResetLogs();
    if(!Check(!sin_phase1828_install_synthetic(
          &object,table,table[1],0,Observe),
          "wrong original client slot0 accepted"))return 0;
    if(!Check(object.vptr==table,
              "client vptr changed on rejected install"))return 0;
    if(!Check(sin_phase1828_install_synthetic(
          &object,table,table[0],0,Observe),
          "valid synthetic client Init witness rejected"))return 0;
    if(!Check(object.vptr!=table,
              "client vtable pointer not swapped"))return 0;
    if(!Check(!sin_phase1828_install_synthetic(
          &object,table,table[0],0,Observe),
          "double install accepted"))return 0;
    for(i=1u;i<48u;++i)
        if(!Check(object.vptr[i]==original[i],
            "non-Init client virtual slot changed"))return 0;
    if(!Check(OtherMethod(object.vptr)(&object)==821 &&
              object.other_calls==1u,
              "client non-Init virtual thiscall altered"))return 0;
    result=ClientMethod(object.vptr)(&object,engine,second,globals);
    if(!Check(result==1 && object.init_calls==1u &&
              object.arg_mismatches==0u,
              "client original Init success/args not preserved"))return 0;
    if(!Check(observed==2u &&
              strcmp(observations[0],"client-init-enter")==0 &&
              strcmp(observations[1],"client-init-return-true")==0 &&
              results[1]==1u,
              "client successful engine-driven Init trace wrong"))return 0;
    object.forced_result=0u;
    result=ClientMethod(object.vptr)(&object,engine,second,globals);
    if(!Check(result==0 && object.init_calls==2u &&
              object.arg_mismatches==0u,
              "client original Init failure not preserved"))return 0;
    if(!Check(observed==4u &&
              strcmp(observations[3],"client-init-return-false")==0,
              "client failed engine-driven Init trace wrong"))return 0;
    sin_phase1828_restore();
    if(!Check(object.vptr==table,
              "original client singleton vptr not restored"))return 0;
    if(!Check(ClientMethod(object.vptr)(&object,engine,second,globals)==0 &&
              observed==4u && object.init_calls==3u,
              "unhooked client Init incorrectly traced"))return 0;
    return 1;
}
static int TestClientSlot29Recompile(void) {
    void *table[48];
    void *original[48];
    SyntheticGameDLL object;
    int (__fastcall *old_slot)(void*,void*)=SyntheticOriginalClientSlot29;
    int result;
    size_t i;
    void *engine=(void*)0x11001000u;
    void *second=(void*)0x12002000u;
    void *globals=(void*)0x13003000u;
    MakeClientTable(table);
    memcpy(&table[29],&old_slot,sizeof(old_slot));
    memcpy(original,table,sizeof(table));
    memset(&object,0,sizeof(object));
    object.vptr=table;
    object.expected_engine=engine;
    object.expected_second=second;
    object.expected_globals=globals;
    object.forced_result=1u;
    ResetLogs();

    if(!Check(!sin_phase1835_install_synthetic_client_slot29(
           &object,table,table[0],table[1],Observe),
           "incorrect original client slot29 accepted"))return 0;
    if(!Check(object.vptr==table && observed==0u,
           "rejected slot29 opt-in mutated original singleton"))return 0;
    if(!Check(!sin_phase1835_install_synthetic_client_slot29(
           &object,table,table[1],table[29],Observe),
           "incorrect slot0 accepted during slot29 opt-in"))return 0;
    if(!Check(sin_phase1835_install_synthetic_client_slot29(
           &object,table,table[0],table[29],Observe),
           "authenticated synthetic client slot29 opt-in rejected"))return 0;
    if(!Check(!sin_phase1835_install_synthetic_client_slot29(
           &object,table,table[0],table[29],Observe),
           "re-entrant slot29 install accepted"))return 0;
    if(!Check(object.vptr!=table &&
              object.vptr[0]!=table[0] &&
              object.vptr[29]!=table[29],
           "client vptr slot0 or slot29 not replaced"))return 0;
    for(i=1u;i<48u;++i) {
        if(i==29u)continue;
        if(!Check(object.vptr[i]==original[i],
             "unexpected client vtable slot changed"))return 0;
    }
    if(!Check(table[29]==original[29],
              "original client vtable memory modified"))return 0;
    if(!Check(OtherMethod(object.vptr)(&object)==821 &&
              object.other_calls==1u,
              "unmodified virtual slot1 not forwarded"))return 0;

    /* Native THISCALL virtual call through ACTUAL shadow table function.
     * Returning 48 requires independent proxy code, not original code.
     */
    result=((OtherSlotCall)object.vptr[29])(&object);
    if(!Check(result==48 && observed==1u &&
              strcmp(observations[0],"client-slot29-recompiled-called")==0 &&
              results[0]==48u && object.other_calls==1u,
              "native recompiled slot29 incorrect return or witness"))return 0;
    result=((OtherSlotCall)object.vptr[29])(&object);
    if(!Check(result==48 && observed==1u,
              "slot29 repeat call changed behavior or spammed log"))return 0;
    result=ClientMethod(object.vptr)(&object,engine,second,globals);
    if(!Check(result==1 && object.init_calls==1u &&
              object.arg_mismatches==0u && observed==3u,
              "client original Init broken by independent slot29"))return 0;

    sin_phase1828_restore();
    if(!Check(object.vptr==table &&
              ((OtherSlotCall)object.vptr[29])(&object)==-29 &&
              object.other_calls==2u &&
              observed==3u,
              "slot29 restore did not reinstate original behavior"))return 0;
    ResetLogs();
    if(!Check(sin_phase1828_install_synthetic(
          &object,table,table[0],0,Observe),
          "default no-recompile witness refused"))return 0;
    if(!Check(object.vptr[29]==table[29] &&
              ((OtherSlotCall)object.vptr[29])(&object)==-29 &&
              observed==0u,
              "default opt-out altered slot29"))return 0;
    sin_phase1828_restore();
    return Check(object.vptr==table,
                 "default client original vptr not restored");
}
/* Phase1836 synthetic BSS global read via independent x86 virtual slot5. */
static int TestClientGetAllClassesRecompiled(void) {
    void *table[48];
    void *original[48];
    SyntheticGameDLL object;
    void *fake_global=(void*)0x33550000u;
    void *fake_original_result=(void*)0x44770000u;
    void *second=(void*)0x12002000u;
    void *globals=(void*)0x13003000u;
    void *result;
    void* (__fastcall *old_slot5)(void*,void*)=
        SyntheticOriginalClientGetAllClasses;
    int (__fastcall *old_slot29)(void*,void*)=
        SyntheticOriginalClientSlot29;
    size_t i;
    MakeClientTable(table);
    memcpy(&table[5],&old_slot5,sizeof(old_slot5));
    memcpy(&table[29],&old_slot29,sizeof(old_slot29));
    memcpy(original,table,sizeof(table));
    memset(&object,0,sizeof(object));
    object.vptr=table;
    object.expected_engine=fake_original_result;
    object.expected_second=second;
    object.expected_globals=globals;
    object.forced_result=1u;
    ResetLogs();

    /* Invalid original method pointer, wrong Init slot, or unmapped
     * source-global must reject WITHOUT touching the object's vptr.
     */
    if(!Check(!sin_phase1836_install_synthetic_client_slot5(
            &object,table,table[0],table[1],&fake_global,
            0,NULL,Observe),"wrong original slot5 accepted"))return 0;
    if(!Check(!sin_phase1836_install_synthetic_client_slot5(
            &object,table,table[1],table[5],&fake_global,
            0,NULL,Observe),"wrong original slot0 for slot5 accepted"))return 0;
    if(!Check(!sin_phase1836_install_synthetic_client_slot5(
            &object,table,table[0],table[5],(void*)1,
            0,NULL,Observe),"unreadable original global accepted"))return 0;
    if(!Check(object.vptr==table && observed==0u,
              "rejected native GetAllClasses mutated source vptr"))return 0;

    /* Upgrade ONLY slot5: slot29 must continue forwarding to original. */
    if(!Check(sin_phase1836_install_synthetic_client_slot5(
           &object,table,table[0],table[5],&fake_global,
           0,NULL,Observe),
           "valid independent GetAllClasses slot5 rejected"))return 0;
    if(!Check(object.vptr!=table &&
              object.vptr[0]!=table[0] &&
              object.vptr[5]!=table[5] &&
              object.vptr[29]==table[29],
              "slot5 opt-in affected original slot29 or missed Init"))return 0;
    for(i=1u;i<48u;++i) {
        if(i==5u)continue;
        if(!Check(object.vptr[i]==original[i],
             "unexpected original client virtual pointer changed"))return 0;
    }
    result=ClientGetClassesMethod(object.vptr)(&object);
    if(!Check(result==fake_global && result!=fake_original_result &&
              object.other_calls==0u && observed==1u &&
              strcmp(observations[0],"client-slot5-recompiled-called")==0 &&
              results[0]==1u,
              "native recompiled GetAllClasses did not read fake BSS"))return 0;
    fake_global=(void*)0x33660000u;
    if(!Check(ClientGetClassesMethod(object.vptr)(&object)==fake_global &&
              object.other_calls==0u && observed==1u,
              "GetAllClasses failed to read newly updated global"))return 0;
    fake_global=NULL;
    if(!Check(ClientGetClassesMethod(object.vptr)(&object)==NULL &&
              observed==1u,"GetAllClasses did not preserve original NULL"))return 0;
    if(!Check(ClientMethod(object.vptr)(
          &object,fake_original_result,second,globals)==1 &&
          object.init_calls==1u && object.arg_mismatches==0u &&
          observed==3u,"original client Init was altered by slot5"))return 0;

    sin_phase1828_restore();
    if(!Check(object.vptr==table &&
              ClientGetClassesMethod(object.vptr)(&object)==fake_original_result &&
              object.other_calls==1u && observed==3u,
              "GetAllClasses restore did not reinstate original function"))return 0;

    /* Both reconstructed methods coexist: only slots 0, 5 and 29
     * may differ from original. The real original vtable is unmodified.
     */
    ResetLogs();
    fake_global=(void*)0x33550000u;
    if(!Check(sin_phase1836_install_synthetic_client_slot5(
           &object,table,table[0],table[5],&fake_global,
           1,table[29],Observe),
           "combined GetAllClasses/GetSpriteSize native mode rejected"))return 0;
    for(i=0u;i<48u;++i) {
        if(i==0u || i==5u || i==29u) {
            if(!Check(object.vptr[i]!=original[i],
                      "combined independent client slot not replaced"))return 0;
        } else if(!Check(object.vptr[i]==original[i],
                         "combined mode changed unrelated client method"))
            return 0;
    }
    if(!Check(table[0]==original[0] && table[5]==original[5] &&
              table[29]==original[29],
              "original client vtable modified instead of shadow clone"))return 0;
    if(!Check(ClientGetClassesMethod(object.vptr)(&object)==fake_global &&
              ((OtherSlotCall)object.vptr[29])(&object)==48 &&
              observed==2u &&
              strcmp(observations[0],"client-slot5-recompiled-called")==0 &&
              strcmp(observations[1],"client-slot29-recompiled-called")==0 &&
              object.other_calls==1u,
              "combined native client methods did not execute independently"))
        return 0;
    sin_phase1828_restore();
    return Check(object.vptr==table,
                 "combined native client vptr was not restored");
}
/*
 * Phase1837 native x86 THISCALL server slot10. The synthetic fake
 * original module is host-owned; the actual production path requires
 * full original retail SHA and the source 31-entry server vtable.
 */
static int TestServerGetAllClassesRecompiled(void) {
    void *table[31];
    void *original[31];
    SyntheticGameDLL object;
    void *fake_global=(void*)0x66550000u;
    void *fake_original_result=(void*)0x77880000u;
    void *second=(void*)0x22002000u;
    void *filesystem=(void*)0x23003000u;
    void *globals=(void*)0x24004000u;
    void* (__fastcall *original_slot10)(void*,void*)=
        SyntheticOriginalServerGetAllClasses;
    size_t i;
    void *result;
    MakeServerTable(table);
    memcpy(&table[10],&original_slot10,sizeof(original_slot10));
    memcpy(original,table,sizeof(table));
    memset(&object,0,sizeof(object));
    object.vptr=table;
    object.expected_engine=fake_original_result;
    object.expected_second=second;
    object.expected_filesystem=filesystem;
    object.expected_globals=globals;
    object.forced_result=1u;
    ResetLogs();
    if(!Check(!sin_phase1837_install_synthetic_server_slot10(
          &object,table,table[0],table[1],&fake_global,Observe),
          "incorrect original server slot10 accepted"))return 0;
    if(!Check(!sin_phase1837_install_synthetic_server_slot10(
          &object,table,table[1],table[10],&fake_global,Observe),
          "incorrect original server Init slot0 accepted"))return 0;
    if(!Check(!sin_phase1837_install_synthetic_server_slot10(
          &object,table,table[0],table[10],(const void*)1,Observe),
          "unreadable original server source global accepted"))return 0;
    if(!Check(object.vptr==table && observed==0u,
          "rejected server slot10 touched singleton"))return 0;
    if(!Check(sin_phase1837_install_synthetic_server_slot10(
          &object,table,table[0],table[10],&fake_global,Observe),
          "authenticated synthetic server slot10 rejected"))return 0;
    if(!Check(!sin_phase1837_install_synthetic_server_slot10(
          &object,table,table[0],table[10],&fake_global,Observe),
          "re-entrant server slot10 installation accepted"))return 0;
    if(!Check(object.vptr!=table &&
          object.vptr[0]!=table[0] &&
          object.vptr[10]!=table[10] &&
          object.vptr[1]==table[1],
          "server slot0 or slot10 shadow replacement failed"))return 0;
    for(i=1u;i<31u;++i) {
        if(i==10u)continue;
        if(!Check(object.vptr[i]==original[i],
                  "unrelated server method changed by slot10"))return 0;
    }
    if(!Check(table[10]==original[10],
          "original server vtable memory modified"))return 0;
    result=ServerGetClassesMethod(object.vptr)(&object);
    if(!Check(result==fake_global && result!=fake_original_result &&
          observed==1u && object.other_calls==0u &&
          strcmp(observations[0],"server-slot10-recompiled-called")==0 &&
          results[0]==1u,
          "native server GetAllServerClasses did not read fake BSS"))return 0;
    fake_global=(void*)0x66880000u;
    if(!Check(ServerGetClassesMethod(object.vptr)(&object)==fake_global &&
              observed==1u && object.other_calls==0u,
              "native server GetAllServerClasses returned stale pointer"))return 0;
    fake_global=NULL;
    if(!Check(ServerGetClassesMethod(object.vptr)(&object)==NULL &&
              observed==1u,
              "server GetAllServerClasses failed to preserve NULL"))return 0;
    if(!Check(OtherMethod(object.vptr)(&object)==821 &&
              object.other_calls==1u,
              "server original slot1 no longer forwards"))return 0;
    if(!Check(ServerMethod(object.vptr)(
          &object,fake_original_result,second,filesystem,globals)==1u &&
          object.init_calls==1u && object.arg_mismatches==0u &&
          observed==3u,
          "server original Init ABI altered by slot10"))return 0;
    sin_phase1828_restore();
    if(!Check(object.vptr==table &&
              ServerGetClassesMethod(object.vptr)(&object)==fake_original_result &&
              object.other_calls==2u && observed==3u,
              "server slot10 original callback not restored"))return 0;
    ResetLogs();
    if(!Check(sin_phase1828_install_synthetic(
          &object,table,table[0],1,Observe),
          "server opt-out original Init witness rejected"))return 0;
    if(!Check(object.vptr[10]==table[10] &&
              ServerGetClassesMethod(object.vptr)(&object)==fake_original_result &&
              object.other_calls==3u && observed==0u,
              "server default opt-out changed original slot10"))return 0;
    sin_phase1828_restore();
    return Check(object.vptr==table,
                 "server default vptr not restored");
}
/* Phase1838: actual synthetic x86 THISCALL + floating ST0 result and
 * two virtual ICommandLine callbacks. Original DLL never loaded.
 */
static int TestServerTickIntervalRecompiled(void) {
    void *table[31];
    void *original[31];
    void *cmd_table[12];
    SyntheticGameDLL object;
    void *source_engine=(void*)0x11001100u;
    void *fake_global=(void*)0x66550000u;
    float (__fastcall *old_slot9)(void*,void*)=
        SyntheticOriginalServerTickInterval;
    void* (__cdecl *fake_accessor)(void)=SyntheticCommandLineAccessor;
    const char* (__fastcall *fake_check)(
        void*,void*,const char*,const char**)=SyntheticCheckParm;
    int (__fastcall *fake_value)(void*,void*,const char*,int)=SyntheticParmValueInt;
    void* (__fastcall *old_slot10)(void*,void*)=
        SyntheticOriginalServerGetAllClasses;
    float value;
    size_t i;
    MakeServerTable(table);
    memcpy(&table[9],&old_slot9,sizeof(old_slot9));
    memcpy(&table[10],&old_slot10,sizeof(old_slot10));
    memcpy(original,table,sizeof(table));
    for(i=0;i<12u;++i)
        cmd_table[i]=table[1];
    memcpy(&cmd_table[3],&fake_check,sizeof(fake_check));
    memcpy(&cmd_table[7],&fake_value,sizeof(fake_value));
    memset(&g_synthetic_commandline,0,sizeof(g_synthetic_commandline));
    g_synthetic_commandline.vptr=cmd_table;
    g_synthetic_commandline_accessor_calls=0u;
    memset(&object,0,sizeof(object));
    object.vptr=table;
    object.expected_engine=source_engine;
    object.expected_second=(void*)0x22220000u;
    object.expected_filesystem=(void*)0x33330000u;
    object.expected_globals=(void*)0x44440000u;
    object.forced_result=1;
    ResetLogs();

    if(!Check(!sin_phase1838_install_synthetic_server_tickrate(
        &object,table,table[0],table[10],&fake_accessor,
        0,NULL,NULL,Observe),"wrong original GetTickInterval slot9 accepted"))
        return 0;
    if(!Check(!sin_phase1838_install_synthetic_server_tickrate(
        &object,table,table[1],table[9],&fake_accessor,
        0,NULL,NULL,Observe),"wrong original server Init accepted"))return 0;
    if(!Check(!sin_phase1838_install_synthetic_server_tickrate(
        &object,table,table[0],table[9],(const void*)1,
        0,NULL,NULL,Observe),"unreadable original CommandLine IAT accepted"))
        return 0;
    if(!Check(object.vptr==table && observed==0u,
        "rejected tick interval source opt-in mutated singleton"))return 0;
    if(!Check(sin_phase1838_install_synthetic_server_tickrate(
        &object,table,table[0],table[9],&fake_accessor,
        0,NULL,NULL,Observe),"authentic fake tick interval opt-in rejected"))
        return 0;
    if(!Check(!sin_phase1838_install_synthetic_server_tickrate(
        &object,table,table[0],table[9],&fake_accessor,
        0,NULL,NULL,Observe),"duplicate server slot9 install accepted"))return 0;
    if(!Check(object.vptr[0]!=table[0] &&
              object.vptr[9]!=table[9] &&
              object.vptr[10]==table[10],
        "server slot9 opt-in changed unexpected source callback"))return 0;
    for(i=1u;i<31u;++i) {
        if(i==9u)continue;
        if(!Check(object.vptr[i]==original[i],
          "server tick interval opt-in changed unrelated vtable pointer"))
            return 0;
    }
    value=ServerGetTickIntervalMethod(object.vptr)(&object);
    if(!Check(value==0.015f && observed==1u &&
        strcmp(observations[0],"server-slot9-recompiled-called")==0 &&
        results[0]==0u && object.other_calls==0u &&
        g_synthetic_commandline.check_calls==1u &&
        g_synthetic_commandline_accessor_calls==1u &&
        g_synthetic_commandline.value_calls==0u &&
        g_synthetic_commandline.abi_mismatches==0u,
        "default tick interval or CheckParm ABI mismatch"))return 0;

    g_synthetic_commandline.has_tickrate=1;
    g_synthetic_commandline.tickrate=10;
    value=ServerGetTickIntervalMethod(object.vptr)(&object);
    if(!Check(value==0.015f &&
              g_synthetic_commandline.value_calls==1u && observed==1u,
        "-tickrate 10 must use 0.015 default"))return 0;
    g_synthetic_commandline.tickrate=-66;
    if(!Check(ServerGetTickIntervalMethod(object.vptr)(&object)==0.015f,
        "-tickrate negative must use default"))return 0;
    g_synthetic_commandline.tickrate=11;
    value=ServerGetTickIntervalMethod(object.vptr)(&object);
    if(!Check(value==1.0f/11.0f &&
              observed==1u && object.other_calls==0u,
        "-tickrate 11 override returned wrong x87 float"))return 0;
    g_synthetic_commandline.tickrate=60;
    if(!Check(ServerGetTickIntervalMethod(object.vptr)(&object)==1.0f/60.0f &&
        g_synthetic_commandline.abi_mismatches==0u &&
        g_synthetic_commandline.check_calls==5u &&
        g_synthetic_commandline_accessor_calls==9u &&
        g_synthetic_commandline.value_calls==4u,
        "-tickrate 60 engine interface or repeated live reads failed"))return 0;
    if(!Check(ServerMethod(object.vptr)(
        &object,source_engine,object.expected_second,
        object.expected_filesystem,object.expected_globals)==1u &&
        object.init_calls==1u && object.arg_mismatches==0u &&
        observed==3u,"server four-stack-argument original Init broken by slot9"))
        return 0;
    sin_phase1828_restore();
    if(!Check(object.vptr==table &&
              ServerGetTickIntervalMethod(object.vptr)(&object)==2.0f &&
              object.other_calls==1u,
        "restoration did not reinstate original server tick getter"))return 0;

    /* Combined server 9+10: original complete 31-slot vtable unchanged;
     * both independently recompiled functions must dispatch natively.
     */
    ResetLogs();
    g_synthetic_commandline.tickrate=66;
    if(!Check(sin_phase1838_install_synthetic_server_tickrate(
        &object,table,table[0],table[9],&fake_accessor,
        1,table[10],&fake_global,Observe),
        "combined server getter/tick interval install rejected"))return 0;
    for(i=0u;i<31u;++i) {
        if(i==0u || i==9u || i==10u) {
            if(!Check(object.vptr[i]!=original[i],
                      "combined server independent slot did not replace"))
                return 0;
        } else if(!Check(object.vptr[i]==original[i],
             "combined server mode altered unrelated virtual slot"))
            return 0;
    }
    if(!Check(table[0]==original[0] && table[9]==original[9] &&
              table[10]==original[10],
        "combined server mode wrote into source vtable"))return 0;
    if(!Check(ServerGetClassesMethod(object.vptr)(&object)==fake_global &&
              ServerGetTickIntervalMethod(object.vptr)(&object)==1.0f/66.0f &&
              observed==2u &&
              strcmp(observations[0],"server-slot10-recompiled-called")==0 &&
              strcmp(observations[1],"server-slot9-recompiled-called")==0 &&
              results[1]==1u && object.other_calls==1u &&
              g_synthetic_commandline_accessor_calls==11u,
        "both independent server callbacks did not coexist"))return 0;
    sin_phase1828_restore();
    ResetLogs();
    if(!Check(sin_phase1828_install_synthetic(
          &object,table,table[0],1,Observe),
          "legacy server Init witness failed after tick interval test"))
        return 0;
    if(!Check(object.vptr[9]==table[9] &&
              ServerGetTickIntervalMethod(object.vptr)(&object)==2.0f &&
              object.other_calls==2u && observed==0u,
              "default opt-out altered original tick interval"))return 0;
    sin_phase1828_restore();
    return Check(object.vptr==table,
                 "server tick interval opt-out vptr not restored");
}
/* Phase1856: native x86 Source ServerGameDLL003 slot24 IsRestoring
 * reads a LIVE 8-bit source BSS flag at every call. Original retail
 * server.dll is neither loaded nor embedded in this CI executable.
 */
static int TestServerIsRestoringRecompiled(void) {
    void *table[31];
    void *original[31];
    SyntheticGameDLL object{};
    volatile unsigned char restoring=0u;
    unsigned char (__fastcall *old_slot24)(void*,void*)=
        SyntheticOriginalServerIsRestoring;
    ServerIsRestoringCall getter=NULL;
    MakeServerTable(table);
    memcpy(&table[24],&old_slot24,sizeof(old_slot24));
    memcpy(original,table,sizeof(table));
    object.vptr=table;
    ResetLogs();
    if(!Check(!sin_phase1856_install_synthetic_server_is_restoring(
          &object,table,table[0],table[1],&restoring,Observe),
          "Phase1856 wrong original server slot24 accepted"))return 0;
    if(!Check(!sin_phase1856_install_synthetic_server_is_restoring(
          &object,table,table[0],table[24],
          (const volatile unsigned char*)1,Observe),
          "Phase1856 unreadable source restoring byte accepted"))return 0;
    if(!Check(object.vptr==table && observed==0u,
          "Phase1856 invalid source candidate mutated original vptr"))
        return 0;
    if(!Check(sin_phase1856_install_synthetic_server_is_restoring(
          &object,table,table[0],table[24],&restoring,Observe),
          "Phase1856 synthetic native server IsRestoring source gate failed"))
        return 0;
    if(!Check(!sin_phase1856_enable_server_is_restoring(
          GetModuleHandleW(NULL)),
          "Phase1856 synthetic host bypassed original whole-file SHA gate"))
        return 0;
    if(!Check(object.vptr!=table &&
              object.vptr[0]!=table[0] &&
              object.vptr[24]!=table[24],
          "Phase1856 installed vtable lacks independent slot24"))return 0;
    for(size_t i=1u;i<31u;++i) {
        if(i==24u)continue;
        if(!Check(object.vptr[i]==original[i],
          "Phase1856 replacement changed unrelated server vtable slot"))
            return 0;
    }
    memcpy(&getter,&object.vptr[24],sizeof(getter));
    if(!Check(getter(&object)==0u &&
              restoring==0u && object.other_calls==0u &&
              observed==1u &&
              strcmp(observations[0],"server-slot24-recompiled-called")==0 &&
              results[0]==0u,
          "Phase1856 initial false/restoring state or exact x86 ABI wrong"))
        return 0;
    restoring=1u;
    if(!Check(getter(&object)==1u && observed==1u &&
              object.other_calls==0u,
          "Phase1856 dynamic state true not observed without original call"))
        return 0;
    restoring=7u;
    if(!Check(getter(&object)==7u && observed==1u,
          "Phase1856 source byte was incorrectly bool-normalized"))
        return 0;
    restoring=0u;
    if(!Check(getter(&object)==0u && observed==1u &&
              object.other_calls==0u,
          "Phase1856 false after true not dynamically observed"))return 0;
    sin_phase1828_restore();
    if(!Check(object.vptr==table &&
              table[24]==original[24] &&
              table[0]==original[0],
          "Phase1856 restore did not reinstate complete original vtable"))
        return 0;
    memcpy(&getter,&object.vptr[24],sizeof(getter));
    if(!Check(getter(&object)==0x7fu &&
              object.other_calls==1u,
          "Phase1856 restoration did not call real synthetic slot24"))
        return 0;
    return 1;
}

/* Phase1839: actually dispatch native original-free client/server
 * class getters through BOTH shadow virtual tables. A separate
 * observer clones the 24B ClientClass and 20B ServerClass records,
 * stores names + classId in PROXY-owned memory, then returns the
 * unchanged original class pointer to its synthetic Source caller.
 */
typedef struct SyntheticClientClassNodePhase1839 {
    void *creator;
    void *eventCreator;
    const char *networkName;
    void *recvTable;
    void *next;
    int classId;
} SyntheticClientClassNodePhase1839;
typedef struct SyntheticServerClassNodePhase1839 {
    const char *networkName;
    void *sendTable;
    void *next;
    int classId;
    int initialized;
} SyntheticServerClassNodePhase1839;
static int TestPhase1839NativeRegistrySnapshot(void) {
    void *client_table[48];
    void *server_table[31];
    SyntheticGameDLL client;
    SyntheticGameDLL server;
    void *client_global=NULL;
    void *server_global=NULL;
    void* (__fastcall *original_client_slot5)(void*,void*)=
        SyntheticOriginalClientGetAllClasses;
    void* (__fastcall *original_server_slot10)(void*,void*)=
        SyntheticOriginalServerGetAllClasses;
    SyntheticClientClassNodePhase1839 client_class={
        NULL,NULL,"CSyntheticClientClass",NULL,NULL,-1};
    SyntheticServerClassNodePhase1839 server_class={
        "CSyntheticServerClass",NULL,NULL,0,0};
    SyntheticClientClassNodePhase1839 client_before=client_class;
    SyntheticServerClassNodePhase1839 server_before=server_class;
    static_assert(sizeof(SyntheticClientClassNodePhase1839)==24u,
                  "Source 2006 PE32 client class record ABI changed");
    static_assert(offsetof(SyntheticClientClassNodePhase1839,networkName)==8u,
                  "ClientClass name offset must be +8");
    static_assert(offsetof(SyntheticClientClassNodePhase1839,next)==16u,
                  "ClientClass next offset must be +16");
    static_assert(sizeof(SyntheticServerClassNodePhase1839)==20u,
                  "Source 2006 PE32 server class record ABI changed");
    static_assert(offsetof(SyntheticServerClassNodePhase1839,next)==8u,
                  "ServerClass next offset must be +8");

    if(!Check(!sin_phase1839_enable_registry_snapshot() &&
              !sin_phase1839_enable_registry_snapshot_test(),
              "native class snapshot enabled with no installed original Init"))
        return 0;
    MakeClientTable(client_table);
    memcpy(&client_table[5],&original_client_slot5,
           sizeof(original_client_slot5));
    memset(&client,0,sizeof(client));
    client.vptr=client_table;
    client_global=&client_class;
    ResetLogs();
    if(!Check(sin_phase1836_install_synthetic_client_slot5(
              &client,client_table,client_table[0],client_table[5],
              &client_global,0,NULL,Observe),
              "synthetic native client class getter cannot install"))return 0;
    if(!Check(!sin_phase1839_enable_registry_snapshot(),
              "public retail-only registry enabled on fake client DLL"))
        return 0;
    if(!Check(sin_phase1839_enable_registry_snapshot_test(),
              "synthetic test-only client class census refused"))return 0;
    if(!Check(ClientGetClassesMethod(client.vptr)(&client)==&client_class &&
              observed==3u &&
              strcmp(observations[0],"client-registry-snapshot-count")==0 &&
              results[0]==1u &&
              strcmp(observations[1],
                     "client-registry-snapshot-source-match")==0 &&
              results[1]==0u &&
              strcmp(observations[2],"client-slot5-recompiled-called")==0 &&
              results[2]==1u,
              "native client class snapshot did not preserve original class pointer or emit count/manifest"))return 0;
    if(!Check(memcmp(&client_class,&client_before,sizeof(client_class))==0,
              "native client registry changed the synthetic original class"))
        return 0;
    if(!Check(ClientGetClassesMethod(client.vptr)(&client)==&client_class &&
              observed==3u,
              "client source snapshot repeated on second getter invocation"))
        return 0;
    sin_phase1828_restore();
    if(!Check(client.vptr==client_table,
              "native class census failed to restore client vptr"))return 0;

    MakeServerTable(server_table);
    memcpy(&server_table[10],&original_server_slot10,
           sizeof(original_server_slot10));
    memset(&server,0,sizeof(server));
    server.vptr=server_table;
    server_global=&server_class;
    ResetLogs();
    if(!Check(sin_phase1837_install_synthetic_server_slot10(
              &server,server_table,server_table[0],server_table[10],
              &server_global,Observe),
              "synthetic native server class getter cannot install"))return 0;
    if(!Check(!sin_phase1839_enable_registry_snapshot() &&
              sin_phase1839_enable_registry_snapshot_test(),
              "server class snapshot not restricted to host-only synthetic tester"))return 0;
    if(!Check(ServerGetClassesMethod(server.vptr)(&server)==&server_class &&
              observed==4u &&
              strcmp(observations[0],"server-registry-snapshot-count")==0 &&
              results[0]==1u &&
              strcmp(observations[1],
                     "server-registry-snapshot-source-match")==0 &&
              results[1]==0u &&
              strcmp(observations[2],
                     "server-registry-snapshot-ids-sequential")==0 &&
              results[2]==1u &&
              strcmp(observations[3],
                     "server-slot10-recompiled-called")==0 &&
              results[3]==1u,
              "native server class snapshot did not preserve original class pointer or emit expected metadata"))return 0;
    if(!Check(memcmp(&server_class,&server_before,sizeof(server_class))==0,
              "server snapshot changed original fake source class"))return 0;
    if(!Check(ServerGetClassesMethod(server.vptr)(&server)==&server_class &&
              observed==4u,
              "server registry capture duplicated its one-time snapshot"))
        return 0;
    sin_phase1828_restore();
    return Check(server.vptr==server_table,
                 "native server census failed to restore source virtual table");
}

/* Phase1841: a pair of EXACT public-source-name linked lists, built
 * from FAKE HOST 24B/20B descriptor structs. The independent native
 * getter must still return the same fake source pointer to the caller
 * while our real compiled proxy builds a second OWNED descriptor image.
 */
static int TestPhase1841NativeOwnedClassDescriptors(void) {
    static SyntheticClientClassNodePhase1839 clientNodes[191];
    static SyntheticServerClassNodePhase1839 serverNodes[164];
    void *client_table[48];
    void *server_table[31];
    SyntheticGameDLL client;
    SyntheticGameDLL server;
    void *client_global=NULL;
    void *server_global=NULL;
    void* (__fastcall *old_client_slot5)(void*,void*)=
        SyntheticOriginalClientGetAllClasses;
    void* (__fastcall *old_server_slot10)(void*,void*)=
        SyntheticOriginalServerGetAllClasses;
    const auto clientFirst=sin_phase1839_test_manifest::kClientNames[0];
    const auto serverFirst=sin_phase1839_test_manifest::kServerNames[0];
    size_t i;
    for(i=0u;i<191u;++i) {
        memset(&clientNodes[i],0,sizeof(clientNodes[i]));
        clientNodes[i].networkName=
            sin_phase1839_test_manifest::kClientNames[i];
        clientNodes[i].next=i+1u<191u?(void*)&clientNodes[i+1u]:NULL;
        clientNodes[i].classId=-1;
    }
    for(i=0u;i<164u;++i) {
        memset(&serverNodes[i],0,sizeof(serverNodes[i]));
        serverNodes[i].networkName=
            sin_phase1839_test_manifest::kServerNames[i];
        serverNodes[i].next=i+1u<164u?(void*)&serverNodes[i+1u]:NULL;
        serverNodes[i].classId=-1; /* source snapshot BEFORE AssignClassIds */
    }
    MakeClientTable(client_table);
    memcpy(&client_table[5],&old_client_slot5,sizeof(old_client_slot5));
    memset(&client,0,sizeof(client));
    client.vptr=client_table;
    client_global=&clientNodes[0];
    ResetLogs();
    if(!Check(!sin_phase1841_enable_owned_class_descriptors() &&
              !sin_phase1841_enable_owned_class_descriptors_test() &&
              !sin_phase1842_enable_owned_network_roots() &&
              !sin_phase1842_enable_owned_network_roots_test(),
              "Phase1841 native descriptor builder enabled before authenticated class getters"))return 0;
    if(!Check(sin_phase1836_install_synthetic_client_slot5(
          &client,client_table,client_table[0],client_table[5],
          &client_global,0,NULL,Observe),
          "Phase1841 native client class getter not installed"))return 0;
    if(!Check(!sin_phase1841_enable_owned_class_descriptors_test() &&
              !sin_phase1842_enable_owned_network_roots_test(),
              "Phase1841/1842 descriptor and root build allowed without class snapshot"))return 0;
    if(!Check(sin_phase1839_enable_registry_snapshot_test(),
              "Phase1841 client metadata census could not be armed"))return 0;
    if(!Check(!sin_phase1842_enable_owned_network_roots_test() &&
              !sin_phase1841_enable_owned_class_descriptors() &&
              sin_phase1841_enable_owned_class_descriptors_test() &&
              !sin_phase1842_enable_owned_network_roots() &&
              sin_phase1842_enable_owned_network_roots_test(),
              "Phase1841 client builder not restricted to original SHA or fake-source test"))return 0;
    if(!Check(ClientGetClassesMethod(client.vptr)(&client)==&clientNodes[0] &&
              client.other_calls==0u && observed==10u &&
              strcmp(observations[0],"client-registry-snapshot-count")==0 &&
              results[0]==191u &&
              strcmp(observations[1],"client-registry-snapshot-source-match")==0 &&
              results[1]==1u &&
              strcmp(observations[2],"client-own-descriptor-count")==0 &&
              results[2]==191u &&
              strcmp(observations[3],"client-own-descriptor-candidate-matched")==0 &&
              results[3]==164u &&
              strcmp(observations[4],"client-own-descriptor-candidate-unmatched")==0 &&
              results[4]==27u &&
              strcmp(observations[5],"client-own-descriptor-unresolved-recvtables")==0 &&
              results[5]==191u &&
              strcmp(observations[6],"client-own-network-roots-count")==0 &&
               results[6]==191u &&
               strcmp(observations[7],"client-own-network-roots-declared-recvprops")==0 &&
               results[7]==939u &&
               strcmp(observations[8],"client-own-network-roots-unresolved-recvprops")==0 &&
               results[8]==939u &&
               strcmp(observations[9],"client-slot5-recompiled-called")==0,
              "native client getter failed exact 191/164/27 independently owned descriptor construction"))return 0;
    if(!Check(strcmp(clientNodes[0].networkName,clientFirst)==0 &&
              clientNodes[0].next==&clientNodes[1] &&
              clientNodes[0].classId==-1,
              "client original fake source descriptor was modified"))return 0;
    if(!Check(ClientGetClassesMethod(client.vptr)(&client)==&clientNodes[0] &&
              observed==10u,
              "client independent owned descriptors rebuilt twice"))return 0;
    sin_phase1828_restore();
    if(!Check(client.vptr==client_table,
              "Phase1841 client original vptr not restored"))return 0;

    MakeServerTable(server_table);
    memcpy(&server_table[10],&old_server_slot10,sizeof(old_server_slot10));
    memset(&server,0,sizeof(server));
    server.vptr=server_table;
    server_global=&serverNodes[0];
    ResetLogs();
    if(!Check(sin_phase1837_install_synthetic_server_slot10(
          &server,server_table,server_table[0],server_table[10],
          &server_global,Observe),
          "Phase1841 server original fake class getter not installed"))return 0;
    if(!Check(sin_phase1839_enable_registry_snapshot_test() &&
              !sin_phase1842_enable_owned_network_roots_test() &&
              !sin_phase1841_enable_owned_class_descriptors() &&
              sin_phase1841_enable_owned_class_descriptors_test() &&
              !sin_phase1842_enable_owned_network_roots() &&
              sin_phase1842_enable_owned_network_roots_test(),
              "Phase1841 server owned-descriptor build arm not isolated to authenticated originals"))return 0;
    if(!Check(ServerGetClassesMethod(server.vptr)(&server)==&serverNodes[0] &&
              server.other_calls==0u && observed==10u &&
              strcmp(observations[0],"server-registry-snapshot-count")==0 &&
              results[0]==164u &&
              strcmp(observations[1],"server-registry-snapshot-source-match")==0 &&
              results[1]==1u &&
              strcmp(observations[2],"server-registry-snapshot-ids-sequential")==0 &&
              results[2]==0u &&
              strcmp(observations[3],"server-own-descriptor-count")==0 &&
              results[3]==164u &&
              strcmp(observations[4],"server-own-descriptor-source-id-count")==0 &&
              results[4]==164u &&
              strcmp(observations[5],"server-own-descriptor-unresolved-sendtables")==0 &&
              results[5]==164u &&
              strcmp(observations[6],"server-own-network-roots-count")==0 &&
               results[6]==164u &&
               strcmp(observations[7],"server-own-network-roots-declared-sendprops")==0 &&
               results[7]==858u &&
               strcmp(observations[8],"server-own-network-roots-unresolved-sendprops")==0 &&
               results[8]==858u &&
               strcmp(observations[9],"server-slot10-recompiled-called")==0,
              "native server getter failed independently owned 164-node source ID descriptors"))return 0;
    if(!Check(strcmp(serverNodes[0].networkName,serverFirst)==0 &&
              serverNodes[0].next==&serverNodes[1] &&
              serverNodes[0].classId==-1,
              "server original preassignment nodes modified by independent builder"))return 0;
    if(!Check(ServerGetClassesMethod(server.vptr)(&server)==&serverNodes[0] &&
              observed==10u,
              "server native descriptor source getter rebuilt snapshot twice"))return 0;
    sin_phase1828_restore();
    return Check(server.vptr==server_table,
        "Phase1841 server original vptr not restored");
}

/*
 * Phase1843: actual native x86 getter HANDS AN ENGINE CLIENT A NEW 191-NODE
 * CLASS LIST, not just a private metadata snapshot. Original fake tables,
 * native creator callbacks and original static descriptors are unmodified.
 * The two negative cases reject publication and return ORIGINAL head.
 */
static int TestPhase1843NativeLiveClientRegistry(void) {
    static SyntheticClientClassNodePhase1839 classes[191];
    static sin_phase1842::RecvTable32 tables[191];
    void *client_table[48];
    SyntheticGameDLL client;
    void *client_global=NULL;
    void* (__fastcall *old_slot5)(void*,void*)=
        SyntheticOriginalClientGetAllClasses;
    size_t i;
    for(i=0u;i<191u;++i) {
        memset(&classes[i],0,sizeof(classes[i]));
        memset(&tables[i],0,sizeof(tables[i]));
        classes[i].networkName=sin_phase1839_test_manifest::kClientNames[i];
        classes[i].next=i+1u<191u?(void*)&classes[i+1u]:NULL;
        classes[i].classId=-1;
        classes[i].creator=i%2u?NULL:(void*)SyntheticOriginalClientSlot29;
        classes[i].eventCreator=i%2u?(void*)SyntheticOriginalClientSlot29:NULL;
        classes[i].recvTable=&tables[i];
        tables[i].name=(std::uint32_t)(uintptr_t)
            sin_phase1842_catalog::kRecvRoots[i].name;
        tables[i].propCount=sin_phase1842_catalog::kRecvRoots[i].declaredProps;
        tables[i].props=tables[i].propCount>0?0x10101010u:0u;
    }
    MakeClientTable(client_table);
    memcpy(&client_table[5],&old_slot5,sizeof(old_slot5));
    memset(&client,0,sizeof(client));
    client.vptr=client_table;
    client_global=&classes[0];
    ResetLogs();
    if(!Check(!sin_phase1843_enable_published_client_classes() &&
              !sin_phase1843_enable_published_client_classes_test(),
              "Phase1843 active getter unexpectedly enabled before install"))return 0;
    if(!Check(sin_phase1836_install_synthetic_client_slot5(
          &client,client_table,client_table[0],client_table[5],
          &client_global,0,NULL,Observe),
          "Phase1843 independent client getter not installed"))return 0;
    if(!Check(!sin_phase1843_enable_published_client_classes_test() &&
              sin_phase1839_enable_registry_snapshot_test() &&
              sin_phase1841_enable_owned_class_descriptors_test() &&
              sin_phase1842_enable_owned_network_roots_test() &&
              !sin_phase1843_enable_published_client_classes() &&
              sin_phase1843_enable_published_client_classes_test(),
              "Phase1843 active class publication bypassed authenticated prerequisite chain"))
        return 0;
    auto* head=(SyntheticClientClassNodePhase1839*)
        ClientGetClassesMethod(client.vptr)(&client);
    if(!Check(head!=NULL && head!=classes && 
              client.other_calls==0u && observed>=13u &&
              head[0].next==&head[1] &&
              head[0].recvTable==&tables[0] &&
              head[0].creator==(void*)SyntheticOriginalClientSlot29 &&
              head[1].creator==NULL &&
              head[1].eventCreator==(void*)SyntheticOriginalClientSlot29 &&
              head[190].next==NULL &&
              strcmp(head[190].networkName,
                     sin_phase1839_test_manifest::kClientNames[190])==0,
              "native client getter did not hand engine owned 191-class registry"))
        return 0;
    if(!Check(classes[0].classId==-1 &&
              classes[0].recvTable==&tables[0] &&
              classes[0].next==&classes[1],
              "original class changed during active metadata handoff"))
        return 0;
    head[0].classId=77;
    if(!Check(classes[0].classId==-1 &&
              ClientGetClassesMethod(client.vptr)(&client)==head,
              "engine class ID write leaked into original or getter changed head"))
        return 0;
    sin_phase1828_restore();
    if(!Check(client.vptr==client_table,"Phase1843 failed original vptr restoration"))
        return 0;

    // Break the first root source metadata and test strictly original fallback.
    tables[0].propCount+=1;
    memset(&client,0,sizeof(client));
    client.vptr=client_table;
    ResetLogs();
    if(!Check(sin_phase1836_install_synthetic_client_slot5(
          &client,client_table,client_table[0],client_table[5],
          &client_global,0,NULL,Observe) &&
              sin_phase1839_enable_registry_snapshot_test() &&
              sin_phase1841_enable_owned_class_descriptors_test() &&
              sin_phase1842_enable_owned_network_roots_test() &&
              sin_phase1843_enable_published_client_classes_test(),
              "Phase1843 negative case native mode not armed"))
        return 0;
    if(!Check(ClientGetClassesMethod(client.vptr)(&client)==&classes[0] &&
              classes[0].classId==-1 &&
              ClientGetClassesMethod(client.vptr)(&client)==&classes[0],
              "invalid native RecvTable published instead of original head"))
        return 0;
    bool sawReject=false;
    for(size_t n=0;n<observed;++n)
        if(strcmp(observations[n],"client-published-class-list-rejected")==0)
            sawReject=true;
    if(!Check(sawReject,"rejected network metadata had no native witness"))
        return 0;
    sin_phase1828_restore();
    return Check(client.vptr==client_table,
                 "Phase1843 negative case did not restore original vtable");
}


/*
 * Phase1844: native x86 Source engine calls actual compiled server
 * getter and receives 164 owned ServerClass nodes, while original
 * ServerClass / SendTable memory remains unmodified. No retail DLL.
 */
static int TestPhase1844NativeLiveServerRegistry(void) {
    static SyntheticServerClassNodePhase1839 classes[164];
    static sin_phase1842::SendTable32 tables[164];
    void *server_table[31];
    SyntheticGameDLL server;
    void *server_global=NULL;
    void* (__fastcall *old_slot10)(void*,void*)=
        SyntheticOriginalServerGetAllClasses;
    size_t i;
    for(i=0u;i<164u;++i) {
        memset(&classes[i],0,sizeof(classes[i]));
        memset(&tables[i],0,sizeof(tables[i]));
        classes[i].networkName=sin_phase1839_test_manifest::kServerNames[i];
        classes[i].next=i+1u<164u?(void*)&classes[i+1u]:NULL;
        classes[i].classId=-1;
        classes[i].initialized=(i%2u)==0u?1:0;
        classes[i].sendTable=&tables[i];
        tables[i].name=(std::uint32_t)(uintptr_t)
            sin_phase1842_catalog::kSendRoots[i].name;
        tables[i].propCount=sin_phase1842_catalog::kSendRoots[i].declaredProps;
        tables[i].props=tables[i].propCount>0?0x10101010u:0u;
    }
    MakeServerTable(server_table);
    memcpy(&server_table[10],&old_slot10,sizeof(old_slot10));
    memset(&server,0,sizeof(server));
    server.vptr=server_table;
    server_global=&classes[0];
    ResetLogs();
    if(!Check(!sin_phase1844_enable_published_server_classes() &&
              !sin_phase1844_enable_published_server_classes_test(),
              "Phase1844 server publication enabled before installation"))
        return 0;
    if(!Check(sin_phase1837_install_synthetic_server_slot10(
          &server,server_table,server_table[0],server_table[10],
          &server_global,Observe),
          "Phase1844 native server getter cannot install"))return 0;
    if(!Check(!sin_phase1844_enable_published_server_classes_test() &&
              sin_phase1839_enable_registry_snapshot_test() &&
              sin_phase1841_enable_owned_class_descriptors_test() &&
              sin_phase1842_enable_owned_network_roots_test() &&
              !sin_phase1844_enable_published_server_classes() &&
              sin_phase1844_enable_published_server_classes_test(),
              "Phase1844 server handoff bypassed authenticated prerequisite chain"))
        return 0;
    auto* head=(SyntheticServerClassNodePhase1839*)
        ServerGetClassesMethod(server.vptr)(&server);
    if(!Check(head!=NULL && head!=classes &&
              server.other_calls==0u && observed>=13u &&
              head[0].next==&head[1] &&
              head[0].sendTable==&tables[0] &&
              head[0].classId==-1 &&
              head[0].initialized==1 &&
              head[1].initialized==0 &&
              head[163].next==NULL &&
              strcmp(head[163].networkName,
                     sin_phase1839_test_manifest::kServerNames[163])==0,
              "native server getter failed active owned 164-node publication"))
        return 0;
    if(!Check(classes[0].classId==-1 &&
              classes[0].sendTable==&tables[0] &&
              classes[0].next==&classes[1],
              "original source server descriptor was mutated"))
        return 0;
    for(i=0u;i<164u;++i)
        head[i].classId=(int)i;
    if(!Check(classes[0].classId==-1 &&
              sin_phase1844::AssignedSequential(
                *(sin_phase1844::ServerPublishedImage*)
                  ((char*)head-
                   offsetof(sin_phase1844::ServerPublishedImage,nodes))) &&
              ServerGetClassesMethod(server.vptr)(&server)==head,
              "engine class ID write leaked into original or getter changed"))
        return 0;
    bool sawAssignment=false;
    for(i=0u;i<observed;++i)
        if(strcmp(observations[i],"server-published-assigned-ids-observed")==0)
            sawAssignment=true;
    if(!Check(sawAssignment,"server owned class ID late getter witness missing"))
        return 0;
    sin_phase1828_restore();
    if(!Check(server.vptr==server_table,
              "Phase1844 original server vptr not restored"))return 0;

    // Poison a root name/count: the original list must be returned.
    tables[0].propCount+=1;
    memset(&server,0,sizeof(server));
    server.vptr=server_table;
    ResetLogs();
    if(!Check(sin_phase1837_install_synthetic_server_slot10(
          &server,server_table,server_table[0],server_table[10],
          &server_global,Observe) &&
              sin_phase1839_enable_registry_snapshot_test() &&
              sin_phase1841_enable_owned_class_descriptors_test() &&
              sin_phase1842_enable_owned_network_roots_test() &&
              sin_phase1844_enable_published_server_classes_test(),
              "Phase1844 native negative case not armed"))
        return 0;
    if(!Check(ServerGetClassesMethod(server.vptr)(&server)==&classes[0] &&
              classes[0].classId==-1 &&
              ServerGetClassesMethod(server.vptr)(&server)==&classes[0],
              "corrupt original SendTable was published, not refused"))
        return 0;
    bool sawReject=false;
    for(i=0u;i<observed;++i)
        if(strcmp(observations[i],"server-published-class-list-rejected")==0)
            sawReject=true;
    if(!Check(sawReject,"bad server source metadata had no native witness"))
        return 0;
    sin_phase1828_restore();
    return Check(server.vptr==server_table,
                 "Phase1844 negative case failed vtable restoration");
}


/*
 * Phase1845 native Win32 end-to-end ID compatibility:
 * Source engine assigns IDs to OWNED ServerClass nodes, then the
 * next native getter mirrors those 164 IDs into ORIGINAL static
 * source nodes whose addresses are returned by GetServerClass().
 * No source SendTables, names, linked-list topology or baseline
 * string-table index are changed by the mirror.
 */
static int TestPhase1845NativeClassIdMirror(void) {
    static SyntheticServerClassNodePhase1839 classes[164];
    static sin_phase1842::SendTable32 tables[164];
    void *server_table[31];
    SyntheticGameDLL server;
    void *server_global=NULL;
    void* (__fastcall *old_slot10)(void*,void*)=
        SyntheticOriginalServerGetAllClasses;
    size_t i;
    for(i=0u;i<164u;++i) {
        memset(&classes[i],0,sizeof(classes[i]));
        memset(&tables[i],0,sizeof(tables[i]));
        classes[i].networkName=sin_phase1839_test_manifest::kServerNames[i];
        classes[i].next=i+1u<164u?(void*)&classes[i+1u]:NULL;
        classes[i].classId=-1;
        classes[i].initialized=-1; // instance baseline string-table index
        classes[i].sendTable=&tables[i];
        tables[i].name=(std::uint32_t)(uintptr_t)
            sin_phase1842_catalog::kSendRoots[i].name;
        tables[i].propCount=sin_phase1842_catalog::kSendRoots[i].declaredProps;
        tables[i].props=tables[i].propCount>0?0x10101010u:0u;
    }
    MakeServerTable(server_table);
    memcpy(&server_table[10],&old_slot10,sizeof(old_slot10));
    memset(&server,0,sizeof(server));
    server.vptr=server_table;
    server_global=&classes[0];
    ResetLogs();
    if(!Check(!sin_phase1845_enable_server_classid_mirror() &&
              !sin_phase1845_enable_server_classid_mirror_test(),
              "Phase1845 mirror enabled without installed server proxy"))
        return 0;
    if(!Check(sin_phase1837_install_synthetic_server_slot10(
          &server,server_table,server_table[0],server_table[10],
          &server_global,Observe),
          "Phase1845 server native proxy installation failed"))return 0;
    if(!Check(!sin_phase1845_enable_server_classid_mirror_test() &&
              sin_phase1839_enable_registry_snapshot_test() &&
              sin_phase1841_enable_owned_class_descriptors_test() &&
              sin_phase1842_enable_owned_network_roots_test() &&
              !sin_phase1845_enable_server_classid_mirror_test() &&
              sin_phase1844_enable_published_server_classes_test() &&
              !sin_phase1845_enable_server_classid_mirror() &&
              sin_phase1845_enable_server_classid_mirror_test(),
              "Phase1845 mirror bypassed full owned publication source gates"))
        return 0;
    auto* head=(SyntheticServerClassNodePhase1839*)
        ServerGetClassesMethod(server.vptr)(&server);
    if(!Check(head!=NULL && head!=classes && head[0].classId==-1 &&
              classes[0].classId==-1 &&
              head[163].next==NULL,
              "native server getter did not publish independent 164-node list"))
        return 0;
    // Premature second getter must not write partially assigned IDs.
    head[0].classId=0;
    if(!Check(ServerGetClassesMethod(server.vptr)(&server)==head &&
              classes[0].classId==-1 &&
              classes[163].classId==-1,
              "server original ID write happened before full assignment"))
        return 0;
    for(i=0u;i<164u;++i)head[i].classId=(int)i;
    if(!Check(ServerGetClassesMethod(server.vptr)(&server)==head,
              "native getter lost the owned class list after assignment"))
        return 0;
    for(i=0u;i<164u;++i) {
        if(!Check(classes[i].classId==(int)i &&
                  classes[i].initialized==-1 &&
                  classes[i].sendTable==&tables[i] &&
                  classes[i].next==(i+1u<164u?(void*)&classes[i+1u]:NULL),
                  "original source class was not ID-mirrored or other fields changed"))
            return 0;
    }
    bool sawMirror=false, sawWriteCount=false;
    for(i=0u;i<observed;++i) {
        if(strcmp(observations[i],"server-published-source-ids-mirrored")==0 &&
           results[i]==164u)sawMirror=true;
        if(strcmp(observations[i],"server-published-source-id-writes")==0 &&
           results[i]==164u)sawWriteCount=true;
    }
    if(!Check(sawMirror && sawWriteCount,
              "native full original static class-ID mirror witness absent"))
        return 0;
    if(!Check(ServerGetClassesMethod(server.vptr)(&server)==head &&
              classes[163].classId==163,
              "source class mirror repeated or pointer changed on later getter"))
        return 0;
    sin_phase1828_restore();
    if(!Check(server.vptr==server_table,
              "Phase1845 original singleton vptr not restored"))
        return 0;

    // If source metadata fails validation, never modify a source ID.
    for(i=0u;i<164u;++i)classes[i].classId=-1;
    tables[0].propCount+=1;
    memset(&server,0,sizeof(server));
    server.vptr=server_table;
    ResetLogs();
    if(!Check(sin_phase1837_install_synthetic_server_slot10(
          &server,server_table,server_table[0],server_table[10],
          &server_global,Observe) &&
              sin_phase1839_enable_registry_snapshot_test() &&
              sin_phase1841_enable_owned_class_descriptors_test() &&
              sin_phase1842_enable_owned_network_roots_test() &&
              sin_phase1844_enable_published_server_classes_test() &&
              sin_phase1845_enable_server_classid_mirror_test(),
              "Phase1845 invalid source negative case not armed"))
        return 0;
    if(!Check(ServerGetClassesMethod(server.vptr)(&server)==&classes[0] &&
              classes[0].classId==-1 &&
              classes[163].classId==-1,
              "invalid source returned OWN server list or wrote original IDs"))
        return 0;
    sin_phase1828_restore();
    return Check(server.vptr==server_table,
                 "Phase1845 rejected-source case failed to restore vptr");
}


/*
 * Phase1846 native Win32 synthetic Source getter integration. Each
 * class carries the real 20-byte synthetic table-root ABI and a
 * contiguous 60B/76B property array of phase-catalog count. The
 * compiled shadow getter captures all the properties into PRIVATE
 * proxy-owned memory, not into real game networking tables.
 */
static int TestPhase1846NativePrivatePropertyImages(void) {
    static SyntheticClientClassNodePhase1839 clientNodes[191];
    static SyntheticServerClassNodePhase1839 serverNodes[164];
    static sin_phase1842::RecvTable32 recvTables[191];
    static sin_phase1842::SendTable32 sendTables[164];
    alignas(4) static unsigned char recvProps[939][60];
    alignas(4) static unsigned char sendProps[858][76];
    static char recvNames[939][64];
    static char sendNames[858][64];
    void *client_table[48],*server_table[31];
    SyntheticGameDLL client,server;
    void *client_global=NULL,*server_global=NULL;
    void* (__fastcall *old_client_slot5)(void*,void*)=
        SyntheticOriginalClientGetAllClasses;
    void* (__fastcall *old_server_slot10)(void*,void*)=
        SyntheticOriginalServerGetAllClasses;
    size_t i,p,index=0u;
    for(i=0u;i<191u;++i) {
        memset(&clientNodes[i],0,sizeof(clientNodes[i]));
        memset(&recvTables[i],0,sizeof(recvTables[i]));
        clientNodes[i].networkName=sin_phase1839_test_manifest::kClientNames[i];
        clientNodes[i].next=i+1u<191u?(void*)&clientNodes[i+1u]:NULL;
        clientNodes[i].recvTable=&recvTables[i];
        clientNodes[i].classId=-1;
        const auto count=sin_phase1842_catalog::kRecvRoots[i].declaredProps;
        recvTables[i].name=(std::uint32_t)(uintptr_t)
            sin_phase1842_catalog::kRecvRoots[i].name;
        recvTables[i].propCount=count;
        recvTables[i].props=count?
            (std::uint32_t)(uintptr_t)&recvProps[index]:0u;
        for(p=0u;p<count;++p) {
            (void)snprintf(recvNames[index],sizeof(recvNames[index]),
                            "m_RecvProperty_%u",(unsigned)index);
            const auto nameptr=(std::uint32_t)(uintptr_t)recvNames[index];
            const std::uint32_t type=sin_phase1846_types::Type(index);
            memset(recvProps[index],0,sizeof(recvProps[index]));
            memcpy(recvProps[index],&nameptr,4u);
            memcpy(recvProps[index]+4u,&type,4u);
            ++index;
        }
    }
    if(!Check(index==939u,"Phase1846 native client prop setup not 939"))
        return 0;
    MakeClientTable(client_table);
    memcpy(&client_table[5],&old_client_slot5,sizeof(old_client_slot5));
    memset(&client,0,sizeof(client));client.vptr=client_table;
    client_global=&clientNodes[0];
    ResetLogs();
    if(!Check(!sin_phase1846_enable_owned_network_property_images() &&
              !sin_phase1846_enable_owned_network_property_images_test(),
              "Phase1846 native private snapshot enabled before install"))
        return 0;
    if(!Check(sin_phase1836_install_synthetic_client_slot5(
          &client,client_table,client_table[0],client_table[5],
          &client_global,0,NULL,Observe),
          "Phase1846 native client slot5 not installed"))return 0;
    if(!Check(!sin_phase1846_enable_owned_network_property_images_test() &&
              sin_phase1839_enable_registry_snapshot_test() &&
              sin_phase1841_enable_owned_class_descriptors_test() &&
              sin_phase1842_enable_owned_network_roots_test() &&
              !sin_phase1846_enable_owned_network_property_images() &&
              sin_phase1846_enable_owned_network_property_images_test(),
              "Phase1846 fake client private prop image skipped source gates"))
        return 0;
    if(!Check(ClientGetClassesMethod(client.vptr)(&client)==&clientNodes[0] &&
              clientNodes[0].recvTable==&recvTables[0] &&
              recvTables[0].props==(std::uint32_t)(uintptr_t)&recvProps[0],
              "Phase1846 native client prop capture changed engine class/RecvTable"))
        return 0;
    bool sawClient=false,sawClientNames=false,sawClientDeps=false,sawClientAux=false,sawClientAuxOwned=false,sawClientDeep=false,sawClientNextHop=false,sawClientSecondSkipped=false;
    for(i=0u;i<observed;++i) {
        if(strcmp(observations[i],"client-own-root-prop-image-built")==0 &&
           results[i]==939u)sawClient=true;
        if(strcmp(observations[i],"client-own-root-prop-names-owned")==0 &&
           results[i]==939u)sawClientNames=true;
        if(strcmp(observations[i],"client-own-root-deps-scanned")==0 &&
           results[i]==939u)sawClientDeps=true;
        if(strcmp(observations[i],"client-own-aux-nodes-scanned")==0 &&
           results[i]==939u)sawClientAux=true;
        if(strcmp(observations[i],"client-own-aux-props-built")==0 &&
           results[i]==1u)sawClientAuxOwned=true;
        if(strcmp(observations[i],"client-own-aux-child-deps-scanned")==0 &&
           results[i]==0u)sawClientDeep=true;
        if(strcmp(observations[i],"client-own-next-hop-ready")==0 &&
           results[i]==1u)sawClientNextHop=true;
        if(strcmp(observations[i],"client-own-second-props-skipped")==0 &&
           results[i]==1u)sawClientSecondSkipped=true;
    }
    if(!Check(sawClient && sawClientNames && sawClientDeps && sawClientAux && sawClientAuxOwned && sawClientDeep && sawClientNextHop && sawClientSecondSkipped,
              "native client 939-property capture or private deps scan missing"))
        return 0;
    sin_phase1828_restore();
    if(!Check(client.vptr==client_table,"Phase1846 client vptr restore failed"))
        return 0;

    index=0u;
    for(i=0u;i<164u;++i) {
        memset(&serverNodes[i],0,sizeof(serverNodes[i]));
        memset(&sendTables[i],0,sizeof(sendTables[i]));
        serverNodes[i].networkName=sin_phase1839_test_manifest::kServerNames[i];
        serverNodes[i].next=i+1u<164u?(void*)&serverNodes[i+1u]:NULL;
        serverNodes[i].sendTable=&sendTables[i];
        serverNodes[i].classId=-1;
        const auto count=sin_phase1842_catalog::kSendRoots[i].declaredProps;
        sendTables[i].name=(std::uint32_t)(uintptr_t)
            sin_phase1842_catalog::kSendRoots[i].name;
        sendTables[i].propCount=count;
        sendTables[i].props=count?
            (std::uint32_t)(uintptr_t)&sendProps[index]:0u;
        for(p=0u;p<count;++p) {
            (void)snprintf(sendNames[index],sizeof(sendNames[index]),
                            "m_SendProperty_%u",(unsigned)index);
            const auto nameptr=(std::uint32_t)(uintptr_t)sendNames[index];
            const std::uint32_t type=(std::uint32_t)((i+p)%8u);
            memset(sendProps[index],0,sizeof(sendProps[index]));
            const std::uint32_t fakeVptr=0x50070000u;
            const std::uint32_t fakeMatchedRecv=0x50071000u;
            memcpy(sendProps[index],&fakeVptr,4u);
            memcpy(sendProps[index]+4u,&fakeMatchedRecv,4u);
            memcpy(sendProps[index]+sin_phase1848_abi::kTypeOffset,&type,4u);
            memcpy(sendProps[index]+sin_phase1848_abi::kNameOffset,
                   &nameptr,4u);
            ++index;
        }
    }
    if(!Check(index==858u,"Phase1846 native server prop setup not 858"))
        return 0;
    MakeServerTable(server_table);
    memcpy(&server_table[10],&old_server_slot10,sizeof(old_server_slot10));
    memset(&server,0,sizeof(server));server.vptr=server_table;
    server_global=&serverNodes[0];
    ResetLogs();
    if(!Check(sin_phase1837_install_synthetic_server_slot10(
          &server,server_table,server_table[0],server_table[10],
          &server_global,Observe) &&
              sin_phase1839_enable_registry_snapshot_test() &&
              sin_phase1841_enable_owned_class_descriptors_test() &&
              sin_phase1842_enable_owned_network_roots_test() &&
              sin_phase1846_enable_owned_network_property_images_test(),
              "Phase1846 native server getter or opt-in failed"))return 0;
    if(!Check(ServerGetClassesMethod(server.vptr)(&server)==&serverNodes[0] &&
              serverNodes[0].sendTable==&sendTables[0],
              "Phase1846 native server getter mutated original SendTable"))
        return 0;
    bool sawServer=false,sawServerNames=false,sawServerDeps=false,sawServerAux=false,sawServerAuxOwned=false,sawServerDeep=false,sawServerNextHop=false,sawServerSecondSkipped=false;
    for(i=0u;i<observed;++i) {
        if(strcmp(observations[i],"server-own-root-prop-image-built")==0 &&
           results[i]==858u)sawServer=true;
        if(strcmp(observations[i],"server-own-root-prop-names-owned")==0 &&
           results[i]==858u)sawServerNames=true;
        if(strcmp(observations[i],"server-own-root-deps-scanned")==0 &&
           results[i]==858u)sawServerDeps=true;
        if(strcmp(observations[i],"server-own-aux-nodes-scanned")==0 &&
           results[i]==858u)sawServerAux=true;
        if(strcmp(observations[i],"server-own-aux-props-built")==0 &&
           results[i]==1u)sawServerAuxOwned=true;
        if(strcmp(observations[i],"server-own-aux-child-deps-scanned")==0 &&
           results[i]==0u)sawServerDeep=true;
        if(strcmp(observations[i],"server-own-next-hop-ready")==0 &&
           results[i]==1u)sawServerNextHop=true;
        if(strcmp(observations[i],"server-own-second-props-skipped")==0 &&
           results[i]==1u)sawServerSecondSkipped=true;
    }
    if(!Check(sawServer && sawServerNames && sawServerDeps && sawServerAux && sawServerAuxOwned && sawServerDeep && sawServerNextHop && sawServerSecondSkipped,
              "native server 858-property capture or private deps scan missing"))
        return 0;
    sin_phase1828_restore();
    if(!Check(server.vptr==server_table,"Phase1846 server restore failed"))
        return 0;

    // Phase1847: a fake server SendProp type8 is invalid, and must
    // diagnose its bounded root ordinal and slot without exposing
    // original prop names, raw bytes or pointer values.
    const std::uint32_t invalidSendType=8u;
    std::uint32_t originalSendType=0u;
    memcpy(&originalSendType,
           sendProps[0]+sin_phase1848_abi::kTypeOffset,4u);
    memcpy(sendProps[0]+sin_phase1848_abi::kTypeOffset,
           &invalidSendType,4u);
    memset(&server,0,sizeof(server));server.vptr=server_table;
    ResetLogs();
    if(!Check(sin_phase1837_install_synthetic_server_slot10(
          &server,server_table,server_table[0],server_table[10],
          &server_global,Observe) &&
              sin_phase1839_enable_registry_snapshot_test() &&
              sin_phase1841_enable_owned_class_descriptors_test() &&
              sin_phase1842_enable_owned_network_roots_test() &&
              sin_phase1846_enable_owned_network_property_images_test(),
              "Phase1847 native server type8 negative source gating failed"))
        return 0;
    if(!Check(ServerGetClassesMethod(server.vptr)(&server)==&serverNodes[0],
              "Phase1847 failed server shallow copy changed actual class list"))
        return 0;
    bool sawServerReject=false,sawRoot=false,sawSlot=false,sawType=false;
    for(i=0u;i<observed;++i) {
        if(strcmp(observations[i],"server-own-root-prop-image-rejected")==0 &&
           results[i]==(std::uint32_t)sin_phase1846::Status::PropMismatch)
            sawServerReject=true;
        if(strcmp(observations[i],"server-own-root-prop-failure-root")==0 &&
           results[i]==0u)sawRoot=true;
        if(strcmp(observations[i],"server-own-root-prop-failure-slot")==0 &&
           results[i]==0u)sawSlot=true;
        if(strcmp(observations[i],"server-own-root-prop-failure-type")==0 &&
           results[i]==8u)sawType=true;
    }
    if(!Check(sawServerReject && sawRoot && sawSlot && sawType,
              "Phase1847 failed server capture did not report bounded index/type"))
        return 0;
    sin_phase1828_restore();
    if(!Check(server.vptr==server_table,
              "Phase1847 negative server getter not restored"))return 0;
    memcpy(sendProps[0]+sin_phase1848_abi::kTypeOffset,
           &originalSendType,4u);

    // A corrupted original RecvProp type must not reach ready state.
    std::uint32_t damaged=0u;
    memcpy(recvProps[0]+4u,&damaged,4u);
    if(sin_phase1846_types::Type(0u)==0u)
        damaged=5u;
    memcpy(recvProps[0]+4u,&damaged,4u);
    memset(&client,0,sizeof(client));client.vptr=client_table;
    ResetLogs();
    if(!Check(sin_phase1836_install_synthetic_client_slot5(
          &client,client_table,client_table[0],client_table[5],
          &client_global,0,NULL,Observe) &&
              sin_phase1839_enable_registry_snapshot_test() &&
              sin_phase1841_enable_owned_class_descriptors_test() &&
              sin_phase1842_enable_owned_network_roots_test() &&
              sin_phase1846_enable_owned_network_property_images_test(),
              "Phase1846 negative native source setup failed"))return 0;
    if(!Check(ClientGetClassesMethod(client.vptr)(&client)==&clientNodes[0],
              "Phase1846 malformed root changed original getter"))
        return 0;
    bool sawReject=false;
    for(i=0u;i<observed;++i)
        if(strcmp(observations[i],"client-own-root-prop-image-rejected")==0)
            sawReject=true;
    if(!Check(sawReject,
              "Phase1846 invalid client source type was not rejected"))
        return 0;
    sin_phase1828_restore();
    return Check(client.vptr==client_table,
                 "Phase1846 rejected client fake getter not restored");
}

static int TestServer(void) {
    void *table[31];
    void *original[31];
    SyntheticGameDLL object;
    unsigned char result;
    size_t i;
    void *engine=(void*)0x21001000u;
    void *second=(void*)0x22002000u;
    void *filesystem=(void*)0x23003000u;
    void *globals=(void*)0x24004000u;
    MakeServerTable(table);
    memcpy(original,table,sizeof(table));
    memset(&object,0,sizeof(object));
    object.vptr=table;
    object.expected_engine=engine;
    object.expected_second=second;
    object.expected_filesystem=filesystem;
    object.expected_globals=globals;
    object.forced_result=1u;
    ResetLogs();
    if(!Check(sin_phase1828_install_synthetic(
          &object,table,table[0],1,Observe),
          "valid synthetic server Init witness rejected"))return 0;
    if(!Check(object.vptr!=table,
              "server vtable pointer not swapped"))return 0;
    for(i=1u;i<31u;++i)
        if(!Check(object.vptr[i]==original[i],
                  "non-Init server virtual slot changed"))return 0;
    if(!Check(OtherMethod(object.vptr)(&object)==821 &&
              object.other_calls==1u,
              "server non-Init virtual thiscall altered"))return 0;
    result=ServerMethod(object.vptr)(&object,engine,second,filesystem,globals);
    if(!Check(result==1u && object.init_calls==1u &&
              object.arg_mismatches==0u,
              "server original Init success/4 args not preserved"))return 0;
    if(!Check(observed==2u &&
              strcmp(observations[0],"server-init-enter")==0 &&
              strcmp(observations[1],"server-init-return-true")==0 &&
              results[1]==1u,
              "server success observer ordering wrong"))return 0;
    object.forced_result=0u;
    result=ServerMethod(object.vptr)(&object,engine,second,filesystem,globals);
    if(!Check(result==0u && object.init_calls==2u &&
              object.arg_mismatches==0u,
              "server original Init failure not preserved"))return 0;
    if(!Check(observed==4u &&
              strcmp(observations[3],"server-init-return-false")==0,
              "server failure observer ordering wrong"))return 0;
    sin_phase1828_restore();
    if(!Check(object.vptr==table,
              "original server singleton vptr not restored"))return 0;
    if(!Check(ServerMethod(object.vptr)(
           &object,engine,second,filesystem,globals)==0u &&
           observed==4u && object.init_calls==3u,
           "server unhooked source Init not untouched"))return 0;
    return 1;
}
int main(void) {
    void *table[48];
    SyntheticGameDLL object;
    MakeClientTable(table);
    memset(&object,0,sizeof(object));
    object.vptr=table;
    if(!Check(!sin_phase1828_install_original(&object,NULL,0,Observe),
              "null non-original module SHA gate bypassed"))
        return 1;
    if(!Check(!sin_phase1828_install_original(
         &object,GetModuleHandleW(NULL),0,Observe),
         "host synthetic EXE incorrectly accepted as SHA-pinned retail DLL"))
        return 2;
    if(!Check(object.vptr==table,
              "bad original SHA test mutated test object's vptr"))
        return 3;
    if(!TestClient())return 4;
    if(!TestClientSlot29Recompile())return 12;
    if(!TestClientGetAllClassesRecompiled())return 13;
    if(!TestServerGetAllClassesRecompiled())return 14;
    if(!TestServerTickIntervalRecompiled())return 15;
    if(!TestServerIsRestoringRecompiled())return 22;
    if(!TestPhase1839NativeRegistrySnapshot())return 16;
    if(!TestPhase1841NativeOwnedClassDescriptors())return 17;
    if(!TestPhase1843NativeLiveClientRegistry())return 18;
    if(!TestPhase1844NativeLiveServerRegistry())return 19;
    if(!TestPhase1845NativeClassIdMirror())return 20;
    if(!TestPhase1846NativePrivatePropertyImages())return 21;
    if(!TestServer())return 5;
    // Phase1831 original-free source-state memory verifier:
    // it checks ONLY presence bits of synthetic host-owned bytes.
    // In production, 15 original server and 8 original client
    // SOURCE-LABELED globals are read AFTER the original Init
    // returns, only if the entire original DLL SHA passed.
    {
        unsigned char fake_original_state[64]={0};
        uint32_t token=0x42424242u;
        if(!Check(sin_phase1831_test_source_flag(
                fake_original_state,4u,0)==0u,
                "zero synthetic source DWORD incorrectly nonzero"))return 6;
        memcpy(fake_original_state+4,&token,sizeof(token));
        if(!Check(sin_phase1831_test_source_flag(
                fake_original_state,4u,0)==1u,
                "nonnull synthetic source DWORD not observed"))return 7;
        fake_original_state[16u]=1u;
        if(!Check(sin_phase1831_test_source_flag(
                fake_original_state,16u,1)==1u &&
                sin_phase1831_test_source_flag(
                    fake_original_state,17u,1)==0u,
                "synthetic original-source one-byte status failed"))return 8;
        if(!Check(sin_phase1831_test_source_flag(
                NULL,16u,1)==2u,
                "unreadable synthetic original-source pointer not refused"))return 9;
        if(!Check(sin_phase1831_test_source_flag(
                fake_original_state,0xffffffffu,0)==2u,
                "original-source status uintptr overflow not refused"))return 10;
        if(!Check(observed==4u,
                "synthetic host memory probe emitted forbidden original source events"))return 11;
    }
    puts("PASS Phase1856 original-free x86 native server IServerGameDLL003 IsRestoring() live byte return, SHA refusal, exact 31-slot vtable preservation, no original method calls and rollback");
    puts("PASS Phase1828-1837 native Win32 x86 original Init witness and independently recompiled client slots5/29 and server slot10: SHA refusal, exact 48/31 virtual preservation, 3/4-stack-arg thiscall, original true/false propagation, callback log and vptr restore; zero game code in hosted tests");
    return 0;
}
