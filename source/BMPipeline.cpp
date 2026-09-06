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
		try
		{
			CreateGraphicsPipeline(ConfigInfo, VertexShaderPath, FragmentShaderPath);
		}
		catch (...)
		{
			if (GraphicsPipeline != VK_NULL_HANDLE)
			{
				vkDestroyPipeline(Device.GetDevice(), GraphicsPipeline, nullptr);
			}
			if (VertexShaderModule != VK_NULL_HANDLE)
			{
				vkDestroyShaderModule(Device.GetDevice(), VertexShaderModule, nullptr);
			}
			if (FragmentShaderModule != VK_NULL_HANDLE)
			{
				vkDestroyShaderModule(Device.GetDevice(), FragmentShaderModule, nullptr);
			}
			throw;
		}
	}
	BMPipeline::~BMPipeline()
	{
		if (VertexShaderModule != VK_NULL_HANDLE)
		{
			vkDestroyShaderModule(Device.GetDevice(), VertexShaderModule, nullptr);
		}
		if (FragmentShaderModule != VK_NULL_HANDLE)
		{
			vkDestroyShaderModule(Device.GetDevice(), FragmentShaderModule, nullptr);
		}
		if (GraphicsPipeline != VK_NULL_HANDLE)
		{
			vkDestroyPipeline(Device.GetDevice(), GraphicsPipeline, nullptr);
		}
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
		assert(ConfigInfo.PipelineLayout != VK_NULL_HANDLE);
		assert(ConfigInfo.RenderPass != VK_NULL_HANDLE);
		const std::vector<char> VertexShader = ReadFile(VertexShaderPath);
		const std::vector<char> FragmentShader = ReadFile(FragmentShaderPath);
	
		CreateShaderModule(VertexShader, VertexShaderModule);
		CreateShaderModule(FragmentShader, FragmentShaderModule);
		
		VkPipelineShaderStageCreateInfo ShaderStages[2]{};
		ShaderStages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
		ShaderStages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
		ShaderStages[0].module = VertexShaderModule;
		ShaderStages[0].pName = "main";
		ShaderStages[0].flags = 0;
		ShaderStages[0].pNext = nullptr;
		ShaderStages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
		ShaderStages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
		ShaderStages[1].module = FragmentShaderModule;
		ShaderStages[1].pName = "main";
		ShaderStages[1].flags = 0;
		ShaderStages[1].pNext = nullptr;

		const std::vector<VkVertexInputBindingDescription> BindingDescriptions = BMModel::Vertex::GetBindingDescriptions();
		const std::vector<VkVertexInputAttributeDescription> AttributeDescriptions = BMModel::Vertex::GetAttributeDescriptions();
		VkPipelineVertexInputStateCreateInfo VertexInputInfo{};
		VertexInputInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
		VertexInputInfo.vertexAttributeDescriptionCount = static_cast<uint32_t>(AttributeDescriptions.size());
		VertexInputInfo.vertexBindingDescriptionCount = static_cast<uint32_t>(BindingDescriptions.size());
		VertexInputInfo.pVertexAttributeDescriptions = AttributeDescriptions.data();
		VertexInputInfo.pVertexBindingDescriptions = BindingDescriptions.data();
		
		VkPipelineViewportStateCreateInfo ViewportInfo{};
		ViewportInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
		ViewportInfo.viewportCount = 1;
		ViewportInfo.pViewports = &ConfigInfo.Viewport;
		ViewportInfo.scissorCount = 1;
		ViewportInfo.pScissors = &ConfigInfo.Scissor;
		
		VkGraphicsPipelineCreateInfo PipelineInfo{};
		PipelineInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
		PipelineInfo.stageCount = 2;
		PipelineInfo.pStages = ShaderStages;
		PipelineInfo.pVertexInputState = &VertexInputInfo;
		PipelineInfo.pInputAssemblyState = &ConfigInfo.InputAssemblyInfo;
		PipelineInfo.pViewportState = &ViewportInfo;
		PipelineInfo.pMultisampleState = &ConfigInfo.MultisampleInfo;
		PipelineInfo.pRasterizationState = &ConfigInfo.RasterizationInfo;
		PipelineInfo.pColorBlendState = &ConfigInfo.ColorBlendInfo;
		PipelineInfo.pDepthStencilState = &ConfigInfo.DepthStencilInfo;
		PipelineInfo.pDynamicState = nullptr;
		
		PipelineInfo.layout = ConfigInfo.PipelineLayout;
		PipelineInfo.renderPass = ConfigInfo.RenderPass;
		PipelineInfo.subpass = ConfigInfo.Subpass;
		
		PipelineInfo.basePipelineIndex = -1;
		PipelineInfo.basePipelineHandle = VK_NULL_HANDLE;
		
		if (vkCreateGraphicsPipelines(Device.GetDevice(), VK_NULL_HANDLE, 1, &PipelineInfo, nullptr, &GraphicsPipeline) != VK_SUCCESS)
		{
			throw std::runtime_error("Failed to create graphics pipeline");
		}
		
	}
	void BMPipeline::CreateShaderModule(const std::vector<char>& ShaderCode, VkShaderModule& ShaderModule)
	{
		VkShaderModuleCreateInfo CreateInfo = {};
		CreateInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
		CreateInfo.codeSize = ShaderCode.size();
		CreateInfo.pCode = reinterpret_cast<const uint32_t*>(ShaderCode.data());
		
		if (vkCreateShaderModule(Device.GetDevice(), &CreateInfo, nullptr, &ShaderModule) != VK_SUCCESS)
		{
			throw std::runtime_error("Failed to create shader module");
		}
	}

	void BMPipeline::Bind(VkCommandBuffer CommandBuffer)
	{
		vkCmdBindPipeline(CommandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, GraphicsPipeline);
	}
	
	PipelineConfigInfo BMPipeline::DefaultPipelineConfigInfo(const uint32_t Width, const uint32_t Height)
	{
		PipelineConfigInfo ConfigInfo{};
		ConfigInfo.InputAssemblyInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
		ConfigInfo.InputAssemblyInfo.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
		ConfigInfo.InputAssemblyInfo.primitiveRestartEnable = VK_FALSE;
		
		ConfigInfo.Viewport.x = 0.0f;
		ConfigInfo.Viewport.y = 0.0f;
		ConfigInfo.Viewport.width = static_cast<float>(Width);
		ConfigInfo.Viewport.height = static_cast<float>(Height);
		ConfigInfo.Viewport.minDepth = 0.0f;
		ConfigInfo.Viewport.maxDepth = 1.0f;
		
		ConfigInfo.Scissor.offset = { 0, 0 };
		ConfigInfo.Scissor.extent = { Width, Height };
		
		ConfigInfo.RasterizationInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
		ConfigInfo.RasterizationInfo.depthClampEnable = VK_FALSE;
		ConfigInfo.RasterizationInfo.rasterizerDiscardEnable = VK_FALSE;
		ConfigInfo.RasterizationInfo.polygonMode = VK_POLYGON_MODE_FILL;
		ConfigInfo.RasterizationInfo.lineWidth = 1.0f;
		ConfigInfo.RasterizationInfo.cullMode = VK_CULL_MODE_NONE;
		ConfigInfo.RasterizationInfo.frontFace = VK_FRONT_FACE_CLOCKWISE;
		ConfigInfo.RasterizationInfo.depthBiasEnable = VK_FALSE;
		ConfigInfo.RasterizationInfo.depthBiasConstantFactor = 0.0f;
		ConfigInfo.RasterizationInfo.depthBiasClamp = 0.0f;
		ConfigInfo.RasterizationInfo.depthBiasSlopeFactor = 0.0f;
		
		ConfigInfo.MultisampleInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
		ConfigInfo.MultisampleInfo.sampleShadingEnable = VK_FALSE;
		ConfigInfo.MultisampleInfo.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
		ConfigInfo.MultisampleInfo.minSampleShading = 1.0f;           
		ConfigInfo.MultisampleInfo.pSampleMask = nullptr;             
		ConfigInfo.MultisampleInfo.alphaToCoverageEnable = VK_FALSE;  
		ConfigInfo.MultisampleInfo.alphaToOneEnable = VK_FALSE;       
 
		ConfigInfo.ColorBlendAttachment.colorWriteMask =
		  VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT |
		  VK_COLOR_COMPONENT_A_BIT;
		ConfigInfo.ColorBlendAttachment.blendEnable = VK_FALSE;
		ConfigInfo.ColorBlendAttachment.srcColorBlendFactor = VK_BLEND_FACTOR_ONE;   
		ConfigInfo.ColorBlendAttachment.dstColorBlendFactor = VK_BLEND_FACTOR_ZERO;  
		ConfigInfo.ColorBlendAttachment.colorBlendOp = VK_BLEND_OP_ADD;              
		ConfigInfo.ColorBlendAttachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;   
		ConfigInfo.ColorBlendAttachment.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;  
		ConfigInfo.ColorBlendAttachment.alphaBlendOp = VK_BLEND_OP_ADD;              
 
		ConfigInfo.ColorBlendInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
		ConfigInfo.ColorBlendInfo.logicOpEnable = VK_FALSE;
		ConfigInfo.ColorBlendInfo.logicOp = VK_LOGIC_OP_COPY;  
		ConfigInfo.ColorBlendInfo.attachmentCount = 1;
		ConfigInfo.ColorBlendInfo.pAttachments = &ConfigInfo.ColorBlendAttachment;
		ConfigInfo.ColorBlendInfo.blendConstants[0] = 0.0f;  
		ConfigInfo.ColorBlendInfo.blendConstants[1] = 0.0f;  
		ConfigInfo.ColorBlendInfo.blendConstants[2] = 0.0f;  
		ConfigInfo.ColorBlendInfo.blendConstants[3] = 0.0f;  
 
		ConfigInfo.DepthStencilInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
		ConfigInfo.DepthStencilInfo.depthTestEnable = VK_TRUE;
		ConfigInfo.DepthStencilInfo.depthWriteEnable = VK_TRUE;
		ConfigInfo.DepthStencilInfo.depthCompareOp = VK_COMPARE_OP_LESS;
		ConfigInfo.DepthStencilInfo.depthBoundsTestEnable = VK_FALSE;
		ConfigInfo.DepthStencilInfo.minDepthBounds = 0.0f;  
		ConfigInfo.DepthStencilInfo.maxDepthBounds = 1.0f;  
		ConfigInfo.DepthStencilInfo.stencilTestEnable = VK_FALSE;
		ConfigInfo.DepthStencilInfo.front = {};  
		ConfigInfo.DepthStencilInfo.back = {};   
		
		return ConfigInfo;
	}
}
