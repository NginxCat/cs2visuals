#pragma once
#include <windows.h>
#include <cstdint>

// ─── Manual map result ────────────────────────────────────────────────────────
enum class MmResult : int
{
    Ok = 0,
    OpenProcessFailed,
    ReadFileFailed,
    InvalidPE,
    AllocFailed,
    WriteHeaderFailed,
    WriteSectionFailed,
    ShellcodeAllocFailed,
    ShellcodeWriteFailed,
    ThreadFailed,
};

// ─── Public interface ─────────────────────────────────────────────────────────
MmResult ManualMap(HANDLE hProc, const wchar_t* dllPath, bool erasePE, bool hideModule);
