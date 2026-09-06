#pragma once

#include "BMEngineDevice.h"

// std lib headers
#include <vector>

namespace BloodMoon
{
	class BMSwapChain
	{
	public:
		static constexpr size_t MaxFramesInFlight = 2;

		BMSwapChain(BMDevice& Device, VkExtent2D WindowExtent);
		~BMSwapChain();

		BMSwapChain(const BMSwapChain&) = delete;
		void operator=(const BMSwapChain&) = delete;
		BMSwapChain(BMSwapChain&&) = delete;
		void operator=(BMSwapChain&&) = delete;

		VkFramebuffer GetFrameBuffer(size_t Index) const { return SwapChainFramebuffers[Index]; }
		VkRenderPass GetRenderPass() const { return RenderPass; }
		VkImageView GetImageView(size_t Index) const { return SwapChainImageViews[Index]; }
		size_t ImageCount() const { return SwapChainImages.size(); }
		VkFormat GetSwapChainImageFormat() const { return SwapChainImageFormat; }
		VkExtent2D GetSwapChainExtent() const { return SwapChainExtent; }
		uint32_t Width() const { return SwapChainExtent.width; }
		uint32_t Height() const { return SwapChainExtent.height; }

		float ExtentAspectRatio() const
		{
			return static_cast<float>(SwapChainExtent.width) / static_cast<float>(SwapChainExtent.height);
		}
		VkFormat FindDepthFormat() const;

		VkResult AcquireNextImage(uint32_t* ImageIndex);
		VkResult SubmitCommandBuffers(const VkCommandBuffer* Buffers, uint32_t* ImageIndex);

	private:
		void CreateSwapChain();
		void CreateImageViews();
		void CreateDepthResources();
		void CreateRenderPass();
		void CreateFramebuffers();
		void CreateSyncObjects();
		void Cleanup();

		// Helper functions
		VkSurfaceFormatKHR ChooseSwapSurfaceFormat(
			const std::vector<VkSurfaceFormatKHR>& AvailableFormats);
		VkPresentModeKHR ChooseSwapPresentMode(
			const std::vector<VkPresentModeKHR>& AvailablePresentModes);
		VkExtent2D ChooseSwapExtent(const VkSurfaceCapabilitiesKHR& Capabilities);

		VkFormat SwapChainImageFormat{};
		VkExtent2D SwapChainExtent{};

		std::vector<VkFramebuffer> SwapChainFramebuffers;
		VkRenderPass RenderPass = VK_NULL_HANDLE;

		std::vector<VkImage> DepthImages;
		std::vector<VkDeviceMemory> DepthImageMemorys;
		std::vector<VkImageView> DepthImageViews;
		std::vector<VkImage> SwapChainImages;
		std::vector<VkImageView> SwapChainImageViews;

		BMDevice& Device;
		VkExtent2D WindowExtent;

		VkSwapchainKHR SwapChain = VK_NULL_HANDLE;

		std::vector<VkSemaphore> ImageAvailableSemaphores;
		std::vector<VkSemaphore> RenderFinishedSemaphores;
		std::vector<VkFence> InFlightFences;
		std::vector<VkFence> ImagesInFlight;
		size_t CurrentFrame = 0;
	};
}
