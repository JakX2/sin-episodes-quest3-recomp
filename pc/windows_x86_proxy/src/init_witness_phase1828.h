#ifndef SIN_COMPAT_WIN32_HYBRID_INIT_WITNESS_PHASE1828_H
#define SIN_COMPAT_WIN32_HYBRID_INIT_WITNESS_PHASE1828_H

/*
 * Phase1828: exact original 2006 PE32 SiN Windows game-DLL Init witness.
 *
 * The EXISTING client.dll/server.dll built proxies continue to return
 * the owner-original singleton. This opt-in, hash-pinned witness changes
 * ONLY that object's vptr to a LOCAL copy of the COMPLETE original
 * native x86 method table with slot zero replaced by an ABI-compatible
 * log/forward thunk. All other slot addresses remain original.
 *
 * The original Init ALWAYS runs. Its actual return is returned unchanged.
 * The proxy never fabricates INIT_OK or presents reconstruction as complete.
 *
 * Unlike Phase1824 host-only synthetic assembly, this can observe actual
 * engine-driven Init when the owner launches a real Windows test copy.
 *
 * No original DLL bytes are bundled with source or public CI.
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#if !defined(_M_IX86) && !defined(__i386__)
#error Phase1828 requires Win32 x86 Source 2006 thiscall ABI
#endif

#ifdef __cplusplus
extern "C" {
#endif
typedef void (__cdecl *SinPhase1828Trace)(const char *event, DWORD detail);

/* Install only after locally verifying the WHOLE original PE32 file,
 * its exact object and vtable RVAs, and original slot0 method RVA.
 *
 * role: 1=server (ServerGameDLL003), 0=client (VClient011).
 * True denotes observer installed, NOT successful original Init.
 * Every rejection leaves actual original GameDLL vptr untouched.
 */
int sin_phase1828_install_original(
    void *actual_original_interface,
    HMODULE verified_original_module,
    int server_role,
    SinPhase1828Trace observer);

/* Phase1835: independently recompile ORIGINAL VClient011 vtable slot29
 * only when enable_client_slot29=1, original whole-DLL SHA matches, and
 * the complete original singleton/vtable/slot29 address checks pass.
 * The default older API still changes ONLY slot0, unchanged.
 */
int sin_phase1835_install_original(
    void *actual_original_interface,
    HMODULE original_module,
    int server_role,
    SinPhase1828Trace observer,
    int enable_client_slot29);

/* Phase1836: optionally replace source-authenticated VClient011 slot5
 * GetAllClasses() with an independent x86 getter that reads the current
 * relocated original BSS ClientClass-list pointer, on EACH invocation.
 * This is a hybrid state adapter, not an independent ClientClass registry.
 * The existing slot29 GetSpriteSize opt-in remains independently selectable.
 * Requires exact full original owner DLL SHA, complete original singleton
 * layout, slot5 VA and a committed readable original global pointer.
 */
int sin_phase1836_install_original(
    void *actual_original_interface,
    HMODULE original_module,
    int server_role,
    SinPhase1828Trace observer,
    int enable_client_slot29,
    int enable_client_slot5);

/* Phase1837: server-side source-authenticated GetAllServerClasses()
 * (ServerGameDLL003 slot10) on a separate default-disabled opt-in.
 * Reads the current relocated original server zero-fill BSS pointer.
 * Requires whole-original file SHA, 31-slot vtable and exact slot10
 * RVA plus committed readable runtime pointer-global. No original
 * game bytes embedded in compiled proxy; all other methods delegate.
 */
int sin_phase1837_install_original(
    void *actual_original_interface,
    HMODULE original_module,
    int server_role,
    SinPhase1828Trace observer,
    int enable_client_slot29,
    int enable_client_slot5,
    int enable_server_slot10);

/* Phase1838: independently rebuilt IServerGameDLL::GetTickInterval()
 * at original server slot9. Uses original engine ICommandLine API
 * (not original server method), reproducing -tickrate >10 override
 * or fallback 0.015f. Strict whole-original server SHA, source
 * slot9 RVA and readable original CommandLine IAT pointer required.
 * This remains a hybrid engine-dependent implementation.
 */
int sin_phase1838_install_original(
    void *actual_original_interface,
    HMODULE original_module,
    int server_role,
    SinPhase1828Trace observer,
    int enable_client_slot29,
    int enable_client_slot5,
    int enable_server_slot10,
    int enable_server_slot9);

/* Phase1856: extra optional independently compiled original 2006
 * ServerGameDLL003 slot24 IsRestoring() native x86 method.
 * The SHA-authenticated original method returns ONE volatile byte
 * from the original module's current BSS save/restore state.
 * This substitutes the method, NOT its mutable game state.
 * Requires prior successful exact authenticated server Init install.
 * A mismatched slot, module, vtable or unreadable byte fails closed.
 */
int sin_phase1856_enable_server_is_restoring(HMODULE original_module);

/* Phase1839: opt-in, read-only snapshot into our OWN C++ data, without
 * altering the original GetAllClasses/GetAllServerClasses return value.
 * Requires prior successful authentic whole-original SHA/vtable install
 * and relevant independently compiled class-list getter.
 * No pointer, creator or RecvTable is stored in this registry snapshot.
 */
int sin_phase1839_enable_registry_snapshot(void);

