#pragma once

#include "Core/BMPCH.h"

#include "Renderer/BMModel.h"
#include "Core/BMWindow.h"
#include "BMDevice.h"
#include "Renderer/BMPipeline.h"
#include "Renderer/BMSwapChain.h"
#include "Renderer/IMGUIVulkanUtil.h"

struct UniformBufferObject
{
    glm::mat4 Model;
    glm::mat4 View;
    glm::mat4 Proj;
};

// Scene parameters exposed to the editor UI
struct RenderSettings
{
    glm::vec3 ClearColour{0.0f, 0.0f, 0.0f};
    bool bAutoRotate = true;
    float RotationSpeed = 90.0f; // degrees per second, about Z
    glm::vec3 ModelPosition{0.0f};
    glm::vec3 ModelRotation{0.0f}; // degrees, applied Z then Y then X
    glm::vec3 ModelScale{1.0f};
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

    // Ends the ImGui frame begun by the caller (ImguiVulkanUtilities::NewFrame)
    // and renders scene + UI.
    void DrawFrame(float DeltaTime);

    ImguiVulkanUtilities &GetImGui() { return *ImGuiUtil; }
    RenderSettings &GetSettings() { return Settings; }
    ImTextureID GetSceneTextureID() const { return SceneTextureID; }
    vk::Extent2D GetSceneTextureSize() const { return SceneTextureSize; }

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
    void UpdateSceneAnimation(float DeltaTime);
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
    void CreateImGui();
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

    vk::raii::Image TextureImage = nullptr;
    vk::raii::DeviceMemory TextureImageMemory = nullptr;
    vk::raii::ImageView TextureImageView = nullptr;
    vk::raii::Sampler TextureSampler = nullptr;
    vk::Extent2D SceneTextureSize{};
    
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

    RenderSettings Settings;

    // Declared last so it is destroyed first (it waits for the device to idle)
    std::unique_ptr<ImguiVulkanUtilities> ImGuiUtil;
    ImTextureID SceneTextureID = ImTextureID_Invalid;
};