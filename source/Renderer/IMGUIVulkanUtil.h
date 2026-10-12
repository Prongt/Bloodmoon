#pragma once

#include "Core/BMPCH.h"

#include "Renderer/BMDevice.h"
#include <imgui.h>

namespace BloodMoon
{
	class ImguiVulkanUtilities
	{
	public:
		ImguiVulkanUtilities(BMDevice& BmDevice);
		~ImguiVulkanUtilities();

		// Not copyable or movable
		ImguiVulkanUtilities(const ImguiVulkanUtilities &) = delete;
		ImguiVulkanUtilities &operator=(const ImguiVulkanUtilities &) = delete;
		ImguiVulkanUtilities(ImguiVulkanUtilities &&) = delete;
		ImguiVulkanUtilities &operator=(ImguiVulkanUtilities &&) = delete;

	private:
		vk::raii::Sampler Sampler = nullptr;
		vk::Buffer VertexBuffer;
		vk::Buffer IndexBuffer;
		uint32_t VertexCount = 0;
		uint32_t IndexCount = 0;
		vk::Image FontImage;
		vk::ImageView FontImageView;

		vk::raii::PipelineCache PipelineCache = nullptr;
		vk::raii::PipelineLayout PipelineLayout = nullptr;
		vk::raii::Pipeline Pipeline = nullptr;
		vk::raii::DescriptorPool DescriptorPool = nullptr;
		vk::raii::DescriptorSetLayout DescriptorSetLayout = nullptr;
		vk::raii::DescriptorSet DescriptorSet = nullptr;

		BMDevice& Device;
	};
}
