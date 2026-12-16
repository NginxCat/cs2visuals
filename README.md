# CS2 Skybox Changer & Manual Mapper

![Screenshot](screenshot.png)

A super light and simple C++ project to tweak your skybox in Counter-Strike 2. It has an internal DLL that does the hooking and rendering magic, and a custom manual map injector to load it without getting caught immediately by anti-cheat. 

> **Warning:** This is for educational / research purposes only. Using this on VAC-secured servers will probably get you banned, so don't do it!

## Features
- **Manual Map Injector:** Injects `skyboxchanger.dll` into `cs2.exe` using custom manual mapping (relocations, imports resolving, and post-injection page protections).
- **Skybox Changer:** Change the skybox enabled state, toggle Rainbow Mode, remove sky completely, change bloom strength, and scale the sky.
- **Dynamic Offsets:** Downloads the latest pattern for `DrawSkyboxArray` dynamically from GitHub so it doesn't break every time the game updates!
- **MinHook:** Hooking scenesystem DLL internals safely.

## Project Structure
- `src/injector.cpp`: Finding the CS2 process and handling DLL path finding.
- `src/manual_map.cpp`: Doing the actual manual mapping injection (allocating memory, writing code, and calling DllMain).
- `src/main.cpp`: DLL entry point, handles keyboard inputs and print menu for features.
- `src/skybox.cpp`: Hooks the rendering functions, fetches patterns, and handles custom sky colors.

## How to Build
1. Open `skyboxchanger.sln` in Visual Studio 2022.
2. Select **Release | x64** configuration.
3. Build the solution or just run `build.bat` in the root folder!
