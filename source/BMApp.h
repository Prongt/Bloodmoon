#pragma once
#include "BMWindow.h"
#include "BMPipeline.h"

namespace BloodMoon
{
    class BMApp
    {
    public:
        static constexpr int32_t WIDTH = 1280;
        static constexpr int32_t HEIGHT = 720;
        
        void Run();
    
    private:
        BMWindow Window{WIDTH, HEIGHT, "BloodMoon"};
        BMDevice Device{Window};
        BMPipeline Pipeline{Device, BMPipeline::DefaultPipelineConfigInfo(WIDTH, HEIGHT), "shaders/SimpleShader.vert.spv", "shaders/SimpleShader.frag.spv"};
    };
}