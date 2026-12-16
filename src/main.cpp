#include <windows.h>
#include <iostream>
#include <thread>
#include <conio.h>
#include <MinHook.h>
#include "skybox.hpp"

void EnableAnsiEscapeCodes() {
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut == INVALID_HANDLE_VALUE) return;
    DWORD dwMode = 0;
    if (GetConsoleMode(hOut, &dwMode)) {
        dwMode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
        SetConsoleMode(hOut, dwMode);
    }
}

// menuuuuu
void PrintMenu() {
    printf("\033[H\033[2J");
    printf("cs2visuals NginxCat \n\n");
    printf("Active: %s | Rainbow: %s | No Sky: %s\n", 
           skybox::bEnabled ? "ON" : "OFF", 
           skybox::bRainbowMode ? "ON" : "OFF", 
           skybox::bNoSky ? "ON" : "OFF");
           
    if (!skybox::bRainbowMode) {
        printf("Tint: R:%.2f G:%.2f B:%.2f\n", skybox::skyColor[0], skybox::skyColor[1], skybox::skyColor[2]);
    } else {
        printf("Speed: %.2f\n", skybox::rainbowSpeed);
    }
    printf("Bloom: %.1fx | Scale: %.1fx\n\n", skybox::bloomStrength, skybox::skyboxScale);
    
    printf("1: Toggle | 2: Rainbow | 3: No Sky\n");
    printf("+- Speed  | */ Bloom   | [] Scale\n");
    printf("4-9: Presets (Red/Green/Blue/Purple/Orange/Cyan)\n");
    printf("C: Custom RGB | U: Unload\n\n");
    printf("Option: ");
    fflush(stdout);
}

