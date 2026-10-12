#include "Renderer/BMPipeline.h"

#include <cassert>
#include <fstream>

#include "Renderer/BMModel.h"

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
		assert(ConfigInfo.ColorAttachmentFormat != vk::Format::eUndefined);
		assert(ConfigInfo.DepthAttachmentFormat != vk::Format::eUndefined);
		const std::vector<char> VertexShader = ReadFile(VertexShaderPath);
		const std::vector<char> FragmentShader = ReadFile(FragmentShaderPath);
	
		vk::raii::ShaderModule VertexShaderModule = CreateShaderModule(VertexShader);
		vk::raii::ShaderModule FragmentShaderModule = CreateShaderModule(FragmentShader);
		
		vk::PipelineShaderStageCreateInfo ShaderStages[2]{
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
		vk::PipelineVertexInputStateCreateInfo VertexInputInfo{
			.vertexBindingDescriptionCount = static_cast<uint32_t>(BindingDescriptions.size()),
			.pVertexBindingDescriptions = BindingDescriptions.data(),
			.vertexAttributeDescriptionCount = static_cast<uint32_t>(AttributeDescriptions.size()),
			.pVertexAttributeDescriptions = AttributeDescriptions.data()
		};
		
		vk::PipelineDepthStencilStateCreateInfo DepthStencil{
			.depthTestEnable       = vk::True,
			.depthWriteEnable      = vk::True,
			.depthCompareOp        = vk::CompareOp::eLess,
			.depthBoundsTestEnable = vk::False,
			.stencilTestEnable     = vk::False};

		// Dynamic rendering: the pipeline is created against a color attachment
		// format instead of a render pass.
		const vk::StructureChain<vk::GraphicsPipelineCreateInfo, vk::PipelineRenderingCreateInfo> PipelineCreateInfoChain = {
			{
				.stageCount = 2,
				.pStages = ShaderStages,
				.pVertexInputState = &VertexInputInfo,
				.pInputAssemblyState = &ConfigInfo.InputAssemblyInfo,
				.pViewportState = &ConfigInfo.ViewportStateInfo,
				.pRasterizationState = &ConfigInfo.RasterizationInfo,
				.pMultisampleState = &ConfigInfo.MultisampleInfo,
				.pDepthStencilState = &DepthStencil,
				.pColorBlendState = &ConfigInfo.ColorBlendInfo,
				.pDynamicState = &ConfigInfo.DynamicStateInfo,
				.layout = ConfigInfo.PipelineLayout,
				.basePipelineIndex = -1,
			},
			{
				.colorAttachmentCount = 1,
				.pColorAttachmentFormats = &ConfigInfo.ColorAttachmentFormat,
				.depthAttachmentFormat = ConfigInfo.DepthAttachmentFormat,
			},
		};

		GraphicsPipeline = Device.GetDevice().createGraphicsPipeline(nullptr, PipelineCreateInfoChain.get<vk::GraphicsPipelineCreateInfo>());
	}
	
	vk::raii::ShaderModule BMPipeline::CreateShaderModule(const std::vector<char>& ShaderCode)
	{
		assert(ShaderCode.size() % 4 == 0 && "Shader code size must be a multiple of 4");
		const vk::ShaderModuleCreateInfo CreateInfo{
			.codeSize = ShaderCode.size(),
			.pCode = reinterpret_cast<const uint32_t*>(ShaderCode.data()),
		};
		
		return Device.GetDevice().createShaderModule(CreateInfo);
	}

	void BMPipeline::Bind(vk::CommandBuffer CommandBuffer) const
	{
		CommandBuffer.bindPipeline(vk::PipelineBindPoint::eGraphics, *GraphicsPipeline);
	}
	
	void BMPipeline::DefaultPipelineConfigInfo(PipelineConfigInfo& ConfigInfo) 
	{
		ConfigInfo.InputAssemblyInfo.topology = vk::PrimitiveTopology::eTriangleList;
		ConfigInfo.InputAssemblyInfo.primitiveRestartEnable = VK_FALSE;
		
		ConfigInfo.ViewportStateInfo.viewportCount = 1;
		ConfigInfo.ViewportStateInfo.pViewports = nullptr;
		ConfigInfo.ViewportStateInfo.scissorCount = 1;
		ConfigInfo.ViewportStateInfo.pScissors = nullptr;
		
		ConfigInfo.RasterizationInfo.depthClampEnable = VK_FALSE;
		ConfigInfo.RasterizationInfo.rasterizerDiscardEnable = VK_FALSE;
		ConfigInfo.RasterizationInfo.polygonMode = vk::PolygonMode::eFill;
		ConfigInfo.RasterizationInfo.lineWidth = 1.0f;
		ConfigInfo.RasterizationInfo.cullMode = vk::CullModeFlagBits::eBack;
		ConfigInfo.RasterizationInfo.frontFace = vk::FrontFace::eCounterClockwise;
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

		ConfigInfo.DynamicStateEnables = { vk::DynamicState::eViewport, vk::DynamicState::eScissor };
		ConfigInfo.DynamicStateInfo.pDynamicStates = ConfigInfo.DynamicStateEnables.data();
		ConfigInfo.DynamicStateInfo.dynamicStateCount = static_cast<uint32_t>(ConfigInfo.DynamicStateEnables.size());
		ConfigInfo.DynamicStateInfo.flags = {};
	}
}
