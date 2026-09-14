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
        vk::PipelineLayoutCreateInfo pipelineLayoutInfo{};
        PipelineLayout = Device.GetDevice().createPipelineLayout(pipelineLayoutInfo);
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
        vk::CommandBufferAllocateInfo allocateInfo{
            .commandPool = *Device.GetCommandPool(),
            .level = vk::CommandBufferLevel::ePrimary,
            .commandBufferCount = static_cast<uint32_t>(SwapChain->ImageCount()),
        };

        CommandBuffers = Device.GetDevice().allocateCommandBuffers(allocateInfo);
    }
    void BMGame::FreeCommandBuffers()
    {
       CommandBuffers.clear();
    }

    void BMGame::DrawFrame()
    {
        uint32_t ImageIndex;
        VkResult Result = SwapChain->AcquireNextImage(&ImageIndex);
        
        if (Result == VK_ERROR_OUT_OF_DATE_KHR)
        {
            RecreateSwapChain();
            return;
        }
        
        if (Result != VK_SUCCESS && Result != VK_SUBOPTIMAL_KHR)
        {
            throw std::runtime_error("failed to acquire swap chain image!");
        }
        
        RecordCommandBuffer(ImageIndex);
        Result = SwapChain->SubmitCommandBuffers(&*CommandBuffers[ImageIndex], &ImageIndex);
        
        if (Result == VK_ERROR_OUT_OF_DATE_KHR || Result == VK_SUBOPTIMAL_KHR || Window.WasWindowResized())
        {
            Window.SetWindowResized();
            RecreateSwapChain();
            return;
        }
        
        if (Result != VK_SUCCESS && Result != VK_SUBOPTIMAL_KHR)
        {
            throw std::runtime_error("failed to present swap chain image!");
        }
    }
    void BMGame::RecreateSwapChain()
    {
        VkExtent2D Extent = Window.GetExtent();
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
    
    void BMGame::RecordCommandBuffer(uint32_t ImageIndex)
    {
        vk::CommandBufferBeginInfo beginInfo{};
            
        CommandBuffers[ImageIndex].begin(beginInfo);
            
        vk::RenderPassBeginInfo renderPassInfo{
            .renderPass = SwapChain->GetRenderPass(),
            .framebuffer = SwapChain->GetFrameBuffer(ImageIndex),
            .renderArea = vk::Rect2D{
                .offset = vk::Offset2D{0, 0},
                .extent = SwapChain->GetSwapChainExtent(),
            },
        };
            
        std::array<vk::ClearValue, 2> clearValues{};
        clearValues[0].color = vk::ClearColorValue{0.1f, 0.1f, 0.1f, 1.0f};
        clearValues[1].depthStencil = vk::ClearDepthStencilValue{.depth = 1.0f, .stencil = 0};
        renderPassInfo.clearValueCount = static_cast<uint32_t>(clearValues.size());
        renderPassInfo.pClearValues = clearValues.data();
            
        CommandBuffers[ImageIndex].beginRenderPass(renderPassInfo, vk::SubpassContents::eInline);
        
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
            {{0.0f, -0.5f}, {1.0f, 0.0f, 0.0f}},
            {{0.5f, 0.5f}, {0.0f, 1.0f, 0.0f}},
            {{-0.5f, 0.5f}, {0.0f, 0.0f, 1.0f}},
        };
        
        Model = std::make_unique<BMModel>(Device, Vertices);
    }
}
