#include "BMModel.h"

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
	
	void BMModel::Bind(vk::CommandBuffer CommandBuffer) const
	{
		const vk::Buffer Buffers[] = {*VertexBuffer};
		constexpr vk::DeviceSize Offsets[] = {0};
		CommandBuffer.bindVertexBuffers(0, Buffers, Offsets);
	}
	
	void BMModel::Draw(vk::CommandBuffer CommandBuffer) const
	{
		CommandBuffer.draw(VertexCount, 1, 0, 0);
	}
	
	void BMModel::CreateVertexBuffers(const std::vector<Vertex>& Vertices)
	{
		VertexCount = static_cast<uint32_t>(Vertices.size());
		if (VertexCount < 3)
		{
			throw std::runtime_error("Vertex count must be at least 3");
		}
		const vk::DeviceSize BufferSize = sizeof(Vertex) * Vertices.size();

		vk::raii::Buffer StagingBuffer = nullptr;
		vk::raii::DeviceMemory StagingBufferMemory = nullptr;
		Device.CreateBuffer(BufferSize,
			vk::BufferUsageFlagBits::eTransferSrc,
			vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent,
			StagingBuffer,
			StagingBufferMemory);

		void* Data = StagingBufferMemory.mapMemory(0, BufferSize);
		std::memcpy(Data, Vertices.data(), static_cast<size_t>(BufferSize));
		StagingBufferMemory.unmapMemory();

		Device.CreateBuffer(BufferSize,
			vk::BufferUsageFlagBits::eVertexBuffer | vk::BufferUsageFlagBits::eTransferDst,
			vk::MemoryPropertyFlagBits::eDeviceLocal,
			VertexBuffer,
			VertexBufferMemory);

		Device.CopyBuffer(*StagingBuffer, *VertexBuffer, BufferSize);
	}
}
