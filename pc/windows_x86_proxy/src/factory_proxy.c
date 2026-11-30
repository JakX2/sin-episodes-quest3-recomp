/*
 * Windows x86 PC engine-loading compatibility seam.
 *
 * Exports the real SiN 2006 factory name and delegates to an owner-provided
 * original DLL in the same directory. This deliberately does not fabricate
 * an IServerGameDLL / IBaseClientDLL vtable or pretend to rebuild gameplay.
 * Never call LoadLibrary from DllMain.
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include "init_witness_phase1828.h"

#if defined(SIN_PC_PROXY_SERVER) == defined(SIN_PC_PROXY_CLIENT)
#error "Specify exactly one PC proxy role"
#endif

#if defined(SIN_PC_PROXY_SERVER)
#define SIN_ORIGINAL_DLL L"sin_original_server.dll"
#define SIN_ROLE_NAME "server"
#else
#define SIN_ORIGINAL_DLL L"sin_original_client.dll"
#define SIN_ROLE_NAME "client"
#endif

typedef void *(__cdecl *SinCreateInterfaceFn)(const char *, int *);
static HMODULE sin_self = NULL;
static HMODULE sin_original = NULL;
static SinCreateInterfaceFn sin_original_factory = NULL;
static INIT_ONCE sin_initialize_once = INIT_ONCE_STATIC_INIT;
static void sin_trace_event(const char *phase, const char *name, DWORD detail);

BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID reserved) {
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) {
        sin_self = (HMODULE)instance;
        DisableThreadLibraryCalls(instance);
    } else if (reason==DLL_PROCESS_DETACH && reserved==NULL) {
        /* Explicit FreeLibrary: unhook the ORIGINAL singleton before our
         * synthetic slot-zero thunk code leaves the address space.
         * During process exit the OS tears down the whole image instead.
         */
        sin_phase1828_restore();
    }
    return TRUE;
}

static BOOL CALLBACK sin_initialize_original(PINIT_ONCE once, PVOID parameter,
                                              PVOID *context) {
    wchar_t dll_path[4096];
    wchar_t *separator;
    const wchar_t *original_name = SIN_ORIGINAL_DLL;
    DWORD length;
    size_t available, name_length;
    FARPROC entry;

    (void)once;
    (void)parameter;
    (void)context;

    length = GetModuleFileNameW(sin_self, dll_path,
                                (DWORD)(sizeof(dll_path) / sizeof(dll_path[0])));
    if (length == 0 || length >= (DWORD)(sizeof(dll_path) / sizeof(dll_path[0])))
        return FALSE;
    separator = wcsrchr(dll_path, L'\\');
    if (separator == NULL)
        return FALSE;
    name_length = wcslen(original_name);
    available = (size_t)((dll_path +
        (sizeof(dll_path) / sizeof(dll_path[0]))) - (separator + 1));
    if (available <= name_length)
        return FALSE;
    memcpy(separator + 1, original_name,
           (name_length + 1U) * sizeof(wchar_t));

    /* Absolute, sibling-file path avoids recursive loading of our own DLL.
     * LOAD_WITH_ALTERED_SEARCH_PATH keeps the original's dependencies local.
     */
    sin_original = LoadLibraryExW(dll_path, NULL, LOAD_WITH_ALTERED_SEARCH_PATH);
    if (sin_original == NULL) {
        sin_trace_event("original-load-failed", NULL, GetLastError());
        return FALSE;
    }
    entry = GetProcAddress(sin_original, "CreateInterface");
    if (entry == NULL) {
        sin_trace_event("original-factory-export-missing", NULL, GetLastError());
        return FALSE;
    }
    sin_original_factory = (SinCreateInterfaceFn)entry;
    sin_trace_event("original-load-ok", NULL, 0U);
    return TRUE;
}

/* Both trace channels are explicitly opt-in and never modify factory
 * behavior. File tracing is useful for real engine launches where no debugger
 * is attached, unlike OutputDebugStringA alone.
 *
 * The log is always in the user's Win32 TEMP directory, named
 * sin-pc-proxy-<PID>.log. No arbitrary path or original binary bytes are read
 * from the environment. No logging is performed in DllMain.
 */
