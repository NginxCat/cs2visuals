//manual map :3 this shit is difficult ah
// warning: you MUST compile this file with /GS- (disable security cookies) and optimization off,
// or the shellcode size calculation goes boom and it will crash the game

#include <windows.h>
#include "manual_map.h"
#include <fstream>
#include <vector>
#include <cstdint>

struct MANUAL_INJECT
{
    BYTE*   imageBase;
    PIMAGE_NT_HEADERS ntHeaders;
    PIMAGE_BASE_RELOCATION baseRelocation;
    PIMAGE_IMPORT_DESCRIPTOR importDirectory;
    LPVOID  fnLoadLibraryA;
    LPVOID  fnGetProcAddress;
};

#pragma optimize("", off)
__declspec(safebuffers) static DWORD WINAPI LibraryLoader(MANUAL_INJECT* mi)
{
    using pLoadLibraryA  = HMODULE(WINAPI*)(LPCSTR);
    using pGetProcAddress= FARPROC(WINAPI*)(HMODULE, LPCSTR);
    using pDllMain       = BOOL   (WINAPI*)(HINSTANCE, DWORD, LPVOID);

    auto fnLL  = reinterpret_cast<pLoadLibraryA >( mi->fnLoadLibraryA );
    auto fnGPA = reinterpret_cast<pGetProcAddress>( mi->fnGetProcAddress );

    BYTE* base = mi->imageBase;

    LONGLONG delta = (LONGLONG)(base - (BYTE*)mi->ntHeaders->OptionalHeader.ImageBase);
    if (delta != 0)
    {
        auto reloc = mi->baseRelocation;
        while (reloc->VirtualAddress)
        {
            DWORD count = (reloc->SizeOfBlock - sizeof(IMAGE_BASE_RELOCATION)) / sizeof(WORD);
            auto entries = reinterpret_cast<WORD*>(reloc + 1);
            for (DWORD i = 0; i < count; ++i)
            {
                WORD type   = entries[i] >> 12;
                WORD offset = entries[i] & 0x0FFF;
                if (type == IMAGE_REL_BASED_DIR64)
                {
                    auto patch = reinterpret_cast<LONGLONG*>(base + reloc->VirtualAddress + offset);
                    *patch += delta;
                }
            }
            reloc = reinterpret_cast<PIMAGE_BASE_RELOCATION>(
                reinterpret_cast<BYTE*>(reloc) + reloc->SizeOfBlock);
        }
    }

    auto imp = mi->importDirectory;
    while (imp->Name)
    {
        HMODULE hMod = fnLL(reinterpret_cast<LPCSTR>(base + imp->Name));
        auto origThunk = reinterpret_cast<PIMAGE_THUNK_DATA>(base + imp->OriginalFirstThunk);
        auto iatThunk  = reinterpret_cast<PIMAGE_THUNK_DATA>(base + imp->FirstThunk);

        while (origThunk->u1.AddressOfData)
        {
            FARPROC fn;
            if (IMAGE_SNAP_BY_ORDINAL(origThunk->u1.Ordinal))
            {
                fn = fnGPA(hMod, reinterpret_cast<LPCSTR>(IMAGE_ORDINAL(origThunk->u1.Ordinal)));
            }
            else
            {
                auto ibn = reinterpret_cast<PIMAGE_IMPORT_BY_NAME>(
                    base + origThunk->u1.AddressOfData);
                fn = fnGPA(hMod, ibn->Name);
            }
            iatThunk->u1.Function = reinterpret_cast<ULONGLONG>(fn);
            ++origThunk;
            ++iatThunk;
        }
        ++imp;
    }

    if (mi->ntHeaders->OptionalHeader.AddressOfEntryPoint)
    {
        auto dllMain = reinterpret_cast<pDllMain>(
            base + mi->ntHeaders->OptionalHeader.AddressOfEntryPoint);
        dllMain(reinterpret_cast<HINSTANCE>(base), DLL_PROCESS_ATTACH, nullptr);
    }
    
    return 0;
}
#pragma optimize("", on)

static void LibraryLoader_end() {}

