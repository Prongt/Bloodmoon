#include "BMGame.h"

#include <array>
#include <stdexcept>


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
        vk::PipelineLayoutCreateInfo PipelineLayoutInfo{};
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
        Viewport.y = 0.0f;
        Viewport.width = static_cast<float>(SwapChain->GetSwapChainExtent().width);
        Viewport.height = static_cast<float>(SwapChain->GetSwapChainExtent().height);
        Viewport.minDepth = 0.0f;
        Viewport.maxDepth = 1.0f;
        const vk::Rect2D Scissor{.offset = { .x = 0, .y = 0}, .extent = SwapChain->GetSwapChainExtent()};
        
        CommandBuffers[ImageIndex].setViewport(0, Viewport);
        CommandBuffers[ImageIndex].setScissor(0, Scissor);
        
            
        Pipeline->Bind(*CommandBuffers[ImageIndex]);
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
