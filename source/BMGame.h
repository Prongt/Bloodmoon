#pragma once

#include "BMPCH.h"

#include "BMModel.h"
#include "BMWindow.h"
#include "BMPipeline.h"
#include "BMSwapChain.h"

namespace BloodMoon
{
    struct UniformBufferObject
    {
        glm::mat4 Model;
        glm::mat4 View;
        glm::mat4 Proj;
    };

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
        void CreateUniformBuffers();
        void CreateDescriptorSets();
        void UpdateUniformBuffer(uint32_t FrameIndex);
        void DrawFrame();
        void CreateDescriptorPool();
        void RecreateSwapChain();
        void RecordCommandBuffer(uint32_t FrameIndex);
        std::pair<vk::raii::Image, vk::raii::DeviceMemory> CreateImage(uint32_t TextureWidth, uint32_t TextureHeight, vk::Format Format, vk::ImageTiling Tiling, vk::ImageUsageFlags Usage, vk::MemoryPropertyFlags PropertyFlags) const;
        void CreateTextureImage();
        
        BMWindow Window{WIDTH, HEIGHT, "BloodMoon"};
        BMDevice Device{Window};
        std::unique_ptr<BMSwapChain> SwapChain;
        vk::raii::DescriptorSetLayout DescriptorSetLayout = nullptr;
        vk::raii::PipelineLayout PipelineLayout = nullptr;
        std::unique_ptr<BMPipeline> Pipeline;
        std::vector<vk::raii::CommandBuffer> CommandBuffers;
        std::unique_ptr<BMModel> Model;
        std::vector<vk::raii::Buffer> UniformBuffers;
        std::vector<vk::raii::DeviceMemory> UniformBuffersMemory;
        std::vector<void*> UniformBuffersMapped;
        vk::raii::DescriptorPool DescriptorPool = nullptr;
        std::vector<vk::raii::DescriptorSet> DescriptorSets;
    };
}