//yea errors and titles to get credits to my famous ass (lie btw)
DWORD WINAPI ConsoleThread(LPVOID lpParam) {
    HMODULE hMod = (HMODULE)lpParam;
    
    AllocConsole();
    FILE* fOut = nullptr;
    FILE* fIn = nullptr;
    freopen_s(&fOut, "CONOUT$", "w", stdout);
    freopen_s(&fOut, "CONOUT$", "w", stderr);
    freopen_s(&fIn, "CONIN$", "r", stdin);
    
    SetConsoleTitleA("cs2visuals by NginxCat");
    EnableAnsiEscapeCodes();

    printf("Initializing features...\n");
    if (MH_Initialize() != MH_OK) {
        printf("Error: Failed to initialize MinHook.\n");
        Sleep(3000);
        FreeConsole();
        if (fOut) fclose(fOut);
        if (fIn) fclose(fIn);
        FreeLibraryAndExitThread(hMod, 0);
    }

    printf("Hooking DrawSkyboxArray...\n");
    if (!skybox::InitSkyboxHook()) {
        printf("Error: Failed to hook DrawSkyboxArray.\n");
        Sleep(5000);
        MH_Uninitialize();
        FreeConsole();
        if (fOut) fclose(fOut);
        if (fIn) fclose(fIn);
        FreeLibraryAndExitThread(hMod, 0);
    }

    //yeaa colors and functions idk why i even write these comments pretty usless here 
    skybox::bEnabled = true;
    skybox::bRainbowMode = false;
    skybox::bNoSky = false;
    skybox::bloomStrength = 1.0f;
    skybox::skyboxScale = 1.0f;

    bool bRunning = true;

    while (bRunning) {
        if (GetAsyncKeyState(VK_END) & 0x8000) {
            break;
        }

        PrintMenu();

        while (!_kbhit()) {
            if (GetAsyncKeyState(VK_END) & 0x8000) {
                bRunning = false;
                break;
            }
            if (skybox::bRainbowMode) {
                PrintMenu();
                Sleep(100);
            } else {
                Sleep(50);
            }
        }

        if (!bRunning) break;

        int ch = _getch();
        switch (ch) {
            case '1':
                skybox::bEnabled = !skybox::bEnabled;
                break;
            case '2':
                skybox::bRainbowMode = !skybox::bRainbowMode;
                break;
            case '3':
                skybox::bNoSky = !skybox::bNoSky;
                break;
            case '+':
            case '=':
                skybox::rainbowSpeed += 0.1f;
                if (skybox::rainbowSpeed > 10.0f) skybox::rainbowSpeed = 10.0f;
                break;
            case '-':
            case '_':
                skybox::rainbowSpeed -= 0.1f;
                if (skybox::rainbowSpeed < 0.05f) skybox::rainbowSpeed = 0.05f;
                break;
            case '*':
                skybox::bloomStrength += 0.5f;
                if (skybox::bloomStrength > 10.0f) skybox::bloomStrength = 10.0f;
                break;
            case '/':
                skybox::bloomStrength -= 0.5f;
                if (skybox::bloomStrength < 0.1f) skybox::bloomStrength = 0.1f;
                break;
            case '[':
            case '{':
                skybox::skyboxScale -= 0.1f;
                if (skybox::skyboxScale < 0.1f) skybox::skyboxScale = 0.1f;
                break;
            case ']':
            case '}':
                skybox::skyboxScale += 0.1f;
                if (skybox::skyboxScale > 10.0f) skybox::skyboxScale = 10.0f;
                break;
            case '4':
                skybox::bRainbowMode = false;
                skybox::skyColor[0] = 1.0f; skybox::skyColor[1] = 0.0f; skybox::skyColor[2] = 0.0f;
                break;
            case '5':
                skybox::bRainbowMode = false;
                skybox::skyColor[0] = 0.0f; skybox::skyColor[1] = 1.0f; skybox::skyColor[2] = 0.0f;
                break;
            case '6':
                skybox::bRainbowMode = false;
                skybox::skyColor[0] = 0.0f; skybox::skyColor[1] = 0.0f; skybox::skyColor[2] = 1.0f;
                break;
            case '7':
                skybox::bRainbowMode = false;
                skybox::skyColor[0] = 0.8f; skybox::skyColor[1] = 0.0f; skybox::skyColor[2] = 0.8f;
                break;
            case '8':
                skybox::bRainbowMode = false;
                skybox::skyColor[0] = 1.0f; skybox::skyColor[1] = 0.3f; skybox::skyColor[2] = 0.0f;
                break;
            case '9':
                skybox::bRainbowMode = false;
                skybox::skyColor[0] = 0.0f; skybox::skyColor[1] = 1.0f; skybox::skyColor[2] = 1.0f;
                break;
            case 'c':
            case 'C': {
                skybox::bRainbowMode = false;
                printf("\nEnter R G B (0.0 - 1.0): ");
                float r = 0, g = 0, b = 0;
                if (std::cin >> r >> g >> b) {
                    skybox::skyColor[0] = r;
                    skybox::skyColor[1] = g;
                    skybox::skyColor[2] = b;
                } else {
                    std::cin.clear();
                    std::cin.ignore(INT_MAX, '\n');
                }
                break;
            }
            case 'u':
            case 'U':
                bRunning = false;
                break;
            default:
                break;
        }
    }

    printf("\nCleaning up hooks...\n");
    skybox::ShutdownSkyboxHook();
    MH_Uninitialize();
    
    printf("Unloading...\n");
    Sleep(1000);

    if (fOut) fclose(fOut);
    if (fIn) fclose(fIn);
    FreeConsole();

    CreateThread(nullptr, 0, [](LPVOID lpLib) -> DWORD {
        FreeLibraryAndExitThread((HMODULE)lpLib, 0);
    }, hMod, 0, nullptr);

    return 0;
}

BOOL WINAPI DllMain(HMODULE hModule, DWORD dwReason, LPVOID lpReserved) {
    if (dwReason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hModule);
        HANDLE hThread = CreateThread(nullptr, 0, ConsoleThread, hModule, 0, nullptr);
        if (hThread) CloseHandle(hThread);
    }
    return TRUE;
}
