// Phase1819 owner-only authenticated 2006 PE32 SiN server gamma witness.
//
// Public CI compiles this native Win32 x86 tool and runs --self-test.
// It NEVER loads/executes original server.dll without exact owner
// opt-in AND whole original retail SHA256 verification first.
//
// Owner usage in an isolated trusted Windows x86 environment:
//   sin_phase1819_owner_gamma_compare.exe
//       --owner-execute-sha-pinned-original "C:\SiN\bin\server.dll"
//
// It loads the original owner-held DLL (DllMain also runs), invokes
// ONLY two source-authenticated private math functions (49B sine,
// 833B gamma) by ASLR-adjusted RVA, snapshots the contiguous original
// 34,048-byte gamma+sine+exponent globals, and compares against our
// portable numerical host. It prints per-table mismatch COUNTS,
// NEVER original values, private code bytes or process pointers.
//
// This is not a game boot test; it can fail if the installed game's
// retail runtime dependencies are missing. Run only on a trusted
// owner-controlled machine and a disposable process.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "sin_compat/phase100_sha256.hpp"
#include "sin_compat/original_gamma_numeric_host_phase1818.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>
#if !defined(_M_IX86) && !defined(__i386__)
#error Phase1819 owner private original game DLL mathematical witness requires x86 Win32.
#endif
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>

