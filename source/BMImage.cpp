#include "BMImage.h"

namespace BloodMoon
{
	vk::raii::ImageView BMImage::CreateImageView(const BMDevice& Device, const vk::Image& Image, const vk::Format Format)
	{
		const vk::ImageViewCreateInfo ViewInfo{
			.image            = Image,
			.viewType         = vk::ImageViewType::e2D,
			.format           = Format,
			.subresourceRange = {
				.aspectMask = vk::ImageAspectFlagBits::eColor, 
				.baseMipLevel = 0, 
				.levelCount = 1, 
				.baseArrayLayer = 0, 
				.layerCount = 1
			}
		};
		return vk::raii::ImageView(Device.GetDevice(), ViewInfo);
	}
}
