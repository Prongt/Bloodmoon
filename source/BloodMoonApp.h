#pragma once
#include "BLWindow.h"

namespace BloodMoon
{
    class BloodMoonApp
    {
    public:
        static constexpr int32_t WIDTH = 1280;
        static constexpr int32_t HEIGHT = 720;
        
        void Run();
    
    private:
        BLWindow Window{WIDTH, HEIGHT, "BloodMoon"};
    };
}