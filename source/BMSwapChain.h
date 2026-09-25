#pragma once

#include "BMEngineDevice.h"

// std lib headers
#include <vector>

namespace BloodMoon
{
	class BMSwapChain
	{
	public:
		static constexpr uint32_t MAX_FRAMES_IN_FLIGHT = 2;

		BMSwapChain(BMDevice& Device, vk::Extent2D WindowExtent);
		BMSwapChain(BMDevice& Device, vk::Extent2D WindowExtent, std::unique_ptr<BMSwapChain> Previous);
		~BMSwapChain() = default;

		BMSwapChain(const BMSwapChain&) = delete;
		BMSwapChain& operator=(const BMSwapChain&) = delete;
		BMSwapChain(BMSwapChain&&) = delete;
		BMSwapChain& operator=(BMSwapChain&&) = delete;

		VkFramebuffer GetFrameBuffer(size_t Index) const { return *SwapChainFramebuffers[Index]; }
		VkRenderPass GetRenderPass() const { return *RenderPass; }
		VkImageView GetImageView(size_t Index) const { return *SwapChainImageViews[Index]; }
		size_t ImageCount() const { return SwapChainImages.size(); }
		VkFormat GetSwapChainImageFormat() const { return static_cast<VkFormat>(SwapChainImageFormat); }
		vk::Extent2D GetSwapChainExtent() const { return SwapChainExtent; }
		uint32_t Width() const { return SwapChainExtent.width; }
		uint32_t Height() const { return SwapChainExtent.height; }

		float ExtentAspectRatio() const
		{
			return static_cast<float>(SwapChainExtent.width) / static_cast<float>(SwapChainExtent.height);
		}
		vk::Format FindDepthFormat() const;

		vk::Result AcquireNextImage(uint32_t* FrameIndex);
		vk::Result SubmitCommandBuffers(const vk::CommandBuffer* Buffers, uint32_t* FrameIndex);

	private:
		void Init();
		void CreateSwapChain();
		void CreateImageViews();
		void CreateDepthResources();
		void CreateRenderPass();
		void CreateFramebuffers();
		void CreateSyncObjects();

		// Helper functions
		vk::SurfaceFormatKHR ChooseSwapSurfaceFormat(
			const std::vector<vk::SurfaceFormatKHR>& AvailableFormats);
		vk::PresentModeKHR ChooseSwapPresentMode(
			const std::vector<vk::PresentModeKHR>& AvailablePresentModes);
		vk::Extent2D ChooseSwapExtent(const vk::SurfaceCapabilitiesKHR& Capabilities);

		vk::Format SwapChainImageFormat{};
		vk::Extent2D SwapChainExtent{};

		std::vector<vk::raii::Framebuffer> SwapChainFramebuffers;
		vk::raii::RenderPass RenderPass = nullptr;

		std::vector<vk::raii::Image> DepthImages;
		std::vector<vk::raii::DeviceMemory> DepthImageMemories;
		std::vector<vk::raii::ImageView> DepthImageViews;
		std::vector<vk::Image> SwapChainImages;
		std::vector<vk::raii::ImageView> SwapChainImageViews;

		BMDevice& Device;
		const vk::Extent2D WindowExtent;

		vk::raii::SwapchainKHR SwapChain = nullptr;
		std::unique_ptr<BMSwapChain> OldSwapChain = nullptr;

		std::vector<vk::raii::Semaphore> ImageAvailableSemaphores;
		std::vector<vk::raii::Semaphore> RenderFinishedSemaphores;
		std::vector<vk::raii::Fence> InFlightFences;
		std::vector<vk::Fence> ImagesInFlight;
		uint32_t CurrentFrame = 0;
	};
}
