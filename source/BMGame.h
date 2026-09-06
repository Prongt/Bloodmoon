#pragma once
#include <memory>

#include "BMModel.h"
#include "BMWindow.h"
#include "BMPipeline.h"
#include "BMSwapChain.h"

namespace BloodMoon
{
    class BMGame
    {
    public:
        static constexpr uint32_t WIDTH = 1280;
        static constexpr uint32_t HEIGHT = 720;

        BMGame();
        ~BMGame();

        BMGame(const BMGame &) = delete;
        BMGame &operator=(const BMGame &) = delete;
        BMGame(BMGame &&) = delete;
        BMGame &operator=(BMGame &&) = delete;
        
        void Run();
    
    private:
        void LoadModels();
        void CreatePipelineLayout();
        void CreatePipeline();
        void CreateCommandBuffers();
        void DrawFrame();
        
        BMWindow Window{WIDTH, HEIGHT, "BloodMoon"};
        BMDevice Device{Window};
        BMSwapChain SwapChain{Device, Window.GetExtent()};
        std::unique_ptr<BMPipeline> Pipeline;
        VkPipelineLayout PipelineLayout = VK_NULL_HANDLE;
        std::vector<VkCommandBuffer> CommandBuffers;
        std::unique_ptr<BMModel> Model;
    };
}
