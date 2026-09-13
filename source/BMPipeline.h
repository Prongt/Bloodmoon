#pragma once
#include <string>
#include <vector>

#include "BMEngineDevice.h"

namespace BloodMoon
{
	struct PipelineConfigInfo
	{
		vk::Viewport Viewport;
		vk::Rect2D Scissor;
		vk::PipelineInputAssemblyStateCreateInfo InputAssemblyInfo;
		vk::PipelineRasterizationStateCreateInfo RasterizationInfo;
		vk::PipelineMultisampleStateCreateInfo MultisampleInfo;
		vk::PipelineColorBlendAttachmentState ColorBlendAttachment;
		vk::PipelineColorBlendStateCreateInfo ColorBlendInfo;
		vk::PipelineDepthStencilStateCreateInfo DepthStencilInfo;
		vk::PipelineLayout PipelineLayout = nullptr;
		vk::RenderPass RenderPass = nullptr;
		uint32_t Subpass = 0;
	};
	
	class BMPipeline
	{
	public:
		BMPipeline(BMDevice& Device, const PipelineConfigInfo& ConfigInfo, const std::string& VertexShaderPath, const std::string& FragmentShaderPath);
		~BMPipeline() = default;
		
		BMPipeline(const BMPipeline&) = delete;
		BMPipeline& operator=(const BMPipeline&) = delete;
		BMPipeline(BMPipeline&&) = delete;
		BMPipeline& operator=(BMPipeline&&) = delete;
		
		void Bind(VkCommandBuffer CommandBuffer);
		static PipelineConfigInfo DefaultPipelineConfigInfo(uint32_t Width, uint32_t Height);
		
	private:
		static std::vector<char> ReadFile(const std::string& Filepath);
		void CreateGraphicsPipeline(const PipelineConfigInfo& ConfigInfo, const std::string& VertexShaderPath, const std::string& FragmentShaderPath);
		
		vk::raii::ShaderModule CreateShaderModule(const std::vector<char>& ShaderCode);
		
		BMDevice& Device;
		vk::raii::Pipeline GraphicsPipeline = nullptr;
	};
}
