/*
 * Phase1828: observable REAL original Windows engine GameDLL Init
 * while routing through the independently compiled client/server proxies.
 *
 * Only installed if the owner EXPLICITLY opts in, the WHOLE original
 * on-disk DLL SHA256 matches the 2006 PE32 file, CreateInterface
 * returned the one expected singleton at its exact original RVA,
 * the complete original vtable pointer matches its RVA and slot0
 * equals the exact original Init native function RVA.
 *
 * We mutate ONE original singleton VTABLE POINTER, not its vtable,
 * game code, memory contents, slot1..N methods or original Init result.
 * An anonymous static cloned table lives as long as our proxy DLL.
 * Every unmodified slot still receives the SAME original this pointer.
 * This is a diagnostic only, never a game-specific reconstruction.
 */
#include "init_witness_phase1828.h"
#include "class_registry_snapshot_phase1839.hpp"
#include "owned_class_descriptors_phase1841.hpp"
#include "owned_network_table_roots_phase1842.hpp"
#include "published_client_classes_phase1843.hpp"
#include "published_server_classes_phase1844.hpp"
#include "server_classid_mirror_phase1845.hpp"
#include "owned_network_properties_phase1846.hpp"
#include "network_prop_dependency_inventory_phase1849.hpp"
#include "auxiliary_network_node_survey_phase1850.hpp"
#include "owned_aux_network_props_phase1851.hpp"
#include "aux_child_pointer_census_phase1852.hpp"
#include "next_hop_aux_network_survey_phase1853.hpp"
#include "owned_next_hop_network_props_phase1854.hpp"
#include <bcrypt.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#pragma comment(lib,"bcrypt.lib")

enum { SIN_WITNESS_CLIENT_METHODS=48, SIN_WITNESS_SERVER_METHODS=31 };

typedef int (__thiscall *SinClientInitFn)(
    void *self,void *engine_factory,void *second,void *globals);
typedef unsigned char (__thiscall *SinServerInitFn)(
    void *self,void *engine_factory,void *second,
    void *filesystem_factory,void *globals);

typedef struct SinWitnessState {
    void *object;
    void **original_vtable;
    void *original_init;
    SinPhase1828Trace trace;
    int role_server;
    int installed;
    int retail_source_authenticated;
    int client_slot29_recompiled;
    int client_slot5_recompiled;
    const void *client_slot5_global;
    int server_slot10_recompiled;
    const void *server_slot10_global;
    int server_slot9_recompiled;
    const void *server_slot9_commandline_iat;
} SinWitnessState;

static SinWitnessState g_witness={0};
static void *g_shadow_vtable[SIN_WITNESS_CLIENT_METHODS]={0};
static volatile LONG g_client_slot29_logged=0;
static volatile LONG g_client_slot5_logged=0;
static volatile LONG g_server_slot10_logged=0;
static volatile LONG g_server_slot9_logged=0;
/* Phase1856: independently compiled server slot24 IsRestoring() reads
 * ONE original game BSS byte at original RVA 0x5721F5 on EVERY call.
 * The user's SHA-authenticated server.dll contains an unconditional
 * byte load and ret at the exact original slot24 RVA 0x1E7B50.
 * No original method executes. Source/game state is NOT reconstructed
 * yet: a verified original state byte is still borrowed.
 */
static const volatile unsigned char *g_server_restoring_byte=NULL;
static volatile LONG g_server_restoring_logged=0;
/* These are owned by our compiled proxy, not the original game DLL.
 * No pointer, creator or RecvTable from the retail game is retained.
 */
static sin_phase1839::Snapshot g_registry_snapshot={};
static volatile LONG g_registry_snapshot_requested=0;
static volatile LONG g_registry_snapshot_state=0; /* 0 untried,1 busy,2 ready,3 rejected */
/* Phase1841: independently allocated, native 24B/20B descriptor images
 * with OWN linked-list pointers and copied names. Client metadata gets
 * a 164/27 source name join. Null creators/SendTables/RecvTables mean
 * these images MUST NEVER be returned to the Source engine.
 */
static sin_phase1841::ClientImage g_owned_client_descriptors={};
static sin_phase1841::ServerImage g_owned_server_descriptors={};
static volatile LONG g_owned_descriptors_requested=0;
static volatile LONG g_owned_descriptors_state=0; /* 0 idle,1 building,2 built,3 rejected */
/* Phase1842 root headers hold ONLY names and original SOURCE declared
 * property counts. Both props fields are NULL; callbacks and network
 * field graphs have NOT been reconstructed. Never publish to game.
 */
static sin_phase1842::ClientRoots g_owned_client_recv_roots={};
static sin_phase1842::ServerRoots g_owned_server_send_roots={};
static volatile LONG g_owned_network_roots_requested=0;
static volatile LONG g_owned_network_roots_state=0; /* 0 idle,1 busy,2 valid,3 rejected */
/* Phase1846: PRIVATE copied actual root-property descriptor bytes. Names
 * are relocated to own stable buffers, callback/child-table words still
 * refer to original. NEVER published to game as working Send/RecvProps.
 */
static sin_phase1846::ClientPropImage g_private_recvprop_image={};
static sin_phase1846::ServerPropImage g_private_sendprop_image={};
static volatile LONG g_private_prop_requested=0;
static volatile LONG g_private_prop_state=0; /* 0 idle,1 copying,2 complete,3 rejected */
/* Phase1851: optional PRIVATE own-allocated first-level auxiliary
 * child property arrays and candidate array descriptors. The actual
 * engine continues to use original SendTable/RecvTable networks.
 */
static sin_phase1851::ClientImage g_private_client_aux_props={};
static sin_phase1851::ServerImage g_private_server_aux_props={};
/* Phase1855: independently cloned SECOND-HOP Source child metadata.
 * Owner Phase1853 PID 6472 verified 4 client tables / 145 RecvProps,
 * 4 server tables / 144 SendProps and 2 server array descriptors.
 * Private BSS only. Never return the cloned networking graph to the
 * engine; callback words and deeper nested pointers are borrowed.
 */
static sin_phase1851::ClientImage g_private_client_second_props={};
static sin_phase1851::ServerImage g_private_server_second_props={};
/* Phase1843: opt-in real engine use of independently allocated CLIENT
 * descriptors, while retaining original SHA-pinned creators/RecvTables.
 * This is a true class-registry handoff, unlike private Phase1841/1842.
 */
static sin_phase1843::ClientPublishedImage g_published_client_classes={};
static volatile LONG g_published_client_requested=0;
static volatile LONG g_published_client_state=0; /* 0 idle,1 building,2 ready,3 rejected */
static volatile LONG g_published_client_return_logged=0;
/* Phase1844: native server getter can optionally hand Source its own
 * 164-class list, preserving original SendTable pointers and source IDs.
 * Original static server class IDs are not changed or synchronized.
 */
static sin_phase1844::ServerPublishedImage g_published_server_classes={};
static volatile LONG g_published_server_requested=0;
static volatile LONG g_published_server_state=0;
static volatile LONG g_published_server_return_logged=0;
static volatile LONG g_published_server_assigned_logged=0;
/* Phase1845 explicitly opted-in compatibility mirror. Retains engine
 * OWN nodes while updating class ID words of original static nodes only
 * after an authenticated 164-entry source preflight and assignment.
 */
static volatile LONG g_server_id_mirror_requested=0;
static volatile LONG g_server_id_mirror_state=0; /* 0 untried,1 busy,2 verified,3 rejected */

/* All bytes in these arrays are SHA256 of WHOLE owner original files,
 * including unused sections. No original executable bytes included.
 */
static const unsigned char kServerSha256[32]={
    0x56u,0x8au,0x00u,0x86u,0xfdu,0xe6u,0x07u,0x34u,
    0x5au,0xdfu,0x31u,0xd7u,0xcfu,0xb2u,0xa5u,0xbfu,
    0x4eu,0x4eu,0xfeu,0x9au,0x86u,0xf4u,0x16u,0xfau,
    0xa9u,0x70u,0x76u,0xddu,0xf9u,0xd9u,0x76u,0x50u
};
static const unsigned char kClientSha256[32]={
    0x65u,0x35u,0xf1u,0x3eu,0x3cu,0x5du,0x8fu,0x02u,
    0x05u,0xb5u,0xd1u,0x98u,0xa3u,0x12u,0x4du,0x3bu,
    0x99u,0x97u,0x14u,0x04u,0xdeu,0x30u,0xc3u,0xfdu,
    0xacu,0xafu,0x0fu,0x87u,0x28u,0xe1u,0x84u,0x1du
};

/* File must be SHA-authenticated BEFORE touching a retail vptr.
 * BCryptHashData incremental stream avoids reading owner game bytes
 * into output logs or GitHub CI and does not change loaded image.
 */
static int sin_full_original_sha256(HMODULE original,int server) {
    wchar_t path[4096];
    HANDLE file=INVALID_HANDLE_VALUE;
    BCRYPT_ALG_HANDLE alg=NULL;
    BCRYPT_HASH_HANDLE hash=NULL;
    unsigned char digest[32];
    unsigned char block[16384];
    DWORD read_bytes=0;
    DWORD length;
    int good=0;
    const unsigned char *expected=server?kServerSha256:kClientSha256;
    length=GetModuleFileNameW(original,path,(DWORD)(sizeof(path)/sizeof(path[0])));
    if(length==0 || length>=sizeof(path)/sizeof(path[0]))
        return 0;
    file=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,
                     NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if(file==INVALID_HANDLE_VALUE)
        return 0;
    if(BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,NULL,0)<0)
        goto done;
    if(BCryptCreateHash(alg,&hash,NULL,0,NULL,0,0)<0)
        goto done;
    for(;;) {
        if(!ReadFile(file,block,(DWORD)sizeof(block),&read_bytes,NULL))
            goto done;
        if(!read_bytes)
            break;
        if(BCryptHashData(hash,block,read_bytes,0)<0)
            goto done;
    }
    if(BCryptFinishHash(hash,digest,(ULONG)sizeof(digest),0)<0)
        goto done;
    good=memcmp(digest,expected,sizeof(digest))==0;
done:
    if(hash!=NULL)(void)BCryptDestroyHash(hash);
    if(alg!=NULL)(void)BCryptCloseAlgorithmProvider(alg,0);
    if(file!=INVALID_HANDLE_VALUE)(void)CloseHandle(file);
    SecureZeroMemory(block,sizeof(block));
    SecureZeroMemory(digest,sizeof(digest));
    return good;
}

/* Source original 2006 vtable entry count determined by reading
 * every contiguous 4-byte function pointer until next RTTI/literals:
 * client VClient011 48 slots; server ServerGameDLL003 31 slots.
 * This source code only copies the exact number for each role.
 */
static int sin_page_allows(const void *p,SIZE_T length,int need_write) {
    MEMORY_BASIC_INFORMATION memory;
    uintptr_t begin=(uintptr_t)p;
    uintptr_t base;
    uintptr_t end;
    DWORD protect;
    if(!p || length==0 || begin>UINTPTR_MAX-length)
        return 0;
    if(!VirtualQuery(p,&memory,sizeof(memory)))
        return 0;
    if(memory.State!=MEM_COMMIT ||
       (memory.Protect&(PAGE_GUARD|PAGE_NOACCESS))!=0)
        return 0;
    base=(uintptr_t)memory.BaseAddress;
    if(memory.RegionSize>UINTPTR_MAX-base)
        return 0;
    end=base+memory.RegionSize;
    if(begin<base || begin+length>end)
        return 0;
    protect=memory.Protect&0xffu;
    if(need_write) {
        return protect==PAGE_READWRITE ||
               protect==PAGE_WRITECOPY ||
               protect==PAGE_EXECUTE_READWRITE ||
               protect==PAGE_EXECUTE_WRITECOPY;
    }
    return protect==PAGE_READONLY ||
           protect==PAGE_READWRITE ||
           protect==PAGE_WRITECOPY ||
           protect==PAGE_EXECUTE_READ ||
           protect==PAGE_EXECUTE_READWRITE ||
           protect==PAGE_EXECUTE_WRITECOPY;
}
static void sin_log(const char *event,DWORD outcome) {
    SinPhase1828Trace callback=g_witness.trace;
    if(callback!=NULL)callback(event,outcome);
}

