#pragma once

#include <cstdint>
#include <string>

namespace NemoEngine {

    struct WindowSize {
        int32_t width;
        int32_t height;
    };

    struct EngineSettings {
        WindowSize resolution = { 1920, 1080 };
        WindowSize windowSize = { 1920, 1080 };
        bool isFullscreen = false;
        std::wstring windowTitle = L"CG2";
        bool vSync = true;
        double targetFPS = 60.0;
        uint32_t swapChainBufferCount = 2;
    };

}