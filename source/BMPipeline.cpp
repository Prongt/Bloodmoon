#include "BMPipeline.h"

#include <cassert>
#include <fstream>
#include <iostream>

#include "BMModel.h"

namespace BloodMoon
{
	BMPipeline::BMPipeline(BMDevice& Device, const PipelineConfigInfo& ConfigInfo, const std::string& VertexShaderPath, const std::string& FragmentShaderPath)
		: Device(Device)
	{
		CreateGraphicsPipeline(ConfigInfo, VertexShaderPath, FragmentShaderPath);
	}
	
	std::vector<char> BMPipeline::ReadFile(const std::string& Filepath)
	{
		std::ifstream File(Filepath, std::ios::ate | std::ios::binary);
	
		if (!File.is_open())
		{
			throw std::runtime_error("Failed to open file: " + Filepath);
		}

		const std::streampos EndPos = File.tellg();
		if (EndPos == std::streampos(-1))
		{
			throw std::runtime_error("Failed to determine file size: " + Filepath);
		}
		const std::streamsize FileSize = EndPos;
		std::vector<char> Buffer(static_cast<std::vector<char>::size_type>(FileSize));
	
		File.seekg(0);
		File.read(Buffer.data(), FileSize);
		if (File.gcount() != FileSize)
		{
			throw std::runtime_error("Failed to read entire file: " + Filepath);
		}
		return Buffer;
	}

	void BMPipeline::CreateGraphicsPipeline(const PipelineConfigInfo& ConfigInfo, const std::string& VertexShaderPath, const std::string& FragmentShaderPath)
	{
		assert(ConfigInfo.PipelineLayout != nullptr);
		assert(ConfigInfo.RenderPass != nullptr);
		const std::vector<char> VertexShader = ReadFile(VertexShaderPath);
		const std::vector<char> FragmentShader = ReadFile(FragmentShaderPath);
	
		vk::raii::ShaderModule VertexShaderModule = CreateShaderModule(VertexShader);
		vk::raii::ShaderModule FragmentShaderModule = CreateShaderModule(FragmentShader);
		
		vk::PipelineShaderStageCreateInfo shaderStages[2]{
			{
				.stage = vk::ShaderStageFlagBits::eVertex,
				.module = *VertexShaderModule,
				.pName = "main",
			},
			{
				.stage = vk::ShaderStageFlagBits::eFragment,
				.module = *FragmentShaderModule,
				.pName = "main",
			},
		};

		const std::vector<vk::VertexInputBindingDescription> BindingDescriptions = BMModel::Vertex::GetBindingDescriptions();
		const std::vector<vk::VertexInputAttributeDescription> AttributeDescriptions = BMModel::Vertex::GetAttributeDescriptions();
		vk::PipelineVertexInputStateCreateInfo vertexInputInfo{
			.vertexBindingDescriptionCount = static_cast<uint32_t>(BindingDescriptions.size()),
			.pVertexBindingDescriptions = BindingDescriptions.data(),
			.vertexAttributeDescriptionCount = static_cast<uint32_t>(AttributeDescriptions.size()),
			.pVertexAttributeDescriptions = AttributeDescriptions.data(),
		};
		
		vk::PipelineViewportStateCreateInfo viewportInfo{
			.viewportCount = 1,
			.pViewports = &ConfigInfo.Viewport,
			.scissorCount = 1,
			.pScissors = &ConfigInfo.Scissor,
		};
		
		vk::GraphicsPipelineCreateInfo pipelineInfo{
			.stageCount = 2,
			.pStages = shaderStages,
			.pVertexInputState = &vertexInputInfo,
			.pInputAssemblyState = &ConfigInfo.InputAssemblyInfo,
			.pViewportState = &viewportInfo,
			.pRasterizationState = &ConfigInfo.RasterizationInfo,
			.pMultisampleState = &ConfigInfo.MultisampleInfo,
			.pDepthStencilState = &ConfigInfo.DepthStencilInfo,
			.pColorBlendState = &ConfigInfo.ColorBlendInfo,
			.pDynamicState = nullptr,
			.layout = ConfigInfo.PipelineLayout,
			.renderPass = ConfigInfo.RenderPass,
			.subpass = ConfigInfo.Subpass,
			.basePipelineIndex = -1,
		};
		
		GraphicsPipeline = Device.GetDevice().createGraphicsPipeline(nullptr, pipelineInfo);
	}
	
	vk::raii::ShaderModule BMPipeline::CreateShaderModule(const std::vector<char>& ShaderCode)
	{
		assert(ShaderCode.size() % 4 == 0 && "Shader code size must be a multiple of 4");
		vk::ShaderModuleCreateInfo createInfo{
			.codeSize = ShaderCode.size(),
			.pCode = reinterpret_cast<const uint32_t*>(ShaderCode.data()),
		};
		
		return Device.GetDevice().createShaderModule(createInfo);
	}

	void BMPipeline::Bind(VkCommandBuffer CommandBuffer)
	{
		vkCmdBindPipeline(CommandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, *GraphicsPipeline);
	}
	