/* Phase1841: independently build ABI-sized 24B/20B descriptor images
 * in native proxy-owned memory. Requires source-authenticated Phase1839
 * snapshot and real opt-in; UNRESOLVED creator/RecvTable/SendTable fields
 * are NULL and these images must NEVER be returned to Source engine.
 */
int sin_phase1841_enable_owned_class_descriptors(void);

/* Phase1842 private own 20-byte SendTable/RecvTable root name/count
 * images. Unresolved prop arrays remain NULL, NEVER engine-published.
 */
int sin_phase1842_enable_owned_network_roots(void);
/* Phase1846: optional private copies of all 939 class-root RecvProps or
 * 858 class-root SendProps in our own stable PE32 memory. Property names
 * are owned; ORIGINAL child-table/callback/proxy pointers are borrowed.
 * NEVER engine-published; same authentication as Phase1842 metadata.
 */
int sin_phase1846_enable_owned_network_property_images(void);

/* Phase1843: SHA-gated client ONLY, reconstruct and RETURN 191 owned
 * class descriptors to the real Source engine using original validated
 * creator/EventCreator and RecvTable pointers. Requires all 1839-1842
 * opt-ins; no original class nodes or networking tables are modified.
 * The server class getter is never replaced with owned nodes.
 */
int sin_phase1843_enable_published_client_classes(void);
/* Phase1844: SHA-gated server-only live 164-node ServerClass handoff.
 * Borrow original SendTables; leave original static IDs untouched.
 * Requires the same registry/descriptors/root source validation chain.
 */
int sin_phase1844_enable_published_server_classes(void);
/* Phase1845: separate explicit SHA-gated compatibility switch. Once
 * engine assigns 0..163 to OWN ServerClass nodes, validate and mirror
 * ONLY the IDs back to the original static ServerClass descriptors.
 */
int sin_phase1845_enable_server_classid_mirror(void);

/* If still installed, restore the original singleton's exact vptr.
 * Called from proxy DLL_PROCESS_DETACH on explicit FreeLibrary only.
 */
void sin_phase1828_restore(void);

#ifdef SIN_PHASE1828_TEST_HOST
/* ONLY in private non-retail CI synthetic module build.
 * No game DLL or original SHA pin; returns false if object/vtable/slot
 * differ from injected EXPECTED TEST pointer values.
 */
/* Phase1831 ONLY original-free synthetic memory safety regression.
 * Return: 0=zero, 1=nonnull/nonzero, 2=unreadable/overflow.
 * Never exports any raw original memory content or pointer.
 */
DWORD sin_phase1831_test_source_flag(
    const void* synthetic_host_base,DWORD offset,int read_one_byte);

int sin_phase1828_install_synthetic(
    void *test_object,void **expected_test_vtable,
    void *expected_test_slot_zero,int server_role,
    SinPhase1828Trace observer);

/* Original-free native ABI regression; production never calls this. */
int sin_phase1835_install_synthetic_client_slot29(
    void *test_object,void **expected_test_vtable,
    void *expected_test_slot_zero,void *expected_test_slot29,
    SinPhase1828Trace observer);

/* Test-only fake BSS pointer global and host vtable. Never in DLL. */
int sin_phase1836_install_synthetic_client_slot5(
    void *test_object,void **expected_test_vtable,
    void *expected_test_slot_zero,void *expected_test_slot5,
    const void *synthetic_global,int enable_slot29,
    void *expected_test_slot29,SinPhase1828Trace observer);

/* Phase1837 synthetic-only host-owned server table and global. */
int sin_phase1837_install_synthetic_server_slot10(
    void *test_object,void **expected_test_vtable,
    void *expected_test_slot_zero,void *expected_test_slot10,
    const void *synthetic_global,SinPhase1828Trace observer);

/* Phase1856 original-free x86 slot24 IsRestoring() dynamic-byte
 * replacement with strict synthetic source method/value gates.
 * The production function NEVER permits this bypass.
 */
int sin_phase1856_install_synthetic_server_is_restoring(
    void *test_object,void **expected_test_table,
    void *expected_test_slot_zero,void *expected_test_slot24,
    const volatile unsigned char *synthetic_state,
    SinPhase1828Trace observer);

/* Test-only fake CommandLine IAT, source table, and optional slot10. */
int sin_phase1838_install_synthetic_server_tickrate(
    void *test_object,void **expected_test_vtable,
    void *expected_test_slot_zero,void *expected_test_slot9,
    const void *synthetic_iat,int enable_server_slot10,
    void *expected_test_slot10,const void *synthetic_global,
    SinPhase1828Trace observer);

/* Phase1839: test-only bypass of retail SHA gate on fabricated host
 * Win32 class records, never exported from production proxy DLLs. */
int sin_phase1839_enable_registry_snapshot_test(void);

/* Synthetic-only equivalent, no retail source SHA claims. */
int sin_phase1841_enable_owned_class_descriptors_test(void);

/* Original-free fake native client/server class-list integration only. */
int sin_phase1842_enable_owned_network_roots_test(void);
int sin_phase1846_enable_owned_network_property_images_test(void);
/* Native fake-original Win32 test only, never production SHA bypass. */
int sin_phase1843_enable_published_client_classes_test(void);
int sin_phase1844_enable_published_server_classes_test(void);
int sin_phase1845_enable_server_classid_mirror_test(void);
#endif

#ifdef __cplusplus
}
#endif
#endif
