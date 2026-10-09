#pragma once

#include "BMPCH.h"
#include "BMEngineDevice.h"

namespace BloodMoon
{
	class BMModel
	{
	public:
		struct Vertex
		{
			glm::vec2 TexCoord;
			glm::vec3 Position;
			glm::vec3 Colour;
			
			Vertex(const glm::vec3 Position, const glm::vec3 Colour, const glm::vec2 TexCoord)
				: TexCoord(TexCoord), Position(Position), Colour(Colour){}
			
			static std::vector<vk::VertexInputBindingDescription> GetBindingDescriptions();
			static std::vector<vk::VertexInputAttributeDescription> GetAttributeDescriptions();
		};
		
		BMModel(BMDevice& Device, const std::vector<Vertex>& Vertices, const std::vector<uint16_t>& Indices);
		~BMModel() = default;

		BMModel(const BMModel&) = delete;
		BMModel& operator=(const BMModel&) = delete;

		BMModel(BMModel&&) = delete;
		BMModel& operator=(BMModel&&) = delete;

		void Bind(vk::CommandBuffer CommandBuffer) const;
		void Draw(vk::CommandBuffer CommandBuffer) const;
	private:
		void CreateVertexBuffers(const std::vector<Vertex>& Vertices);
		void CreateIndexBuffers(const std::vector<uint16_t>& Indices);

		BMDevice& Device;
		vk::raii::Buffer VertexBuffer = nullptr;
		vk::raii::DeviceMemory VertexBufferMemory = nullptr;
		vk::raii::Buffer IndexBuffer = nullptr;
		vk::raii::DeviceMemory IndexBufferMemory = nullptr;
		uint32_t IndexCount = 0;
	};
}
