#include "BMPipeline.h"

#include <fstream>
#include <iostream>

namespace BloodMoon
{
	BMPipeline::BMPipeline(BMDevice& Device, const PipelineConfigInfo& ConfigInfo, const std::string& VertexShaderPath, const std::string& FragmentShaderPath)
		: Device(Device)
	{
		CreateGraphicsPipeline(ConfigInfo, VertexShaderPath, FragmentShaderPath);
	}
	BMPipeline::~BMPipeline() {}
	
	std::vector<char> BMPipeline::ReadFile(const std::string& Filepath)
	{
		std::ifstream File(Filepath, std::ios::ate | std::ios::binary);
	
		if (!File.is_open())
		{
			throw std::runtime_error("Failed to open file: " + Filepath);
		}

		const std::streamsize FileSize = File.tellg();
		std::vector<char> Buffer(static_cast<std::vector<char>::size_type>(FileSize));
	
		File.seekg(0);
		File.read(Buffer.data(), FileSize);
		File.close();
		return Buffer;
	}

	void BMPipeline::CreateGraphicsPipeline([[maybe_unused]] const PipelineConfigInfo& ConfigInfo, const std::string& VertexShaderPath, const std::string& FragmentShaderPath)
	{
		const std::vector<char> VertexShader = ReadFile(VertexShaderPath);
		const std::vector<char> FragmentShader = ReadFile(FragmentShaderPath);
	
		std::cout << "Vertex Shader Code Size: " << VertexShader.size() << std::endl;
		std::cout << "Fragment Shader Code Size: " << FragmentShader.size() << std::endl;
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
	
	PipelineConfigInfo BMPipeline::DefaultPipelineConfigInfo([[maybe_unused]] const int32_t Width, [[maybe_unused]] const int32_t Height)
	{
		return PipelineConfigInfo{};
	}
}
