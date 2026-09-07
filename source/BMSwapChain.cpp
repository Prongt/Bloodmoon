#include "BMSwapChain.h"

// std
#include <array>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace BloodMoon
{
	BMSwapChain::BMSwapChain(BMDevice& Device, VkExtent2D WindowExtent)
		: Device{Device}, WindowExtent{WindowExtent}
	{
		CreateSwapChain();
		CreateImageViews();
		CreateRenderPass();
		CreateDepthResources();
		CreateFramebuffers();
		CreateSyncObjects();
	}

	VkResult BMSwapChain::AcquireNextImage(uint32_t* ImageIndex)
	{
		(void)Device.GetDevice().waitForFences(*InFlightFences[CurrentFrame], VK_TRUE, std::numeric_limits<uint64_t>::max());

		auto [result, index] = SwapChain.acquireNextImage(
			std::numeric_limits<uint64_t>::max(),
			*ImageAvailableSemaphores[CurrentFrame],
			nullptr);

		*ImageIndex = index;
		return static_cast<VkResult>(result);
	}

	VkResult BMSwapChain::SubmitCommandBuffers(
		const vk::CommandBuffer* Buffers, uint32_t* ImageIndex)
	{
		if (ImagesInFlight[*ImageIndex] != nullptr)
		{
			(void)Device.GetDevice().waitForFences(ImagesInFlight[*ImageIndex], VK_TRUE, std::numeric_limits<uint64_t>::max());
		}
		ImagesInFlight[*ImageIndex] = *InFlightFences[CurrentFrame];

		vk::PipelineStageFlags waitStages = vk::PipelineStageFlagBits::eColorAttachmentOutput;
		vk::SubmitInfo submitInfo{
			.waitSemaphoreCount = 1,
			.pWaitSemaphores = &*ImageAvailableSemaphores[CurrentFrame],
			.pWaitDstStageMask = &waitStages,
			.commandBufferCount = 1,
			.pCommandBuffers = Buffers,
			.signalSemaphoreCount = 1,
			.pSignalSemaphores = &*RenderFinishedSemaphores[*ImageIndex],
		};

		Device.GetDevice().resetFences(*InFlightFences[CurrentFrame]);
		Device.GraphicsQueue().submit(submitInfo, *InFlightFences[CurrentFrame]);

		vk::PresentInfoKHR presentInfo{
			.waitSemaphoreCount = 1,
			.pWaitSemaphores = &*RenderFinishedSemaphores[*ImageIndex],
			.swapchainCount = 1,
			.pSwapchains = &*SwapChain,
			.pImageIndices = ImageIndex,
		};

		auto result = Device.PresentQueue().presentKHR(presentInfo);

		CurrentFrame = (CurrentFrame + 1) % MaxFramesInFlight;

		return static_cast<VkResult>(result);
	}

	void BMSwapChain::CreateSwapChain()
	{
		SwapChainSupportDetails SwapChainSupport = Device.GetSwapChainSupport();

		vk::SurfaceFormatKHR SurfaceFormat = ChooseSwapSurfaceFormat(SwapChainSupport.Formats);
		vk::PresentModeKHR PresentMode = ChooseSwapPresentMode(SwapChainSupport.PresentModes);
		vk::Extent2D Extent = ChooseSwapExtent(SwapChainSupport.Capabilities);

		uint32_t ImageCount = SwapChainSupport.Capabilities.minImageCount + 1;
		if (SwapChainSupport.Capabilities.maxImageCount > 0 &&
			ImageCount > SwapChainSupport.Capabilities.maxImageCount)
		{
			ImageCount = SwapChainSupport.Capabilities.maxImageCount;
		}

		vk::SwapchainCreateInfoKHR createInfo{
			.surface = *Device.Surface(),
			.minImageCount = ImageCount,
			.imageFormat = SurfaceFormat.format,
			.imageColorSpace = SurfaceFormat.colorSpace,
			.imageExtent = Extent,
			.imageArrayLayers = 1,
			.imageUsage = vk::ImageUsageFlagBits::eColorAttachment,
		};

		QueueFamilyIndices Indices = Device.FindPhysicalQueueFamilies();
		std::array<uint32_t, 2> queueFamilyIndices = {Indices.GraphicsFamily, Indices.PresentFamily};

		if (Indices.GraphicsFamily != Indices.PresentFamily)
		{
			createInfo.imageSharingMode = vk::SharingMode::eConcurrent;
			createInfo.queueFamilyIndexCount = 2;
			createInfo.pQueueFamilyIndices = queueFamilyIndices.data();
		}
		else
		{
			createInfo.imageSharingMode = vk::SharingMode::eExclusive;
			createInfo.queueFamilyIndexCount = 0;
			createInfo.pQueueFamilyIndices = nullptr;
		}

		createInfo.preTransform = SwapChainSupport.Capabilities.currentTransform;
		createInfo.compositeAlpha = vk::CompositeAlphaFlagBitsKHR::eOpaque;
		createInfo.presentMode = PresentMode;
		createInfo.clipped = VK_TRUE;
		createInfo.oldSwapchain = nullptr;

		SwapChain = Device.GetDevice().createSwapchainKHR(createInfo);
		SwapChainImages = SwapChain.getImages();

		SwapChainImageFormat = SurfaceFormat.format;
		SwapChainExtent = Extent;
	}

	void BMSwapChain::CreateImageViews()
	{
		SwapChainImageViews.reserve(SwapChainImages.size());
		for (size_t i = 0; i < SwapChainImages.size(); i++)
		{
			vk::ImageViewCreateInfo viewInfo{
				.image = SwapChainImages[i],
				.viewType = vk::ImageViewType::e2D,
				.format = SwapChainImageFormat,
				.subresourceRange = vk::ImageSubresourceRange{
					.aspectMask = vk::ImageAspectFlagBits::eColor,
					.baseMipLevel = 0,
					.levelCount = 1,
					.baseArrayLayer = 0,
					.layerCount = 1,
				},
			};

			SwapChainImageViews.emplace_back(Device.GetDevice().createImageView(viewInfo));
		}
	}

	void BMSwapChain::CreateRenderPass()
	{
		vk::AttachmentDescription depthAttachment{
			.format = FindDepthFormat(),
			.samples = vk::SampleCountFlagBits::e1,
			.loadOp = vk::AttachmentLoadOp::eClear,
			.storeOp = vk::AttachmentStoreOp::eDontCare,
			.stencilLoadOp = vk::AttachmentLoadOp::eDontCare,
			.stencilStoreOp = vk::AttachmentStoreOp::eDontCare,
			.initialLayout = vk::ImageLayout::eUndefined,
			.finalLayout = vk::ImageLayout::eDepthStencilAttachmentOptimal,
		};

		vk::AttachmentReference depthAttachmentRef{
			.attachment = 1,
			.layout = vk::ImageLayout::eDepthStencilAttachmentOptimal,
		};

		vk::AttachmentDescription colorAttachment{
			.format = SwapChainImageFormat,
			.samples = vk::SampleCountFlagBits::e1,
			.loadOp = vk::AttachmentLoadOp::eClear,
			.storeOp = vk::AttachmentStoreOp::eStore,
			.stencilLoadOp = vk::AttachmentLoadOp::eDontCare,
			.stencilStoreOp = vk::AttachmentStoreOp::eDontCare,
			.initialLayout = vk::ImageLayout::eUndefined,
			.finalLayout = vk::ImageLayout::ePresentSrcKHR,
		};

		vk::AttachmentReference colorAttachmentRef{
			.attachment = 0,
			.layout = vk::ImageLayout::eColorAttachmentOptimal,
		};

		vk::SubpassDescription subpass{
			.pipelineBindPoint = vk::PipelineBindPoint::eGraphics,
			.colorAttachmentCount = 1,
			.pColorAttachments = &colorAttachmentRef,
			.pDepthStencilAttachment = &depthAttachmentRef,
		};

		vk::SubpassDependency dependency{
			.srcSubpass = VK_SUBPASS_EXTERNAL,
			.dstSubpass = 0,
			.srcStageMask = vk::PipelineStageFlagBits::eColorAttachmentOutput | vk::PipelineStageFlagBits::eEarlyFragmentTests,
			.dstStageMask = vk::PipelineStageFlagBits::eColorAttachmentOutput | vk::PipelineStageFlagBits::eEarlyFragmentTests,
			.dstAccessMask = vk::AccessFlagBits::eColorAttachmentWrite | vk::AccessFlagBits::eDepthStencilAttachmentWrite,
		};

		std::array<vk::AttachmentDescription, 2> attachments = {colorAttachment, depthAttachment};
		vk::RenderPassCreateInfo renderPassInfo{
			.attachmentCount = static_cast<uint32_t>(attachments.size()),
			.pAttachments = attachments.data(),
			.subpassCount = 1,
			.pSubpasses = &subpass,
			.dependencyCount = 1,
			.pDependencies = &dependency,
		};

		RenderPass = Device.GetDevice().createRenderPass(renderPassInfo);
	}

	void BMSwapChain::CreateFramebuffers()
	{
		SwapChainFramebuffers.reserve(ImageCount());
		for (size_t i = 0; i < ImageCount(); i++)
		{
			std::array<vk::ImageView, 2> attachments = {*SwapChainImageViews[i], *DepthImageViews[i]};

			vk::FramebufferCreateInfo framebufferInfo{
				.renderPass = *RenderPass,
				.attachmentCount = static_cast<uint32_t>(attachments.size()),
				.pAttachments = attachments.data(),
				.width = SwapChainExtent.width,
				.height = SwapChainExtent.height,
				.layers = 1,
			};

			SwapChainFramebuffers.emplace_back(Device.GetDevice().createFramebuffer(framebufferInfo));
		}
	}

	void BMSwapChain::CreateDepthResources()
	{
		vk::Format DepthFormat = FindDepthFormat();
		vk::Extent2D Extent = SwapChainExtent;

		DepthImages.reserve(ImageCount());
		DepthImageMemorys.reserve(ImageCount());
		DepthImageViews.reserve(ImageCount());

		for (size_t i = 0; i < ImageCount(); i++)
		{
			vk::ImageCreateInfo imageInfo{
				.imageType = vk::ImageType::e2D,
				.format = DepthFormat,
				.extent = vk::Extent3D{Extent.width, Extent.height, 1},
				.mipLevels = 1,
				.arrayLayers = 1,
				.samples = vk::SampleCountFlagBits::e1,
				.tiling = vk::ImageTiling::eOptimal,
				.usage = vk::ImageUsageFlagBits::eDepthStencilAttachment,
				.sharingMode = vk::SharingMode::eExclusive,
				.initialLayout = vk::ImageLayout::eUndefined,
			};

			vk::raii::Image depthImage = nullptr;
			vk::raii::DeviceMemory depthImageMemory = nullptr;
			Device.CreateImageWithInfo(imageInfo, vk::MemoryPropertyFlagBits::eDeviceLocal, depthImage, depthImageMemory);
			DepthImages.push_back(std::move(depthImage));
			DepthImageMemorys.push_back(std::move(depthImageMemory));

			vk::ImageViewCreateInfo viewInfo{
				.image = *DepthImages[i],
				.viewType = vk::ImageViewType::e2D,
				.format = DepthFormat,
				.subresourceRange = vk::ImageSubresourceRange{
					.aspectMask = vk::ImageAspectFlagBits::eDepth,
					.baseMipLevel = 0,
					.levelCount = 1,
					.baseArrayLayer = 0,
					.layerCount = 1,
				},
			};

			DepthImageViews.emplace_back(Device.GetDevice().createImageView(viewInfo));
		}
	}

	void BMSwapChain::CreateSyncObjects()
	{
		ImageAvailableSemaphores.reserve(MaxFramesInFlight);
		RenderFinishedSemaphores.reserve(ImageCount());
		InFlightFences.reserve(MaxFramesInFlight);
		ImagesInFlight.resize(ImageCount(), nullptr);

		vk::SemaphoreCreateInfo semaphoreInfo{};
		vk::FenceCreateInfo fenceInfo{
			.flags = vk::FenceCreateFlagBits::eSignaled,
		};

		for (size_t i = 0; i < MaxFramesInFlight; i++)
		{
			ImageAvailableSemaphores.emplace_back(Device.GetDevice().createSemaphore(semaphoreInfo));
			InFlightFences.emplace_back(Device.GetDevice().createFence(fenceInfo));
		}

		for (size_t i = 0; i < ImageCount(); i++)
		{
			RenderFinishedSemaphores.emplace_back(Device.GetDevice().createSemaphore(semaphoreInfo));
		}
	}

	vk::SurfaceFormatKHR BMSwapChain::ChooseSwapSurfaceFormat(
		const std::vector<vk::SurfaceFormatKHR>& AvailableFormats)
	{
		for (const auto& AvailableFormat : AvailableFormats)
		{
			if (AvailableFormat.format == vk::Format::eB8G8R8A8Unorm &&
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

		if (BMDevice::EnableValidationLayers) {
			std::cout << "Present mode: V-Sync" << std::endl;
		}
		return vk::PresentModeKHR::eFifo;
	}

	vk::Extent2D BMSwapChain::ChooseSwapExtent(const vk::SurfaceCapabilitiesKHR& Capabilities)
	{
		if (Capabilities.currentExtent.width != std::numeric_limits<uint32_t>::max())
		{
			return Capabilities.currentExtent;
		}
		else
		{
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

	vk::Format BMSwapChain::FindDepthFormat() const
	{
		return Device.FindSupportedFormat(
			{vk::Format::eD32Sfloat, vk::Format::eD32SfloatS8Uint, vk::Format::eD24UnormS8Uint},
			vk::ImageTiling::eOptimal,
			vk::FormatFeatureFlagBits::eDepthStencilAttachment);
	}
}
