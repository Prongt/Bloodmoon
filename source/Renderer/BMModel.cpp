#include "Renderer/BMModel.h"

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
			{.location = 0,
				.binding = 0,
				.format = vk::Format::eR32G32B32Sfloat,
				.offset = offsetof(Vertex, Position)},
			{.location = 1,
				.binding = 0,
				.format = vk::Format::eR32G32B32Sfloat,
				.offset = offsetof(Vertex, Colour)},
			{.location = 2,
				.binding = 0,
				.format = vk::Format::eR32G32Sfloat,
				.offset = offsetof(Vertex, TexCoord)},
		};
	}

	BMModel::BMModel(BMDevice& Device, const std::vector<Vertex>& Vertices, const std::vector<uint16_t>& Indices)
		: Device(Device)
	{
		CreateVertexBuffers(Vertices);
		CreateIndexBuffers(Indices);
	}

	void BMModel::Bind(vk::CommandBuffer CommandBuffer) const
	{
		const vk::Buffer Buffers[] = {*VertexBuffer};
		constexpr vk::DeviceSize Offsets[] = {0};
		CommandBuffer.bindVertexBuffers(0, Buffers, Offsets);
		CommandBuffer.bindIndexBuffer(*IndexBuffer, 0, vk::IndexType::eUint16);
	}

	void BMModel::Draw(vk::CommandBuffer CommandBuffer) const
	{
		CommandBuffer.drawIndexed(IndexCount, 1, 0, 0, 0);
	}

	void BMModel::CreateVertexBuffers(const std::vector<Vertex>& Vertices)
	{
		if (Vertices.size() < 3)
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

	void BMModel::CreateIndexBuffers(const std::vector<uint16_t>& Indices)
	{
		IndexCount = static_cast<uint32_t>(Indices.size());
		if (IndexCount < 3)
		{
			throw std::runtime_error("Index count must be at least 3");
		}
		const vk::DeviceSize BufferSize = sizeof(Indices[0]) * Indices.size();

		vk::raii::Buffer StagingBuffer = nullptr;
		vk::raii::DeviceMemory StagingBufferMemory = nullptr;
		Device.CreateBuffer(BufferSize,
			vk::BufferUsageFlagBits::eTransferSrc,
			vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent,
			StagingBuffer,
			StagingBufferMemory);

		void* Data = StagingBufferMemory.mapMemory(0, BufferSize);
		std::memcpy(Data, Indices.data(), static_cast<size_t>(BufferSize));
		StagingBufferMemory.unmapMemory();

		Device.CreateBuffer(BufferSize,
			vk::BufferUsageFlagBits::eIndexBuffer | vk::BufferUsageFlagBits::eTransferDst,
			vk::MemoryPropertyFlagBits::eDeviceLocal,
			IndexBuffer,
			IndexBufferMemory);

		Device.CopyBuffer(*StagingBuffer, *IndexBuffer, BufferSize);
	}
}