	PipelineConfigInfo BMPipeline::DefaultPipelineConfigInfo(const uint32_t Width, const uint32_t Height)
	{
		PipelineConfigInfo ConfigInfo{};
		ConfigInfo.InputAssemblyInfo.topology = vk::PrimitiveTopology::eTriangleList;
		ConfigInfo.InputAssemblyInfo.primitiveRestartEnable = VK_FALSE;
		
		ConfigInfo.Viewport.x = 0.0f;
		ConfigInfo.Viewport.y = 0.0f;
		ConfigInfo.Viewport.width = static_cast<float>(Width);
		ConfigInfo.Viewport.height = static_cast<float>(Height);
		ConfigInfo.Viewport.minDepth = 0.0f;
		ConfigInfo.Viewport.maxDepth = 1.0f;
		
		ConfigInfo.Scissor.offset = vk::Offset2D{0, 0};
		ConfigInfo.Scissor.extent = vk::Extent2D{Width, Height};
		
		ConfigInfo.RasterizationInfo.depthClampEnable = VK_FALSE;
		ConfigInfo.RasterizationInfo.rasterizerDiscardEnable = VK_FALSE;
		ConfigInfo.RasterizationInfo.polygonMode = vk::PolygonMode::eFill;
		ConfigInfo.RasterizationInfo.lineWidth = 1.0f;
		ConfigInfo.RasterizationInfo.cullMode = vk::CullModeFlagBits::eNone;
		ConfigInfo.RasterizationInfo.frontFace = vk::FrontFace::eClockwise;
		ConfigInfo.RasterizationInfo.depthBiasEnable = VK_FALSE;
		ConfigInfo.RasterizationInfo.depthBiasConstantFactor = 0.0f;
		ConfigInfo.RasterizationInfo.depthBiasClamp = 0.0f;
		ConfigInfo.RasterizationInfo.depthBiasSlopeFactor = 0.0f;
		
		ConfigInfo.MultisampleInfo.sampleShadingEnable = VK_FALSE;
		ConfigInfo.MultisampleInfo.rasterizationSamples = vk::SampleCountFlagBits::e1;
		ConfigInfo.MultisampleInfo.minSampleShading = 1.0f;
		ConfigInfo.MultisampleInfo.pSampleMask = nullptr;
		ConfigInfo.MultisampleInfo.alphaToCoverageEnable = VK_FALSE;
		ConfigInfo.MultisampleInfo.alphaToOneEnable = VK_FALSE;
 
		ConfigInfo.ColorBlendAttachment.colorWriteMask =
		  vk::ColorComponentFlagBits::eR | vk::ColorComponentFlagBits::eG | vk::ColorComponentFlagBits::eB |
		  vk::ColorComponentFlagBits::eA;
		ConfigInfo.ColorBlendAttachment.blendEnable = VK_FALSE;
		ConfigInfo.ColorBlendAttachment.srcColorBlendFactor = vk::BlendFactor::eOne;
		ConfigInfo.ColorBlendAttachment.dstColorBlendFactor = vk::BlendFactor::eZero;
		ConfigInfo.ColorBlendAttachment.colorBlendOp = vk::BlendOp::eAdd;
		ConfigInfo.ColorBlendAttachment.srcAlphaBlendFactor = vk::BlendFactor::eOne;
		ConfigInfo.ColorBlendAttachment.dstAlphaBlendFactor = vk::BlendFactor::eZero;
		ConfigInfo.ColorBlendAttachment.alphaBlendOp = vk::BlendOp::eAdd;
 
		ConfigInfo.ColorBlendInfo.logicOpEnable = VK_FALSE;
		ConfigInfo.ColorBlendInfo.logicOp = vk::LogicOp::eCopy;
		ConfigInfo.ColorBlendInfo.attachmentCount = 1;
		ConfigInfo.ColorBlendInfo.pAttachments = &ConfigInfo.ColorBlendAttachment;
		ConfigInfo.ColorBlendInfo.blendConstants[0] = 0.0f;
		ConfigInfo.ColorBlendInfo.blendConstants[1] = 0.0f;
		ConfigInfo.ColorBlendInfo.blendConstants[2] = 0.0f;
		ConfigInfo.ColorBlendInfo.blendConstants[3] = 0.0f;
 
		ConfigInfo.DepthStencilInfo.depthTestEnable = VK_TRUE;
		ConfigInfo.DepthStencilInfo.depthWriteEnable = VK_TRUE;
		ConfigInfo.DepthStencilInfo.depthCompareOp = vk::CompareOp::eLess;
		ConfigInfo.DepthStencilInfo.depthBoundsTestEnable = VK_FALSE;
		ConfigInfo.DepthStencilInfo.minDepthBounds = 0.0f;
		ConfigInfo.DepthStencilInfo.maxDepthBounds = 1.0f;
		ConfigInfo.DepthStencilInfo.stencilTestEnable = VK_FALSE;
		ConfigInfo.DepthStencilInfo.front = {};
		ConfigInfo.DepthStencilInfo.back = {};
		
		return ConfigInfo;
	}
}
