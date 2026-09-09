#include "BMModel.h"

#include <cassert>
#include <cstring>
#include <stdexcept>

namespace BloodMoon
{
	std::vector<vk::VertexInputBindingDescription> BMModel::Vertex::GetBindingDescriptions()
	{
		return {vk::VertexInputBindingDescription{.binding = 0, 
			.stride = sizeof(Vertex), 
			.inputRate = vk::VertexInputRate::eVertex}};
	}
	
	std::vector<vk::VertexInputAttributeDescription> BMModel::Vertex::GetAttributeDescriptions()
	{
		return {
			vk::VertexInputAttributeDescription{.location = 0, 
				.binding = 0, 
				.format = vk::Format::eR32G32Sfloat, 
				.offset = offsetof(Vertex,Position)}, 
			vk::VertexInputAttributeDescription{.location = 1, 
				.binding = 0, 
				.format = vk::Format::eR32G32B32Sfloat, 
				.offset = offsetof(Vertex, Colour)}
		};
	}
	
	BMModel::BMModel(BMDevice& Device, const std::vector<Vertex>& Vertices) 
		: Device(Device)
	{
		CreateVertexBuffers(Vertices);
	}
	
	void BMModel::Bind(const VkCommandBuffer CommandBuffer)
	{
		const VkBuffer Buffers[] = {*VertexBuffer};
		constexpr VkDeviceSize Offsets[] = {0};
		vkCmdBindVertexBuffers(CommandBuffer, 0, 1, Buffers, Offsets);
	}
	
	void BMModel::Draw(const VkCommandBuffer CommandBuffer)
	{
		vkCmdDraw(CommandBuffer, VertexCount, 1, 0, 0);
	}
	
	void BMModel::CreateVertexBuffers(const std::vector<Vertex>& Vertices)
	{
		VertexCount = static_cast<uint32_t>(Vertices.size());
		assert(VertexCount >= 3 && "Vertex count must be at least 3");
		const VkDeviceSize BufferSize = sizeof(Vertex) * VertexCount;
		Device.CreateBuffer(BufferSize,
			vk::BufferUsageFlagBits::eVertexBuffer,
			vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent,
			VertexBuffer,
			VertexBufferMemory);

		void* Data = VertexBufferMemory.mapMemory(0, BufferSize);
		memcpy(Data, Vertices.data(), static_cast<size_t>(BufferSize));
		VertexBufferMemory.unmapMemory();
	}
}
