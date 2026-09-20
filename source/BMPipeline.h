#pragma once
#include <string>
#include <vector>

#include "BMEngineDevice.h"

namespace BloodMoon
{
	// Holds create-info structs for the graphics pipeline. Several members contain
	// internal pointers to other members (e.g. ColorBlendInfo.pAttachments points
	// to ColorBlendAttachment), set by DefaultPipelineConfigInfo. The struct must
	// outlive the pipeline creation call and must not be moved or copied.
	struct PipelineConfigInfo
	{
		PipelineConfigInfo(const PipelineConfigInfo&) = delete;
		PipelineConfigInfo() = default;
		PipelineConfigInfo& operator=(const PipelineConfigInfo&) = delete;
		
		vk::PipelineViewportStateCreateInfo ViewportStateInfo;
		vk::PipelineInputAssemblyStateCreateInfo InputAssemblyInfo;
		vk::PipelineRasterizationStateCreateInfo RasterizationInfo;
		vk::PipelineMultisampleStateCreateInfo MultisampleInfo;
		vk::PipelineColorBlendAttachmentState ColorBlendAttachment;
		vk::PipelineColorBlendStateCreateInfo ColorBlendInfo;
		vk::PipelineDepthStencilStateCreateInfo DepthStencilInfo;
		std::vector<vk::DynamicState> DynamicStateEnables;
		vk::PipelineDynamicStateCreateInfo DynamicStateInfo;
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
		
		void Bind(vk::CommandBuffer CommandBuffer) const;
		static void DefaultPipelineConfigInfo(PipelineConfigInfo& ConfigInfo);
		
	private:
		static std::vector<char> ReadFile(const std::string& Filepath);
		void CreateGraphicsPipeline(const PipelineConfigInfo& ConfigInfo, const std::string& VertexShaderPath, const std::string& FragmentShaderPath);
		
		vk::raii::ShaderModule CreateShaderModule(const std::vector<char>& ShaderCode);
		
		BMDevice& Device;
		vk::raii::Pipeline GraphicsPipeline = nullptr;
	};
}
