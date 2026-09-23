#include "BMGame.h"

#include <array>
#include <chrono>
#include <cstring>
#include <stdexcept>

#include <glm/gtc/matrix_transform.hpp>


namespace BloodMoon
{
    BMGame::BMGame()
    {
        LoadModels();
        CreatePipelineLayout();
        RecreateSwapChain();
        CreateCommandBuffers();
    }

    void BMGame::CreatePipelineLayout()
    {
        constexpr vk::DescriptorSetLayoutBinding UboLayoutBinding{
            .binding = 0,
            .descriptorType = vk::DescriptorType::eUniformBuffer,
            .descriptorCount = 1,
            .stageFlags = vk::ShaderStageFlagBits::eVertex,
        };

        const vk::DescriptorSetLayoutCreateInfo LayoutInfo{
            .bindingCount = 1,
            .pBindings = &UboLayoutBinding,
        };
        DescriptorSetLayout = Device.GetDevice().createDescriptorSetLayout(LayoutInfo);

        const vk::PipelineLayoutCreateInfo PipelineLayoutInfo{
            .setLayoutCount = 1,
            .pSetLayouts = &*DescriptorSetLayout,
        };
        PipelineLayout = Device.GetDevice().createPipelineLayout(PipelineLayoutInfo);
    }

    void BMGame::CreatePipeline()
    {
        assert(SwapChain != nullptr && "Cannot create pipeline before creating swap chain!");
        assert(PipelineLayout != nullptr && "Cannot create pipeline before creating pipeline layout!");
        
        PipelineConfigInfo PipelineConfig{};
        BMPipeline::DefaultPipelineConfigInfo(PipelineConfig);
        PipelineConfig.RenderPass = SwapChain->GetRenderPass();
        PipelineConfig.PipelineLayout = *PipelineLayout;
        Pipeline = std::make_unique<BMPipeline>(Device, PipelineConfig, "shaders/SimpleShader.vert.spv", "shaders/SimpleShader.frag.spv");
    }

    void BMGame::CreateCommandBuffers()
    {
        const vk::CommandBufferAllocateInfo AllocateInfo{
            .commandPool = *Device.GetCommandPool(),
            .level = vk::CommandBufferLevel::ePrimary,
            .commandBufferCount = static_cast<uint32_t>(SwapChain->ImageCount()),
        };

        CommandBuffers = Device.GetDevice().allocateCommandBuffers(AllocateInfo);
    }
    void BMGame::FreeCommandBuffers()
    {
       CommandBuffers.clear();
    }

    void BMGame::DrawFrame()
    {
        uint32_t ImageIndex;
        vk::Result Result = SwapChain->AcquireNextImage(&ImageIndex);

        if (Result == vk::Result::eErrorOutOfDateKHR)
        {
            RecreateSwapChain();
            return;
        }

        if (Result != vk::Result::eSuccess && Result != vk::Result::eSuboptimalKHR)
        {
            throw std::runtime_error("failed to acquire swap chain image!");
        }

        UpdateUniformBuffer(ImageIndex);
        RecordCommandBuffer(ImageIndex);
        Result = SwapChain->SubmitCommandBuffers(&*CommandBuffers[ImageIndex], &ImageIndex);

        if (Result == vk::Result::eErrorOutOfDateKHR || Result == vk::Result::eSuboptimalKHR || Window.WasWindowResized())
        {
            Window.ResetWindowResized();
            RecreateSwapChain();
            return;
        }

        if (Result != vk::Result::eSuccess && Result != vk::Result::eSuboptimalKHR)
        {
            throw std::runtime_error("failed to present swap chain image!");
        }
    }
    void BMGame::RecreateSwapChain()
    {
        vk::Extent2D Extent = Window.GetExtent();
        while (Extent.width == 0 || Extent.height == 0)
        {
            Extent = Window.GetExtent();
            glfwWaitEvents();
        }
        
        Device.GetDevice().waitIdle();
        
        if (SwapChain == nullptr)
        {
            SwapChain = std::make_unique<BMSwapChain>(Device, Extent);
        }
        else
        {
            SwapChain = std::make_unique<BMSwapChain>(Device, Extent, std::move(SwapChain));
            if (SwapChain->ImageCount() != CommandBuffers.size())
            {
                FreeCommandBuffers();
                CreateCommandBuffers();
            }
        }
        CreatePipeline();
        CreateUniformBuffers();
        CreateDescriptorSets();
    }

    void BMGame::CreateUniformBuffers()
    {
        const size_t Count = SwapChain->ImageCount();
        
        UniformBuffers.clear();
        UniformBuffers.reserve(Count);
        UniformBuffersMapped.resize(Count);
        UniformBuffersMemory.clear();
        UniformBuffersMemory.reserve(Count);

        for (size_t I = 0; I < Count; I++)
        {
            constexpr vk::DeviceSize BufferSize = sizeof(UniformBufferObject);
            vk::raii::Buffer Buffer = nullptr;
            vk::raii::DeviceMemory BufferMemory = nullptr;
            Device.CreateBuffer(
                BufferSize,
                vk::BufferUsageFlagBits::eUniformBuffer,
                vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent,
                Buffer,
                BufferMemory);
            UniformBuffersMapped[I] = BufferMemory.mapMemory(0, BufferSize);
            UniformBuffers.push_back(std::move(Buffer));
            UniformBuffersMemory.push_back(std::move(BufferMemory));
        }
    }