/* Phase1839: bounded, read-only capture of source class metadata,
 * with ALL source accesses guarded by VirtualQuery and no writes to the
 * commercial class objects. Called only AFTER a retail SHA/vtable-gated
 * original client slot5 or server slot10 replacement is armed, and
 * only when a separate explicit owner opt-in is present.
 */
static bool sin_phase1839_read_original(
    void *unused,std::uint32_t address,void *output,std::size_t length) {
    (void)unused;
    if(!sin_page_allows((const void*)(uintptr_t)address,length,0))
        return false;
    memcpy(output,(const void*)(uintptr_t)address,length);
    return true;
}
/* Phase1842: independently reconstructed 20-byte RecvTable/SendTable
 * ROOT HEADERS and copied original-source table names/counts. The
 * original source PROP ARRAYS are deliberately absent. This is safe
 * only after source-authenticated Phase1841 descriptor build.
 *
 * The root images are never put into the native ClientClass.recvTable
 * or ServerClass.sendTable fields: those fields remain NULL and the
 * real original class getter still returns its original pointer.
 */
static void sin_phase1842_build_network_roots(int server) {
    sin_phase1842::Status status=sin_phase1842::Status::BadSnapshot;
    bool valid=false;
    if(InterlockedCompareExchange(&g_owned_network_roots_requested,0L,0L)==0L ||
       InterlockedCompareExchange(&g_owned_network_roots_state,1L,0L)!=0L)
        return;
    if(InterlockedCompareExchange(&g_owned_descriptors_state,0L,0L)!=2L) {
        sin_log(server?"server-own-network-roots-rejected":
                       "client-own-network-roots-rejected",
                (DWORD)sin_phase1842::Status::BadSnapshot);
        InterlockedExchange(&g_owned_network_roots_state,3L);
        return;
    }
    if(server) {
        const uintptr_t address=(uintptr_t)&g_owned_server_send_roots;
        if(address>UINT32_MAX)
            status=sin_phase1842::Status::AddressOverflow;
        else {
            const std::uint32_t base=(std::uint32_t)address;
            status=sin_phase1842::BuildServer(
                g_registry_snapshot,base,g_owned_server_send_roots);
            valid=status==sin_phase1842::Status::Ok &&
                sin_phase1842::ValidateServer(g_owned_server_send_roots,base);
        }
    } else {
        const uintptr_t address=(uintptr_t)&g_owned_client_recv_roots;
        if(address>UINT32_MAX)
            status=sin_phase1842::Status::AddressOverflow;
        else {
            const std::uint32_t base=(std::uint32_t)address;
            status=sin_phase1842::BuildClient(
                g_registry_snapshot,base,g_owned_client_recv_roots);
            valid=status==sin_phase1842::Status::Ok &&
                sin_phase1842::ValidateClient(g_owned_client_recv_roots,base);
        }
    }
    if(valid) {
        if(server) {
            sin_log("server-own-network-roots-count",164u);
            sin_log("server-own-network-roots-declared-sendprops",
                    g_owned_server_send_roots.totalDeclared);
            sin_log("server-own-network-roots-unresolved-sendprops",
                    g_owned_server_send_roots.totalDeclared);
        } else {
            sin_log("client-own-network-roots-count",191u);
            sin_log("client-own-network-roots-declared-recvprops",
                    g_owned_client_recv_roots.totalDeclared);
            sin_log("client-own-network-roots-unresolved-recvprops",
                    g_owned_client_recv_roots.totalDeclared);
        }
        InterlockedExchange(&g_owned_network_roots_state,2L);
    } else {
        sin_log(server?"server-own-network-roots-rejected":
                       "client-own-network-roots-rejected",
                (DWORD)(status!=sin_phase1842::Status::Ok?
                        status:sin_phase1842::Status::BadImage));
        InterlockedExchange(&g_owned_network_roots_state,3L);
    }
}
/* Phase1841: safe independent snapshot-to-descriptor conversion.
 * This is ONLY native proxy memory, no original object writes.
 * A complete source name-order fingerprint is mandatory. The
 * 164-class server ID order is independently built from the source
 * catalog confirmed by owner's Phase1840 runtime. Client class IDs
 * are copied as observed; source-only 164/27 candidate name join
 * lives outside the original 24-byte class records.
 */
static void sin_phase1841_build_descriptors(int server) {
    sin_phase1841::Status status;
    bool valid=false;
    if(InterlockedCompareExchange(&g_owned_descriptors_requested,0L,0L)==0L ||
       InterlockedCompareExchange(&g_owned_descriptors_state,1L,0L)!=0L)
        return;
    if(server) {
        const uintptr_t address=(uintptr_t)&g_owned_server_descriptors;
        if(address>UINT32_MAX)
            status=sin_phase1841::Status::UnsupportedAddress;
        else {
            const std::uint32_t base=(std::uint32_t)address;
            status=sin_phase1841::BuildServer(
                g_registry_snapshot,base,g_owned_server_descriptors);
            valid=status==sin_phase1841::Status::Ok &&
                sin_phase1841::ValidateServer(g_owned_server_descriptors,base);
        }
    } else {
        const uintptr_t address=(uintptr_t)&g_owned_client_descriptors;
        if(address>UINT32_MAX)
            status=sin_phase1841::Status::UnsupportedAddress;
        else {
            const std::uint32_t base=(std::uint32_t)address;
            status=sin_phase1841::BuildClient(
                g_registry_snapshot,base,g_owned_client_descriptors);
            valid=status==sin_phase1841::Status::Ok &&
                sin_phase1841::ValidateClient(g_owned_client_descriptors,base);
        }
    }
    if(valid) {
        sin_log(server?"server-own-descriptor-count":
                       "client-own-descriptor-count",
                server?164u:191u);
        if(server) {
            sin_log("server-own-descriptor-source-id-count",164u);
            sin_log("server-own-descriptor-unresolved-sendtables",164u);
        } else {
            sin_log("client-own-descriptor-candidate-matched",
                    (DWORD)g_owned_client_descriptors.candidateMatched);
            sin_log("client-own-descriptor-candidate-unmatched",
                    (DWORD)(191u-g_owned_client_descriptors.candidateMatched));
            sin_log("client-own-descriptor-unresolved-recvtables",191u);
        }
        InterlockedExchange(&g_owned_descriptors_state,2L);
        sin_phase1842_build_network_roots(server);
    } else {
        sin_log(server?"server-own-descriptor-rejected":
                       "client-own-descriptor-rejected",
                (DWORD)(status!=sin_phase1841::Status::Ok?
                        status:sin_phase1841::Status::InternalInvariant));
        InterlockedExchange(&g_owned_descriptors_state,3L);
    }
}
static void sin_phase1839_try_capture(void *original_head,int server) {
    const char *role=server?"server":"client";
    sin_phase1839::Status status;
    (void)role;
    if(!original_head ||
       InterlockedCompareExchange(&g_registry_snapshot_requested,0L,0L)==0L ||
       InterlockedCompareExchange(&g_registry_snapshot_state,1L,0L)!=0L)
        return;
    status=sin_phase1839::Capture(
        (std::uint32_t)(uintptr_t)original_head,server,
        sin_phase1839_read_original,NULL,g_registry_snapshot);
    if(status==sin_phase1839::Status::Ok) {
        sin_log(server?"server-registry-snapshot-count":
                       "client-registry-snapshot-count",
                (DWORD)g_registry_snapshot.count);
        sin_log(server?"server-registry-snapshot-source-match":
                       "client-registry-snapshot-source-match",
                g_registry_snapshot.sourceManifestMatches?1u:0u);
        if(server)
            sin_log("server-registry-snapshot-ids-sequential",
                    g_registry_snapshot.serverIdsSequential?1u:0u);
        sin_phase1841_build_descriptors(server);
        InterlockedExchange(&g_registry_snapshot_state,2L);
    } else {
        /* Error status only. No raw network names, pointer addresses,
         * source memory bytes, entity handles or originals in logs.
         * Failure of this OPTIONAL observer never affects gameplay.
         */
        sin_log(server?"server-registry-snapshot-rejected":
                       "client-registry-snapshot-rejected",
                (DWORD)status);
        InterlockedExchange(&g_registry_snapshot_state,3L);
    }
}
int sin_phase1839_enable_registry_snapshot(void) {
    if(!g_witness.installed || !g_witness.retail_source_authenticated)
        return 0;
    if(g_witness.role_server) {
        if(!g_witness.server_slot10_recompiled)return 0;
    } else {
        if(!g_witness.client_slot5_recompiled)return 0;
    }
    InterlockedExchange(&g_registry_snapshot_requested,1L);
    return 1;
}
int sin_phase1841_enable_owned_class_descriptors(void) {
    if(!g_witness.installed || !g_witness.retail_source_authenticated ||
       InterlockedCompareExchange(&g_registry_snapshot_requested,0L,0L)==0L)
        return 0;
    if(g_witness.role_server) {
        if(!g_witness.server_slot10_recompiled)return 0;
    } else {
        if(!g_witness.client_slot5_recompiled)return 0;
    }
    InterlockedExchange(&g_owned_descriptors_requested,1L);
    return 1;
}
int sin_phase1843_enable_published_client_classes(void) {
    if(!g_witness.installed || g_witness.role_server ||
       !g_witness.retail_source_authenticated ||
       !g_witness.client_slot5_recompiled ||
       InterlockedCompareExchange(&g_registry_snapshot_requested,0L,0L)==0L ||
       InterlockedCompareExchange(&g_owned_descriptors_requested,0L,0L)==0L ||
       InterlockedCompareExchange(&g_owned_network_roots_requested,0L,0L)==0L)
        return 0;
    InterlockedExchange(&g_published_client_requested,1L);
    return 1;
}
#ifdef SIN_PHASE1828_TEST_HOST
int sin_phase1843_enable_published_client_classes_test(void) {
    if(!g_witness.installed || g_witness.role_server ||
       !g_witness.client_slot5_recompiled ||
       InterlockedCompareExchange(&g_registry_snapshot_requested,0L,0L)==0L ||
       InterlockedCompareExchange(&g_owned_descriptors_requested,0L,0L)==0L ||
       InterlockedCompareExchange(&g_owned_network_roots_requested,0L,0L)==0L)
        return 0;
    InterlockedExchange(&g_published_client_requested,1L);
    return 1;
}
#endif
int sin_phase1844_enable_published_server_classes(void) {
    if(!g_witness.installed || !g_witness.role_server ||
       !g_witness.retail_source_authenticated ||
       !g_witness.server_slot10_recompiled ||
       InterlockedCompareExchange(&g_registry_snapshot_requested,0L,0L)==0L ||
       InterlockedCompareExchange(&g_owned_descriptors_requested,0L,0L)==0L ||
       InterlockedCompareExchange(&g_owned_network_roots_requested,0L,0L)==0L)
        return 0;
    InterlockedExchange(&g_published_server_requested,1L);
    return 1;
}
#ifdef SIN_PHASE1828_TEST_HOST
int sin_phase1844_enable_published_server_classes_test(void) {
    if(!g_witness.installed || !g_witness.role_server ||
       !g_witness.server_slot10_recompiled ||
       InterlockedCompareExchange(&g_registry_snapshot_requested,0L,0L)==0L ||
       InterlockedCompareExchange(&g_owned_descriptors_requested,0L,0L)==0L ||
       InterlockedCompareExchange(&g_owned_network_roots_requested,0L,0L)==0L)
        return 0;
    InterlockedExchange(&g_published_server_requested,1L);
    return 1;
}
#endif
int sin_phase1845_enable_server_classid_mirror(void) {
    if(!g_witness.installed || !g_witness.role_server ||
       !g_witness.retail_source_authenticated ||
       !g_witness.server_slot10_recompiled ||
       InterlockedCompareExchange(&g_published_server_requested,0L,0L)==0L)
        return 0;
    InterlockedExchange(&g_server_id_mirror_requested,1L);
    return 1;
}
#ifdef SIN_PHASE1828_TEST_HOST
int sin_phase1845_enable_server_classid_mirror_test(void) {
    if(!g_witness.installed || !g_witness.role_server ||
       !g_witness.server_slot10_recompiled ||
       InterlockedCompareExchange(&g_published_server_requested,0L,0L)==0L)
        return 0;
    InterlockedExchange(&g_server_id_mirror_requested,1L);
    return 1;
}
#endif
int sin_phase1846_enable_owned_network_property_images(void) {
    if(!g_witness.installed || !g_witness.retail_source_authenticated ||
       InterlockedCompareExchange(&g_registry_snapshot_requested,0L,0L)==0L ||
       InterlockedCompareExchange(&g_owned_descriptors_requested,0L,0L)==0L ||
       InterlockedCompareExchange(&g_owned_network_roots_requested,0L,0L)==0L ||
       (g_witness.role_server?!g_witness.server_slot10_recompiled:
                              !g_witness.client_slot5_recompiled))
        return 0;
    InterlockedExchange(&g_private_prop_requested,1L);
    return 1;
}
#ifdef SIN_PHASE1828_TEST_HOST
int sin_phase1846_enable_owned_network_property_images_test(void) {
    if(!g_witness.installed ||
       InterlockedCompareExchange(&g_registry_snapshot_requested,0L,0L)==0L ||
       InterlockedCompareExchange(&g_owned_descriptors_requested,0L,0L)==0L ||
       InterlockedCompareExchange(&g_owned_network_roots_requested,0L,0L)==0L ||
       (g_witness.role_server?!g_witness.server_slot10_recompiled:
                              !g_witness.client_slot5_recompiled))
        return 0;
    InterlockedExchange(&g_private_prop_requested,1L);
    return 1;
}
#endif
int sin_phase1842_enable_owned_network_roots(void) {
    if(!g_witness.installed || !g_witness.retail_source_authenticated ||
       InterlockedCompareExchange(&g_registry_snapshot_requested,0L,0L)==0L ||
       InterlockedCompareExchange(&g_owned_descriptors_requested,0L,0L)==0L)
        return 0;
    if(g_witness.role_server) {
        if(!g_witness.server_slot10_recompiled)return 0;
    } else {
        if(!g_witness.client_slot5_recompiled)return 0;
    }
    InterlockedExchange(&g_owned_network_roots_requested,1L);
    return 1;
}
#ifdef SIN_PHASE1828_TEST_HOST
int sin_phase1842_enable_owned_network_roots_test(void) {
    if(!g_witness.installed ||
       InterlockedCompareExchange(&g_registry_snapshot_requested,0L,0L)==0L ||
       InterlockedCompareExchange(&g_owned_descriptors_requested,0L,0L)==0L)
        return 0;
    if(g_witness.role_server) {
        if(!g_witness.server_slot10_recompiled)return 0;
    } else {
        if(!g_witness.client_slot5_recompiled)return 0;
    }
    InterlockedExchange(&g_owned_network_roots_requested,1L);
    return 1;
}
#endif
#ifdef SIN_PHASE1828_TEST_HOST
int sin_phase1841_enable_owned_class_descriptors_test(void) {
    if(!g_witness.installed ||
       InterlockedCompareExchange(&g_registry_snapshot_requested,0L,0L)==0L)
        return 0;
    if(g_witness.role_server) {
        if(!g_witness.server_slot10_recompiled)return 0;
    } else {
        if(!g_witness.client_slot5_recompiled)return 0;
    }
    InterlockedExchange(&g_owned_descriptors_requested,1L);
    return 1;
}
#endif

