#pragma once

#include "Core/BMPCH.h"

#include "Core/BMWindow.h"
#include "Renderer/BMDevice.h"
#include "Renderer/BMRenderer.h"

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