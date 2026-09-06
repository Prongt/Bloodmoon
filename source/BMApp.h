#pragma once
#include <memory>

#include "BMWindow.h"
#include "BMPipeline.h"
#include "BMSwapChain.h"

namespace BloodMoon
{
    class BMApp
    {
    public:
        static constexpr uint32_t WIDTH = 1280;
        static constexpr uint32_t HEIGHT = 720;
        
        BMApp();
        ~BMApp();
        
        BMApp(const BMApp &) = delete;
        BMApp &operator=(const BMApp &) = delete;
        
        void Run();
    
    private:
        void CreatePipelineLayout();
        void CreatePipeline();
        void CreateCommandBuffers();
        void DrawFrame();
        
        BMWindow Window{WIDTH, HEIGHT, "BloodMoon"};
        BMDevice Device{Window};
        BMSwapChain SwapChain{Device, Window.GetExtent()};
        std::unique_ptr<BMPipeline> Pipeline;
        VkPipelineLayout PipelineLayout;
        std::vector<VkCommandBuffer> CommandBuffers;
    };
}
