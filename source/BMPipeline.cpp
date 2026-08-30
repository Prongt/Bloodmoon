#include "BMPipeline.h"

#include <fstream>
#include <iostream>

namespace BloodMoon
{
	BMPipeline::BMPipeline(const std::string& VertexShaderPath, const std::string& FragmentShaderPath)
	{
		CreateGraphicsPipeline(VertexShaderPath, FragmentShaderPath);
	}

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

	void BMPipeline::CreateGraphicsPipeline(const std::string& VertexShaderPath, const std::string& FragmentShaderPath)
	{
		const std::vector<char> VertexShader = ReadFile(VertexShaderPath);
		const std::vector<char> FragmentShader = ReadFile(FragmentShaderPath);
	
		std::cout << "Vertex Shader Code Size: " << VertexShader.size() << std::endl;
		std::cout << "Fragment Shader Code Size: " << FragmentShader.size() << std::endl;
	}
}