#ifdef SIN_PHASE1828_TEST_HOST
/* Test-only synthetic vtable sources. Production never skips SHA for
 * this observer. It permits native end-to-end getter hook testing
 * using original-free fabricated Win32 class objects.
 */
int sin_phase1839_enable_registry_snapshot_test(void) {
    if(!g_witness.installed)return 0;
    if(g_witness.role_server) {
        if(!g_witness.server_slot10_recompiled)return 0;
    } else {
        if(!g_witness.client_slot5_recompiled)return 0;
    }
    InterlockedExchange(&g_registry_snapshot_requested,1L);
    return 1;
}
#endif

/* Phase1831: local ORIGINAL server/client state after their REAL Init call.
 * The original file SHA256 and exact virtual entry RVAs were verified
 * BEFORE hooking. These probes are READ-ONLY, no original method calls.
 * Only log BOOL status 0=zero, 1=nonnull/nonzero, 2=unreadable.
 * Original 32-bit pointer contents and private addresses are NEVER logged.
 */
typedef struct SinSourceStateField {
    uint32_t source_rva;
    const char *status_name;
    int is_byte;
} SinSourceStateField;
static const SinSourceStateField kSourceServerStartupFlags[]={
    {0x572190u,"server-init-state-globalvars",0},
    {0x572198u,"server-init-state-engine",0},
    {0x5721A0u,"server-init-state-cvar",0},
    {0x5721A4u,"server-init-state-filesystem",0},
    {0x5721C4u,"server-init-state-gameevents",0},
    {0x5721D0u,"server-init-state-emitter",0},
    {0x575E68u,"server-init-state-svcheats",0},
    {0x572CB8u,"server-init-state-autogamesystems",1},
    {0x503F1Du,"server-init-state-scene-cache-initialized",1},
    {0x503F1Cu,"server-init-state-scene-cache-rebuild",1},
    {0x4F03C5u,"server-init-state-modelsounds-cache-initialized",1},
    {0x4F03C4u,"server-init-state-modelsounds-cache-rebuild",1},
    {0x572194u,"server-init-state-game-stats",0},
    {0x5721CCu,"server-init-state-optional-overlay",0},
    {0x54B888u,"server-init-state-optional-object",0}
};
static const SinSourceStateField kSourceClientStartupFlags[]={
    {0x2FA458u,"client-init-state-globalvars",0},
    {0x33F684u,"client-init-state-engine",0},
    {0x33F690u,"client-init-state-cvar",0},
    {0x33F69Cu,"client-init-state-material",0},
    {0x33F6A4u,"client-init-state-hardware-config",0},
    {0x33F6E4u,"client-init-state-emitter",0},
    {0x33F6A0u,"client-init-state-optional-stub",0},
    {0x33F6FCu,"client-init-state-textmode",1}
};
static DWORD sin_phase1831_source_nonzero(
    uintptr_t module_base,uint32_t source_rva,int is_byte) {
    uintptr_t va;
    uint32_t dword=0u;
    unsigned char byte=0u;
    const SIZE_T len=is_byte?sizeof(byte):sizeof(dword);
    if(module_base>UINTPTR_MAX-source_rva)return 2u;
    va=module_base+source_rva;
    if(!sin_page_allows((const void*)va,len,0))return 2u;
    if(is_byte) {
        memcpy(&byte,(const void*)va,sizeof(byte));
        return byte!=0u?1u:0u;
    }
    memcpy(&dword,(const void*)va,sizeof(dword));
    return dword!=0u?1u:0u;
}
#ifdef SIN_PHASE1828_TEST_HOST
DWORD sin_phase1831_test_source_flag(
    const void* synthetic_host_base,DWORD offset,int read_one_byte) {
    return sin_phase1831_source_nonzero(
        (uintptr_t)synthetic_host_base,offset,read_one_byte);
}
#endif
static void sin_phase1831_after_original_init(int original_server) {
    const uintptr_t native_init=(uintptr_t)g_witness.original_init;
    const uintptr_t expected_rva=original_server?0x1E7640u:0x0FE0E0u;
    const SinSourceStateField *fields=original_server?
        kSourceServerStartupFlags:kSourceClientStartupFlags;
    const size_t count=original_server?
        sizeof(kSourceServerStartupFlags)/sizeof(kSourceServerStartupFlags[0]):
        sizeof(kSourceClientStartupFlags)/sizeof(kSourceClientStartupFlags[0]);
    uintptr_t base;
    size_t i;
    // NEVER inspect host synthetic virtual objects based on fake
    // source base: only the SHA-verified unchanged owner retail DLLs.
    if(!g_witness.retail_source_authenticated ||
       native_init<expected_rva)return;
    base=native_init-expected_rva;
    for(i=0u;i<count;++i)
        sin_log(fields[i].status_name,
                sin_phase1831_source_nonzero(
                    base,fields[i].source_rva,fields[i].is_byte));
}
/*
 * Phase1838: reconstructed original IServerGameDLL::GetTickInterval()
 * slot9, original 97-byte body SHA and x87 instruction disassembly.
 * Engine CommandLine() through original imported function pointer,
 * ICommandLine vtable index3 CheckParm and index7 ParmValue(int).
 * If "-tickrate" is present and parsed integer >10 -> 1.0/rate.
 * Otherwise return original 0.015f default. No original server method
 * is invoked, although the original engine ICommandLine API remains.
 */
typedef void* (__cdecl *SinCommandLineAccessorFn)(void);
typedef const char* (__thiscall *SinCommandLineCheckParmFn)(
    void *self,const char *name,const char **value);
typedef int (__thiscall *SinCommandLineParmValueIntFn)(
    void *self,const char *name,int fallback);
static float sin_server_tick_interval_engine(
    const void *commandline_iat,int *used_override) {
    SinCommandLineAccessorFn accessor=NULL;
    void *commandline;
    void **vtable;
    SinCommandLineCheckParmFn check_parm=NULL;
    SinCommandLineParmValueIntFn parm_int=NULL;
    int tickrate;
    *used_override=0;
    memcpy(&accessor,commandline_iat,sizeof(accessor));
    if(accessor==NULL)return 0.015f;
    commandline=accessor();
    if(commandline==NULL ||
       !sin_page_allows(commandline,sizeof(void*),0))
        return 0.015f;
    memcpy(&vtable,commandline,sizeof(vtable));
    if(!sin_page_allows(vtable,8u*sizeof(void*),0))
        return 0.015f;
    memcpy(&check_parm,&vtable[3],sizeof(check_parm));
    if(check_parm==NULL)return 0.015f;
    if(check_parm(commandline,"-tickrate",NULL)==NULL)
        return 0.015f;
    /* The original 97-byte body invokes CommandLine() a SECOND
     * time after CheckParm, then reads the NEW object's vtable
     * slot7 ParmValue(int). Do not cache the first interface.
     */
    commandline=accessor();
    if(commandline==NULL ||
       !sin_page_allows(commandline,sizeof(void*),0))
        return 0.015f;
    memcpy(&vtable,commandline,sizeof(vtable));
    if(!sin_page_allows(vtable,8u*sizeof(void*),0))
        return 0.015f;
    memcpy(&parm_int,&vtable[7],sizeof(parm_int));
    if(parm_int==NULL)return 0.015f;
    tickrate=parm_int(commandline,"-tickrate",0);
    if(tickrate<=10)return 0.015f;
    *used_override=1;
    return 1.0f/(float)tickrate;
}
static float __fastcall sin_server_get_tick_interval_recompiled(
    void *self,void *unused_edx) {
    int used_override=0;
    float result;
    (void)self;
    (void)unused_edx;
    result=sin_server_tick_interval_engine(
        g_witness.server_slot9_commandline_iat,&used_override);
    if(InterlockedCompareExchange(&g_server_slot9_logged,1L,0L)==0L)
        sin_log("server-slot9-recompiled-called",(DWORD)used_override);
    return result;
}

