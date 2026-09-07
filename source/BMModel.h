#pragma once
#include "BMEngineDevice.h"

#define GLM_FORCE_RADIANS
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>

namespace BloodMoon
{
	class BMModel
	{
	public:
		struct Vertex
		{
			glm::vec2 Position;
			static std::vector<VkVertexInputBindingDescription> GetBindingDescriptions();
			static std::vector<VkVertexInputAttributeDescription> GetAttributeDescriptions();
		};
		
		BMModel(BMDevice& Device, const std::vector<Vertex>& Vertices);
		~BMModel();
		
		BMModel(const BMModel&) = delete;
		BMModel& operator=(const BMModel&) = delete;
		
		void Bind(VkCommandBuffer CommandBuffer);
		void Draw(VkCommandBuffer CommandBuffer);
	private:
		void CreateVertexBuffers(const std::vector<Vertex>& Vertices);
		
		BMDevice& Device;
		VkBuffer VertexBuffer = VK_NULL_HANDLE;
		VkDeviceMemory VertexBufferMemory = VK_NULL_HANDLE;
		uint32_t VertexCount = 0;
	};
}