static int sin_trace_enabled(const char *variable) {
    char value[2] = {0, 0};
    DWORD n = GetEnvironmentVariableA(variable, value, (DWORD)sizeof(value));
    return n == 1 && value[0] == '1';
}

static void sin_trace_file(const char *line) {
    wchar_t path[MAX_PATH];
    wchar_t leaf[80];
    DWORD n = GetTempPathW((DWORD)(sizeof(path) / sizeof(path[0])), path);
    size_t used, extra;
    int formatted;
    HANDLE file;
    DWORD written;
    if (n == 0 || n >= (DWORD)(sizeof(path) / sizeof(path[0])))
        return;
    formatted = swprintf(leaf, sizeof(leaf) / sizeof(leaf[0]),
                         L"sin-pc-proxy-%lu.log",
                         (unsigned long)GetCurrentProcessId());
    if (formatted <= 0 || (size_t)formatted >= sizeof(leaf)/sizeof(leaf[0]))
        return;
    used = wcslen(path);
    extra = wcslen(leaf);
    if (used + extra >= sizeof(path)/sizeof(path[0]))
        return;
    memcpy(path + used, leaf, (extra + 1U) * sizeof(wchar_t));
    file = CreateFileW(path, FILE_APPEND_DATA,
                       FILE_SHARE_READ | FILE_SHARE_WRITE,
                       NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE)
        return;
    (void)WriteFile(file, line, (DWORD)strlen(line), &written, NULL);
    CloseHandle(file);
}

/* 'detail' is Win32 GetLastError for load failures or the CreateInterface
 * return status. No original function pointers, addresses or filesystem paths
 * are written. Raw interface names are sanitized to prevent forged log lines.
 */
static void sin_trace_event(const char *phase, const char *name, DWORD detail) {
    char safe_name[121];
    char line[360];
    size_t i;
    int debug_enabled = sin_trace_enabled("SIN_PC_PROXY_TRACE");
    int file_enabled = sin_trace_enabled("SIN_PC_PROXY_TRACE_FILE");
    if (!debug_enabled && !file_enabled)
        return;
    if (name == NULL)
        name = "<none>";
    for (i = 0; i < sizeof(safe_name)-1U && name[i] != '\0'; ++i) {
        unsigned char ch = (unsigned char)name[i];
        safe_name[i] = (ch >= 32U && ch <= 126U) ? (char)ch : '?';
    }
    safe_name[i] = '\0';
    (void)snprintf(line, sizeof(line),
                   "[SiN PC proxy] role=%s phase=%s name=%s detail=%lu\n",
                   SIN_ROLE_NAME, phase, safe_name, (unsigned long)detail);
    if (debug_enabled)
        OutputDebugStringA(line);
    if (file_enabled)
        sin_trace_file(line);
}
// Source 2006 PE32 slot-zero Init remains ORIGINAL. This logging callback
// is entered only on a genuine engine-driven Init virtual invocation.
// Unlike factory-only traces, a nonzero result here is a direct
// original GameDLL Init return, NOT proof a level/player booted.
static void __cdecl sin_proxy_log_original_init(
    const char *event,DWORD original_result) {
#if defined(SIN_PC_PROXY_SERVER)
    sin_trace_event(event,"ServerGameDLL003",original_result);
#else
    sin_trace_event(event,"VClient011",original_result);
#endif
}

#if defined(SIN_PC_PROXY_SERVER)
/* Phase615: optional, read-only Grunt bridge load probe.
 * This does NOT hook IServerGameDLL, call NPC methods, change game factories,
 * or execute from DllMain. The engine continues to use the original DLL.
 * The only accepted library path is a fixed DLL beside this proxy, never a
 * user-supplied search path. Missing/invalid bridge must not block the game.
 */
#define SIN_GRUNT_BRIDGE_DLL L"sin_grunt_behavior_c_abi.dll"
typedef unsigned int (__cdecl *SinGruntVersionFn)(void);
static INIT_ONCE sin_grunt_probe_once = INIT_ONCE_STATIC_INIT;
static HMODULE sin_grunt_bridge = NULL;