/*
 * Phase1837: source-SHA-pinned original ServerGameDLL003 slot10,
 * IServerGameDLL::GetAllServerClasses() in matching 2004 Source SDK.
 * Original 2006 PE32 6-byte x86 body at RVA 0x1E7C30:
 * MOV EAX, DWORD PTR [0x22589050]; RET.
 * The operand is the original module's relocated zero-filled BSS
 * global at RVA 0x589050, NOT raw bytes in the original PE file.
 * Read it live on EVERY call. Do not copy or dereference the
 * returned ServerClass list and never log original pointer values.
 *
 * The production opt-in is accepted only with whole-original server
 * file SHA authentication, exact singleton and 31-slot vtable,
 * slot10 original RVA and a committed readable source global.
 */
/* Copy the engine-assigned IDs to original static ServerClass nodes, never
 * to any original SendTable or factory. Plan and writable-check ALL 164
 * ID fields before the first compare/exchange. No private data logged.
 * Source SDK entity GetServerClass() returns static registry addresses.
 */
static bool sin_phase1845_compare_exchange_id(
    void* unused,std::uint32_t address,std::int32_t expected,
    std::int32_t desired) {
    (void)unused;
    if(!sin_page_allows((const void*)(uintptr_t)address,sizeof(LONG),1))
        return false;
    return InterlockedCompareExchange(
        (volatile LONG*)(uintptr_t)address,(LONG)desired,(LONG)expected)==
        (LONG)expected;
}
static void sin_phase1845_try_mirror_server_ids(void) {
    if(InterlockedCompareExchange(&g_server_id_mirror_requested,0L,0L)==0L ||
       InterlockedCompareExchange(&g_server_id_mirror_state,1L,0L)!=0L)
        return;
    sin_phase1845::MirrorPlan plan{};
    const uintptr_t base=(uintptr_t)&g_published_server_classes;
    sin_phase1845::Status status=sin_phase1845::Status::BadSnapshot;
    std::uint32_t changed=0u;
    bool allowed=g_witness.role_server &&
      (g_witness.retail_source_authenticated!=0 ||
#ifdef SIN_PHASE1828_TEST_HOST
       true
#else
       false
#endif
      );
    if(allowed && base<=UINT32_MAX &&
       InterlockedCompareExchange(&g_published_server_state,0L,0L)==2L) {
        status=sin_phase1845::PrepareIdMirror(
            g_registry_snapshot,g_published_server_classes,
            (std::uint32_t)base,
            sin_phase1839_read_original,NULL,plan);
        if(status==sin_phase1845::Status::Ok) {
            for(std::size_t i=0u;i<sin_phase1841::kServers;++i) {
                if(plan.expected[i]!=plan.desired[i] &&
                   !sin_page_allows(
                       (const void*)(uintptr_t)plan.classIdFields[i],
                       sizeof(LONG),1)) {
                    status=sin_phase1845::Status::InvalidAddress;
                    break;
                }
            }
        }
        if(status==sin_phase1845::Status::Ok)
            status=sin_phase1845::ApplyIdMirror(
                plan,sin_phase1845_compare_exchange_id,NULL,changed);
        if(status==sin_phase1845::Status::Ok) {
            sin_phase1845::MirrorPlan verified{};
            status=sin_phase1845::PrepareIdMirror(
                g_registry_snapshot,g_published_server_classes,
                (std::uint32_t)base,
                sin_phase1839_read_original,NULL,verified);
            if(status==sin_phase1845::Status::Ok && verified.pending!=0u)
                status=sin_phase1845::Status::OriginalIdMismatch;
        }
    }
    if(status==sin_phase1845::Status::Ok) {
        sin_log("server-published-source-id-writes",changed);
        sin_log("server-published-source-ids-mirrored",164u);
        InterlockedExchange(&g_server_id_mirror_state,2L);
    } else {
        sin_log("server-published-source-ids-mirror-rejected",(DWORD)status);
        InterlockedExchange(&g_server_id_mirror_state,3L);
    }
}
/* Phase1846 is private, not a SendTable/RecvTable handoff.
 * It runs only when explicitly selected in addition to the prior
 * class-name, descriptor and network-root validation chain.
 * On any mismatched original prop metadata it emits only a status.
 */
/* Phase1849 counters only. Absolutely no original address or function
 * pointer is printed: values are class-root match categories and counts.
 * Inventory never edits the original or the engine-facing tables.
 */
