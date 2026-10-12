#include "BMImage.h"

namespace BloodMoon
{
	vk::raii::ImageView BMImage::CreateImageView(const BMDevice& Device, const vk::Image& Image, const vk::Format Format, const vk::ImageAspectFlags AspectFlags)
	{
		const vk::ImageViewCreateInfo ViewInfo{
			.image            = Image,
			.viewType         = vk::ImageViewType::e2D,
			.format           = Format,
			.subresourceRange = {
				.aspectMask = AspectFlags, 
				.baseMipLevel = 0, 
				.levelCount = 1, 
				.baseArrayLayer = 0, 
				.layerCount = 1
			}
		};
		return vk::raii::ImageView(Device.GetDevice(), ViewInfo);
	}

	std::pair<vk::raii::Image, vk::raii::DeviceMemory> BMImage::CreateImage(
		const BMDevice& Device,
		const uint32_t TextureWidth,
		const uint32_t TextureHeight,
		const vk::Format Format,
		const vk::ImageTiling Tiling,
		const vk::ImageUsageFlags Usage,
		const vk::MemoryPropertyFlags PropertyFlags)
	{
		const vk::ImageCreateInfo ImageInfo = {
			.imageType = vk::ImageType::e2D,
			.format = Format,
			.extent = {
				.width = TextureWidth,
				.height = TextureHeight,
				.depth = 1
			},
			.mipLevels = 1,
			.arrayLayers = 1,
			.samples = vk::SampleCountFlagBits::e1,
			.tiling = Tiling,
			.usage = Usage,
			.sharingMode = vk::SharingMode::eExclusive,
			.initialLayout = vk::ImageLayout::eUndefined,
		};
		vk::raii::Image Image = vk::raii::Image(Device.GetDevice(), ImageInfo);
		const vk::MemoryRequirements MemoryRequirements = Image.getMemoryRequirements();
		const vk::MemoryAllocateInfo MemoryAllocateInfo = {
			.allocationSize = MemoryRequirements.size,
			.memoryTypeIndex = Device.FindMemoryType(MemoryRequirements.memoryTypeBits, PropertyFlags),
		};
		vk::raii::DeviceMemory ImageMemory = vk::raii::DeviceMemory(Device.GetDevice(), MemoryAllocateInfo);
		Image.bindMemory(ImageMemory, 0);

		return {std::move(Image), std::move(ImageMemory)};
	}

	void BMImage::TransitionImageLayout(
		const vk::raii::CommandBuffer& CommandBuffer, 
		const vk::raii::Image& Image,
		const vk::ImageLayout OldLayout,
		const vk::ImageLayout NewLayout,
		const vk::ImageAspectFlags AspectFlags)
	{
		vk::ImageMemoryBarrier2 Barrier{
			.oldLayout = OldLayout,
			.newLayout = NewLayout,
			.srcQueueFamilyIndex = vk::QueueFamilyIgnored,
			.dstQueueFamilyIndex = vk::QueueFamilyIgnored,
			.image = *Image,
			.subresourceRange = vk::ImageSubresourceRange{
				.aspectMask = AspectFlags,
				.baseMipLevel = 0,
				.levelCount = 1,
				.baseArrayLayer = 0,
				.layerCount = 1,
			},
		};

		if (OldLayout == vk::ImageLayout::eUndefined && NewLayout == vk::ImageLayout::eTransferDstOptimal)
		{
			Barrier.srcStageMask = vk::PipelineStageFlagBits2::eNone;
			Barrier.dstStageMask = vk::PipelineStageFlagBits2::eTransfer;
			Barrier.srcAccessMask = {};
			Barrier.dstAccessMask = vk::AccessFlagBits2::eTransferWrite;
		}
		else if (OldLayout == vk::ImageLayout::eTransferDstOptimal && NewLayout == vk::ImageLayout::eShaderReadOnlyOptimal)
		{
			Barrier.srcStageMask = vk::PipelineStageFlagBits2::eTransfer;
			Barrier.dstStageMask = vk::PipelineStageFlagBits2::eFragmentShader;
			Barrier.srcAccessMask = vk::AccessFlagBits2::eTransferWrite;
			Barrier.dstAccessMask = vk::AccessFlagBits2::eShaderRead;
		}
		else
		{
			throw std::invalid_argument("unsupported layout transition!");
		}

		const vk::DependencyInfo DependencyInfo{
			.imageMemoryBarrierCount = 1,
			.pImageMemoryBarriers = &Barrier
		};

		CommandBuffer.pipelineBarrier2(DependencyInfo);
	}

	void BMImage::CopyBufferToImage(
		const vk::raii::CommandBuffer& CommandBuffer, 
		const vk::raii::Buffer& Buffer, 
		const vk::raii::Image& Image, 
		const uint32_t Width, 
		const uint32_t Height)
	{
		const vk::BufferImageCopy CopyRegion{
			.bufferOffset = 0,
			.bufferRowLength = 0,
			.bufferImageHeight = 0,
			.imageSubresource = {
				.aspectMask = vk::ImageAspectFlagBits::eColor,
				.mipLevel = 0,
				.baseArrayLayer = 0,
				.layerCount = 1,
			},
			.imageOffset = {0},
			.imageExtent = {
				.width = Width, 
				.height = Height, 
				.depth = 1
			}
		};
		
		CommandBuffer.copyBufferToImage(Buffer, Image, vk::ImageLayout::eTransferDstOptimal, CopyRegion);
	}
}