static BOOL CALLBACK sin_probe_grunt_bridge(PINIT_ONCE once, PVOID parameter,
                                            PVOID *context) {
    static const char *const required[] = {
        "sin_grunt_behavior_abi_version_v1",
        "sin_grunt_behavior_create_v1",
        "sin_grunt_behavior_destroy_v1",
        "sin_grunt_behavior_step_v1",
        "sin_grunt_behavior_snapshot_v1"
    };
    wchar_t dll_path[4096];
    wchar_t *slash;
    size_t available, name_length, i;
    DWORD length;
    HMODULE candidate;
    FARPROC version_export;
    unsigned int version;

    (void)once; (void)parameter; (void)context;
    length = GetModuleFileNameW(sin_self, dll_path,
                   (DWORD)(sizeof(dll_path) / sizeof(dll_path[0])));
    if (length == 0 ||
        length >= (DWORD)(sizeof(dll_path) / sizeof(dll_path[0]))) {
        sin_trace_event("grunt-bridge-path-failed", NULL, GetLastError());
        return TRUE;
    }
    slash = wcsrchr(dll_path, L'\\');
    if (slash == NULL) {
        sin_trace_event("grunt-bridge-path-failed", NULL, 0U);
        return TRUE;
    }
    available = (size_t)((dll_path + sizeof(dll_path)/sizeof(dll_path[0]))
                         - (slash + 1));
    name_length = wcslen(SIN_GRUNT_BRIDGE_DLL);
    if (available <= name_length) {
        sin_trace_event("grunt-bridge-path-too-long", NULL, 0U);
        return TRUE;
    }
    memcpy(slash + 1, SIN_GRUNT_BRIDGE_DLL,
           (name_length + 1U) * sizeof(wchar_t));

    candidate = LoadLibraryExW(dll_path, NULL, LOAD_WITH_ALTERED_SEARCH_PATH);
    if (candidate == NULL) {
        sin_trace_event("grunt-bridge-load-failed", NULL, GetLastError());
        return TRUE;
    }
    for (i=0; i<sizeof(required)/sizeof(required[0]); ++i) {
        if (GetProcAddress(candidate, required[i]) == NULL) {
            sin_trace_event("grunt-bridge-export-missing", NULL, (DWORD)i);
            (void)FreeLibrary(candidate);
            return TRUE;
        }
    }
    version_export = GetProcAddress(candidate, required[0]);
    version = ((SinGruntVersionFn)version_export)();
    if (version != 1U) {
        sin_trace_event("grunt-bridge-version-rejected", NULL, (DWORD)version);
        (void)FreeLibrary(candidate);
        return TRUE;
    }
    sin_grunt_bridge = candidate;
    sin_trace_event("grunt-bridge-ready", NULL, (DWORD)version);
    return TRUE;
}
/* Phase620: optional SEPARATE native-host C ABI validation in the same
 * original-game factory process. No session is created here: the original
 * game does not delegate NPC ownership to this probe.
 */
#define SIN_GRUNT_NATIVE_HOST_DLL L"sin_grunt_native_host_c_abi.dll"
typedef unsigned int (__cdecl *SinGruntNativeHostVersionFn)(void);
static INIT_ONCE sin_grunt_native_probe_once = INIT_ONCE_STATIC_INIT;
static HMODULE sin_grunt_native_host_bridge = NULL;

