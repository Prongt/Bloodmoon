#pragma once

#include "BMPCH.h"
#include "BMEngineDevice.h"

#include <utility>

namespace BloodMoon
{
	class BMImage
	{
	public:
		static vk::raii::ImageView CreateImageView(const BMDevice& Device, const vk::Image& Image, const vk::Format Format, vk::ImageAspectFlags AspectFlags);
		static std::pair<vk::raii::Image, vk::raii::DeviceMemory> CreateImage(const BMDevice& Device, const uint32_t TextureWidth, const uint32_t TextureHeight, const vk::Format Format, const vk::ImageTiling Tiling, const vk::ImageUsageFlags Usage, const vk::MemoryPropertyFlags PropertyFlags);
		static void TransitionImageLayout(const vk::raii::CommandBuffer& CommandBuffer, const vk::raii::Image& Image, const vk::ImageLayout OldLayout, const vk::ImageLayout NewLayout, const vk::ImageAspectFlags AspectFlags);
		static void CopyBufferToImage(const vk::raii::CommandBuffer& CommandBuffer, const vk::raii::Buffer& Buffer, const vk::raii::Image& Image, const uint32_t Width, const uint32_t Height);
	};
}