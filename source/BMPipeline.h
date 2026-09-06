#pragma once
#include <string>
#include <vector>

#include "BMEngineDevice.h"

namespace BloodMoon
{
	struct PipelineConfigInfo
	{
		VkViewport Viewport;
		VkRect2D Scissor;
		VkPipelineInputAssemblyStateCreateInfo InputAssemblyInfo;
		VkPipelineRasterizationStateCreateInfo RasterizationInfo;
		VkPipelineMultisampleStateCreateInfo MultisampleInfo;
		VkPipelineColorBlendAttachmentState ColorBlendAttachment;
		VkPipelineColorBlendStateCreateInfo ColorBlendInfo;
		VkPipelineDepthStencilStateCreateInfo DepthStencilInfo;
		VkPipelineLayout PipelineLayout = nullptr;
		VkRenderPass RenderPass = nullptr;
		uint32_t Subpass = 0;
	};
	
	class BMPipeline
	{
	public:
		BMPipeline(BMDevice& Device, const PipelineConfigInfo& ConfigInfo, const std::string& VertexShaderPath, const std::string& FragmentShaderPath);
		~BMPipeline();
		
		BMPipeline(const BMPipeline&) = delete;
		void operator=(const BMPipeline&) = delete;
		
		void Bind(VkCommandBuffer CommandBuffer);
		static PipelineConfigInfo DefaultPipelineConfigInfo(uint32_t Width, uint32_t Height);
		
	private:
		static std::vector<char> ReadFile(const std::string& Filepath);
		void CreateGraphicsPipeline(const PipelineConfigInfo& ConfigInfo, const std::string& VertexShaderPath, const std::string& FragmentShaderPath);
		
		void CreateShaderModule(const std::vector<char>& ShaderCode, VkShaderModule& ShaderModule);
		
		BMDevice& Device;
		VkPipeline GraphicsPipeline;
		VkShaderModule VertexShaderModule;
		VkShaderModule FragmentShaderModule;
	};
}