static void sin_phase1849_log_private_graph_counts(
    const sin_phase1849::Counts& counts,int server) {
    sin_log(server?"server-own-root-deps-scanned":
                   "client-own-root-deps-scanned",counts.totalProps);
    sin_log(server?"server-own-root-deps-array-known":
                   "client-own-root-deps-array-known",
            counts.arrayTargets[
                (std::size_t)sin_phase1849::Target::KnownUniqueRoot]);
    sin_log(server?"server-own-root-deps-array-external":
                   "client-own-root-deps-array-external",
            counts.arrayTargets[
                (std::size_t)sin_phase1849::Target::UnknownExternal]);
    sin_log(server?"server-own-root-deps-array-ambiguous":
                   "client-own-root-deps-array-ambiguous",
            counts.arrayTargets[
                (std::size_t)sin_phase1849::Target::AmbiguousRoots]);
    sin_log(server?"server-own-root-deps-table-known":
                   "client-own-root-deps-table-known",
            counts.tableTargets[
                (std::size_t)sin_phase1849::Target::KnownUniqueRoot]);
    sin_log(server?"server-own-root-deps-table-external":
                   "client-own-root-deps-table-external",
            counts.tableTargets[
                (std::size_t)sin_phase1849::Target::UnknownExternal]);
    sin_log(server?"server-own-root-deps-table-ambiguous":
                   "client-own-root-deps-table-ambiguous",
            counts.tableTargets[
                (std::size_t)sin_phase1849::Target::AmbiguousRoots]);
    sin_log(server?"server-own-root-deps-callback-words":
                   "client-own-root-deps-callback-words",
            counts.originalCallbackWords);
}
static void sin_phase1846_try_capture_props(void* original_head,int server) {
    if(original_head==NULL ||
       InterlockedCompareExchange(&g_private_prop_requested,0L,0L)==0L ||
       InterlockedCompareExchange(&g_private_prop_state,1L,0L)!=0L)
        return;
    sin_phase1846::Status status=sin_phase1846::Status::BadSnapshot;
    bool valid=false;
    if((g_witness.retail_source_authenticated!=0 ||
#ifdef SIN_PHASE1828_TEST_HOST
        true
#else
        false
#endif
        ) &&
       InterlockedCompareExchange(&g_registry_snapshot_state,0L,0L)==2L &&
       InterlockedCompareExchange(&g_owned_descriptors_state,0L,0L)==2L &&
       InterlockedCompareExchange(&g_owned_network_roots_state,0L,0L)==2L) {
        if(server) {
            const uintptr_t base=(uintptr_t)&g_private_sendprop_image;
            if(base<=UINT32_MAX) {
                status=sin_phase1846::BuildServer(
                    g_registry_snapshot,
                    (std::uint32_t)(uintptr_t)original_head,
                    (std::uint32_t)base,
                    sin_phase1839_read_original,NULL,g_private_sendprop_image);
                valid=status==sin_phase1846::Status::Ok &&
                    sin_phase1846::ValidateServer(
                        g_private_sendprop_image,(std::uint32_t)base);
            } else status=sin_phase1846::Status::BadAddress;
        } else {
            const uintptr_t base=(uintptr_t)&g_private_recvprop_image;
            if(base<=UINT32_MAX) {
                status=sin_phase1846::BuildClient(
                    g_registry_snapshot,
                    (std::uint32_t)(uintptr_t)original_head,
                    (std::uint32_t)base,
                    sin_phase1839_read_original,NULL,g_private_recvprop_image);
                valid=status==sin_phase1846::Status::Ok &&
                    sin_phase1846::ValidateClient(
                        g_private_recvprop_image,(std::uint32_t)base);
            } else status=sin_phase1846::Status::BadAddress;
        }
    }
    if(valid) {
        sin_log(server?"server-own-root-prop-image-built":
                       "client-own-root-prop-image-built",
                server?858u:939u);
        sin_log(server?"server-own-root-prop-names-owned":
                       "client-own-root-prop-names-owned",
                server?858u:939u);
        /* Read private snapshots only, once; no callback calls and
         * no bytes or addresses sent to diagnostics. If the
         * inventory disagrees, keep Phase1848's validated copy.
         */
        sin_phase1849::Counts counts{};
        bool inventoryOk=false;
        if(server) {
            const auto base=(uintptr_t)&g_private_sendprop_image;
            if(base<=UINT32_MAX)
                inventoryOk=sin_phase1849::InventoryServer(
                    g_private_sendprop_image,(std::uint32_t)base,counts);
        } else {
            const auto base=(uintptr_t)&g_private_recvprop_image;
            if(base<=UINT32_MAX)
                inventoryOk=sin_phase1849::InventoryClient(
                    g_private_recvprop_image,(std::uint32_t)base,counts);
        }
        if(inventoryOk)
            sin_phase1849_log_private_graph_counts(counts,server);
        else
            sin_log(server?"server-own-root-deps-unavailable":
                           "client-own-root-deps-unavailable",1u);
        /* Phase1850: deduplicate only external raw pointer words,
         * inspect their first 20B table or 60B/76B array descriptor
         * through the ORIGINAL read-only VirtualQuery guard. No
         * recursive dereference, no writes, and no engine publication.
         * A failed auxiliary survey cannot invalidate Phase1848's
         * complete, verified 939/858 property copy.
         */
        sin_phase1850::Report aux{};
        bool surveyed=false;
        if(server) {
            const auto base=(uintptr_t)&g_private_sendprop_image;
            if(base<=UINT32_MAX)
                surveyed=sin_phase1850::SurveyServer(
                    g_private_sendprop_image,(std::uint32_t)base,
                    sin_phase1839_read_original,NULL,aux);
        } else {
            const auto base=(uintptr_t)&g_private_recvprop_image;
            if(base<=UINT32_MAX)
                surveyed=sin_phase1850::SurveyClient(
                    g_private_recvprop_image,(std::uint32_t)base,
                    sin_phase1839_read_original,NULL,aux);
        }
        if(surveyed) {
            sin_log(server?"server-own-aux-nodes-scanned":
                           "client-own-aux-nodes-scanned",aux.scanned);
            sin_log(server?"server-own-aux-table-edges":
                           "client-own-aux-table-edges",
                    aux.externalTableEdges);
            sin_log(server?"server-own-aux-table-unique":
                           "client-own-aux-table-unique",
                    aux.externalTableUnique);
            sin_log(server?"server-own-aux-table-valid":
                           "client-own-aux-table-valid",
                    aux.externalTableHeadersValid);
            sin_log(server?"server-own-aux-table-rejected":
                           "client-own-aux-table-rejected",
                    aux.externalTableHeadersRejected);
            sin_log(server?"server-own-aux-table-declared-props":
                           "client-own-aux-table-declared-props",
                    aux.externalTableDeclaredProps);
            sin_log(server?"server-own-aux-table-max-props":
                           "client-own-aux-table-max-props",
                    aux.externalTableMaxProps);
            sin_log(server?"server-own-aux-table-type5-edges":
                           "client-own-aux-table-type5-edges",
                    aux.type5TableEdges);
            sin_log(server?"server-own-aux-array-edges":
                           "client-own-aux-array-edges",
                    aux.externalArrayEdges);
            sin_log(server?"server-own-aux-array-unique":
                           "client-own-aux-array-unique",
                    aux.externalArrayUnique);
            sin_log(server?"server-own-aux-array-valid":
                           "client-own-aux-array-valid",
                    aux.externalArrayDescriptorsValid);
            sin_log(server?"server-own-aux-array-rejected":
                           "client-own-aux-array-rejected",
                    aux.externalArrayDescriptorsRejected);
            sin_log(server?"server-own-aux-array-type4-edges":
                           "client-own-aux-array-type4-edges",
                    aux.type4ArrayEdges);
        } else {
            sin_log(server?"server-own-aux-survey-unavailable":
                           "client-own-aux-survey-unavailable",1u);
        }
        /* Phase1851 never publishes the auxiliary records, callbacks
         * or runtime table precalculations to the engine. A rejected
         * auxiliary copy does NOT affect the proven Phase1848 root
         * copy or Phase1845 engine class-list/ID mirror.
         */
        if(surveyed) {
            sin_phase1851::Status auxStatus=sin_phase1851::Status::BadInput;
            bool auxReady=false;
            std::uint32_t copiedTables=0u,copiedProps=0u,copiedArrays=0u;
            if(server) {
                const auto rootsBase=(uintptr_t)&g_private_sendprop_image;
                const auto auxBase=(uintptr_t)&g_private_server_aux_props;
                if(rootsBase<=UINT32_MAX && auxBase<=UINT32_MAX) {
                    auxStatus=sin_phase1851::BuildServer(
                        g_private_sendprop_image,(std::uint32_t)rootsBase,
                        (std::uint32_t)auxBase,sin_phase1839_read_original,
                        NULL,g_private_server_aux_props);
                    auxReady=(auxStatus==sin_phase1851::Status::Ok) &&
                        sin_phase1851::ValidateServer(
                            g_private_server_aux_props,(std::uint32_t)auxBase);
                } else auxStatus=sin_phase1851::Status::BadAddress;
                copiedTables=g_private_server_aux_props.tables;
                copiedProps=g_private_server_aux_props.childCount;
                copiedArrays=g_private_server_aux_props.arrayCount;
            } else {
                const auto rootsBase=(uintptr_t)&g_private_recvprop_image;
                const auto auxBase=(uintptr_t)&g_private_client_aux_props;
                if(rootsBase<=UINT32_MAX && auxBase<=UINT32_MAX) {
                    auxStatus=sin_phase1851::BuildClient(
                        g_private_recvprop_image,(std::uint32_t)rootsBase,
                        (std::uint32_t)auxBase,sin_phase1839_read_original,
                        NULL,g_private_client_aux_props);
                    auxReady=(auxStatus==sin_phase1851::Status::Ok) &&
                        sin_phase1851::ValidateClient(
                            g_private_client_aux_props,(std::uint32_t)auxBase);
                } else auxStatus=sin_phase1851::Status::BadAddress;
                copiedTables=g_private_client_aux_props.tables;
                copiedProps=g_private_client_aux_props.childCount;
                copiedArrays=g_private_client_aux_props.arrayCount;
            }
            if(auxReady && copiedTables==aux.externalTableUnique &&
               copiedProps==aux.externalTableDeclaredProps &&
               copiedArrays==aux.externalArrayUnique) {
                sin_log(server?"server-own-aux-props-built":
                               "client-own-aux-props-built",1u);
                sin_log(server?"server-own-aux-props-tables":
                               "client-own-aux-props-tables",copiedTables);
                sin_log(server?"server-own-aux-props-children":
                               "client-own-aux-props-children",copiedProps);
                sin_log(server?"server-own-aux-props-arrays":
                               "client-own-aux-props-arrays",copiedArrays);
                /* Phase1852 examines COPIED children only. It never
                 * reads original target pointers or invokes them.
                 * All emitted values are non-address numeric counts.
                 */
                sin_phase1852::Census deeper{};
                bool scanned=false;
                if(server) {
                    const auto base=(uintptr_t)&g_private_server_aux_props;
                    if(base<=UINT32_MAX)
                        scanned=sin_phase1852::ScanServer(
                            g_private_sendprop_image,
                            g_private_server_aux_props,
                            (std::uint32_t)base,deeper);
                } else {
                    const auto base=(uintptr_t)&g_private_client_aux_props;
                    if(base<=UINT32_MAX)
                        scanned=sin_phase1852::ScanClient(
                            g_private_recvprop_image,
                            g_private_client_aux_props,
                            (std::uint32_t)base,deeper);
                }
                if(scanned) {
                    const auto& d=deeper.children;
                    const auto& a=deeper.arrayCandidates;
                    sin_log(server?"server-own-aux-child-deps-scanned":
                                   "client-own-aux-child-deps-scanned",
                            d.scanned);
                    sin_log(server?"server-own-aux-child-table-root":
                                   "client-own-aux-child-table-root",
                            d.tableTargets[(std::size_t)
                                 sin_phase1852::TableTarget::KnownRoot]);
                    sin_log(server?"server-own-aux-child-table-aux":
                                   "client-own-aux-child-table-aux",
                            d.tableTargets[(std::size_t)
                                 sin_phase1852::TableTarget::KnownAuxiliary]);
                    sin_log(server?"server-own-aux-child-table-external":
                                   "client-own-aux-child-table-external",
                            d.tableTargets[(std::size_t)
                                 sin_phase1852::TableTarget::External]);
                    sin_log(server?"server-own-aux-child-table-ambiguous":
                                   "client-own-aux-child-table-ambiguous",
                            d.tableTargets[(std::size_t)
                                 sin_phase1852::TableTarget::Ambiguous]);
                    sin_log(server?"server-own-aux-child-array-root":
                                   "client-own-aux-child-array-root",
                            d.arrayTargets[(std::size_t)
                                 sin_phase1852::ArrayTarget::KnownRootProp]);
                    sin_log(server?"server-own-aux-child-array-aux":
                                   "client-own-aux-child-array-aux",
                            d.arrayTargets[(std::size_t)
                                 sin_phase1852::ArrayTarget::KnownAuxiliaryProp]);
                    sin_log(server?"server-own-aux-child-array-candidate":
                                   "client-own-aux-child-array-candidate",
                            d.arrayTargets[(std::size_t)
                                 sin_phase1852::ArrayTarget::KnownArrayDescriptor]);
                    sin_log(server?"server-own-aux-child-array-external":
                                   "client-own-aux-child-array-external",
                            d.arrayTargets[(std::size_t)
                                 sin_phase1852::ArrayTarget::External]);
                    sin_log(server?"server-own-aux-child-array-ambiguous":
                                   "client-own-aux-child-array-ambiguous",
                            d.arrayTargets[(std::size_t)
                                 sin_phase1852::ArrayTarget::Ambiguous]);
                    sin_log(server?"server-own-aux-child-callback-words":
                                   "client-own-aux-child-callback-words",
                            d.borrowedProxyWords);
                    sin_log(server?"server-own-aux-array-deps-scanned":
                                   "client-own-aux-array-deps-scanned",
                            a.scanned);
                    sin_log(server?"server-own-aux-array-table-external":
                                   "client-own-aux-array-table-external",
                            a.tableTargets[(std::size_t)
                                 sin_phase1852::TableTarget::External]);
                    sin_log(server?"server-own-aux-array-array-external":
                                   "client-own-aux-array-array-external",
                            a.arrayTargets[(std::size_t)
                                 sin_phase1852::ArrayTarget::External]);
                    /* Phase1853: read only fixed 20B Source headers and
                     * 60/76B external array candidate descriptors
                     * classified by Phase1852. Do not visit their
                     * original child arrays, touch game networking or
                     * invoke callbacks. Fail nonfatally on any mismatch.
                     */
                    sin_phase1853::Report second{};
                    bool secondOk=false;
                    if(server) {
                        const auto rb=(uintptr_t)&g_private_sendprop_image;
                        const auto ab=(uintptr_t)&g_private_server_aux_props;
                        if(rb<=UINT32_MAX && ab<=UINT32_MAX)
                            secondOk=sin_phase1853::SurveyServer(
                                g_private_sendprop_image,(std::uint32_t)rb,
                                g_private_server_aux_props,(std::uint32_t)ab,
                                sin_phase1839_read_original,NULL,second);
                    } else {
                        const auto rb=(uintptr_t)&g_private_recvprop_image;
                        const auto ab=(uintptr_t)&g_private_client_aux_props;
                        if(rb<=UINT32_MAX && ab<=UINT32_MAX)
                            secondOk=sin_phase1853::SurveyClient(
                                g_private_recvprop_image,(std::uint32_t)rb,
                                g_private_client_aux_props,(std::uint32_t)ab,
                                sin_phase1839_read_original,NULL,second);
                    }
                    const auto expectTable=d.tableTargets[(std::size_t)
                        sin_phase1852::TableTarget::External];
                    const auto expectArray=d.arrayTargets[(std::size_t)
                        sin_phase1852::ArrayTarget::External];
                    const auto expectCandidateTable=a.tableTargets[(std::size_t)
                        sin_phase1852::TableTarget::External];
                    const auto expectCandidateArray=a.arrayTargets[(std::size_t)
                        sin_phase1852::ArrayTarget::External];
                    if(secondOk && second.ready &&
                       second.children.tableEdges==expectTable &&
                       second.children.arrayEdges==expectArray &&
                       second.candidateDescriptors.tableEdges==
                           expectCandidateTable &&
                       second.candidateDescriptors.arrayEdges==
                           expectCandidateArray) {
                        sin_log(server?"server-own-next-hop-ready":
                                       "client-own-next-hop-ready",1u);
                        sin_log(server?"server-own-next-hop-tables":
                                       "client-own-next-hop-tables",
                                second.children.tableEdges);
                        sin_log(server?"server-own-next-hop-table-unique":
                                       "client-own-next-hop-table-unique",
                                second.children.tableUnique);
                        sin_log(server?"server-own-next-hop-table-valid":
                                       "client-own-next-hop-table-valid",
                                second.children.tableValid);
                        sin_log(server?"server-own-next-hop-table-rejected":
                                       "client-own-next-hop-table-rejected",
                                second.children.tableRejected);
                        sin_log(server?"server-own-next-hop-table-props":
                                       "client-own-next-hop-table-props",
                                second.children.tableDeclaredProps);
                        sin_log(server?"server-own-next-hop-array-edges":
                                       "client-own-next-hop-array-edges",
                                second.children.arrayEdges);
                        sin_log(server?"server-own-next-hop-array-unique":
                                       "client-own-next-hop-array-unique",
                                second.children.arrayUnique);
                        sin_log(server?"server-own-next-hop-array-valid":
                                       "client-own-next-hop-array-valid",
                                second.children.arrayValid);
                        sin_log(server?"server-own-next-hop-array-rejected":
                                       "client-own-next-hop-array-rejected",
                                second.children.arrayRejected);
                        /* Phase1855 owner-proof gate: clone second-hop
                         * child records ONLY after the same authentic
                         * source-built metadata cardinalities observed
                         * in Phase1853's original-game run. Source's
                         * currently active serializer, callback and
                         * table pointers are untouched. Original-free
                         * fake-Source (0 next hops) is explicitly
                         * skipped; portable C++ covers positive clones.
                         */
                        const bool ownerShape=
                            second.children.tableEdges==4u &&
                            second.children.tableUnique==4u &&
                            second.children.arrayEdges==(server?2u:0u) &&
                            second.children.tableValid==4u &&
                            second.children.tableRejected==0u &&
                            second.children.tableDeclaredProps==
                                (server?144u:145u) &&
                            second.children.arrayUnique==
                                (server?2u:0u) &&
                            second.children.arrayValid==
                                (server?2u:0u) &&
                            second.children.arrayRejected==0u &&
                            second.candidateDescriptors.tableEdges==0u &&
                            second.candidateDescriptors.arrayEdges==0u &&
                            second.candidateDescriptors.tableRejected==0u &&
                            second.candidateDescriptors.arrayRejected==0u;
                        if(ownerShape) {
                            sin_phase1854::Status cloneStatus=
                                sin_phase1854::Status::BadSnapshot;
                            bool cloneValid=false;
                            std::uint32_t imageTables=0u;
                            std::uint32_t imageProps=0u;
                            std::uint32_t imageArrays=0u;
                            if(server) {
                                const auto rb=(uintptr_t)&g_private_sendprop_image;
                                const auto ab=(uintptr_t)&g_private_server_aux_props;
                                const auto nb=(uintptr_t)&g_private_server_second_props;
                                if(rb<=UINT32_MAX && ab<=UINT32_MAX &&
                                   nb<=UINT32_MAX) {
                                    cloneStatus=sin_phase1854::BuildServer(
                                        g_private_sendprop_image,
                                        (std::uint32_t)rb,
                                        g_private_server_aux_props,
                                        (std::uint32_t)ab,(std::uint32_t)nb,
                                        sin_phase1839_read_original,NULL,
                                        g_private_server_second_props);
                                    cloneValid=cloneStatus==
                                        sin_phase1854::Status::Ok &&
                                        sin_phase1851::ValidateServer(
                                            g_private_server_second_props,
                                            (std::uint32_t)nb);
                                } else cloneStatus=
                                    sin_phase1854::Status::BadAddress;
                                imageTables=g_private_server_second_props.tables;
                                imageProps=g_private_server_second_props.childCount;
                                imageArrays=g_private_server_second_props.arrayCount;
                            } else {
                                const auto rb=(uintptr_t)&g_private_recvprop_image;
                                const auto ab=(uintptr_t)&g_private_client_aux_props;
                                const auto nb=(uintptr_t)&g_private_client_second_props;
                                if(rb<=UINT32_MAX && ab<=UINT32_MAX &&
                                   nb<=UINT32_MAX) {
                                    cloneStatus=sin_phase1854::BuildClient(
                                        g_private_recvprop_image,
                                        (std::uint32_t)rb,
                                        g_private_client_aux_props,
                                        (std::uint32_t)ab,(std::uint32_t)nb,
                                        sin_phase1839_read_original,NULL,
                                        g_private_client_second_props);
                                    cloneValid=cloneStatus==
                                        sin_phase1854::Status::Ok &&
                                        sin_phase1851::ValidateClient(
                                            g_private_client_second_props,
                                            (std::uint32_t)nb);
                                } else cloneStatus=
                                    sin_phase1854::Status::BadAddress;
                                imageTables=g_private_client_second_props.tables;
                                imageProps=g_private_client_second_props.childCount;
                                imageArrays=g_private_client_second_props.arrayCount;
                            }
                            if(cloneValid &&
                               imageTables==second.children.tableUnique &&
                               imageProps==second.children.tableDeclaredProps &&
                               imageArrays==second.children.arrayUnique) {
                                sin_log(server?"server-own-second-props-ready":
                                               "client-own-second-props-ready",1u);
                                sin_log(server?"server-own-second-props-tables":
                                               "client-own-second-props-tables",
                                        imageTables);
                                sin_log(server?"server-own-second-props-children":
                                               "client-own-second-props-children",
                                        imageProps);
                                sin_log(server?"server-own-second-props-arrays":
                                               "client-own-second-props-arrays",
                                        imageArrays);
                            } else {
                                sin_log(server?"server-own-second-props-rejected":
                                               "client-own-second-props-rejected",
                                        (DWORD)(cloneStatus!=
                                                sin_phase1854::Status::Ok?
                                                cloneStatus:
                                                sin_phase1854::Status::InvalidImage));
                            }
                        } else {
                            sin_log(server?"server-own-second-props-skipped":
                                           "client-own-second-props-skipped",1u);
                        }
                    } else {
                        sin_log(server?"server-own-next-hop-unavailable":
                                       "client-own-next-hop-unavailable",1u);
                    }
                } else {
                    sin_log(server?"server-own-aux-child-deps-unavailable":
                                   "client-own-aux-child-deps-unavailable",1u);
                }
            } else {
                sin_log(server?"server-own-aux-props-rejected":
                               "client-own-aux-props-rejected",
                        (DWORD)(auxStatus!=sin_phase1851::Status::Ok?
                                auxStatus:sin_phase1851::Status::InvalidImage));
            }
        }
        InterlockedExchange(&g_private_prop_state,2L);
    } else {
        sin_log(server?"server-own-root-prop-image-rejected":
                       "client-own-root-prop-image-rejected",
                (DWORD)(status!=sin_phase1846::Status::Ok?
                        status:sin_phase1846::Status::InvalidImage));
        if(server) {
            /* Only bounded root/slot/type ENUM diagnostics, no addresses,
             * names, original byte strings or pointer values.
             */
            const auto root=g_private_sendprop_image.failedRoot;
            const auto slot=g_private_sendprop_image.failedSlot;
            const auto type=g_private_sendprop_image.failedType;
            sin_log("server-own-root-prop-failure-root",
                    root<164u?root:164u); /* 164 = unknown root */
            sin_log("server-own-root-prop-failure-slot",
                    slot<128u?slot:128u); /* 128 = no slot */
            sin_log("server-own-root-prop-failure-type",
                    type<=7u?type:8u);    /* 8 = invalid/unknown */
        }
        InterlockedExchange(&g_private_prop_state,3L);
    }
}
static void* __fastcall sin_server_get_all_classes_recompiled(
    void *self,void *unused_edx) {
    void *result=NULL;
    (void)self;
    (void)unused_edx;
    memcpy(&result,g_witness.server_slot10_global,sizeof(result));
    sin_phase1839_try_capture(result,1);
    sin_phase1846_try_capture_props(result,1);
    /* The original getter was a simple relocated BSS load. Publish only
     * after the SHA and 164-class/858-prop source metadata checks pass;
     * otherwise preserve the original pointer and all game behavior.
     * Source server IDs can be -1 before engine AssignClassIds runs.
     */
    if(result!=NULL &&
       InterlockedCompareExchange(&g_published_server_requested,0L,0L)!=0L &&
       InterlockedCompareExchange(&g_published_server_state,1L,0L)==0L) {
        const uintptr_t base=(uintptr_t)&g_published_server_classes;
        sin_phase1844::Status status=sin_phase1844::Status::BadSnapshot;
        bool valid=false;
        if(g_witness.retail_source_authenticated ||
#ifdef SIN_PHASE1828_TEST_HOST
           true
#else
           false
#endif
           ) {
            if(base<=UINT32_MAX &&
               InterlockedCompareExchange(&g_owned_network_roots_state,0L,0L)==2L &&
               InterlockedCompareExchange(&g_owned_descriptors_state,0L,0L)==2L) {
                status=sin_phase1844::BuildServer(
                    g_registry_snapshot,(std::uint32_t)(uintptr_t)result,
                    (std::uint32_t)base,
                    sin_phase1839_read_original,NULL,g_published_server_classes);
                valid=status==sin_phase1844::Status::Ok &&
                    sin_phase1844::ValidateServer(
                        g_published_server_classes,(std::uint32_t)base);
            }
        }
        if(valid) {
            sin_log("server-published-class-list-built",164u);
            sin_log("server-published-borrowed-sendtables",
                    g_published_server_classes.borrowedSendTables);
            InterlockedExchange(&g_published_server_state,2L);
        } else {
            sin_log("server-published-class-list-rejected",
                    (DWORD)(status!=sin_phase1844::Status::Ok?
                            status:sin_phase1844::Status::InvalidImage));
            InterlockedExchange(&g_published_server_state,3L);
        }
    }
    if(InterlockedCompareExchange(&g_published_server_state,0L,0L)==2L) {
        if(InterlockedCompareExchange(&g_published_server_return_logged,1L,0L)==0L)
            sin_log("server-published-class-list-returned",164u);
        if(sin_phase1844::AssignedSequential(g_published_server_classes)) {
            if(InterlockedCompareExchange(&g_published_server_assigned_logged,1L,0L)==0L)
                sin_log("server-published-assigned-ids-observed",164u);
            sin_phase1845_try_mirror_server_ids();
        }
        result=(void*)&g_published_server_classes.nodes[0];
    }
    if(InterlockedCompareExchange(&g_server_slot10_logged,1L,0L)==0L)
        sin_log("server-slot10-recompiled-called",result!=NULL?1u:0u);
    return result;
}