    void BMGame::CreateDescriptorSets()
    {
        DescriptorSets.clear();
        DescriptorPool = nullptr;

        const size_t Count = SwapChain->ImageCount();

        const vk::DescriptorPoolSize PoolSize{
            .type = vk::DescriptorType::eUniformBuffer,
            .descriptorCount = static_cast<uint32_t>(Count),
        };
        const vk::DescriptorPoolCreateInfo PoolInfo{
            .flags = vk::DescriptorPoolCreateFlagBits::eFreeDescriptorSet,
            .maxSets = static_cast<uint32_t>(Count),
            .poolSizeCount = 1,
            .pPoolSizes = &PoolSize,
        };
        DescriptorPool = Device.GetDevice().createDescriptorPool(PoolInfo);

        const std::vector<vk::DescriptorSetLayout> Layouts(Count, *DescriptorSetLayout);
        const vk::DescriptorSetAllocateInfo AllocInfo{
            .descriptorPool = *DescriptorPool,
            .descriptorSetCount = static_cast<uint32_t>(Count),
            .pSetLayouts = Layouts.data(),
        };
        DescriptorSets = Device.GetDevice().allocateDescriptorSets(AllocInfo);

        for (size_t I = 0; I < Count; I++)
        {
            const vk::DescriptorBufferInfo BufferInfo{
                .buffer = *UniformBuffers[I],
                .offset = 0,
                .range = sizeof(UniformBufferObject),
            };
            const vk::WriteDescriptorSet DescriptorWrite{
                .dstSet = *DescriptorSets[I],
                .dstBinding = 0,
                .dstArrayElement = 0,
                .descriptorCount = 1,
                .descriptorType = vk::DescriptorType::eUniformBuffer,
                .pBufferInfo = &BufferInfo,
            };
            Device.GetDevice().updateDescriptorSets(DescriptorWrite, {});
        }
    }

    void BMGame::UpdateUniformBuffer(const uint32_t ImageIndex)
    {
        static auto StartTime = std::chrono::high_resolution_clock::now();
        const auto CurrentTime = std::chrono::high_resolution_clock::now();
        const float Time = std::chrono::duration<float>(CurrentTime - StartTime).count();

        UniformBufferObject Ubo{};
        Ubo.Model = glm::rotate(glm::mat4(1.0f), Time * glm::radians(90.0f), glm::vec3(0.0f, 0.0f, 1.0f));
        Ubo.View = glm::lookAt(glm::vec3(2.0f, 2.0f, 2.0f), glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f));
        Ubo.Proj = glm::perspective(glm::radians(45.0f), SwapChain->ExtentAspectRatio(), 0.1f, 10.0f);

        std::memcpy(UniformBuffersMapped[ImageIndex], &Ubo, sizeof(Ubo));
    }
    
    void BMGame::RecordCommandBuffer(const uint32_t ImageIndex)
    {
        constexpr vk::CommandBufferBeginInfo BeginInfo{};
            
        CommandBuffers[ImageIndex].begin(BeginInfo);
            
        vk::RenderPassBeginInfo RenderPassInfo{
            .renderPass = SwapChain->GetRenderPass(),
            .framebuffer = SwapChain->GetFrameBuffer(ImageIndex),
            .renderArea = vk::Rect2D{
                .offset = vk::Offset2D{0, 0},
                .extent = SwapChain->GetSwapChainExtent(),
            },
        };
            
        std::array<vk::ClearValue, 2> ClearValues{};
        ClearValues[0].color = vk::ClearColorValue{0.1f, 0.1f, 0.1f, 1.0f};
        ClearValues[1].depthStencil = vk::ClearDepthStencilValue{.depth = 1.0f, .stencil = 0};
        RenderPassInfo.clearValueCount = static_cast<uint32_t>(ClearValues.size());
        RenderPassInfo.pClearValues = ClearValues.data();
            
        CommandBuffers[ImageIndex].beginRenderPass(RenderPassInfo, vk::SubpassContents::eInline);
        
        vk::Viewport Viewport{};
        Viewport.x = 0.0f;
        Viewport.y = static_cast<float>(SwapChain->GetSwapChainExtent().height);
        Viewport.width = static_cast<float>(SwapChain->GetSwapChainExtent().width);
        Viewport.height = -static_cast<float>(SwapChain->GetSwapChainExtent().height);
        Viewport.minDepth = 0.0f;
        Viewport.maxDepth = 1.0f;
        const vk::Rect2D Scissor{.offset = { .x = 0, .y = 0}, .extent = SwapChain->GetSwapChainExtent()};
        
        CommandBuffers[ImageIndex].setViewport(0, Viewport);
        CommandBuffers[ImageIndex].setScissor(0, Scissor);
        
            
        Pipeline->Bind(*CommandBuffers[ImageIndex]);
        CommandBuffers[ImageIndex].bindDescriptorSets(
            vk::PipelineBindPoint::eGraphics, *PipelineLayout, 0,
            *DescriptorSets[ImageIndex], {});
        Model->Bind(*CommandBuffers[ImageIndex]);
        Model->Draw(*CommandBuffers[ImageIndex]);
            
        CommandBuffers[ImageIndex].endRenderPass();
        CommandBuffers[ImageIndex].end();
    }

    void BMGame::Run()
    {
        try
        {
            while (!Window.ShouldClose())
            {
                glfwPollEvents();
                DrawFrame();
            }
        }
        catch (...)
        {
            Device.GetDevice().waitIdle();
            throw;
        }
        
        Device.GetDevice().waitIdle();
    }
    
    void BMGame::LoadModels()
    {
        std::vector<BMModel::Vertex> Vertices {
            {.Position = {0.0f, -0.5f}, .Colour = {1.0f, 0.0f, 0.0f}},
            {.Position = {0.5f, 0.5f}, .Colour = {0.0f, 1.0f, 0.0f}},
            {.Position = {-0.5f, 0.5f}, .Colour = {0.0f, 0.0f, 1.0f}},
        };
        
        Model = std::make_unique<BMModel>(Device, Vertices);
    }
}
