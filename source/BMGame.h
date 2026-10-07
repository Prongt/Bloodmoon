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
        static constexpr uint32_t MAX_FRAMES_IN_FLIGHT = 2;

        void LoadModels();
        void CreatePipelineLayout();
        void CreateSwapChain();
        void CreatePipeline();
        void CreateCommandBuffers();
        void CreateUniformBuffers();
        void CreateDescriptorPool();
        void CreateDescriptorSets();
        void UpdateUniformBuffer(uint32_t CurrentFrame);
        void CreateSyncObjects();
        void DrawFrame();
        void RecreateSwapChain();
        void RecordCommandBuffer(uint32_t ImageIndex);
        void TransitionSwapChainImage(
            vk::raii::CommandBuffer &CommandBuffer,
            uint32_t ImageIndex,
            vk::ImageLayout OldLayout,
            vk::ImageLayout NewLayout,
            vk::AccessFlags2 SrcAccessMask,
            vk::AccessFlags2 DstAccessMask,
            vk::PipelineStageFlags2 SrcStageMask,
            vk::PipelineStageFlags2 DstStageMask);
        std::pair<vk::raii::Image, vk::raii::DeviceMemory> CreateImage(uint32_t TextureWidth, uint32_t TextureHeight, vk::Format Format, vk::ImageTiling Tiling, vk::ImageUsageFlags Usage, vk::MemoryPropertyFlags PropertyFlags) const;
        void CreateTextureImage();
        void CreateTextureSampler();
        static void TransitionImageLayout(const vk::raii::CommandBuffer& CommandBuffer, const vk::raii::Image &Image, vk::ImageLayout OldLayout, vk::ImageLayout NewLayout);
        static void CopyBufferToImage(const vk::raii::CommandBuffer& CommandBuffer, const vk::raii::Buffer& Buffer, const vk::raii::Image& Image, const uint32_t Width, const uint32_t Height);

        BMWindow Window{WIDTH, HEIGHT, "BloodMoon"};
        BMDevice Device{Window};
        std::unique_ptr<BMSwapChain> SwapChain;
        vk::raii::DescriptorSetLayout DescriptorSetLayout = nullptr;
        vk::raii::PipelineLayout PipelineLayout = nullptr;
        std::unique_ptr<BMPipeline> Pipeline;
        std::unique_ptr<BMModel> Model;

        vk::raii::Image TextureImage = nullptr;
        vk::raii::DeviceMemory TextureImageMemory = nullptr;
        vk::raii::ImageView TextureImageView = nullptr;
        vk::raii::Sampler TextureSampler = nullptr;

        std::vector<vk::raii::CommandBuffer> CommandBuffers;
        std::vector<vk::raii::Buffer> UniformBuffers;
        std::vector<vk::raii::DeviceMemory> UniformBuffersMemory;
        std::vector<void *> UniformBuffersMapped;
        vk::raii::DescriptorPool DescriptorPool = nullptr;
        std::vector<vk::raii::DescriptorSet> DescriptorSets;

        std::vector<vk::raii::Semaphore> ImageAvailableSemaphores;
        std::vector<vk::raii::Semaphore> RenderFinishedSemaphores;
        std::vector<vk::raii::Fence> InFlightFences;
        uint32_t FrameIndex = 0;
    };
}