/*
 * Phase1836: exact SHA-pinned VClient011 vtable slot5,
 * IBaseClientDLL::GetAllClasses(), original VA 0x240FD990.
 * Authenticated entire six-byte original body semantics:
 *   EAX = DWORD PTR [original module base + 0x33FD90]; RET
 * This location is in the image's writable zero-filled .data/BSS tail:
 * it is runtime state, NOT a static file-backed pointer. Read the
 * current pointer on EACH invocation, just as the original did.
 *
 * The original file SHA, object, 48-entry table, slot5 address and
 * the runtime global's committed/readable address must ALL match
 * before installation. No original method executes from this callback.
 * Never log the pointer or original memory contents.
 */
static void* __fastcall sin_client_get_all_classes_recompiled(
    void *self,void *unused_edx) {
    void *result=NULL;
    (void)self;
    (void)unused_edx;
    /* The original object remains loaded until its vtable is restored.
     * This is a fixed, previously verified read-only access to the
     * source module's global variable, not a dereference of the
     * returned ClientClass pointer or any game-owned object.
     */
    memcpy(&result,g_witness.client_slot5_global,sizeof(result));
    sin_phase1839_try_capture(result,0);
    sin_phase1846_try_capture_props(result,0);
    /* Phase1843: only the client GetAllClasses getter can now return
     * independent nodes to the engine, gated behind a separate opt-in.
     * Bad source/prop catalog falls back to original without modifying
     * any original node, factory callback, network table or server ID.
     */
    if(result!=NULL &&
       InterlockedCompareExchange(&g_published_client_requested,0L,0L)!=0L &&
       InterlockedCompareExchange(&g_published_client_state,1L,0L)==0L) {
        const uintptr_t base=(uintptr_t)&g_published_client_classes;
        sin_phase1843::Status status=sin_phase1843::Status::BadSnapshot;
        bool valid=false;
        if(g_witness.retail_source_authenticated ||
#ifdef SIN_PHASE1828_TEST_HOST
           true
#else
           false
#endif
           ) {
            if(base<=UINT32_MAX &&
               InterlockedCompareExchange(&g_owned_network_roots_state,0L,0L)==2L &&
               InterlockedCompareExchange(&g_owned_descriptors_state,0L,0L)==2L) {
                status=sin_phase1843::BuildClient(
                    g_registry_snapshot,(std::uint32_t)(uintptr_t)result,
                    (std::uint32_t)base,
                    sin_phase1839_read_original,NULL,g_published_client_classes);
                valid=status==sin_phase1843::Status::Ok &&
                    sin_phase1843::ValidateClient(
                       g_published_client_classes,(std::uint32_t)base);
            }
        }
        if(valid) {
            sin_log("client-published-class-list-built",191u);
            sin_log("client-published-borrowed-recvtables",
                    g_published_client_classes.borrowedRecvTables);
            InterlockedExchange(&g_published_client_state,2L);
        } else {
            sin_log("client-published-class-list-rejected",
                    (DWORD)(status!=sin_phase1843::Status::Ok?
                            status:sin_phase1843::Status::InvalidImage));
            InterlockedExchange(&g_published_client_state,3L);
        }
    }
    if(InterlockedCompareExchange(&g_published_client_state,0L,0L)==2L) {
        if(InterlockedCompareExchange(&g_published_client_return_logged,1L,0L)==0L)
            sin_log("client-published-class-list-returned",191u);
        result=(void*)&g_published_client_classes.nodes[0];
    }
    if(InterlockedCompareExchange(&g_client_slot5_logged,1L,0L)==0L)
        sin_log("client-slot5-recompiled-called",result!=NULL?1u:0u);
    return result;
}