namespace digest=sin_compat::phase100;
namespace gamma_model=sin_compat::original_gamma_numeric_host_phase1818;
namespace layout=sin_compat::original_math_lut_layout_phase1817;
namespace {
constexpr char kExactOriginalServerSha[]=
 "568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650";
constexpr std::size_t kMaxOwnerFile=16u*1024u*1024u;
constexpr std::uintptr_t kOriginalSineRva=0x268910u;
constexpr std::uintptr_t kOriginalGammaRva=0x26CDA0u;
constexpr std::uintptr_t kOriginalMathGlobalRva=0x5800A8u;

bool ReadFileBounded(const char* path,std::vector<std::uint8_t>& result) {
    std::FILE* source=nullptr;
    if(fopen_s(&source,path,"rb")!=0 || !source)return false;
    bool ok=std::fseek(source,0,SEEK_END)==0;
    const auto length=ok?std::ftell(source):-1l;
    if(length<=0l||static_cast<unsigned long>(length)>kMaxOwnerFile)ok=false;
    if(ok && std::fseek(source,0,SEEK_SET)!=0)ok=false;
    if(ok) {
        result.resize(static_cast<std::size_t>(length));
        ok=std::fread(result.data(),1u,result.size(),source)==result.size()
           && !std::ferror(source);
    }
    std::fclose(source);
    return ok;
}
void HexDigest(const digest::Digest256& original,char (&hex)[65]) noexcept {
    constexpr char alphabet[]="0123456789abcdef";
    for(std::size_t i=0u;i<original.size();++i) {
        hex[2u*i]=alphabet[original[i]>>4u];
        hex[2u*i+1u]=alphabet[original[i]&15u];
    }
    hex[64u]='\0';
}
bool ExpectedRetailHash(const std::vector<std::uint8_t>& file) noexcept {
    if(file.empty())return false;
    const auto output=digest::sha256(file.data(),file.size());
    char hex[65]{};
    HexDigest(output,hex);
    return std::strcmp(hex,kExactOriginalServerSha)==0;
}
using SineFn=void (__cdecl*)();
using GammaFn=void (__cdecl*)(float,float,float,std::int32_t);
static_assert(sizeof(SineFn)==sizeof(std::uintptr_t));
static_assert(sizeof(GammaFn)==sizeof(std::uintptr_t));

// Keep SEH in a function without C++ objects requiring unwinding,
// preventing MSVC C2712 under /EHsc. This will NOT catch every
// possible failure of DLL initialization or external dependencies.
bool ExecuteOriginalSourceMath(SineFn sine,GammaFn gam) noexcept {
    if(!sine||!gam)return false;
    __try {
        sine();
        gam(2.2f,2.2f,0.0f,2);
        return true;
    } __except(EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
template <typename Function>
Function FromOriginalRva(HMODULE original,std::uintptr_t rva) noexcept {
    const auto address=reinterpret_cast<std::uintptr_t>(original)+rva;
    Function fn=nullptr;
    static_assert(sizeof(fn)==sizeof(address));
    std::memcpy(&fn,&address,sizeof(fn));
    return fn;
}
int SelfTest() {
    // public-in-CI SHA256 known answer; importantly no original file,
    // LoadLibrary, virtual calls or private function execution.
    constexpr char word[]="abc";
    const auto output=digest::sha256(
        reinterpret_cast<const std::uint8_t*>(word),3u);
    char hex[65]{};
    HexDigest(output,hex);
    assert(std::strcmp(hex,
       "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad")==0);
    const std::vector<std::uint8_t> fake{
        static_cast<std::uint8_t>('M'),
        static_cast<std::uint8_t>('Z'),0u,0u,0u};
    assert(!ExpectedRetailHash(fake));
    assert(!gamma_model::CanPublishRetailModules());
    static_assert(layout::kTotalByteCount==34048u);
    static_assert(layout::kMathTableCount==10u);
    std::puts("{\"phase\":1819,\"status\":\"public_original_free_self_test_pass\",\"retail_loaded\":false,\"original_function_invocations\":0}");
    return 0;
}
int OwnerRun(const char* userPath) {
    // Resolve the SAME absolute path for pre-load hash and load.
    // The pinned entire-file SHA gate runs before LoadLibraryEx.
    char absolute[MAX_PATH]{};
    const DWORD got=GetFullPathNameA(userPath,MAX_PATH,absolute,nullptr);
    if(got==0u || got>=MAX_PATH) {
        std::puts("{\"phase\":1819,\"status\":\"invalid_local_path\",\"original_loaded\":false}");
        return 2;
    }
    std::vector<std::uint8_t> file{};
    if(!ReadFileBounded(absolute,file)||!ExpectedRetailHash(file)) {
        std::puts("{\"phase\":1819,\"status\":\"original_sha256_rejected\",\"original_loaded\":false,\"original_function_invocations\":0}");
        return 3;
    }
    // Compute our numerical approximation BEFORE executing original
    // x87 routines, so they cannot affect the host's FPU state.
    layout::HostImage candidate{};
    gamma_model::ImageWriter candidateWriter(candidate);
    const auto candidateReport=gamma_model::Build(
        candidateWriter,gamma_model::Inputs{2.2f,2.2f,0.0f,2},true);
    if(candidateReport.status!=gamma_model::Status::Complete ||
       candidateReport.writes!=layout::kExpectedWriteCount) {
        std::puts("{\"phase\":1819,\"status\":\"portable_candidate_failure\",\"original_loaded\":false}");
        return 4;
    }
    // These are private original owner-retail module instructions.
    // Windows will execute the original DLL's DllMain on loading.
    // Only the owner explicitly enabling this CLI reaches here.
    HMODULE retail=LoadLibraryExA(
        absolute,nullptr,LOAD_WITH_ALTERED_SEARCH_PATH);
    if(!retail) {
        const auto err=GetLastError();
        std::printf(
           "{\"phase\":1819,\"status\":\"original_load_failed\",\"win32_error\":%lu,\"original_function_invocations\":0}\n",
           static_cast<unsigned long>(err));
        return 5;
    }
    const auto sine=FromOriginalRva<SineFn>(retail,kOriginalSineRva);
    const auto originalGamma=FromOriginalRva<GammaFn>(
        retail,kOriginalGammaRva);
    if(!ExecuteOriginalSourceMath(sine,originalGamma)) {
        std::puts("{\"phase\":1819,\"status\":\"original_math_execution_failed\",\"original_function_invocations_attempted\":2}");
        FreeLibrary(retail);
        return 6;
    }
    std::array<std::uint8_t,layout::kTotalByteCount> witness{};
    SIZE_T bytesRead=0u;
    const auto source=reinterpret_cast<LPCVOID>(
        reinterpret_cast<std::uintptr_t>(retail)+kOriginalMathGlobalRva);
    const bool readOK=ReadProcessMemory(
        GetCurrentProcess(),source,witness.data(),
        witness.size(),&bytesRead)!=0 && bytesRead==witness.size();
    FreeLibrary(retail);
    if(!readOK) {
        std::puts("{\"phase\":1819,\"status\":\"original_math_globals_unreadable\",\"original_function_invocations\":2}");
        return 7;
    }
    // No original values or executable bytes are displayed or
    // uploaded. Print ONLY structural per-table mismatch counts.
    const auto& expected=candidate.Bytes();
    std::size_t totalMismatch=0u,totalCompared=0u;
    for(const auto& part:layout::kSegments) {
        const auto offset=part.sourceFirstVA-layout::kFirstOriginalVA;
        const auto length=part.sourceLastExclusiveVA-part.sourceFirstVA;
        std::size_t difference=0u;
        for(std::size_t i=0u;i<length;++i)
            if(expected[offset+i]!=witness[offset+i])++difference;
        totalMismatch+=difference;
        totalCompared+=length;
        std::printf(
            "{\"phase\":1819,\"event\":\"original_gamma_segment_compare\","
            "\"segment\":\"%s\",\"bytes_compared\":%u,"
            "\"mismatched_bytes\":%u,\"retail_values_exposed\":false}\n",
            part.name,static_cast<unsigned>(length),
            static_cast<unsigned>(difference));
    }
    std::printf(
        "{\"phase\":1819,\"status\":\"owner_original_math_compared\","
        "\"sha256_pinned\":true,\"original_function_invocations\":2,"
        "\"tables_compared\":10,\"bytes_compared\":%u,"
        "\"mismatched_bytes\":%u,\"exact_match_this_run\":%s,"
        "\"global_bit_equivalence_claimed\":false}\n",
        static_cast<unsigned>(totalCompared),
        static_cast<unsigned>(totalMismatch),
        totalMismatch==0u?"true":"false");
    assert(totalCompared==layout::kTotalByteCount);
    return 0;
}
} // namespace
int main(int argc,char** argv) {
    if(argc==2 && std::strcmp(argv[1],"--self-test")==0)
        return SelfTest();
    if(argc==3 && std::strcmp(argv[1],
       "--owner-execute-sha-pinned-original")==0)
        return OwnerRun(argv[2]);
    std::puts("Phase1819: no original DLL was loaded. To run locally with the owner's unchanged 2006 retail server.dll, supply --owner-execute-sha-pinned-original followed by its absolute Windows path. Public CI uses only --self-test.");
    return 0;
}
