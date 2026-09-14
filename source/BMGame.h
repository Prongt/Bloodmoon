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
        ~BMGame() = default;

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
        void FreeCommandBuffers();
        void DrawFrame();
        void RecreateSwapChain();
        void RecordCommandBuffer(uint32_t ImageIndex);
        
        BMWindow Window{WIDTH, HEIGHT, "BloodMoon"};
        BMDevice Device{Window};
        std::unique_ptr<BMSwapChain> SwapChain;
        vk::raii::PipelineLayout PipelineLayout = nullptr;
        std::unique_ptr<BMPipeline> Pipeline;
        std::vector<vk::raii::CommandBuffer> CommandBuffers;
        std::unique_ptr<BMModel> Model;
    };
}
