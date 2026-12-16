#pragma once
#include <windows.h>
#include <atomic>

namespace skybox {
    extern std::atomic<int> g_SkyboxRefCount;

    extern bool bEnabled;
    extern float skyColor[3];
    extern bool bRainbowMode;
    extern float rainbowSpeed;
    extern float bloomStrength;
    extern float skyboxScale;
    extern bool bNoSky;

    bool InitSkyboxHook();
    void ShutdownSkyboxHook();
}


//idk i love the file extention .hpp 
//btw i cleaned the code with ai up beacause nobody else then me will understand this code yeaa :3

