/*
 * Phase1840 read-only, OUT-OF-PROCESS original ServerClass ID lifecycle
 * observer. Never modifies the engine, calls original code, injects a DLL,
 * suspends a thread, registers a hook, or exposes original pointer values.
 *
 * The owner script first verifies the exact unmodified original
 * server.dll SHA256 on disk; this executable separately authenticates
 * that the running game PID has loaded the EXACT expected sibling PATH.
 * Only PROCESS_VM_READ and PROCESS_QUERY_INFORMATION are requested.
 *
 * No original PE, original class names, raw pointers, class IDs or
 * memory contents are persisted to files or uploaded. Only bounded
 * counts and source name-order / ID-equivalence booleans are printed.
 *
 * This tool is Windows x86 only because the original Source 2006 PE32
 * server class list uses 32-bit pointers; it is NOT an Android runtime.
 */
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <tlhelp32.h>
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cwchar>
#include <cwctype>
#include <memory>
#include <string>
#include "class_registry_snapshot_phase1839.hpp"
#include "server_class_id_lifecycle_phase1840.hpp"

namespace {
constexpr std::uintptr_t kSourceServerClassHeadRva=0x589050u;
constexpr std::uint32_t kMaxAttempts=50u;
struct Handle final {
    HANDLE value;
    explicit Handle(HANDLE h):value(h){}
    Handle(const Handle&)=delete;
    Handle& operator=(const Handle&)=delete;
    ~Handle() {
        if(value!=nullptr && value!=INVALID_HANDLE_VALUE)
            CloseHandle(value);
    }
};
struct Args final {
    DWORD pid=0u;
    std::wstring originalPath;
    std::uint32_t samples=20u;
    DWORD intervalMs=750u;
};

bool AbsoluteFullPath(const wchar_t* path,std::wstring& result) {
    wchar_t buffer[4096]={};
    const DWORD n=GetFullPathNameW(path,4096u,buffer,nullptr);
    if(n==0u || n>=4096u)return false;
    result.assign(buffer,n);
    for(wchar_t& c:result) {
        if(c==L'/')c=L'\\';
        c=static_cast<wchar_t>(std::towlower(c));
    }
    return true;
}
bool ParseU32(const wchar_t* value,std::uint32_t min,
              std::uint32_t max,std::uint32_t& result) {
    if(value==nullptr || *value==0 || *value==L'-')return false;
    wchar_t* end=nullptr;
    const unsigned long v=std::wcstoul(value,&end,10);
    if(end==value || *end!=0 || v<min || v>max)return false;
    result=static_cast<std::uint32_t>(v);
    return true;
}
bool Parse(int argc,wchar_t**argv,Args& a) {
    if(argc!=9)return false;
    bool gotPid=false,gotPath=false,gotSamples=false,gotInterval=false;
    for(int i=1;i<argc;i+=2) {
        const wchar_t* key=argv[i];
        const wchar_t* val=argv[i+1];
        std::uint32_t number=0u;
        if(std::wcscmp(key,L"--pid")==0 && !gotPid &&
           ParseU32(val,1u,UINT32_MAX,number)) {
            a.pid=static_cast<DWORD>(number);
            gotPid=true;
        } else if(std::wcscmp(key,L"--original-server")==0 && !gotPath &&
                  AbsoluteFullPath(val,a.originalPath)) {
            gotPath=true;
        } else if(std::wcscmp(key,L"--samples")==0 && !gotSamples &&
                  ParseU32(val,2u,kMaxAttempts,number)) {
            a.samples=number;
            gotSamples=true;
        } else if(std::wcscmp(key,L"--interval-ms")==0 && !gotInterval &&
                  ParseU32(val,100u,5000u,number)) {
            a.intervalMs=number;
            gotInterval=true;
        } else {
            return false;
        }
    }
    return gotPid && gotPath && gotSamples && gotInterval;
}
struct ModuleResult final {
    bool found=false;
    bool wrongPath=false;
    std::uintptr_t moduleBase=0u;
};
ModuleResult FindSourceServerModule(DWORD pid,const std::wstring& expected) {
    ModuleResult result{};
    Handle snap(CreateToolhelp32Snapshot(
        TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32,pid));
    if(snap.value==INVALID_HANDLE_VALUE)return result;
    MODULEENTRY32W mod{};
    mod.dwSize=sizeof(mod);
    if(!Module32FirstW(snap.value,&mod))return result;
    do {
        if(_wcsicmp(mod.szModule,L"sin_original_server.dll")!=0)
            continue;
        std::wstring actual;
        if(!AbsoluteFullPath(mod.szExePath,actual) || actual!=expected) {
            result.wrongPath=true;
            return result;
        }
        result.found=true;
        result.moduleBase=reinterpret_cast<std::uintptr_t>(mod.modBaseAddr);
        return result;
    } while(Module32NextW(snap.value,&mod));
    return result;
}
struct ReaderContext final {
    HANDLE process=nullptr;
};
bool ReadSource(void* opaque,std::uint32_t address,
                void* out,std::size_t bytes) {
    auto* reader=static_cast<ReaderContext*>(opaque);
    if(reader==nullptr || reader->process==nullptr || out==nullptr)
        return false;
    SIZE_T got=0u;
    return ReadProcessMemory(
        reader->process,
        reinterpret_cast<LPCVOID>(static_cast<std::uintptr_t>(address)),
        out,static_cast<SIZE_T>(bytes),&got)!=FALSE && got==bytes;
}
const char* StageName(sin_phase1840::Stage state) {
    switch(state) {
        case sin_phase1840::Stage::SequentialAfterAssignment:
            return "sequential_after_assignment";
        case sin_phase1840::Stage::NotYetSequentialOrUnknown:
            return "not_yet_sequential_or_unknown";
        case sin_phase1840::Stage::CatalogMismatch:
            return "catalog_mismatch";
        default:return "unavailable";
    }
}
} // namespace

