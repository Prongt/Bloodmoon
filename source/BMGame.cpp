#include "BMGame.h"

#include <array>
#include <stdexcept>


namespace BloodMoon
{
    BMGame::BMGame()
    {
        LoadModels();
        CreatePipelineLayout();
        CreatePipeline();
        CreateCommandBuffers();
    }

    void BMGame::CreatePipelineLayout()
    {
        vk::PipelineLayoutCreateInfo pipelineLayoutInfo{};
        PipelineLayout = Device.GetDevice().createPipelineLayout(pipelineLayoutInfo);
    }

    void BMGame::CreatePipeline()
    {
        PipelineConfigInfo PipelineConfig = BMPipeline::DefaultPipelineConfigInfo(SwapChain.Width(), SwapChain.Height());
        PipelineConfig.RenderPass = SwapChain.GetRenderPass();
        PipelineConfig.PipelineLayout = *PipelineLayout;
        Pipeline = std::make_unique<BMPipeline>(Device, PipelineConfig, "shaders/SimpleShader.vert.spv", "shaders/SimpleShader.frag.spv");
    }

    void BMGame::CreateCommandBuffers()
    {
        vk::CommandBufferAllocateInfo allocateInfo{
            .commandPool = *Device.GetCommandPool(),
            .level = vk::CommandBufferLevel::ePrimary,
            .commandBufferCount = static_cast<uint32_t>(SwapChain.ImageCount()),
        };

        CommandBuffers = Device.GetDevice().allocateCommandBuffers(allocateInfo);
        
        for (uint32_t I = 0; I < CommandBuffers.size(); ++I)
        {
            vk::CommandBufferBeginInfo beginInfo{};
            
            CommandBuffers[I].begin(beginInfo);
            
            vk::RenderPassBeginInfo renderPassInfo{
                .renderPass = SwapChain.GetRenderPass(),
                .framebuffer = SwapChain.GetFrameBuffer(I),
                .renderArea = vk::Rect2D{
                    .offset = vk::Offset2D{0, 0},
                    .extent = SwapChain.GetSwapChainExtent(),
                },
            };
            
            std::array<vk::ClearValue, 2> clearValues{};
            clearValues[0].color = vk::ClearColorValue{0.1f, 0.1f, 0.1f, 1.0f};
            clearValues[1].depthStencil = vk::ClearDepthStencilValue{.depth = 1.0f, .stencil = 0};
            renderPassInfo.clearValueCount = static_cast<uint32_t>(clearValues.size());
            renderPassInfo.pClearValues = clearValues.data();
            
            CommandBuffers[I].beginRenderPass(renderPassInfo, vk::SubpassContents::eInline);
            
            Pipeline->Bind(*CommandBuffers[I]);
            Model->Bind(*CommandBuffers[I]);
            Model->Draw(*CommandBuffers[I]);
            
            CommandBuffers[I].endRenderPass();
            CommandBuffers[I].end();
        }
    }
    
    void BMGame::DrawFrame()
    {
        uint32_t ImageIndex;
        VkResult Result = SwapChain.AcquireNextImage(&ImageIndex);
        
        if (Result != VK_SUCCESS && Result != VK_SUBOPTIMAL_KHR)
        {
            throw std::runtime_error("failed to acquire swap chain image!");
        }
        
        Result = SwapChain.SubmitCommandBuffers(&*CommandBuffers[ImageIndex], &ImageIndex);
        // VK_ERROR_OUT_OF_DATE_KHR from present is a normal condition indicating the
        // swapchain needs recreation. The window is currently non-resizable so this is
        // unlikely, but when swapchain recreation is added this should trigger recreation
        // rather than throwing.
        if (Result != VK_SUCCESS && Result != VK_SUBOPTIMAL_KHR)
        {
            throw std::runtime_error("failed to present swap chain image!");
        }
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
