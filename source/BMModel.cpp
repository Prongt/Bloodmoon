#include "BMModel.h"
namespace BloodMoon
{
	std::vector<VkVertexInputBindingDescription> BMModel::Vertex::GetBindingDescriptions()
	{
		return {VkVertexInputBindingDescription{.binding = 0, 
			.stride = sizeof(Vertex), 
			.inputRate = VK_VERTEX_INPUT_RATE_VERTEX}};
	}
	
	std::vector<VkVertexInputAttributeDescription> BMModel::Vertex::GetAttributeDescriptions()
	{
		return {VkVertexInputAttributeDescription{.location = 0, 
			.binding = 0, 
			.format = VK_FORMAT_R32G32_SFLOAT, 
			.offset = 0}};
	}
	
	BMModel::BMModel(BMDevice& Device, const std::vector<Vertex>& Vertices) 
		: Device(Device)
	{
		CreateVertexBuffers(Vertices);
	}
	
	BMModel::~BMModel()
	{
		vkDestroyBuffer(Device.GetDevice(), VertexBuffer, nullptr);
		vkFreeMemory(Device.GetDevice(), VertexBufferMemory, nullptr);
	}
	
	void BMModel::Bind(VkCommandBuffer CommandBuffer)
	{
		VkBuffer Buffers[] = {VertexBuffer};
		VkDeviceSize Offsets[] = {0};
		vkCmdBindVertexBuffers(CommandBuffer, 0, 1, Buffers, Offsets);
	}
	
	void BMModel::Draw(VkCommandBuffer CommandBuffer)
	{
		vkCmdDraw(CommandBuffer, VertexCount, 1, 0, 0);
	}
	
	void BMModel::CreateVertexBuffers(const std::vector<Vertex>& Vertices)
	{
		VertexCount = static_cast<uint32_t>(Vertices.size());
		assert(VertexCount >= 3 && "Vertex count must be greater than 3");
		VkDeviceSize BufferSize = sizeof(Vertices[0]) * VertexCount;
		Device.CreateBuffer(BufferSize, 
			VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
			VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
			VertexBuffer, 
			VertexBufferMemory);
		
		void* data;
		vkMapMemory(Device.GetDevice(), VertexBufferMemory, 0, BufferSize, 0, &data);
		memcpy(data, Vertices.data(), static_cast<size_t>(BufferSize));
		vkUnmapMemory(Device.GetDevice(), VertexBufferMemory);
	}
}