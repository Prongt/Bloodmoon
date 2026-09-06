#include "BMGame.h"



namespace BloodMoon
{
    BMGame::BMGame()
    {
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

    void BMGame::CreateCommandBuffers() {}
    void BMGame::DrawFrame() {}
    void BMGame::Run()
    {
        while (!Window.ShouldClose())
        {
            glfwPollEvents();
        }
    }
}