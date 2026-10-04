#pragma once

#include "BMPCH.h"
#include "BMEngineDevice.h"

namespace BloodMoon
{
	class BMSwapChain
	{
	public:
		BMSwapChain(BMDevice& Device, vk::Extent2D WindowExtent);
		~BMSwapChain() = default;

		BMSwapChain(const BMSwapChain&) = delete;
		BMSwapChain& operator=(const BMSwapChain&) = delete;
		BMSwapChain(BMSwapChain&&) = delete;
		BMSwapChain& operator=(BMSwapChain&&) = delete;

		vk::raii::SwapchainKHR const& GetSwapChain() const { return SwapChain; }
		vk::Image GetImage(size_t Index) const { return SwapChainImages[Index]; }
		vk::ImageView GetImageView(size_t Index) const { return *SwapChainImageViews[Index]; }
		size_t ImageCount() const { return SwapChainImages.size(); }
		vk::Format GetSwapChainImageFormat() const { return SwapChainImageFormat; }
		vk::Extent2D GetSwapChainExtent() const { return SwapChainExtent; }

		float ExtentAspectRatio() const
		{
			return static_cast<float>(SwapChainExtent.width) / static_cast<float>(SwapChainExtent.height);
		}

	private:
		void CreateSwapChain();
		void CreateImageViews();

		// Helper functions
		vk::SurfaceFormatKHR ChooseSwapSurfaceFormat(
			const std::vector<vk::SurfaceFormatKHR>& AvailableFormats);
		vk::PresentModeKHR ChooseSwapPresentMode(
			const std::vector<vk::PresentModeKHR>& AvailablePresentModes);
		vk::Extent2D ChooseSwapExtent(const vk::SurfaceCapabilitiesKHR& Capabilities);

		vk::Format SwapChainImageFormat{};
		vk::Extent2D SwapChainExtent{};

		std::vector<vk::Image> SwapChainImages;
		std::vector<vk::raii::ImageView> SwapChainImageViews;

		BMDevice& Device;
		const vk::Extent2D WindowExtent;

		vk::raii::SwapchainKHR SwapChain = nullptr;
	};
}
