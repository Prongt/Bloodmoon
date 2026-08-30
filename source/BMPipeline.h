#pragma once
#include <string>
#include <vector>

namespace BloodMoon
{
	class BMPipeline
	{
	public:
		BMPipeline(const std::string& VertexShaderPath, const std::string& FragmentShaderPath);
		
	private:
		static std::vector<char> ReadFile(const std::string& Filepath);
		void CreateGraphicsPipeline(const std::string& VertexShaderPath, const std::string& FragmentShaderPath);
	};
}
