#include "skybox.hpp"
#include <MinHook.h>
#include <Psapi.h>
#include <wininet.h>
#include <vector>
#include <sstream>
#include <cmath>
#include <string>

#pragma comment(lib, "Psapi.lib")
#pragma comment(lib, "wininet.lib")

namespace skybox {
    std::atomic<int> g_SkyboxRefCount{ 0 };
    bool bEnabled = false;
    float skyColor[3] = { 0.4f, 0.5f, 0.8f };
    bool bRainbowMode = false;
    float rainbowSpeed = 0.5f;
    float bloomStrength = 1.0f;
    float skyboxScale = 1.0f;
    bool bNoSky = false;

    typedef void(__fastcall* DrawSkyboxArrayFn)(void*, void*, void*, int, void*, void*, void*);
    DrawSkyboxArrayFn oDrawSkyboxArray = nullptr;
    static void* g_SkyboxHookTarget = nullptr;

    static bool SafeCompare(const uint8_t* base, const int* pattern, size_t size) {
        __try {
            for (size_t i = 0; i < size; ++i) {
                if (pattern[i] != -1 && base[i] != (uint8_t)pattern[i])
                    return false;
            }
            return true;
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            return false;
        }
    }

    static uintptr_t FindPattern(const wchar_t* module, const char* pattern) {
        uintptr_t moduleBase = (uintptr_t)GetModuleHandleW(module);
        if (!moduleBase) return 0;
        
        MODULEINFO modInfo;
        if (!GetModuleInformation(GetCurrentProcess(), (HMODULE)moduleBase, &modInfo, sizeof(MODULEINFO))) return 0;
        
        std::vector<int> patBytes;
        {
            std::string patStr(pattern);
            std::stringstream ss(patStr);
            std::string word;
            while (ss >> word) {
                if (word == "?" || word == "??") patBytes.push_back(-1);
                else patBytes.push_back((int)strtoul(word.c_str(), nullptr, 16));
            }
        }
        
        uint8_t* scanBytes = (uint8_t*)moduleBase;
        const int* d = patBytes.data();
        size_t s = patBytes.size();
        uint32_t sizeOfImage = modInfo.SizeOfImage;

        for (size_t i = 0; i < sizeOfImage - s; ++i) {
            if (SafeCompare(scanBytes + i, d, s))
                return (uintptr_t)(scanBytes + i);
        }
        return 0;
    }

    //update the patterns and offsets 
    static std::string FetchPattern(const std::string& patternName) {
        std::string content;
        HINTERNET hInternet = InternetOpenA("skyboxchanger", INTERNET_OPEN_TYPE_DIRECT, NULL, NULL, 0);
        if (hInternet) {
            HINTERNET hUrl = InternetOpenUrlA(hInternet, 
                "https://raw.githubusercontent.com/scros22/cs2-universal-offsets/main/include/patterns/patterns.json", 
                NULL, 0, INTERNET_FLAG_RELOAD, 0);
            if (hUrl) {
                char buffer[4096];
                DWORD bytesRead = 0;
                while (InternetReadFile(hUrl, buffer, sizeof(buffer), &bytesRead) && bytesRead > 0) {
                    content.append(buffer, bytesRead);
                }
                InternetCloseHandle(hUrl);
            }
            InternetCloseHandle(hInternet);
        }
        
        if (content.empty()) return "";

        // parse json like a boss without full library bloat
        size_t searchPos = 0;
        while (true) {
            size_t nameKeyPos = content.find("\"name\"", searchPos);
            if (nameKeyPos == std::string::npos) break;

            size_t colonPos = content.find(":", nameKeyPos);
            if (colonPos == std::string::npos) break;

            size_t startQuote = content.find("\"", colonPos);
            if (startQuote == std::string::npos) break;

            size_t endQuote = content.find("\"", startQuote + 1);
            if (endQuote == std::string::npos) break;

            std::string extractedName = content.substr(startQuote + 1, endQuote - startQuote - 1);

            size_t patternKeyPos = content.find("\"pattern\"", endQuote);
            if (patternKeyPos == std::string::npos) break;

            size_t patColonPos = content.find(":", patternKeyPos);
            if (patColonPos == std::string::npos) break;

            size_t patStartQuote = content.find("\"", patColonPos);
            if (patStartQuote == std::string::npos) break;

            size_t patEndQuote = content.find("\"", patStartQuote + 1);
            if (patEndQuote == std::string::npos) break;

            if (extractedName == patternName) {
                return content.substr(patStartQuote + 1, patEndQuote - patStartQuote - 1);
            }

            searchPos = patEndQuote;
        }
        return "";
    }

