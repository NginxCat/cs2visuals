#include <windows.h>
#include <iostream>
#include <tlhelp32.h>
#include <string>
#include "manual_map.h"

DWORD GetProcessIdByName(const wchar_t* processName) {
    DWORD pid = 0;
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot != INVALID_HANDLE_VALUE) {
        PROCESSENTRY32W entry;
        entry.dwSize = sizeof(entry);
        if (Process32FirstW(snapshot, &entry)) {
            do {
                if (_wcsicmp(entry.szExeFile, processName) == 0) {
                    pid = entry.th32ProcessID;
                    break;
                }
            } while (Process32NextW(snapshot, &entry));
        }
        CloseHandle(snapshot);
    }
    return pid;
}
//erros fuh man
const wchar_t* GetMmResultString(MmResult res) {
    switch (res) {
        case MmResult::Ok: return L"Success";
        case MmResult::OpenProcessFailed: return L"OpenProcess Failed";
        case MmResult::ReadFileFailed: return L"Failed to read DLL file";
        case MmResult::InvalidPE: return L"Invalid PE signature";
        case MmResult::AllocFailed: return L"VirtualAllocEx failed";
        case MmResult::WriteHeaderFailed: return L"Failed to write PE headers";
        case MmResult::WriteSectionFailed: return L"Failed to write PE sections";
        case MmResult::ShellcodeAllocFailed: return L"Failed to allocate memory for shellcode";
        case MmResult::ShellcodeWriteFailed: return L"Failed to write shellcode";
        case MmResult::ThreadFailed: return L"CreateRemoteThread failed";
        default: return L"Unknown error";
    }
}
// get process ykyk
int main() {
    DWORD pid = GetProcessIdByName(L"cs2.exe");
    if (pid == 0) {
        std::wcout << L"Error: cs2.exe not found" << std::endl;
        Sleep(2000);
        return 1;
    }
    // yea get the dll
    wchar_t dllPath[MAX_PATH];
    DWORD pathLen = GetFullPathNameW(L"skyboxchanger.dll", MAX_PATH, dllPath, nullptr);
    if (pathLen == 0 || GetFileAttributesW(dllPath) == INVALID_FILE_ATTRIBUTES) {
        pathLen = GetFullPathNameW(L"x64\\Release\\skyboxchanger.dll", MAX_PATH, dllPath, nullptr);
        if (pathLen == 0 || GetFileAttributesW(dllPath) == INVALID_FILE_ATTRIBUTES) {
            std::wcout << L"Error: skyboxchanger.dll not found" << std::endl;
            Sleep(2000);
            return 1;
        }
    }

    std::wcout << L"CS2 PID: " << pid << std::endl;
    std::wcout << L"DLL: " << dllPath << std::endl;
    std::wcout << L"Mapping DLL..." << std::endl;

    HANDLE process = OpenProcess(PROCESS_ALL_ACCESS, FALSE, pid);
    if (!process) {
        std::wcout << L"Error: Failed to open process" << std::endl;
        Sleep(2000);
        return 1;
    }

    MmResult result = ManualMap(process, dllPath, true, false);

    if (result != MmResult::Ok) {
        std::wcout << L"Error: Injection failed: " << GetMmResultString(result) << std::endl;
        CloseHandle(process);
        Sleep(3000);
        return 1;
    }

    std::wcout << L"Success: DLL mapped" << std::endl;

    CloseHandle(process);
    Sleep(1000);
    return 0;
}