static BOOL CALLBACK sin_probe_grunt_native_host(PINIT_ONCE once,
                                                 PVOID parameter,
                                                 PVOID *context) {
    static const char *const required[] = {
        "sin_grunt_native_abi_version_v1",
        "sin_grunt_native_create_v1",
        "sin_grunt_native_destroy_v1",
        "sin_grunt_native_attach_v1",
        "sin_grunt_native_step_v1",
        "sin_grunt_native_snapshot_v1",
        "sin_grunt_native_detach_v1"
    };
    wchar_t dll_path[4096];
    wchar_t *slash;
    size_t available, name_length, i;
    DWORD length;
    HMODULE candidate;
    FARPROC version_export;
    unsigned int version;

    (void)once; (void)parameter; (void)context;
    length = GetModuleFileNameW(sin_self, dll_path,
                  (DWORD)(sizeof(dll_path) / sizeof(dll_path[0])));
    if (length == 0 ||
        length >= (DWORD)(sizeof(dll_path) / sizeof(dll_path[0]))) {
        sin_trace_event("grunt-native-host-path-failed", NULL, GetLastError());
        return TRUE;
    }
    slash = wcsrchr(dll_path, L'\\');
    if (slash == NULL) {
        sin_trace_event("grunt-native-host-path-failed", NULL, 0U);
        return TRUE;
    }
    available = (size_t)((dll_path + sizeof(dll_path)/sizeof(dll_path[0]))
                         - (slash + 1));
    name_length = wcslen(SIN_GRUNT_NATIVE_HOST_DLL);
    if (available <= name_length) {
        sin_trace_event("grunt-native-host-path-too-long", NULL, 0U);
        return TRUE;
    }
    memcpy(slash + 1, SIN_GRUNT_NATIVE_HOST_DLL,
           (name_length + 1U) * sizeof(wchar_t));

    candidate = LoadLibraryExW(dll_path, NULL, LOAD_WITH_ALTERED_SEARCH_PATH);
    if (candidate == NULL) {
        sin_trace_event("grunt-native-host-load-failed", NULL, GetLastError());
        return TRUE;
    }
    for (i=0; i<sizeof(required)/sizeof(required[0]); ++i) {
        if (GetProcAddress(candidate, required[i]) == NULL) {
            sin_trace_event("grunt-native-host-export-missing", NULL, (DWORD)i);
            (void)FreeLibrary(candidate);
            return TRUE;
        }
    }
    version_export = GetProcAddress(candidate, required[0]);
    version = ((SinGruntNativeHostVersionFn)version_export)();
    if (version != 1U) {
        sin_trace_event("grunt-native-host-version-rejected", NULL,
                        (DWORD)version);
        (void)FreeLibrary(candidate);
        return TRUE;
    }
    sin_grunt_native_host_bridge = candidate;
    sin_trace_event("grunt-native-host-ready", NULL, (DWORD)version);
    return TRUE;
}
#endif

/* Exported with the undecorated name CreateInterface via the .def file.
 * Return values and success/failure codes belong to the actual original.
 */
