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
    BMGame::~BMGame()
    {
        vkDestroyPipelineLayout(Device.GetDevice(), PipelineLayout, nullptr);
    }

    void BMGame::CreatePipelineLayout()
    {
        VkPipelineLayoutCreateInfo PipelineLayoutInfo {};
        PipelineLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
        PipelineLayoutInfo.setLayoutCount = 0;
        PipelineLayoutInfo.pSetLayouts = nullptr;
        PipelineLayoutInfo.pushConstantRangeCount = 0;
        PipelineLayoutInfo.pPushConstantRanges = nullptr;

        if (vkCreatePipelineLayout(Device.GetDevice(), &PipelineLayoutInfo, nullptr, &PipelineLayout) != VK_SUCCESS)
        {
            throw std::runtime_error("failed to create pipeline layout!");
        }
    }

    void BMGame::CreatePipeline()
    {
        PipelineConfigInfo PipelineConfig = BMPipeline::DefaultPipelineConfigInfo(SwapChain.Width(), SwapChain.Height());
        PipelineConfig.RenderPass = SwapChain.GetRenderPass();
        PipelineConfig.PipelineLayout = PipelineLayout;
        Pipeline = std::make_unique<BMPipeline>(Device, PipelineConfig, "shaders/SimpleShader.vert.spv", "shaders/SimpleShader.frag.spv");
    }

    void BMGame::CreateCommandBuffers()
    {
        CommandBuffers.resize(SwapChain.ImageCount());
        
        VkCommandBufferAllocateInfo AllocateInfo {};
        AllocateInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
        AllocateInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        AllocateInfo.commandPool = Device.GetCommandPool();
        AllocateInfo.commandBufferCount = static_cast<uint32_t>(CommandBuffers.size());
        
        if (vkAllocateCommandBuffers(Device.GetDevice(), &AllocateInfo, CommandBuffers.data()) != VK_SUCCESS)
        {
            throw std::runtime_error("failed to allocate command buffers!");
        }
        
        
        for (uint32_t I = 0; I < CommandBuffers.size(); ++I )
        {
            VkCommandBufferBeginInfo BeginInfo {};
            BeginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
            
            if (vkBeginCommandBuffer(CommandBuffers[I], &BeginInfo) != VK_SUCCESS)
            {
                throw std::runtime_error("failed to begin command buffer!");
            }
            
            VkRenderPassBeginInfo RenderPassInfo {};
            RenderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
            RenderPassInfo.renderPass = SwapChain.GetRenderPass();
            RenderPassInfo.framebuffer = SwapChain.GetFrameBuffer(I);
            RenderPassInfo.renderArea.offset = { .x = 0, .y = 0 };
            RenderPassInfo.renderArea.extent = SwapChain.GetSwapChainExtent();
            
            std::array<VkClearValue, 2> ClearValues {};
            ClearValues[0].color = {{ 0.1f, 0.1f, 0.1f, 1.0f }};
            ClearValues[1].depthStencil = { .depth = 1.0f, .stencil = 0 };
            RenderPassInfo.clearValueCount = static_cast<uint32_t>(ClearValues.size());
            RenderPassInfo.pClearValues = ClearValues.data();
            
            vkCmdBeginRenderPass(CommandBuffers[I], &RenderPassInfo, VK_SUBPASS_CONTENTS_INLINE);
            
            Pipeline->Bind(CommandBuffers[I]);
            Model->Bind(CommandBuffers[I]);
            Model->Draw(CommandBuffers[I]);
            
            vkCmdEndRenderPass(CommandBuffers[I]);
            if (vkEndCommandBuffer(CommandBuffers[I]) != VK_SUCCESS)
            {
                throw std::runtime_error("failed to end command buffer!");
            }
            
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
        
        Result = SwapChain.SubmitCommandBuffers(&CommandBuffers[ImageIndex], &ImageIndex);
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
            vkDeviceWaitIdle(Device.GetDevice());
            throw;
        }
        
        vkDeviceWaitIdle(Device.GetDevice());
    }
    
    void BMGame::LoadModels()
    {
        std::vector<BMModel::Vertex> Vertices {
            {{0.0f, -0.5f}},
            {{0.5f, 0.5f}},
            {{-0.5f, 0.5f}},
        };
        
        Model = std::make_unique<BMModel>(Device, Vertices);
    }
}
