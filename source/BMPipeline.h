#pragma once
#include <string>
#include <vector>

#include "BMEngineDevice.h"

namespace BloodMoon
{
	struct PipelineConfigInfo{};
	class BMPipeline
	{
	public:
		BMPipeline(BMDevice& Device, const PipelineConfigInfo& ConfigInfo, const std::string& VertexShaderPath, const std::string& FragmentShaderPath);
		~BMPipeline();
		
		BMPipeline(const BMPipeline&) = delete;
		void operator=(const BMPipeline&) = delete;
		
		static PipelineConfigInfo DefaultPipelineConfigInfo(const int32_t Width, const int32_t Height);
		
	private:
		static std::vector<char> ReadFile(const std::string& Filepath);
		void CreateGraphicsPipeline(const PipelineConfigInfo& ConfigInfo, const std::string& VertexShaderPath, const std::string& FragmentShaderPath);
		
		void CreateShaderModule(const std::vector<char>& ShaderCode, VkShaderModule& ShaderModule);
		
		BMDevice& Device;
		[[maybe_unused]] VkPipeline GraphicsPipeline;
		[[maybe_unused]] VkShaderModule VertexShaderModule;
		[[maybe_unused]] VkShaderModule FragmentShaderModule;
	};
}
