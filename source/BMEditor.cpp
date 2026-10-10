#include "BMEditor.h"

#include <imgui.h>
#include <backends/imgui_impl_glfw.h>
#include <backends/imgui_impl_vulkan.h>

namespace BloodMoon
{
    BMEditor::BMEditor(BMDevice &Device, BMWindow &Window, const VkFormat SwapChainImageFormat, const uint32_t ImageCount)
    {
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();

        if (!ImGui_ImplGlfw_InitForVulkan(Window.GetWindow(), true))
        {
            throw std::runtime_error("failed to initialize ImGui GLFW backend!");
        }

        ImGui_ImplVulkan_InitInfo InitInfo{};
        InitInfo.ApiVersion = VK_API_VERSION_1_4;
        InitInfo.Instance = static_cast<VkInstance>(*Device.GetInstance());
        InitInfo.PhysicalDevice = static_cast<VkPhysicalDevice>(*Device.GetPhysicalDevice());
        InitInfo.Device = static_cast<VkDevice>(*Device.GetDevice());
        InitInfo.QueueFamily = Device.GetQueueFamily();
        InitInfo.Queue = static_cast<VkQueue>(*Device.Queue());
        InitInfo.DescriptorPoolSize = IMGUI_IMPL_VULKAN_MINIMUM_SAMPLED_IMAGE_POOL_SIZE;
        InitInfo.MinImageCount = 2;
        InitInfo.ImageCount = ImageCount;
        InitInfo.UseDynamicRendering = true;
        InitInfo.CheckVkResultFn = [](VkResult Result)
        {
            if (Result != VK_SUCCESS)
            {
                throw std::runtime_error("ImGui Vulkan backend error!");
            }
        };
        InitInfo.MinAllocationSize = 1024 * 1024;
        InitInfo.PipelineInfoMain.PipelineRenderingCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO_KHR;
        InitInfo.PipelineInfoMain.PipelineRenderingCreateInfo.colorAttachmentCount = 1;
        InitInfo.PipelineInfoMain.PipelineRenderingCreateInfo.pColorAttachmentFormats = &SwapChainImageFormat;

        if (!ImGui_ImplVulkan_Init(&InitInfo))
        {
            throw std::runtime_error("failed to initialize ImGui Vulkan backend!");
        }
    }

    BMEditor::~BMEditor()
    {
        ImGui_ImplVulkan_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
    }

    void BMEditor::BuildFrame() const
    {
        ImGui_ImplVulkan_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        ImGui::ShowDemoWindow();

        ImGui::Render();
    }

    void BMEditor::Render(const vk::raii::CommandBuffer &CommandBuffer, const vk::ImageView ImageView, const vk::Extent2D Extent) const
    {
        const vk::RenderingAttachmentInfo ColourAttachment{
            .imageView = ImageView,
            .imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
            .loadOp = vk::AttachmentLoadOp::eLoad,
            .storeOp = vk::AttachmentStoreOp::eStore,
        };
        const vk::RenderingInfo RenderingInfo{
            .renderArea = vk::Rect2D{
                .offset = vk::Offset2D{.x = 0, .y = 0},
                .extent = Extent,
            },
            .layerCount = 1,
            .colorAttachmentCount = 1,
            .pColorAttachments = &ColourAttachment,
        };
        CommandBuffer.beginRendering(RenderingInfo);
        ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), *CommandBuffer);
        CommandBuffer.endRendering();
    }
}
