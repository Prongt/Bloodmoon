#include "BMApp.h"



namespace BloodMoon
{
    BMApp::BMApp()
    {
        CreatePipelineLayout();
        CreatePipeline();
        CreateCommandBuffers();
    }
    BMApp::~BMApp()
    {
        vkDestroyPipelineLayout(Device.GetDevice(), PipelineLayout, nullptr);
    }
    
    void BMApp::CreatePipelineLayout()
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
    
    void BMApp::CreatePipeline()
    {
        PipelineConfigInfo PipelineConfig = BMPipeline::DefaultPipelineConfigInfo(SwapChain.Width(), SwapChain.Height());
        PipelineConfig.RenderPass = SwapChain.GetRenderPass();
        PipelineConfig.PipelineLayout = PipelineLayout;
        Pipeline = std::make_unique<BMPipeline>(Device, PipelineConfig, "shaders/SimpleShader.vert.spv", "shaders/SimpleShader.frag.spv");
    }
    
    void BMApp::CreateCommandBuffers() {}
    void BMApp::DrawFrame() {}
    void BMApp::Run()
    {
        while (!Window.ShouldClose())
        {
            glfwPollEvents();
        }
    }
}