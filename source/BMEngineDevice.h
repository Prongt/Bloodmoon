#pragma once

#include "BMWindow.h"

// std lib headers
#include <vector>
#include <vulkan/vulkan_raii.hpp>

namespace BloodMoon {

struct SwapChainSupportDetails {
	vk::SurfaceCapabilitiesKHR Capabilities;
	std::vector<vk::SurfaceFormatKHR> Formats;
	std::vector<vk::PresentModeKHR> PresentModes;
};

struct QueueFamilyIndices {
	uint32_t GraphicsFamily = 0;
	uint32_t PresentFamily = 0;
	bool GraphicsFamilyHasValue = false;
	bool PresentFamilyHasValue = false;
	bool IsComplete() const { return GraphicsFamilyHasValue && PresentFamilyHasValue; }
};

class BMDevice {
public:
#ifdef NDEBUG
	static constexpr bool EnableValidationLayers = false;
#else
	static constexpr bool EnableValidationLayers = true;
#endif

	BMDevice(BMWindow &Window);
	~BMDevice() = default;

	// Not copyable or movable
	BMDevice(const BMDevice &) = delete;
	BMDevice& operator=(const BMDevice &) = delete;
	BMDevice(BMDevice &&) = delete;
	BMDevice& operator=(BMDevice &&) = delete;

	vk::raii::CommandPool const &GetCommandPool() const { return CommandPool; }
	vk::raii::Device const &GetDevice() const { return Device_; }
	vk::raii::SurfaceKHR const &Surface() const { return Surface_; }
	vk::raii::Queue const &GraphicsQueue() const { return GraphicsQueue_; }
	vk::raii::Queue const &PresentQueue() const { return PresentQueue_; }

	SwapChainSupportDetails GetSwapChainSupport() const { return QuerySwapChainSupport(PhysicalDevice); }
	uint32_t FindMemoryType(uint32_t TypeFilter, vk::MemoryPropertyFlags Properties) const;
	QueueFamilyIndices FindPhysicalQueueFamilies() const { return FindQueueFamilies(PhysicalDevice); }
	vk::Format FindSupportedFormat(
		const std::vector<vk::Format> &Candidates, vk::ImageTiling Tiling, vk::FormatFeatureFlags Features) const;

	// Buffer Helper Functions

	void CreateBuffer(
		vk::DeviceSize Size,
		vk::BufferUsageFlags Usage,
		vk::MemoryPropertyFlags Properties,
		vk::raii::Buffer &Buffer,
		vk::raii::DeviceMemory &BufferMemory) const;
	vk::raii::CommandBuffer BeginSingleTimeCommands() const;
	void EndSingleTimeCommands(const vk::raii::CommandBuffer &CommandBuffer) const;
	void CopyBuffer(vk::Buffer SrcBuffer, vk::Buffer DstBuffer, vk::DeviceSize Size) const;
	void CopyBufferToImage(
		vk::Buffer Buffer, vk::Image Image, uint32_t Width, uint32_t Height, uint32_t LayerCount) const;

	void CreateImageWithInfo(
		const vk::ImageCreateInfo &ImageInfo,
		vk::MemoryPropertyFlags Properties,
		vk::raii::Image &Image,
		vk::raii::DeviceMemory &ImageMemory) const;

	vk::PhysicalDeviceProperties DeviceProperties;

private:
	void CreateInstance();
	void SetupDebugMessenger();
	void CreateSurface();
	void PickPhysicalDevice();
	void CreateLogicalDevice();
	void CreateCommandPool();

	// helper functions
	bool IsDeviceSuitable(vk::raii::PhysicalDevice const &Device) const;
	std::vector<const char *> GetRequiredExtensions() const;
	bool CheckValidationLayerSupport() const;
	QueueFamilyIndices FindQueueFamilies(vk::raii::PhysicalDevice const &Device) const;
	void PopulateDebugMessengerCreateInfo(vk::DebugUtilsMessengerCreateInfoEXT &CreateInfo);
	void CheckGlfwRequiredInstanceExtensions() const;
	bool CheckDeviceExtensionSupport(vk::raii::PhysicalDevice const &Device) const;
	SwapChainSupportDetails QuerySwapChainSupport(vk::raii::PhysicalDevice const &Device) const;

	BMWindow &Window;
	vk::raii::Context Context;
	vk::raii::Instance Instance = nullptr;
	vk::raii::DebugUtilsMessengerEXT DebugMessenger = nullptr;
	vk::raii::SurfaceKHR Surface_ = nullptr;
	vk::raii::PhysicalDevice PhysicalDevice = nullptr;
	vk::raii::Device Device_ = nullptr;
	vk::raii::CommandPool CommandPool = nullptr;
	vk::raii::Queue GraphicsQueue_ = nullptr;
	vk::raii::Queue PresentQueue_ = nullptr;

	const std::vector<const char *> ValidationLayers = {"VK_LAYER_KHRONOS_validation"};
	const std::vector<const char *> DeviceExtensions = {VK_KHR_SWAPCHAIN_EXTENSION_NAME};
};

}  // namespace BloodMoon