int wmain(int argc,wchar_t**argv) {
    Args args{};
    if(!Parse(argc,argv,args)) {
        std::fputs(
            "Usage: sin_phase1840_server_classid_observer.exe --pid <running-game-pid> "
            "--original-server <full-path-to-SHA-verified-sin_original_server.dll> "
            "--samples <2..50> --interval-ms <100..5000>\n",stderr);
        return 2;
    }
    Handle game(OpenProcess(PROCESS_VM_READ | PROCESS_QUERY_INFORMATION,
                            FALSE,args.pid));
    if(game.value==nullptr) {
        std::fprintf(stderr,
            "SERVER_CLASSID_OBSERVER_UNAVAILABLE: pid=%lu process not accessible with read-only permissions\n",
            static_cast<unsigned long>(args.pid));
        return 3;
    }
    ReaderContext reader{game.value};
    auto snapshot=std::make_unique<sin_phase1839::Snapshot>();
    bool sawValid=false;
    bool sawMismatch=false;
    std::uint32_t consecutiveComplete=0u;
    std::size_t lastMatching=static_cast<std::size_t>(-1);
    std::size_t lastCount=static_cast<std::size_t>(-1);
    bool printedPending=false;
    for(std::uint32_t sample=1u;sample<=args.samples;++sample) {
        if(WaitForSingleObject(game.value,0u)==WAIT_OBJECT_0) {
            std::printf(
                "SERVER_CLASSID_OBSERVER_PROCESS_EXITED: pid=%lu; no claim about why the user left game\n",
                static_cast<unsigned long>(args.pid));
            break;
        }
        const auto module=FindSourceServerModule(args.pid,args.originalPath);
        if(module.wrongPath) {
            std::fputs(
                "SERVER_CLASSID_OBSERVER_REFUSED: loaded original server module path does not match the SHA-verified owner sibling\n",
                stderr);
            return 4;
        }
        if(!module.found) {
            if(!printedPending) {
                std::printf("SERVER_CLASSID_MODULE_PENDING: pid=%lu\n",
                            static_cast<unsigned long>(args.pid));
                printedPending=true;
            }
        } else if(module.moduleBase>UINT32_MAX-kSourceServerClassHeadRva) {
            std::fputs(
                "SERVER_CLASSID_OBSERVER_REFUSED: invalid original PE32 relocation\n",
                stderr);
            return 5;
        } else {
            std::uint32_t head=0u;
            const auto headGlobal=static_cast<std::uint32_t>(
                module.moduleBase+kSourceServerClassHeadRva);
            if(ReadSource(&reader,headGlobal,&head,sizeof(head)) && head!=0u) {
                const auto status=sin_phase1839::Capture(
                    head,true,&ReadSource,&reader,*snapshot);
                if(status==sin_phase1839::Status::Ok) {
                    const auto a=sin_phase1840::Examine(*snapshot);
                    sawValid=true;
                    if(!a.sourceNamesMatch)sawMismatch=true;
                    if(a.matchingIds!=lastMatching || a.count!=lastCount ||
                       sample==1u) {
                        std::printf(
                            "SERVER_CLASSID_LIFECYCLE: pid=%lu sample=%lu classes=%lu source_order_match=%s ids_matching_index=%lu ids_mismatched=%lu ids_negative=%lu stage=%s\n",
                            static_cast<unsigned long>(args.pid),
                            static_cast<unsigned long>(sample),
                            static_cast<unsigned long>(a.count),
                            a.sourceNamesMatch?"True":"False",
                            static_cast<unsigned long>(a.matchingIds),
                            static_cast<unsigned long>(a.mismatchedIds),
                            static_cast<unsigned long>(a.negativeIds),
                            StageName(a.stage));
                        lastMatching=a.matchingIds;
                        lastCount=a.count;
                    }
                    if(a.stage==sin_phase1840::Stage::SequentialAfterAssignment) {
                        ++consecutiveComplete;
                        if(consecutiveComplete>=2u) {
                            std::printf(
                                "SERVER_CLASSID_POST_ASSIGNMENT_CONFIRMED: pid=%lu classes=164 sequential_ids=164 source_manifest_match=True; read-only external verification, game modules unchanged\n",
                                static_cast<unsigned long>(args.pid));
                            return 0;
                        }
                    } else {
                        consecutiveComplete=0u;
                    }
                } else {
                    consecutiveComplete=0u;
                    std::printf(
                        "SERVER_CLASSID_READER_RETRY: pid=%lu sample=%lu status=%u (no engine modification)\n",
                        static_cast<unsigned long>(args.pid),
                        static_cast<unsigned long>(sample),
                        static_cast<unsigned>(status));
                }
            } else {
                consecutiveComplete=0u;
            }
        }
        if(sample<args.samples)Sleep(args.intervalMs);
    }
    std::printf(
        "SERVER_CLASSID_POST_ASSIGNMENT_UNPROVEN: pid=%lu captured_valid=%s source_mismatch=%s; absence of proof is not a gameplay regression\n",
        static_cast<unsigned long>(args.pid),
        sawValid?"True":"False",sawMismatch?"True":"False");
    return 6;
}