/*
 * Phase1835: independently reconstructed, exact original VClient011
 * virtual slot 29, IBaseClientDLL::GetSpriteSize() const in the
 * user-supplied Source SDK 2004 VClient011 cdll_int.h.
 * The original 2006 target is VA 0x240FDC70, RVA 0x000FDC70.
 * The authenticated six-byte body is: return EAX=0x30; RET.
 * The return is the original x86 sizeof(CEngineSprite)=48.
 * No object fields, engine callbacks, original DLL functions, or stack
 * arguments are needed. The native x86 FASTCALL stub takes the implicit
 * ECX this + unused EDX and returns with the same zero stack cleanup as
 * original THISCALL. Only a separate owner opt-in and whole-original
 * client SHA+vtable pointer check can install this one replacement.
 */
static int __fastcall sin_client_get_sprite_size_recompiled(
    void *self,void *unused_edx) {
    (void)self;
    (void)unused_edx;
    if(InterlockedCompareExchange(&g_client_slot29_logged,1L,0L)==0L)
        sin_log("client-slot29-recompiled-called",48u);
    return 0x30;
}

/*
 * Phase1856: original 2006 IServerGameDLL003 slot24 IsRestoring().
 * The authenticated original PE32 method has no arguments/branches/
 * calls. The state variable may change during save/load, so use a
 * volatile byte read, NEVER an Init-time snapshot or bool reduction.
 * Only AL is part of the original unsigned char ABI return.
 */
static unsigned char __fastcall sin_server_is_restoring_recompiled(
    void *self,void *unused_edx) {
    (void)self;
    (void)unused_edx;
    const volatile unsigned char *state=g_server_restoring_byte;
    const unsigned char value=state!=NULL?*state:0u;
    if(InterlockedCompareExchange(&g_server_restoring_logged,1L,0L)==0L)
        sin_log("server-slot24-recompiled-called",(DWORD)value);
    return value;
}
/* Swap exactly one slot inside the PROXY's already installed shadow
 * vtable. Never mutate the commercial game's .text/.rdata/vtable.
 * The original per-module whole-file SHA check MUST precede this.
 */
static int sin_phase1856_switch_server_slot24(
    void *expected_original_slot24,
    const volatile unsigned char *state) {
    void **current=NULL;
    void *previous=NULL;
    if(!g_witness.installed || !g_witness.role_server ||
       !expected_original_slot24 || !state ||
       g_witness.original_vtable==NULL ||
       g_witness.original_vtable[24]!=expected_original_slot24 ||
       !sin_page_allows(g_witness.object,sizeof(void*),0) ||
       !sin_page_allows((const void*)(uintptr_t)state,1u,0))
        return 0;
    memcpy(&current,g_witness.object,sizeof(current));
    if(current!=g_shadow_vtable)return 0;
    g_server_restoring_byte=state;
    InterlockedExchange(&g_server_restoring_logged,0L);
    previous=InterlockedCompareExchangePointer(
        (PVOID volatile*)&g_shadow_vtable[24],
        (PVOID)sin_server_is_restoring_recompiled,
        (PVOID)expected_original_slot24);
    if(previous!=expected_original_slot24) {
        g_server_restoring_byte=NULL;
        return 0;
    }
    return 1;
}
/* No standalone engine substitute claimed: this exact state-byte
 * read continues to borrow original owner-game BSS memory.
 */
int sin_phase1856_enable_server_is_restoring(HMODULE original) {
    const uintptr_t base=(uintptr_t)original;
    if(!original || !g_witness.installed ||
       !g_witness.retail_source_authenticated ||
       !g_witness.role_server ||
       base>UINTPTR_MAX-0x5721F5u ||
       (uintptr_t)g_witness.original_init!=base+0x1E7640u)
        return 0;
    return sin_phase1856_switch_server_slot24(
        (void*)(base+0x1E7B50u),
        (const volatile unsigned char*)(base+0x5721F5u));
}

/* The Source 2006 THISCALL entry passes "this" in ECX and
 * its other args on the stack. Declaring a FASTCALL thunk with
 * one ignored EDX argument preserves exact x86 stack cleanup:
 * 3 stack DWORDs for client, 4 for server.
 */
static int __fastcall sin_client_init_witness(
    void *self,void *unused_edx,
    void *engine_factory,void *second,void *globals) {
    int result;
    SinClientInitFn original=(SinClientInitFn)g_witness.original_init;
    (void)unused_edx;
    sin_log("client-init-enter",0u);
    result=original(self,engine_factory,second,globals);
    sin_phase1831_after_original_init(0);
    sin_log(result!=0?"client-init-return-true":"client-init-return-false",
            (DWORD)result);
    return result;
}
static unsigned char __fastcall sin_server_init_witness(
    void *self,void *unused_edx,void *engine_factory,
    void *second,void *filesystem_factory,void *globals) {
    unsigned char result;
    SinServerInitFn original=(SinServerInitFn)g_witness.original_init;
    (void)unused_edx;
    sin_log("server-init-enter",0u);
    result=original(self,engine_factory,second,filesystem_factory,globals);
    sin_phase1831_after_original_init(1);
    sin_log(result!=0?"server-init-return-true":"server-init-return-false",
            (DWORD)result);
    return result;
}

static int sin_install_exact(
    void *object,void **expected_original_table,
    void *expected_original_init,int server_role,
    SinPhase1828Trace observer,int actual_retail_sha_authenticated,
    int client_slot29_opt_in,void *expected_original_slot29,
    int client_slot5_opt_in,void *expected_original_slot5,
    const void *client_slot5_global,
    int server_slot10_opt_in,void *expected_original_slot10,
    const void *server_slot10_global,
    int server_slot9_opt_in,void *expected_original_slot9,
    const void *server_slot9_commandline_iat) {
    void **table;
    void *replacement;
    void *previous;
    size_t i;
    size_t count=server_role?
        SIN_WITNESS_SERVER_METHODS:SIN_WITNESS_CLIENT_METHODS;
    if(g_witness.installed || !object || !expected_original_table ||
       !expected_original_init || !observer || (server_role!=0 && server_role!=1))
        return 0;
    if(!sin_page_allows(object,sizeof(void*),1) ||
       !sin_page_allows(expected_original_table,count*sizeof(void*),0))
        return 0;
    memcpy(&table,object,sizeof(table));
    if(table!=expected_original_table || table[0]!=expected_original_init)
        return 0;
    /* Opt-in source body parity must match the exact pinned client vtable
     * slot. Never reinterpret a server slot, unexpected function or any
     * SHA-rejected owner binary. Synthetic host tests pass an explicit
     * synthetic slot pointer and are compiled only in the test EXE.
     */
    if(client_slot29_opt_in &&
       (server_role!=0 || expected_original_slot29==NULL ||
        table[29]!=expected_original_slot29))
        return 0;
    /* Phase1836: verify the EXACT original interface slot and the
     * relocated readable pointer-global before changing the singleton.
     * This gate is independent of slot29's optional replacement.
     */
    if(client_slot5_opt_in &&
       (server_role!=0 || expected_original_slot5==NULL ||
        table[5]!=expected_original_slot5 ||
        !sin_page_allows(client_slot5_global,sizeof(void*),0)))
        return 0;
    /* Phase1837 authenticated server-only virtual slot10. The
     * synthetic tests verify mismatched slot/pointer reject BEFORE
     * changing the original object's vtable pointer.
     */
    if(server_slot10_opt_in &&
       (server_role!=1 || expected_original_slot10==NULL ||
        table[10]!=expected_original_slot10 ||
        !sin_page_allows(server_slot10_global,sizeof(void*),0)))
        return 0;
    if(server_slot9_opt_in &&
       (server_role!=1 || expected_original_slot9==NULL ||
        table[9]!=expected_original_slot9 ||
        !sin_page_allows(server_slot9_commandline_iat,sizeof(void*),0)))
        return 0;
    for(i=0;i<count;++i) {
        /* Source 2006 original table has a complete contiguous
         * 31/48 native function-pointer slot run. All must be
         * nonnull, even slots we do not actually invoke.
         */
        if(table[i]==NULL)return 0;
    }
    replacement=server_role?(void*)sin_server_init_witness:
                            (void*)sin_client_init_witness;
    if(replacement==expected_original_init)
        return 0;
    memcpy(g_shadow_vtable,table,count*sizeof(void*));
    g_shadow_vtable[0]=replacement;
    if(client_slot29_opt_in)
        g_shadow_vtable[29]=(void*)sin_client_get_sprite_size_recompiled;
    if(client_slot5_opt_in)
        g_shadow_vtable[5]=(void*)sin_client_get_all_classes_recompiled;
    if(server_slot10_opt_in)
        g_shadow_vtable[10]=(void*)sin_server_get_all_classes_recompiled;
    if(server_slot9_opt_in)
        g_shadow_vtable[9]=(void*)sin_server_get_tick_interval_recompiled;
    g_witness.object=object;
    g_witness.original_vtable=table;
    g_witness.original_init=expected_original_init;
    g_witness.role_server=server_role;
    g_witness.trace=observer;
    g_witness.retail_source_authenticated=actual_retail_sha_authenticated;
    g_witness.client_slot29_recompiled=client_slot29_opt_in;
    g_witness.client_slot5_recompiled=client_slot5_opt_in;
    g_witness.client_slot5_global=client_slot5_global;
    g_witness.server_slot10_recompiled=server_slot10_opt_in;
    g_witness.server_slot10_global=server_slot10_global;
    g_witness.server_slot9_recompiled=server_slot9_opt_in;
    g_witness.server_slot9_commandline_iat=server_slot9_commandline_iat;
    InterlockedExchange(&g_client_slot29_logged,0L);
    InterlockedExchange(&g_client_slot5_logged,0L);
    InterlockedExchange(&g_server_slot10_logged,0L);
    InterlockedExchange(&g_server_slot9_logged,0L);
    InterlockedExchange(&g_server_restoring_logged,0L);
    g_server_restoring_byte=NULL;
    InterlockedExchange(&g_registry_snapshot_requested,0L);
    InterlockedExchange(&g_registry_snapshot_state,0L);
    InterlockedExchange(&g_owned_descriptors_requested,0L);
    InterlockedExchange(&g_owned_descriptors_state,0L);
    InterlockedExchange(&g_owned_network_roots_requested,0L);
    InterlockedExchange(&g_owned_network_roots_state,0L);
    InterlockedExchange(&g_private_prop_requested,0L);
    InterlockedExchange(&g_private_prop_state,0L);
    g_private_recvprop_image.ready=false;
    g_private_recvprop_image.count=0u;
    g_private_sendprop_image.ready=false;
    g_private_sendprop_image.count=0u;
    g_private_client_aux_props.ready=false;
    g_private_client_aux_props.tables=0u;
    g_private_client_aux_props.childCount=0u;
    g_private_client_aux_props.arrayCount=0u;
    g_private_server_aux_props.ready=false;
    g_private_server_aux_props.tables=0u;
    g_private_server_aux_props.childCount=0u;
    g_private_server_aux_props.arrayCount=0u;
    g_private_client_second_props.ready=false;
    g_private_client_second_props.tables=0u;
    g_private_client_second_props.childCount=0u;
    g_private_client_second_props.arrayCount=0u;
    g_private_server_second_props.ready=false;
    g_private_server_second_props.tables=0u;
    g_private_server_second_props.childCount=0u;
    g_private_server_second_props.arrayCount=0u;
    InterlockedExchange(&g_published_client_requested,0L);
    InterlockedExchange(&g_published_client_state,0L);
    InterlockedExchange(&g_published_client_return_logged,0L);
    g_published_client_classes.ready=false;
    InterlockedExchange(&g_published_server_requested,0L);
    InterlockedExchange(&g_published_server_state,0L);
    InterlockedExchange(&g_published_server_return_logged,0L);
    InterlockedExchange(&g_published_server_assigned_logged,0L);
    g_published_server_classes.ready=false;
    InterlockedExchange(&g_server_id_mirror_requested,0L);
    InterlockedExchange(&g_server_id_mirror_state,0L);
    g_owned_client_recv_roots.ready=false;
    g_owned_server_send_roots.ready=false;
    g_owned_client_descriptors.ready=false;
    g_owned_server_descriptors.ready=false;
    g_registry_snapshot.count=0u;
    g_registry_snapshot.orderedNameHash=0u;
    g_registry_snapshot.sourceManifestMatches=false;
    g_registry_snapshot.serverIdsSequential=false;
    /* Synchronizes with the engine's first virtual call; only the
     * source object's vptr changes. Does NOT modify .text/.rdata,
     * other original data, or invoke original Init ahead of time.
     */
    previous=InterlockedCompareExchangePointer(
        (PVOID volatile*)object,(PVOID)g_shadow_vtable,(PVOID)table);
    if(previous!=table) {
        memset(&g_witness,0,sizeof(g_witness));
        return 0;
    }
    g_witness.installed=1;
    return 1;
}

