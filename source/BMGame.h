#pragma once

#include "BMPCH.h"

#include "BMWindow.h"
#include "BMEngineDevice.h"
#include "BMRenderer.h"

namespace BloodMoon
{
    class BMGame
    {
    public:
        static constexpr uint32_t WIDTH = 1280;
        static constexpr uint32_t HEIGHT = 720;

        BMGame() = default;
        ~BMGame() = default;

        BMGame(const BMGame &) = delete;
        BMGame &operator=(const BMGame &) = delete;
        BMGame(BMGame &&) = delete;
        BMGame &operator=(BMGame &&) = delete;

        void Run();

    private:
        BMWindow Window{WIDTH, HEIGHT, "BloodMoon"};
        BMDevice Device{Window};
        BMRenderer Renderer{Device, Window};
    };
}