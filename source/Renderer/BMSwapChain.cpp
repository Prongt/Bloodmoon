#include "Renderer/BMSwapChain.h"

#include "BMImage.h"

namespace BloodMoon
{
	BMSwapChain::BMSwapChain(BMDevice& Device, vk::Extent2D WindowExtent)
		: Device{Device}, WindowExtent{WindowExtent}
	{
		CreateSwapChain();
		CreateImageViews();
	}

	void BMSwapChain::CreateSwapChain()
	{
		const SwapChainSupportDetails SwapChainSupport = Device.GetSwapChainSupport();

		const vk::SurfaceFormatKHR SurfaceFormat = ChooseSwapSurfaceFormat(SwapChainSupport.Formats);
		const vk::PresentModeKHR PresentMode = ChooseSwapPresentMode(SwapChainSupport.PresentModes);
		const vk::Extent2D Extent = ChooseSwapExtent(SwapChainSupport.Capabilities);

		uint32_t ImageCount = std::max(3u, SwapChainSupport.Capabilities.minImageCount);
		if (SwapChainSupport.Capabilities.maxImageCount > 0 &&
			ImageCount > SwapChainSupport.Capabilities.maxImageCount)
		{
			ImageCount = SwapChainSupport.Capabilities.maxImageCount;
		}

		// A single queue family is used for graphics and presentation, so the
		// sharing mode can simply be exclusive.
		const vk::SwapchainCreateInfoKHR CreateInfo{
			.surface = *Device.Surface(),
			.minImageCount = ImageCount,
			.imageFormat = SurfaceFormat.format,
			.imageColorSpace = SurfaceFormat.colorSpace,
			.imageExtent = Extent,
			.imageArrayLayers = 1,
			.imageUsage = vk::ImageUsageFlagBits::eColorAttachment,
			.imageSharingMode = vk::SharingMode::eExclusive,
			.preTransform = SwapChainSupport.Capabilities.currentTransform,
			.compositeAlpha = vk::CompositeAlphaFlagBitsKHR::eOpaque,
			.presentMode = PresentMode,
			.clipped = VK_TRUE,
		};

		SwapChain = Device.GetDevice().createSwapchainKHR(CreateInfo);
		SwapChainImages = SwapChain.getImages();

		SwapChainImageFormat = SurfaceFormat.format;
		SwapChainExtent = Extent;
	}

	void BMSwapChain::CreateImageViews()
	{
		SwapChainImageViews.reserve(SwapChainImages.size());
		for (const vk::Image Image : SwapChainImages)
		{
			const vk::ImageViewCreateInfo ViewInfo{
				.image            = Image,
				.viewType         = vk::ImageViewType::e2D,
				.format           = SwapChainImageFormat,
				.subresourceRange = {
					.aspectMask = vk::ImageAspectFlagBits::eColor, 
					.baseMipLevel = 0, 
					.levelCount = 1, 
					.baseArrayLayer = 0, 
					.layerCount = 1
				}
			};
			SwapChainImageViews.emplace_back(vk::raii::ImageView(Device.GetDevice(), ViewInfo));
		}
	}

	vk::SurfaceFormatKHR BMSwapChain::ChooseSwapSurfaceFormat(
		const std::vector<vk::SurfaceFormatKHR>& AvailableFormats)
	{
		for (const auto& AvailableFormat : AvailableFormats)
		{
			if (AvailableFormat.format == vk::Format::eB8G8R8A8Srgb &&
				AvailableFormat.colorSpace == vk::ColorSpaceKHR::eSrgbNonlinear)
			{
				return AvailableFormat;
			}
		}

		return AvailableFormats[0];
	}

	vk::PresentModeKHR BMSwapChain::ChooseSwapPresentMode(
		const std::vector<vk::PresentModeKHR>& AvailablePresentModes)
	{
		for (const auto& AvailablePresentMode : AvailablePresentModes)
		{
			if (AvailablePresentMode == vk::PresentModeKHR::eMailbox)
			{
				if (BMDevice::EnableValidationLayers) {
					std::cout << "Present mode: Mailbox" << std::endl;
				}
				return AvailablePresentMode;
			}
		}
		return vk::PresentModeKHR::eFifo;
	}

	vk::Extent2D BMSwapChain::ChooseSwapExtent(const vk::SurfaceCapabilitiesKHR& Capabilities)
	{
		if (Capabilities.currentExtent.width != std::numeric_limits<uint32_t>::max())
		{
			return Capabilities.currentExtent;
		}

		vk::Extent2D ActualExtent;
		ActualExtent = WindowExtent;
		ActualExtent.width = std::max(
			Capabilities.minImageExtent.width,
			std::min(Capabilities.maxImageExtent.width, ActualExtent.width));
		ActualExtent.height = std::max(
			Capabilities.minImageExtent.height,
			std::min(Capabilities.maxImageExtent.height, ActualExtent.height));

		return ActualExtent;
	}
}