    //draw skybox and that stuff 
    void __fastcall HookDrawSkyboxArray(void* a1, void* a2, void* draw_primitive, int count, void* a5, void* a6, void* a7) {
        g_SkyboxRefCount++;
        if (!oDrawSkyboxArray) {
            g_SkyboxRefCount--;
            return;
        }

        if (bNoSky) {
            g_SkyboxRefCount--;
            return;
        }

        if (draw_primitive && count > 0 && count < 100) {
            __try {
                void** pObjPtr = (void**)((uintptr_t)draw_primitive + 0x18);
                if (pObjPtr && *pObjPtr) {
                    uintptr_t pSkyBoxObject = (uintptr_t)*pObjPtr;

                    if (bEnabled) {
                        float r = skyColor[0];
                        float g = skyColor[1];
                        float b = skyColor[2];

                        if (bRainbowMode) {
                            float time = (float)GetTickCount64() * 0.001f * rainbowSpeed;
                            float hue = fmodf(time, 1.0f);
                            float h_temp = hue * 6.0f;
                            int i = (int)floorf(h_temp);
                            float f = h_temp - i;
                            float p = 0.0f;
                            float q = 1.0f - f;
                            float t = f;
                            switch (i % 6) {
                                case 0: r = 1.0f; g = t;    b = p;    break;
                                case 1: r = q;    g = 1.0f; b = p;    break;
                                case 2: r = p;    g = 1.0f; b = t;    break;
                                case 3: r = p;    g = q;    b = 1.0f; break;
                                case 4: r = t;    g = p;    b = 1.0f; break;
                                case 5: r = 1.0f; g = p;    b = q;    break;
                            }
                        }

                        r *= bloomStrength;
                        g *= bloomStrength;
                        b *= bloomStrength;

                        *(int*)(pSkyBoxObject + 0xF4) = 2;
                        float* tint3 = (float*)(pSkyBoxObject + 0xE8);
                        tint3[0] = r * skyboxScale;
                        tint3[1] = g * skyboxScale;
                        tint3[2] = b * skyboxScale;
                        float* tint4 = (float*)(pSkyBoxObject + 0xF8);
                        tint4[0] = r;
                        tint4[1] = g;
                        tint4[2] = b;
                        tint4[3] = 1.0f;
                    } else {
                        float* tint3 = (float*)(pSkyBoxObject + 0xE8);
                        tint3[0] = 1.0f; tint3[1] = 1.0f; tint3[2] = 1.0f;
                        float* tint4 = (float*)(pSkyBoxObject + 0xF8);
                        tint4[0] = 1.0f; tint4[1] = 1.0f; tint4[2] = 1.0f; tint4[3] = 1.0f;
                    }
                }
            }
            __except (EXCEPTION_EXECUTE_HANDLER) {}
        }

        oDrawSkyboxArray(a1, a2, draw_primitive, count, a5, a6, a7);
        g_SkyboxRefCount--;
    }

    //init skybox hook here are the patterns 
    bool InitSkyboxHook() {
        if (g_SkyboxHookTarget) return true;

        std::vector<std::string> patternsList;
        std::string dynamicPattern = FetchPattern("DrawSkyboxArray");
        if (!dynamicPattern.empty()) {
            patternsList.push_back(dynamicPattern);
        }

        patternsList.push_back("45 85 C9 0F 8E ? ? ? ? 4C 8B DC 55 41 56 49 8D AB 58 FC FF FF 48 81 EC 98 04 00 00");
        patternsList.push_back("45 85 C9 0F 8E ? ? ? ? 4C 8B DC 55");

        uintptr_t addr = 0;
        for (const auto& p : patternsList) {
            addr = FindPattern(L"scenesystem.dll", p.c_str());
            if (addr) break;
        }

        if (!addr) return false;

        g_SkyboxHookTarget = (void*)addr;
        if (MH_CreateHook(g_SkyboxHookTarget, &HookDrawSkyboxArray, reinterpret_cast<void**>(&oDrawSkyboxArray)) == MH_OK) {
            if (MH_EnableHook(g_SkyboxHookTarget) == MH_OK) {
                return true;
            } else {
                MH_RemoveHook(g_SkyboxHookTarget);
                g_SkyboxHookTarget = nullptr;
            }
        } else {
            g_SkyboxHookTarget = nullptr;
        }
        return false;
    }

    void ShutdownSkyboxHook() {
        if (g_SkyboxHookTarget) {
            MH_DisableHook(g_SkyboxHookTarget);
            MH_RemoveHook(g_SkyboxHookTarget);
            g_SkyboxHookTarget = nullptr;
        }

        int timeout = 100;
        while (g_SkyboxRefCount > 0 && timeout-- > 0) Sleep(5);
        oDrawSkyboxArray = nullptr;
    }
}
