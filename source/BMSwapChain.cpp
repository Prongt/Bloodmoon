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
		try
		{
			CreateSwapChain();
			CreateImageViews();
			CreateRenderPass();
			CreateDepthResources();
			CreateFramebuffers();
			CreateSyncObjects();
		}
		catch (...)
		{
			Cleanup();
			throw;
		}
	}

	BMSwapChain::~BMSwapChain()
	{
		Cleanup();
	}

	void BMSwapChain::Cleanup()
	{
		for (auto ImageView : SwapChainImageViews)
		{
			if (ImageView != VK_NULL_HANDLE)
			{
				vkDestroyImageView(Device.GetDevice(), ImageView, nullptr);
			}
		}
		SwapChainImageViews.clear();

		if (SwapChain != VK_NULL_HANDLE)
		{
			vkDestroySwapchainKHR(Device.GetDevice(), SwapChain, nullptr);
			SwapChain = VK_NULL_HANDLE;
		}

		for (size_t i = 0; i < DepthImages.size(); i++)
		{
			if (DepthImageViews[i] != VK_NULL_HANDLE)
			{
				vkDestroyImageView(Device.GetDevice(), DepthImageViews[i], nullptr);
			}
			if (DepthImages[i] != VK_NULL_HANDLE)
			{
				vkDestroyImage(Device.GetDevice(), DepthImages[i], nullptr);
			}
			if (DepthImageMemorys[i] != VK_NULL_HANDLE)
			{
				vkFreeMemory(Device.GetDevice(), DepthImageMemorys[i], nullptr);
			}
		}
		DepthImages.clear();
		DepthImageMemorys.clear();
		DepthImageViews.clear();

		for (auto Framebuffer : SwapChainFramebuffers)
		{
			if (Framebuffer != VK_NULL_HANDLE)
			{
				vkDestroyFramebuffer(Device.GetDevice(), Framebuffer, nullptr);
			}
		}
		SwapChainFramebuffers.clear();

		if (RenderPass != VK_NULL_HANDLE)
		{
			vkDestroyRenderPass(Device.GetDevice(), RenderPass, nullptr);
			RenderPass = VK_NULL_HANDLE;
		}

		for (auto Semaphore : RenderFinishedSemaphores)
		{
			if (Semaphore != VK_NULL_HANDLE)
			{
				vkDestroySemaphore(Device.GetDevice(), Semaphore, nullptr);
			}
		}
		RenderFinishedSemaphores.clear();

		for (size_t i = 0; i < ImageAvailableSemaphores.size(); i++)
		{
			if (ImageAvailableSemaphores[i] != VK_NULL_HANDLE)
			{
				vkDestroySemaphore(Device.GetDevice(), ImageAvailableSemaphores[i], nullptr);
			}
			if (InFlightFences[i] != VK_NULL_HANDLE)
			{
				vkDestroyFence(Device.GetDevice(), InFlightFences[i], nullptr);
			}
		}
		ImageAvailableSemaphores.clear();
		InFlightFences.clear();
	}

	VkResult BMSwapChain::AcquireNextImage(uint32_t* ImageIndex)
	{
		vkWaitForFences(
			Device.GetDevice(),
			1,
			&InFlightFences[CurrentFrame],
			VK_TRUE,
			std::numeric_limits<uint64_t>::max());

		VkResult Result = vkAcquireNextImageKHR(
			Device.GetDevice(),
			SwapChain,
			std::numeric_limits<uint64_t>::max(),
			ImageAvailableSemaphores[CurrentFrame],  // must be a not signaled semaphore
			VK_NULL_HANDLE,
			ImageIndex);

		return Result;
	}

	VkResult BMSwapChain::SubmitCommandBuffers(
		const VkCommandBuffer* Buffers, uint32_t* ImageIndex)
	{
		if (ImagesInFlight[*ImageIndex] != VK_NULL_HANDLE)
		{
			vkWaitForFences(Device.GetDevice(), 1, &ImagesInFlight[*ImageIndex], VK_TRUE, UINT64_MAX);
		}
		ImagesInFlight[*ImageIndex] = InFlightFences[CurrentFrame];

		VkSubmitInfo SubmitInfo = {};
		SubmitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;

		VkSemaphore WaitSemaphores[] = {ImageAvailableSemaphores[CurrentFrame]};
		VkPipelineStageFlags WaitStages[] = {VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT};
		SubmitInfo.waitSemaphoreCount = 1;
		SubmitInfo.pWaitSemaphores = WaitSemaphores;
		SubmitInfo.pWaitDstStageMask = WaitStages;

		SubmitInfo.commandBufferCount = 1;
		SubmitInfo.pCommandBuffers = Buffers;

		VkSemaphore SignalSemaphores[] = {RenderFinishedSemaphores[*ImageIndex]};
		SubmitInfo.signalSemaphoreCount = 1;
		SubmitInfo.pSignalSemaphores = SignalSemaphores;

		vkResetFences(Device.GetDevice(), 1, &InFlightFences[CurrentFrame]);
		if (vkQueueSubmit(Device.GraphicsQueue(), 1, &SubmitInfo, InFlightFences[CurrentFrame]) !=
			VK_SUCCESS)
		{
			throw std::runtime_error("failed to submit draw command buffer!");
		}

		VkPresentInfoKHR PresentInfo = {};
		PresentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;

		PresentInfo.waitSemaphoreCount = 1;
		PresentInfo.pWaitSemaphores = SignalSemaphores;

		VkSwapchainKHR SwapChains[] = {SwapChain};
		PresentInfo.swapchainCount = 1;
		PresentInfo.pSwapchains = SwapChains;

		PresentInfo.pImageIndices = ImageIndex;

		auto Result = vkQueuePresentKHR(Device.PresentQueue(), &PresentInfo);

		CurrentFrame = (CurrentFrame + 1) % MaxFramesInFlight;

		return Result;
	}

	void BMSwapChain::CreateSwapChain()
	{
		SwapChainSupportDetails SwapChainSupport = Device.GetSwapChainSupport();

		VkSurfaceFormatKHR SurfaceFormat = ChooseSwapSurfaceFormat(SwapChainSupport.Formats);
		VkPresentModeKHR PresentMode = ChooseSwapPresentMode(SwapChainSupport.PresentModes);
		VkExtent2D Extent = ChooseSwapExtent(SwapChainSupport.Capabilities);

		uint32_t ImageCount = SwapChainSupport.Capabilities.minImageCount + 1;
		if (SwapChainSupport.Capabilities.maxImageCount > 0 &&
			ImageCount > SwapChainSupport.Capabilities.maxImageCount)
		{
			ImageCount = SwapChainSupport.Capabilities.maxImageCount;
		}

		VkSwapchainCreateInfoKHR CreateInfo = {};
		CreateInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
		CreateInfo.surface = Device.Surface();

		CreateInfo.minImageCount = ImageCount;
		CreateInfo.imageFormat = SurfaceFormat.format;
		CreateInfo.imageColorSpace = SurfaceFormat.colorSpace;
		CreateInfo.imageExtent = Extent;
		CreateInfo.imageArrayLayers = 1;
		CreateInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;

		QueueFamilyIndices Indices = Device.FindPhysicalQueueFamilies();
		uint32_t QueueFamilyIndices[] = {Indices.GraphicsFamily, Indices.PresentFamily};

		if (Indices.GraphicsFamily != Indices.PresentFamily)
		{
			CreateInfo.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
			CreateInfo.queueFamilyIndexCount = 2;
			CreateInfo.pQueueFamilyIndices = QueueFamilyIndices;
		}
		else
		{
			CreateInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
			CreateInfo.queueFamilyIndexCount = 0;      // Optional
			CreateInfo.pQueueFamilyIndices = nullptr;  // Optional
		}

		CreateInfo.preTransform = SwapChainSupport.Capabilities.currentTransform;
		CreateInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;

		CreateInfo.presentMode = PresentMode;
		CreateInfo.clipped = VK_TRUE;

		CreateInfo.oldSwapchain = VK_NULL_HANDLE;

		if (vkCreateSwapchainKHR(Device.GetDevice(), &CreateInfo, nullptr, &SwapChain) != VK_SUCCESS)
		{
			throw std::runtime_error("failed to create swap chain!");
		}

		// we only specified a minimum number of images in the swap chain, so the implementation is
		// allowed to create a swap chain with more. That's why we'll first query the final number of
		// images with vkGetSwapchainImagesKHR, then resize the container and finally call it again to
		// retrieve the handles.
		vkGetSwapchainImagesKHR(Device.GetDevice(), SwapChain, &ImageCount, nullptr);
		SwapChainImages.resize(ImageCount);
		vkGetSwapchainImagesKHR(Device.GetDevice(), SwapChain, &ImageCount, SwapChainImages.data());

		SwapChainImageFormat = SurfaceFormat.format;
		SwapChainExtent = Extent;
	}

	void BMSwapChain::CreateImageViews()
	{
		SwapChainImageViews.resize(SwapChainImages.size());
		for (size_t i = 0; i < SwapChainImages.size(); i++)
		{
			VkImageViewCreateInfo ViewInfo{};
			ViewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
			ViewInfo.image = SwapChainImages[i];
			ViewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
			ViewInfo.format = SwapChainImageFormat;
			ViewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
			ViewInfo.subresourceRange.baseMipLevel = 0;
			ViewInfo.subresourceRange.levelCount = 1;
			ViewInfo.subresourceRange.baseArrayLayer = 0;
			ViewInfo.subresourceRange.layerCount = 1;

			if (vkCreateImageView(Device.GetDevice(), &ViewInfo, nullptr, &SwapChainImageViews[i]) !=
				VK_SUCCESS)
			{
				throw std::runtime_error("failed to create texture image view!");
			}
		}
	}

	void BMSwapChain::CreateRenderPass()
	{
		VkAttachmentDescription DepthAttachment{};
		DepthAttachment.format = FindDepthFormat();
		DepthAttachment.samples = VK_SAMPLE_COUNT_1_BIT;
		DepthAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
		DepthAttachment.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
		DepthAttachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
		DepthAttachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
		DepthAttachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
		DepthAttachment.finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

		VkAttachmentReference DepthAttachmentRef{};
		DepthAttachmentRef.attachment = 1;
		DepthAttachmentRef.layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

		VkAttachmentDescription ColorAttachment = {};
		ColorAttachment.format = GetSwapChainImageFormat();
		ColorAttachment.samples = VK_SAMPLE_COUNT_1_BIT;
		ColorAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
		ColorAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
		ColorAttachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
		ColorAttachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
		ColorAttachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
		ColorAttachment.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

		VkAttachmentReference ColorAttachmentRef = {};
		ColorAttachmentRef.attachment = 0;
		ColorAttachmentRef.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

		VkSubpassDescription Subpass = {};
		Subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
		Subpass.colorAttachmentCount = 1;
		Subpass.pColorAttachments = &ColorAttachmentRef;
		Subpass.pDepthStencilAttachment = &DepthAttachmentRef;

		VkSubpassDependency Dependency = {};
		Dependency.srcSubpass = VK_SUBPASS_EXTERNAL;
		Dependency.srcAccessMask = 0;
		Dependency.srcStageMask =
			VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
		Dependency.dstSubpass = 0;
		Dependency.dstStageMask =
			VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
		Dependency.dstAccessMask =
			VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;

		std::array<VkAttachmentDescription, 2> Attachments = {ColorAttachment, DepthAttachment};
		VkRenderPassCreateInfo RenderPassInfo = {};
		RenderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
		RenderPassInfo.attachmentCount = static_cast<uint32_t>(Attachments.size());
		RenderPassInfo.pAttachments = Attachments.data();
		RenderPassInfo.subpassCount = 1;
		RenderPassInfo.pSubpasses = &Subpass;
		RenderPassInfo.dependencyCount = 1;
		RenderPassInfo.pDependencies = &Dependency;

		if (vkCreateRenderPass(Device.GetDevice(), &RenderPassInfo, nullptr, &RenderPass) != VK_SUCCESS)
		{
			throw std::runtime_error("failed to create render pass!");
		}
	}

	void BMSwapChain::CreateFramebuffers()
	{
		SwapChainFramebuffers.resize(ImageCount());
		for (size_t i = 0; i < ImageCount(); i++)
		{
			std::array<VkImageView, 2> Attachments = {SwapChainImageViews[i], DepthImageViews[i]};

			VkExtent2D Extent = GetSwapChainExtent();
			VkFramebufferCreateInfo FramebufferInfo = {};
			FramebufferInfo.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
			FramebufferInfo.renderPass = RenderPass;
			FramebufferInfo.attachmentCount = static_cast<uint32_t>(Attachments.size());
			FramebufferInfo.pAttachments = Attachments.data();
			FramebufferInfo.width = Extent.width;
			FramebufferInfo.height = Extent.height;
			FramebufferInfo.layers = 1;

			if (vkCreateFramebuffer(
					Device.GetDevice(),
					&FramebufferInfo,
					nullptr,
					&SwapChainFramebuffers[i]) != VK_SUCCESS)
			{
				throw std::runtime_error("failed to create framebuffer!");
			}
		}
	}

	void BMSwapChain::CreateDepthResources()
	{
		VkFormat DepthFormat = FindDepthFormat();
		VkExtent2D Extent = GetSwapChainExtent();

		DepthImages.resize(ImageCount());
		DepthImageMemorys.resize(ImageCount());
		DepthImageViews.resize(ImageCount());

		for (size_t i = 0; i < DepthImages.size(); i++)
		{
			VkImageCreateInfo ImageInfo{};
			ImageInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
			ImageInfo.imageType = VK_IMAGE_TYPE_2D;
			ImageInfo.extent.width = Extent.width;
			ImageInfo.extent.height = Extent.height;
			ImageInfo.extent.depth = 1;
			ImageInfo.mipLevels = 1;
			ImageInfo.arrayLayers = 1;
			ImageInfo.format = DepthFormat;
			ImageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
			ImageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
			ImageInfo.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
			ImageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
			ImageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
			ImageInfo.flags = 0;

			Device.CreateImageWithInfo(
				ImageInfo,
				VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
				DepthImages[i],
				DepthImageMemorys[i]);

			VkImageViewCreateInfo ViewInfo{};
			ViewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
			ViewInfo.image = DepthImages[i];
			ViewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
			ViewInfo.format = DepthFormat;
			ViewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;
			ViewInfo.subresourceRange.baseMipLevel = 0;
			ViewInfo.subresourceRange.levelCount = 1;
			ViewInfo.subresourceRange.baseArrayLayer = 0;
			ViewInfo.subresourceRange.layerCount = 1;

			if (vkCreateImageView(Device.GetDevice(), &ViewInfo, nullptr, &DepthImageViews[i]) != VK_SUCCESS)
			{
				throw std::runtime_error("failed to create texture image view!");
			}
		}
	}

	void BMSwapChain::CreateSyncObjects()
	{
		ImageAvailableSemaphores.resize(MaxFramesInFlight);
		RenderFinishedSemaphores.resize(ImageCount());
		InFlightFences.resize(MaxFramesInFlight);
		ImagesInFlight.resize(ImageCount(), VK_NULL_HANDLE);

		VkSemaphoreCreateInfo SemaphoreInfo = {};
		SemaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

		VkFenceCreateInfo FenceInfo = {};
		FenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
		FenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

		for (size_t i = 0; i < MaxFramesInFlight; i++)
		{
			if (vkCreateSemaphore(Device.GetDevice(), &SemaphoreInfo, nullptr, &ImageAvailableSemaphores[i]) !=
					VK_SUCCESS ||
				vkCreateFence(Device.GetDevice(), &FenceInfo, nullptr, &InFlightFences[i]) != VK_SUCCESS)
			{
				throw std::runtime_error("failed to create synchronization objects for a frame!");
			}
		}

		for (size_t i = 0; i < ImageCount(); i++)
		{
			if (vkCreateSemaphore(Device.GetDevice(), &SemaphoreInfo, nullptr, &RenderFinishedSemaphores[i]) !=
				VK_SUCCESS)
			{
				throw std::runtime_error("failed to create render finished semaphore!");
			}
		}
	}

	VkSurfaceFormatKHR BMSwapChain::ChooseSwapSurfaceFormat(
		const std::vector<VkSurfaceFormatKHR>& AvailableFormats)
	{
		for (const auto& AvailableFormat : AvailableFormats)
		{
			if (AvailableFormat.format == VK_FORMAT_B8G8R8A8_UNORM &&
				AvailableFormat.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR)
			{
				return AvailableFormat;
			}
		}

		return AvailableFormats[0];
	}

	VkPresentModeKHR BMSwapChain::ChooseSwapPresentMode(
		const std::vector<VkPresentModeKHR>& AvailablePresentModes)
	{
		for (const auto& AvailablePresentMode : AvailablePresentModes)
		{
			if (AvailablePresentMode == VK_PRESENT_MODE_MAILBOX_KHR)
			{
				if (BMDevice::EnableValidationLayers) {
					std::cout << "Present mode: Mailbox" << std::endl;
				}
				return AvailablePresentMode;
			}
		}

		// for (const auto &availablePresentMode : availablePresentModes) {
		//   if (availablePresentMode == VK_PRESENT_MODE_IMMEDIATE_KHR) {
		//     std::cout << "Present mode: Immediate" << std::endl;
		//     return availablePresentMode;
		//   }
		// }

		if (BMDevice::EnableValidationLayers) {
			std::cout << "Present mode: V-Sync" << std::endl;
		}
		return VK_PRESENT_MODE_FIFO_KHR;
	}

	VkExtent2D BMSwapChain::ChooseSwapExtent(const VkSurfaceCapabilitiesKHR& Capabilities)
	{
		if (Capabilities.currentExtent.width != std::numeric_limits<uint32_t>::max())
		{
			return Capabilities.currentExtent;
		}
		else
		{
			VkExtent2D ActualExtent = WindowExtent;
			ActualExtent.width = std::max(
				Capabilities.minImageExtent.width,
				std::min(Capabilities.maxImageExtent.width, ActualExtent.width));
			ActualExtent.height = std::max(
				Capabilities.minImageExtent.height,
				std::min(Capabilities.maxImageExtent.height, ActualExtent.height));

			return ActualExtent;
		}
	}

	VkFormat BMSwapChain::FindDepthFormat() const
	{
		return Device.FindSupportedFormat(
			{VK_FORMAT_D32_SFLOAT, VK_FORMAT_D32_SFLOAT_S8_UINT, VK_FORMAT_D24_UNORM_S8_UINT},
			VK_IMAGE_TILING_OPTIMAL,
			VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT);
	}
}
