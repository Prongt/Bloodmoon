#pragma once

#include "BMWindow.h"

// std lib headers
#include <vector>

namespace BloodMoon {

struct SwapChainSupportDetails {
  	VkSurfaceCapabilitiesKHR Capabilities;
  	std::vector<VkSurfaceFormatKHR> Formats;
  	std::vector<VkPresentModeKHR> PresentModes;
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
	~BMDevice();

	// Not copyable or movable
	BMDevice(const BMDevice &) = delete;
	void operator=(const BMDevice &) = delete;
	BMDevice(BMDevice &&) = delete;
	BMDevice &operator=(BMDevice &&) = delete;
	
	VkCommandPool GetCommandPool() const { return CommandPool; }
	VkDevice GetDevice() const { return Device_; }
	VkSurfaceKHR Surface() const { return Surface_; }
	VkQueue GraphicsQueue() const { return GraphicsQueue_; }
	VkQueue PresentQueue() const { return PresentQueue_; }
	
	SwapChainSupportDetails GetSwapChainSupport() const { return QuerySwapChainSupport(PhysicalDevice); }
	uint32_t FindMemoryType(uint32_t TypeFilter, VkMemoryPropertyFlags Properties) const;
	QueueFamilyIndices FindPhysicalQueueFamilies() const { return FindQueueFamilies(PhysicalDevice); }
	VkFormat FindSupportedFormat(
	  const std::vector<VkFormat> &Candidates, VkImageTiling Tiling, VkFormatFeatureFlags Features) const;
	
	// Buffer Helper Functions
  
	void CreateBuffer(
	  VkDeviceSize Size,
	  VkBufferUsageFlags Usage,
	  VkMemoryPropertyFlags Properties,
	  VkBuffer &Buffer,
	  VkDeviceMemory &BufferMemory) const;
	VkCommandBuffer BeginSingleTimeCommands() const;
	void EndSingleTimeCommands(VkCommandBuffer CommandBuffer) const;
	void CopyBuffer(VkBuffer SrcBuffer, VkBuffer DstBuffer, VkDeviceSize Size) const;
	void CopyBufferToImage(
	  VkBuffer Buffer, VkImage Image, uint32_t Width, uint32_t Height, uint32_t LayerCount) const;
	
	void CreateImageWithInfo(
	  const VkImageCreateInfo &ImageInfo,
	  VkMemoryPropertyFlags Properties,
	  VkImage &Image,
	  VkDeviceMemory &ImageMemory) const;
	
	VkPhysicalDeviceProperties DeviceProperties;

private:
	void CreateInstance();
	void SetupDebugMessenger();
	void CreateSurface();
	void PickPhysicalDevice();
	void CreateLogicalDevice();
	void CreateCommandPool();

	// helper functions
	bool IsDeviceSuitable(VkPhysicalDevice Device) const;
	std::vector<const char *> GetRequiredExtensions() const;
	bool CheckValidationLayerSupport() const;
	QueueFamilyIndices FindQueueFamilies(VkPhysicalDevice Device) const;
	void PopulateDebugMessengerCreateInfo(VkDebugUtilsMessengerCreateInfoEXT &CreateInfo);
	void CheckGlfwRequiredInstanceExtensions() const;
	bool CheckDeviceExtensionSupport(VkPhysicalDevice Device) const;
	SwapChainSupportDetails QuerySwapChainSupport(VkPhysicalDevice Device) const;
	void Cleanup();

	VkInstance Instance = VK_NULL_HANDLE;
	VkDebugUtilsMessengerEXT DebugMessenger = VK_NULL_HANDLE;
	VkPhysicalDevice PhysicalDevice = VK_NULL_HANDLE;
	BMWindow &Window;
	VkCommandPool CommandPool = VK_NULL_HANDLE;

	VkDevice Device_ = VK_NULL_HANDLE;
	VkSurfaceKHR Surface_ = VK_NULL_HANDLE;
	VkQueue GraphicsQueue_ = VK_NULL_HANDLE;
	VkQueue PresentQueue_ = VK_NULL_HANDLE;
	
	const std::vector<const char *> ValidationLayers = {"VK_LAYER_KHRONOS_validation"};
	const std::vector<const char *> DeviceExtensions = {VK_KHR_SWAPCHAIN_EXTENSION_NAME};
};

}  // namespace BloodMoon