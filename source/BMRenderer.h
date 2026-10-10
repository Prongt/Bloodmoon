#pragma once

#include "BMPCH.h"

#include "BMModel.h"
#include "BMWindow.h"
#include "BMEngineDevice.h"
#include "BMPipeline.h"
#include "BMSwapChain.h"
#include "BMEditor.h"

namespace BloodMoon
{
    struct UniformBufferObject
    {
        glm::mat4 Model;
        glm::mat4 View;
        glm::mat4 Proj;
    };

    class BMRenderer
    {
    public:
        BMRenderer(BMDevice &Device, BMWindow &Window);
        ~BMRenderer() = default;

        BMRenderer(const BMRenderer &) = delete;
        BMRenderer &operator=(const BMRenderer &) = delete;
        BMRenderer(BMRenderer &&) = delete;
        BMRenderer &operator=(BMRenderer &&) = delete;

        void DrawFrame();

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
        void UpdateUniformBuffer(uint32_t CurrentFrame) const;
        void CreateSyncObjects();
        void RecreateSwapChain();
        void RecordCommandBuffer(uint32_t ImageIndex) const;
        void TransitionSwapChainImage(
            const vk::raii::CommandBuffer &CommandBuffer,
            uint32_t ImageIndex,
            vk::ImageLayout OldLayout,
            vk::ImageLayout NewLayout,
            vk::AccessFlags2 SrcAccessMask,
            vk::AccessFlags2 DstAccessMask,
            vk::PipelineStageFlags2 SrcStageMask,
            vk::PipelineStageFlags2 DstStageMask) const;
        void CreateTextureImage();
        void CreateTextureSampler();
        void CreateDepthResources();
        vk::Format FindSupportedDepthFormat(const std::vector<vk::Format> &Formats, vk::ImageTiling Tiling, vk::FormatFeatureFlags Features) const;

        BMDevice &Device;
        BMWindow &Window;
        std::unique_ptr<BMSwapChain> SwapChain;
        vk::raii::DescriptorSetLayout DescriptorSetLayout = nullptr;
        vk::raii::PipelineLayout PipelineLayout = nullptr;
        std::unique_ptr<BMPipeline> Pipeline;
        std::unique_ptr<BMModel> Model;
        std::unique_ptr<BMEditor> Editor;

        vk::raii::Image TextureImage = nullptr;
        vk::raii::DeviceMemory TextureImageMemory = nullptr;
        vk::raii::ImageView TextureImageView = nullptr;
        vk::raii::Sampler TextureSampler = nullptr;
        
        vk::raii::Image DepthImage = nullptr;
        vk::raii::DeviceMemory DepthImageMemory = nullptr;
        vk::raii::ImageView DepthImageView = nullptr;
        vk::Format DepthFormat = vk::Format::eUndefined;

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