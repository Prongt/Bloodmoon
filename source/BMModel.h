#pragma once
#include "BMEngineDevice.h"

#define GLM_FORCE_RADIANS
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#define GLM_FORCE_DEFAULT_ALIGNED_GENTYPES
#include <glm/glm.hpp>

namespace BloodMoon
{
	class BMModel
	{
	public:
		struct Vertex
		{
			glm::vec2 Position;
			glm::vec3 Colour;
			static std::vector<vk::VertexInputBindingDescription> GetBindingDescriptions();
			static std::vector<vk::VertexInputAttributeDescription> GetAttributeDescriptions();
		};
		
		BMModel(BMDevice& Device, const std::vector<Vertex>& Vertices);
		~BMModel() = default;
		
		BMModel(const BMModel&) = delete;
		BMModel& operator=(const BMModel&) = delete;

		BMModel(BMModel&&) = delete;
		BMModel& operator=(BMModel&&) = delete;
		
		void Bind(vk::CommandBuffer CommandBuffer) const;
		void Draw(vk::CommandBuffer CommandBuffer) const;
	private:
		void CreateVertexBuffers(const std::vector<Vertex>& Vertices);
		
		BMDevice& Device;
		vk::raii::Buffer VertexBuffer = nullptr;
		vk::raii::DeviceMemory VertexBufferMemory = nullptr;
		uint32_t VertexCount = 0;
	};
}