MmResult ManualMap(HANDLE hProc, const wchar_t* dllPath, bool erasePE, bool hideModule)
{
    std::ifstream file(dllPath, std::ios::binary | std::ios::ate);
    if (!file.is_open()) return MmResult::ReadFileFailed;

    auto fileSize = static_cast<size_t>(file.tellg());
    file.seekg(0);
    std::vector<BYTE> rawDll(fileSize);
    file.read(reinterpret_cast<char*>(rawDll.data()), fileSize);
    file.close();

    auto dosHdr = reinterpret_cast<PIMAGE_DOS_HEADER>(rawDll.data());
    if (dosHdr->e_magic != IMAGE_DOS_SIGNATURE) return MmResult::InvalidPE;

    auto ntHdr = reinterpret_cast<PIMAGE_NT_HEADERS>(rawDll.data() + dosHdr->e_lfanew);
    if (ntHdr->Signature != IMAGE_NT_SIGNATURE) return MmResult::InvalidPE;
    if (ntHdr->FileHeader.Machine != IMAGE_FILE_MACHINE_AMD64) return MmResult::InvalidPE;

    DWORD imageSize = ntHdr->OptionalHeader.SizeOfImage;

    LPVOID remBase = VirtualAllocEx(hProc,
        reinterpret_cast<LPVOID>(ntHdr->OptionalHeader.ImageBase),
        imageSize, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);

    if (!remBase)
        remBase = VirtualAllocEx(hProc, nullptr, imageSize,
                                 MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    if (!remBase) return MmResult::AllocFailed;

    if (!WriteProcessMemory(hProc, remBase,
            rawDll.data(), ntHdr->OptionalHeader.SizeOfHeaders, nullptr))
        return MmResult::WriteHeaderFailed;

    auto section = IMAGE_FIRST_SECTION(ntHdr);
    for (WORD i = 0; i < ntHdr->FileHeader.NumberOfSections; ++i, ++section)
    {
        if (!section->SizeOfRawData) continue;
        LPVOID dest = reinterpret_cast<BYTE*>(remBase) + section->VirtualAddress;
        if (!WriteProcessMemory(hProc, dest,
                rawDll.data() + section->PointerToRawData,
                section->SizeOfRawData, nullptr))
            return MmResult::WriteSectionFailed;
    }

    MANUAL_INJECT mi{};
    mi.imageBase = static_cast<BYTE*>(remBase);

    DWORD ntOff = dosHdr->e_lfanew;
    mi.ntHeaders = reinterpret_cast<PIMAGE_NT_HEADERS>(
        static_cast<BYTE*>(remBase) + ntOff);

    auto& relocDir = ntHdr->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_BASERELOC];
    mi.baseRelocation = relocDir.VirtualAddress
        ? reinterpret_cast<PIMAGE_BASE_RELOCATION>(
            static_cast<BYTE*>(remBase) + relocDir.VirtualAddress)
        : nullptr;

    auto& importDir = ntHdr->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    mi.importDirectory = importDir.VirtualAddress
        ? reinterpret_cast<PIMAGE_IMPORT_DESCRIPTOR>(
            static_cast<BYTE*>(remBase) + importDir.VirtualAddress)
        : nullptr;

    HMODULE hK32 = GetModuleHandleW(L"kernel32.dll");
    mi.fnLoadLibraryA  = GetProcAddress(hK32, "LoadLibraryA");
    mi.fnGetProcAddress= GetProcAddress(hK32, "GetProcAddress");

    SIZE_T scSize = reinterpret_cast<BYTE*>(LibraryLoader_end)
                  - reinterpret_cast<BYTE*>(LibraryLoader);

    SIZE_T totalSize = sizeof(MANUAL_INJECT) + scSize;
    LPVOID remSC = VirtualAllocEx(hProc, nullptr, totalSize,
                                  MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    if (!remSC) return MmResult::ShellcodeAllocFailed;

    LPVOID remMI = remSC;
    LPVOID remFn = reinterpret_cast<BYTE*>(remSC) + sizeof(MANUAL_INJECT);

    if (!WriteProcessMemory(hProc, remMI, &mi, sizeof(MANUAL_INJECT), nullptr) ||
        !WriteProcessMemory(hProc, remFn, reinterpret_cast<LPVOID>(LibraryLoader), scSize, nullptr))
    {
        VirtualFreeEx(hProc, remSC, 0, MEM_RELEASE);
        return MmResult::ShellcodeWriteFailed;
    }

    HANDLE hThread = CreateRemoteThread(hProc, nullptr, 0,
        reinterpret_cast<LPTHREAD_START_ROUTINE>(remFn),
        remMI, 0, nullptr);

    if (!hThread)
    {
        VirtualFreeEx(hProc, remSC, 0, MEM_RELEASE);
        return MmResult::ThreadFailed;
    }

    WaitForSingleObject(hThread, 8000);
    CloseHandle(hThread);
    VirtualFreeEx(hProc, remSC, 0, MEM_RELEASE);

    // update page protections so anti-cheat doesn't cry
    auto sectionHeader = IMAGE_FIRST_SECTION(ntHdr);
    for (WORD i = 0; i < ntHdr->FileHeader.NumberOfSections; ++i, ++sectionHeader)
    {
        if (!sectionHeader->SizeOfRawData) continue;

        DWORD protect = PAGE_NOACCESS;
        bool isExecutable = (sectionHeader->Characteristics & IMAGE_SCN_MEM_EXECUTE) != 0;
        bool isReadable   = (sectionHeader->Characteristics & IMAGE_SCN_MEM_READ) != 0;
        bool isWritable   = (sectionHeader->Characteristics & IMAGE_SCN_MEM_WRITE) != 0;

        if (isExecutable) {
            if (isReadable) {
                protect = isWritable ? PAGE_EXECUTE_READWRITE : PAGE_EXECUTE_READ;
            } else {
                protect = isWritable ? PAGE_EXECUTE_WRITECOPY : PAGE_EXECUTE;
            }
        } else {
            if (isReadable) {
                protect = isWritable ? PAGE_READWRITE : PAGE_READONLY;
            } else {
                protect = isWritable ? PAGE_WRITECOPY : PAGE_NOACCESS;
            }
        }

        LPVOID dest = reinterpret_cast<BYTE*>(remBase) + sectionHeader->VirtualAddress;
        DWORD oldProtect = 0;
        VirtualProtectEx(hProc, dest, sectionHeader->Misc.VirtualSize, protect, &oldProtect);
    }

    if (erasePE)
    {
        std::vector<BYTE> zeros(ntHdr->OptionalHeader.SizeOfHeaders, 0);
        WriteProcessMemory(hProc, remBase, zeros.data(), zeros.size(), nullptr);
        
        // set header to NOACCESS because we erased it anyway
        DWORD oldProtect = 0;
        VirtualProtectEx(hProc, remBase, ntHdr->OptionalHeader.SizeOfHeaders, PAGE_NOACCESS, &oldProtect);
    }
    else
    {
        // protect the headers as read-only
        DWORD oldProtect = 0;
        VirtualProtectEx(hProc, remBase, ntHdr->OptionalHeader.SizeOfHeaders, PAGE_READONLY, &oldProtect);
    }

    return MmResult::Ok;
}
