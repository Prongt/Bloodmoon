#include "BMSwapChain.h"

// std
#include <array>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace BloodMoon
{
	BMSwapChain::BMSwapChain(BMDevice& Device, vk::Extent2D WindowExtent)
		: Device{Device}, WindowExtent{WindowExtent}
	{
		Init();
	}
	BMSwapChain::BMSwapChain(BMDevice& Device, vk::Extent2D WindowExtent, std::unique_ptr<BMSwapChain> Previous)
		:Device{Device}, WindowExtent{WindowExtent}, OldSwapChain(std::move(Previous))
	{
		Init();
		OldSwapChain = nullptr;
	}
	
	void BMSwapChain::Init()
	{
		CreateSwapChain();
		CreateImageViews();
		CreateRenderPass();
		CreateDepthResources();
		CreateFramebuffers();
		CreateSyncObjects();
	}

	vk::Result BMSwapChain::AcquireNextImage(uint32_t* FrameIndex)
	{
		(void)Device.GetDevice().waitForFences(*InFlightFences[CurrentFrame], VK_TRUE, std::numeric_limits<uint64_t>::max());

		const auto [Result, Index] = SwapChain.acquireNextImage(
			std::numeric_limits<uint64_t>::max(),
			*ImageAvailableSemaphores[CurrentFrame],
			nullptr);

		*FrameIndex = Index;

		// Wait until the previous frame using this image is done before recording into its command buffer.
		if (ImagesInFlight[*FrameIndex] != nullptr)
		{
			(void)Device.GetDevice().waitForFences(ImagesInFlight[*FrameIndex], VK_TRUE, std::numeric_limits<uint64_t>::max());
		}

		return Result;
	}

	vk::Result BMSwapChain::SubmitCommandBuffers(
		const vk::CommandBuffer* Buffers, uint32_t* FrameIndex)
	{
		ImagesInFlight[*FrameIndex] = *InFlightFences[CurrentFrame];

		constexpr vk::PipelineStageFlags WaitStages = vk::PipelineStageFlagBits::eColorAttachmentOutput;
		const vk::SubmitInfo SubmitInfo{
			.waitSemaphoreCount = 1,
			.pWaitSemaphores = &*ImageAvailableSemaphores[CurrentFrame],
			.pWaitDstStageMask = &WaitStages,
			.commandBufferCount = 1,
			.pCommandBuffers = Buffers,
			.signalSemaphoreCount = 1,
			.pSignalSemaphores = &*RenderFinishedSemaphores[*FrameIndex],
		};

		Device.GetDevice().resetFences(*InFlightFences[CurrentFrame]);
		Device.GraphicsQueue().submit(SubmitInfo, *InFlightFences[CurrentFrame]);

		const vk::PresentInfoKHR PresentInfo{
			.waitSemaphoreCount = 1,
			.pWaitSemaphores = &*RenderFinishedSemaphores[*FrameIndex],
			.swapchainCount = 1,
			.pSwapchains = &*SwapChain,
			.pImageIndices = FrameIndex,
		};

		const auto Result = Device.PresentQueue().presentKHR(PresentInfo);

		CurrentFrame = (CurrentFrame + 1) % MAX_FRAMES_IN_FLIGHT;

		return Result;
	}

	void BMSwapChain::CreateSwapChain()
	{
		const SwapChainSupportDetails SwapChainSupport = Device.GetSwapChainSupport();

		const vk::SurfaceFormatKHR SurfaceFormat = ChooseSwapSurfaceFormat(SwapChainSupport.Formats);
		const vk::PresentModeKHR PresentMode = ChooseSwapPresentMode(SwapChainSupport.PresentModes);
		const vk::Extent2D Extent = ChooseSwapExtent(SwapChainSupport.Capabilities);

		uint32_t ImageCount = SwapChainSupport.Capabilities.minImageCount + 1;
		if (SwapChainSupport.Capabilities.maxImageCount > 0 &&
			ImageCount > SwapChainSupport.Capabilities.maxImageCount)
		{
			ImageCount = SwapChainSupport.Capabilities.maxImageCount;
		}

		vk::SwapchainCreateInfoKHR CreateInfo{
			.surface = *Device.Surface(),
			.minImageCount = ImageCount,
			.imageFormat = SurfaceFormat.format,
			.imageColorSpace = SurfaceFormat.colorSpace,
			.imageExtent = Extent,
			.imageArrayLayers = 1,
			.imageUsage = vk::ImageUsageFlagBits::eColorAttachment,
		};

		const QueueFamilyIndices Indices = Device.FindPhysicalQueueFamilies();
		const std::array<uint32_t, 2> QueueFamilyIndices = {Indices.GraphicsFamily, Indices.PresentFamily};

		if (Indices.GraphicsFamily != Indices.PresentFamily)
		{
			CreateInfo.imageSharingMode = vk::SharingMode::eConcurrent;
			CreateInfo.queueFamilyIndexCount = 2;
			CreateInfo.pQueueFamilyIndices = QueueFamilyIndices.data();
		}
		else
		{
			CreateInfo.imageSharingMode = vk::SharingMode::eExclusive;
			CreateInfo.queueFamilyIndexCount = 0;
			CreateInfo.pQueueFamilyIndices = nullptr;
		}

		CreateInfo.preTransform = SwapChainSupport.Capabilities.currentTransform;
		CreateInfo.compositeAlpha = vk::CompositeAlphaFlagBitsKHR::eOpaque;
		CreateInfo.presentMode = PresentMode;
		CreateInfo.clipped = VK_TRUE;
		CreateInfo.oldSwapchain = OldSwapChain ? *OldSwapChain->SwapChain : nullptr;

		SwapChain = Device.GetDevice().createSwapchainKHR(CreateInfo);
		SwapChainImages = SwapChain.getImages();

		SwapChainImageFormat = SurfaceFormat.format;
		SwapChainExtent = Extent;
	}

	void BMSwapChain::CreateImageViews()
	{
		SwapChainImageViews.reserve(SwapChainImages.size());
		for (uint32_t I = 0; I < SwapChainImages.size(); I++)
		{
			const vk::ImageViewCreateInfo ViewInfo{
				.image = SwapChainImages[I],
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

			SwapChainImageViews.emplace_back(Device.GetDevice().createImageView(ViewInfo));
		}
	}

	void BMSwapChain::CreateRenderPass()
	{
		const vk::AttachmentDescription DepthAttachment{
			.format = FindDepthFormat(),
			.samples = vk::SampleCountFlagBits::e1,
			.loadOp = vk::AttachmentLoadOp::eClear,
			.storeOp = vk::AttachmentStoreOp::eDontCare,
			.stencilLoadOp = vk::AttachmentLoadOp::eDontCare,
			.stencilStoreOp = vk::AttachmentStoreOp::eDontCare,
			.initialLayout = vk::ImageLayout::eUndefined,
			.finalLayout = vk::ImageLayout::eDepthStencilAttachmentOptimal,
		};

		constexpr vk::AttachmentReference DepthAttachmentRef{
			.attachment = 1,
			.layout = vk::ImageLayout::eDepthStencilAttachmentOptimal,
		};

		const vk::AttachmentDescription ColorAttachment{
			.format = SwapChainImageFormat,
			.samples = vk::SampleCountFlagBits::e1,
			.loadOp = vk::AttachmentLoadOp::eClear,
			.storeOp = vk::AttachmentStoreOp::eStore,
			.stencilLoadOp = vk::AttachmentLoadOp::eDontCare,
			.stencilStoreOp = vk::AttachmentStoreOp::eDontCare,
			.initialLayout = vk::ImageLayout::eUndefined,
			.finalLayout = vk::ImageLayout::ePresentSrcKHR,
		};

		constexpr vk::AttachmentReference ColorAttachmentRef{
			.attachment = 0,
			.layout = vk::ImageLayout::eColorAttachmentOptimal,
		};

		const vk::SubpassDescription Subpass{
			.pipelineBindPoint = vk::PipelineBindPoint::eGraphics,
			.colorAttachmentCount = 1,
			.pColorAttachments = &ColorAttachmentRef,
			.pDepthStencilAttachment = &DepthAttachmentRef,
		};

		constexpr vk::SubpassDependency Dependency{
			.srcSubpass = VK_SUBPASS_EXTERNAL,
			.dstSubpass = 0,
			.srcStageMask = vk::PipelineStageFlagBits::eColorAttachmentOutput | vk::PipelineStageFlagBits::eEarlyFragmentTests,
			.dstStageMask = vk::PipelineStageFlagBits::eColorAttachmentOutput | vk::PipelineStageFlagBits::eEarlyFragmentTests,
			.dstAccessMask = vk::AccessFlagBits::eColorAttachmentWrite | vk::AccessFlagBits::eDepthStencilAttachmentWrite,
		};

		const std::array<vk::AttachmentDescription, 2> Attachments = {ColorAttachment, DepthAttachment};
		const vk::RenderPassCreateInfo RenderPassInfo{
			.attachmentCount = static_cast<uint32_t>(Attachments.size()),
			.pAttachments = Attachments.data(),
			.subpassCount = 1,
			.pSubpasses = &Subpass,
			.dependencyCount = 1,
			.pDependencies = &Dependency,
		};

		RenderPass = Device.GetDevice().createRenderPass(RenderPassInfo);
	}

	void BMSwapChain::CreateFramebuffers()
	{
		SwapChainFramebuffers.reserve(ImageCount());
		for (uint32_t I = 0; I < ImageCount(); I++)
		{
			const std::array<vk::ImageView, 2> Attachments = {*SwapChainImageViews[I], *DepthImageViews[I]};

			const vk::FramebufferCreateInfo FramebufferInfo{
				.renderPass = *RenderPass,
				.attachmentCount = static_cast<uint32_t>(Attachments.size()),
				.pAttachments = Attachments.data(),
				.width = SwapChainExtent.width,
				.height = SwapChainExtent.height,
				.layers = 1,
			};

			SwapChainFramebuffers.emplace_back(Device.GetDevice().createFramebuffer(FramebufferInfo));
		}
	}

	void BMSwapChain::CreateDepthResources()
	{
		const vk::Format DepthFormat = FindDepthFormat();
		const vk::Extent2D Extent = SwapChainExtent;

		DepthImages.reserve(ImageCount());
		DepthImageMemories.reserve(ImageCount());
		DepthImageViews.reserve(ImageCount());

		for (uint32_t I = 0; I < ImageCount(); I++)
		{
			const vk::ImageCreateInfo ImageInfo{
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

			vk::raii::Image DepthImage = nullptr;
			vk::raii::DeviceMemory DepthImageMemory = nullptr;
			Device.CreateImageWithInfo(ImageInfo, vk::MemoryPropertyFlagBits::eDeviceLocal, DepthImage, DepthImageMemory);
			DepthImages.push_back(std::move(DepthImage));
			DepthImageMemories.push_back(std::move(DepthImageMemory));

			const vk::ImageViewCreateInfo ViewInfo{
				.image = *DepthImages[I],
				.viewType = vk::ImageViewType::e2D,
				.format = DepthFormat,
				.subresourceRange = vk::ImageSubresourceRange{
					// Depth-only aspect; if FindDepthFormat selects a combined
					// depth-stencil format (eD32SfloatS8Uint / eD24UnormS8Uint),
					// the stencil component is unused.
					.aspectMask = vk::ImageAspectFlagBits::eDepth,
					.baseMipLevel = 0,
					.levelCount = 1,
					.baseArrayLayer = 0,
					.layerCount = 1,
				},
			};

			DepthImageViews.emplace_back(Device.GetDevice().createImageView(ViewInfo));
		}
	}

	void BMSwapChain::CreateSyncObjects()
	{
		ImageAvailableSemaphores.reserve(MAX_FRAMES_IN_FLIGHT);
		RenderFinishedSemaphores.reserve(ImageCount());
		InFlightFences.reserve(MAX_FRAMES_IN_FLIGHT);
		ImagesInFlight.resize(ImageCount(), nullptr);

		constexpr vk::SemaphoreCreateInfo SemaphoreInfo{};
		constexpr vk::FenceCreateInfo FenceInfo{
			.flags = vk::FenceCreateFlagBits::eSignaled,
		};

		for (uint32_t I = 0; I < MAX_FRAMES_IN_FLIGHT; I++)
		{
			ImageAvailableSemaphores.emplace_back(Device.GetDevice().createSemaphore(SemaphoreInfo));
			InFlightFences.emplace_back(Device.GetDevice().createFence(FenceInfo));
		}

		for (uint32_t I = 0; I < ImageCount(); I++)
		{
			RenderFinishedSemaphores.emplace_back(Device.GetDevice().createSemaphore(SemaphoreInfo));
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

	vk::Format BMSwapChain::FindDepthFormat() const
	{
		return Device.FindSupportedFormat(
			{vk::Format::eD32Sfloat, vk::Format::eD32SfloatS8Uint, vk::Format::eD24UnormS8Uint},
			vk::ImageTiling::eOptimal,
			vk::FormatFeatureFlagBits::eDepthStencilAttachment);
	}
}