void *__cdecl CreateInterface(const char *name, int *return_code) {
    void *instance;
    if (return_code != NULL)
        *return_code = 1; /* IFACE_FAILED */
    if (name == NULL) {
        sin_trace_event("null-factory-name", NULL, 1U);
        return NULL;
    }
    sin_trace_event("request", name, 0U);
    if (!InitOnceExecuteOnce(&sin_initialize_once,
                            sin_initialize_original, NULL, NULL)) {
        sin_trace_event("original-init-failed", name, 1U);
        return NULL;
    }
    if (sin_original_factory == NULL) {
        sin_trace_event("original-factory-unavailable", name, 1U);
        return NULL;
    }
#if defined(SIN_PC_PROXY_SERVER)
    /* Exact opt-in, once per server proxy instance; even a failed probe must
     * leave original CreateInterface forwarding fully unchanged. */
    if (sin_trace_enabled("SIN_PC_GRUNT_BRIDGE_PROBE")) {
        if (!InitOnceExecuteOnce(&sin_grunt_probe_once,
                                 sin_probe_grunt_bridge, NULL, NULL))
            sin_trace_event("grunt-bridge-initonce-failed", NULL, GetLastError());
    }
#endif
#if defined(SIN_PC_PROXY_SERVER)
    /* Separate opt-in: loading a host ABI never calls its attach/step.
     * It is not evidence that the game has engine-owned Grunt callbacks.
     */
    if (sin_trace_enabled("SIN_PC_GRUNT_NATIVE_HOST_PROBE")) {
        if (!InitOnceExecuteOnce(&sin_grunt_native_probe_once,
                                 sin_probe_grunt_native_host, NULL, NULL))
            sin_trace_event("grunt-native-host-initonce-failed",
                            NULL, GetLastError());
    }
#endif
    instance = sin_original_factory(name, return_code);
    /* Original game boot path: NEVER claim an Init success without
     * the engine actually invoking slot0 of the original singleton.
     * With no explicit environment opt-in, exact original factory
     * forwarding is unchanged. With opt-in, a complete on-disk
     * original game SHA256 and original object/vtable/function RVAs
     * MUST match before one original writable vptr may be swapped.
     * Every other original virtual method is still byte-for-byte
     * delegated, with the original 'this' pointer unchanged.
     */
    if(instance!=NULL && sin_trace_enabled("SIN_PC_INIT_WITNESS")) {
#if defined(SIN_PC_PROXY_SERVER)
        const int match=strcmp(name,"ServerGameDLL003")==0;
        const int server_role=1;
#else
        const int match=strcmp(name,"VClient011")==0;
        const int server_role=0;
#endif
        if(match) {
            /* The independent Phase1835 slot29 GetSpriteSize() and
             * Phase1836 slot5 GetAllClasses() are SEPARATE opt-ins.
             * Only the original's exact SHA-pinned VClient011 singleton
             * can enable either, never the server or fake retail builds.
             * All other game methods retain original vtable pointers.
             */
            const int recompile_slot29=!server_role &&
                sin_trace_enabled("SIN_PC_RECOMPILE_CLIENT_SLOT29");
            const int recompile_slot5=!server_role &&
                sin_trace_enabled("SIN_PC_RECOMPILE_CLIENT_GET_ALL_CLASSES");
            /* Phase1837: an independent ORIGINAL server module slot10
             * (IServerGameDLL::GetAllServerClasses). This is never
             * installed for VClient011 or without an Init witness.
             */
            const int recompile_server_slot10=server_role &&
                sin_trace_enabled("SIN_PC_RECOMPILE_SERVER_GET_ALL_CLASSES");
            /* Phase1838: original-authenticated native server slot9
             * tick interval, separately opted in. Default server and
             * both prior independent client methods unchanged.
             */
            const int recompile_server_slot9=server_role &&
                sin_trace_enabled("SIN_PC_RECOMPILE_SERVER_TICK_INTERVAL");
            /* Phase1856: independently compiled server slot24
             * IsRestoring() reads the live ORIGINAL state byte without
             * invoking the commercial method. SHA/vtable/slot checks
             * are required after the original Init observer installs.
             * The new replacement is default OFF.
             */
            const int recompile_server_slot24=server_role &&
                sin_trace_enabled("SIN_PC_RECOMPILE_SERVER_IS_RESTORING");
            const int installed=sin_phase1838_install_original(
                instance,sin_original,server_role,sin_proxy_log_original_init,
                recompile_slot29,recompile_slot5,
                recompile_server_slot10,recompile_server_slot9);
            const int server_slot24_installed=
                installed && recompile_server_slot24 &&
                sin_phase1856_enable_server_is_restoring(sin_original);
            sin_trace_event(installed?"init-witness-armed":
                "init-witness-unavailable",name,(DWORD)(installed?0u:1u));
            if(recompile_slot29)
                sin_trace_event(installed?"client-slot29-recompiled-armed":
                    "client-slot29-recompiled-unavailable",name,
                    installed?48u:1u);
            if(recompile_slot5)
                sin_trace_event(installed?"client-slot5-recompiled-armed":
                    "client-slot5-recompiled-unavailable",name,
                    installed?5u:1u);
            if(recompile_server_slot10)
                sin_trace_event(installed?"server-slot10-recompiled-armed":
                    "server-slot10-recompiled-unavailable",name,
                    installed?10u:1u);
            if(recompile_server_slot9)
                sin_trace_event(installed?"server-slot9-recompiled-armed":
                    "server-slot9-recompiled-unavailable",name,
                    installed?9u:1u);
            if(recompile_server_slot24)
                sin_trace_event(server_slot24_installed?
                    "server-slot24-recompiled-armed":
                    "server-slot24-recompiled-unavailable",name,
                    server_slot24_installed?24u:1u);
            /* Phase1839: optional, SHA-gated OWNED metadata snapshot
             * of the original live class linked lists. It is
             * read-only and the getter still returns the exact
             * same original pointer to the Source engine.
             */
            if(sin_trace_enabled("SIN_PC_CLASS_REGISTRY_SNAPSHOT")) {
                const int armed=installed &&
                    sin_phase1839_enable_registry_snapshot();
                sin_trace_event(
                    server_role?(armed?"server-registry-snapshot-armed":
                                   "server-registry-snapshot-unavailable"):
                                (armed?"client-registry-snapshot-armed":
                                   "client-registry-snapshot-unavailable"),
                    name,armed?1u:0u);
            }
            /* Phase1841: separately opted-in OWNED class-descriptor
             * construction. Unlike GetAllClasses, these native objects
             * have NULL creators and NULL RecvTable/SendTable pointers.
             * They are private, never engine-published or returned.
             */
            if(sin_trace_enabled("SIN_PC_OWN_CLASS_DESCRIPTORS")) {
                const int armed=installed &&
                    sin_phase1841_enable_owned_class_descriptors();
                sin_trace_event(
                    server_role?(armed?"server-own-descriptor-armed":
                                   "server-own-descriptor-unavailable"):
                                (armed?"client-own-descriptor-armed":
                                   "client-own-descriptor-unavailable"),
                    name,armed?1u:0u);
            }
            /* Phase1842: authenticated, separately enabled 20-byte
             * RecvTable/SendTable ROOTS: source names and declared
             * counts only. Properties/callback pointers remain NULL,
             * and these incomplete roots are NEVER engine-published.
             */
            if(sin_trace_enabled("SIN_PC_OWN_NETWORK_ROOTS")) {
                const int armed=installed &&
                    sin_phase1842_enable_owned_network_roots();
                sin_trace_event(
                    server_role?(armed?"server-own-network-roots-armed":
                                   "server-own-network-roots-unavailable"):
                                (armed?"client-own-network-roots-armed":
                                   "client-own-network-roots-unavailable"),
                    name,armed?1u:0u);
            }
            /* Phase1846: separately optional, strictly private property
             * record copies. Raw descriptor names become own pointers;
             * networking and engine-facing tables remain unchanged.
             */
            if(sin_trace_enabled("SIN_PC_COPY_OWN_NETWORK_PROPERTIES")) {
                const int armed=installed &&
                    sin_phase1846_enable_owned_network_property_images();
                sin_trace_event(
                    server_role?(armed?"server-own-root-props-armed":
                                       "server-own-root-props-unavailable"):
                                (armed?"client-own-root-props-armed":
                                       "client-own-root-props-unavailable"),
                    name,armed?1u:0u);
            }
            /* Phase1844: independent opt-in for real 164-node server
             * Source engine class-list handoff. Client flag is separate;
             * malformed source SendTables cause original-pointer fallback.
             */
            if(server_role &&
               sin_trace_enabled("SIN_PC_PUBLISH_SERVER_CLASSES")) {
                const int armed=installed &&
                    sin_phase1844_enable_published_server_classes();
                sin_trace_event(armed?"server-published-class-list-armed":
                                "server-published-class-list-unavailable",
                                name,armed?1u:0u);
            }
            /* Phase1845: optional class-ID compatibility for server
             * networkable GetServerClass() static original addresses.
             * Only the original 164 class ID words are synchronized,
             * after both snapshot and engine-owned ID assignment pass.
             */
            if(server_role &&
               sin_trace_enabled("SIN_PC_MIRROR_SERVER_CLASSIDS")) {
                const int armed=installed &&
                    sin_phase1845_enable_server_classid_mirror();
                sin_trace_event(armed?"server-source-classid-mirror-armed":
                                "server-source-classid-mirror-unavailable",
                                name,armed?1u:0u);
            }
            /* Phase1843: opt-in real client class-list ownership test.
             * The client getter will return 191 OWNED class nodes and
             * copy only authenticated original creator/RecvTable pointers.
             * The original server getter and class list are unchanged.
             */
            if(!server_role &&
               sin_trace_enabled("SIN_PC_PUBLISH_CLIENT_CLASSES")) {
                const int armed=installed &&
                    sin_phase1843_enable_published_client_classes();
                sin_trace_event(armed?"client-published-class-list-armed":
                                "client-published-class-list-unavailable",
                                name,armed?1u:0u);
            }
        }
    }
    sin_trace_event(instance != NULL ? "result-object" : "result-null",
                    name, return_code != NULL ? (DWORD)(*return_code) : 0xffffffffU);
    return instance;
}