/*
 * Phase1837: exact original-SHA authenticated production install
 * with separately selectable client (slot29, slot5) and server
 * (slot10) native methods. The inherited Phase1836, Phase1835 and
 * Phase1828 interfaces retain their previous opt-out behavior.
 */
int sin_phase1838_install_original(
    void *object,HMODULE original,int server_role,
    SinPhase1828Trace observer,
    int enable_client_slot29,int enable_client_slot5,
    int enable_server_slot10,int enable_server_slot9) {
    uintptr_t base;
    uintptr_t expected_object;
    uintptr_t expected_vtable;
    uintptr_t expected_init;
    void *expected_slot29=NULL;
    void *expected_slot5=NULL;
    void *expected_slot10=NULL;
    void *expected_slot9=NULL;
    const void *client_slot5_global=NULL;
    const void *server_slot10_global=NULL;
    const void *server_slot9_commandline_iat=NULL;
    if(!original || !object || !observer ||
       (server_role!=0 && server_role!=1) ||
       (enable_client_slot29!=0 && enable_client_slot29!=1) ||
       (enable_client_slot5!=0 && enable_client_slot5!=1) ||
       (enable_server_slot10!=0 && enable_server_slot10!=1) ||
       (enable_server_slot9!=0 && enable_server_slot9!=1) ||
       (server_role && (enable_client_slot29 || enable_client_slot5)) ||
       (!server_role && (enable_server_slot10 || enable_server_slot9)))
        return 0;
    if(!sin_full_original_sha256(original,server_role))
        return 0;
    base=(uintptr_t)original;
    if(base>UINTPTR_MAX-0x589050u)return 0;
    expected_object=base+(server_role?0x510650u:0x2FA4B8u);
    expected_vtable=base+(server_role?0x442EFCu:0x296C6Cu);
    expected_init=base+(server_role?0x1E7640u:0x0FE0E0u);
    if((uintptr_t)object!=expected_object)
        return 0;
    if(enable_client_slot29)
        expected_slot29=(void*)(base+0x0FDC70u);
    if(enable_client_slot5) {
        expected_slot5=(void*)(base+0x0FD990u);
        client_slot5_global=(const void*)(base+0x33FD90u);
    }
    if(enable_server_slot10) {
        expected_slot10=(void*)(base+0x1E7C30u);
        server_slot10_global=(const void*)(base+0x589050u);
    }
    if(enable_server_slot9) {
        expected_slot9=(void*)(base+0x1E7A90u);
        server_slot9_commandline_iat=(const void*)(base+0x3D2180u);
    }
    return sin_install_exact(object,(void**)expected_vtable,
                             (void*)expected_init,server_role,observer,1,
                             enable_client_slot29,expected_slot29,
                             enable_client_slot5,expected_slot5,
                             client_slot5_global,
                             enable_server_slot10,expected_slot10,
                             server_slot10_global,
                             enable_server_slot9,expected_slot9,
                             server_slot9_commandline_iat);
}
int sin_phase1837_install_original(
    void *object,HMODULE original,int server_role,
    SinPhase1828Trace observer,
    int enable_client_slot29,int enable_client_slot5,
    int enable_server_slot10) {
    return sin_phase1838_install_original(
        object,original,server_role,observer,
        enable_client_slot29,enable_client_slot5,enable_server_slot10,0);
}
int sin_phase1836_install_original(
    void *object,HMODULE original,int server_role,
    SinPhase1828Trace observer,
    int enable_client_slot29,int enable_client_slot5) {
    return sin_phase1837_install_original(
        object,original,server_role,observer,
        enable_client_slot29,enable_client_slot5,0);
}
int sin_phase1835_install_original(
    void *object,HMODULE original,int server_role,
    SinPhase1828Trace observer,int enable_client_slot29) {
    return sin_phase1837_install_original(
        object,original,server_role,observer,enable_client_slot29,0,0);
}
int sin_phase1828_install_original(
    void *object,HMODULE original,int server_role,
    SinPhase1828Trace observer) {
    return sin_phase1837_install_original(
        object,original,server_role,observer,0,0,0);
}

#ifdef SIN_PHASE1828_TEST_HOST
int sin_phase1828_install_synthetic(
    void *test_object,void **expected_test_vtable,
    void *expected_test_slot_zero,int server_role,
    SinPhase1828Trace observer) {
    return sin_install_exact(test_object,expected_test_vtable,
                             expected_test_slot_zero,server_role,observer,0,
                             0,NULL,0,NULL,NULL,0,NULL,NULL,
                             0,NULL,NULL);
}
/* Test-only opt-in replacement. No production code uses this unchecked
 * path. Callers must provide the expected synthetic slot29 address.
 */
int sin_phase1835_install_synthetic_client_slot29(
    void *test_object,void **expected_test_vtable,
    void *expected_test_slot_zero,void *expected_test_slot29,
    SinPhase1828Trace observer) {
    return sin_install_exact(test_object,expected_test_vtable,
                             expected_test_slot_zero,0,observer,0,
                             1,expected_test_slot29,0,NULL,NULL,
                             0,NULL,NULL,0,NULL,NULL);
}
/* Phase1836: synthetic host-owned pointer-global. The caller supplies
 * explicit expected original fake slot addresses; never used in retail.
 * Both slot5 and slot29 can be requested together to verify preservation.
 */
int sin_phase1836_install_synthetic_client_slot5(
    void *test_object,void **expected_test_vtable,
    void *expected_test_slot_zero,void *expected_test_slot5,
    const void *synthetic_global,int enable_slot29,
    void *expected_test_slot29,SinPhase1828Trace observer) {
    return sin_install_exact(test_object,expected_test_vtable,
                             expected_test_slot_zero,0,observer,0,
                             enable_slot29,expected_test_slot29,
                             1,expected_test_slot5,synthetic_global,
                             0,NULL,NULL,0,NULL,NULL);
}
/*
 * Phase1837: ONLY test-host fake server global, fake table and fake
 * method. Original user DLL is never opened in this EXE.
 */
int sin_phase1837_install_synthetic_server_slot10(
    void *test_object,void **expected_test_vtable,
    void *expected_test_slot_zero,void *expected_test_slot10,
    const void *synthetic_global,SinPhase1828Trace observer) {
    return sin_install_exact(test_object,expected_test_vtable,
                             expected_test_slot_zero,1,observer,0,
                             0,NULL,0,NULL,NULL,
                             1,expected_test_slot10,synthetic_global,
                             0,NULL,NULL);
}

/* Phase1856: test-only source-state byte and synthetic slot24.
 * No retail SHA bypass exists in production. Bad slot or unreadable
 * source is rejected BEFORE the fake singleton is modified.
 */
int sin_phase1856_install_synthetic_server_is_restoring(
    void *test_object,void **expected_test_table,
    void *expected_test_slot_zero,void *expected_test_slot24,
    const volatile unsigned char *synthetic_state,
    SinPhase1828Trace observer) {
    if(!test_object || !expected_test_table ||
       !expected_test_slot_zero || !expected_test_slot24 ||
       expected_test_table[24]!=expected_test_slot24 ||
       !sin_page_allows((const void*)(uintptr_t)synthetic_state,1u,0))
        return 0;
    if(!sin_install_exact(
           test_object,expected_test_table,expected_test_slot_zero,
           1,observer,0,0,NULL,0,NULL,NULL,0,NULL,NULL,0,NULL,NULL))
        return 0;
    if(!sin_phase1856_switch_server_slot24(
        expected_test_slot24,synthetic_state)) {
        sin_phase1828_restore();
        return 0;
    }
    return 1;
}

/* Test-only fake CommandLine() IAT slot, fake ICommandLine object and
 * server source vtable. Never linked into production DLLs.
 */
int sin_phase1838_install_synthetic_server_tickrate(
    void *test_object,void **expected_test_vtable,
    void *expected_test_slot_zero,void *expected_test_slot9,
    const void *synthetic_iat,int enable_server_slot10,
    void *expected_test_slot10,const void *synthetic_global,
    SinPhase1828Trace observer) {
    return sin_install_exact(test_object,expected_test_vtable,
                             expected_test_slot_zero,1,observer,0,
                             0,NULL,0,NULL,NULL,
                             enable_server_slot10,expected_test_slot10,synthetic_global,
                             1,expected_test_slot9,synthetic_iat);
}

#endif

void sin_phase1828_restore(void) {
    void *previous;
    if(!g_witness.installed || !g_witness.object ||
       !g_witness.original_vtable)
        return;
    if(!sin_page_allows(g_witness.object,sizeof(void*),1))
        return;
    previous=InterlockedCompareExchangePointer(
        (PVOID volatile*)g_witness.object,
        (PVOID)g_witness.original_vtable,
        (PVOID)g_shadow_vtable);
    /* If another module changed the object's vptr after ours,
     * do NOT overwrite its pointer or free the static shadow.
     */
    if(previous==(void*)g_shadow_vtable) {
        g_server_restoring_byte=NULL;
        InterlockedExchange(&g_server_restoring_logged,0L);
        memset(&g_witness,0,sizeof(g_witness));
    }
}
