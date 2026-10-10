#pragma once

#include "BMPCH.h"
#include "BMWindow.h"

namespace BloodMoon {

struct SwapChainSupportDetails {
	vk::SurfaceCapabilitiesKHR Capabilities;
	std::vector<vk::SurfaceFormatKHR> Formats;
	std::vector<vk::PresentModeKHR> PresentModes;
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
	vk::raii::Instance const &GetInstance() const { return Instance; }
	vk::raii::PhysicalDevice GetPhysicalDevice() const { return PhysicalDevice; }
	vk::raii::SurfaceKHR const &Surface() const { return Surface_; }
	vk::raii::Queue const &Queue() const { return Queue_; }
	uint32_t GetQueueFamily() const { return QueueIndex; }

	SwapChainSupportDetails GetSwapChainSupport() const { return QuerySwapChainSupport(PhysicalDevice); }
	uint32_t FindMemoryType(uint32_t TypeFilter, vk::MemoryPropertyFlags Properties) const;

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
	uint32_t FindQueueFamilies(vk::raii::PhysicalDevice const &Device) const;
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
	uint32_t QueueIndex = ~0u;
	vk::raii::Queue Queue_ = nullptr;

	const std::vector<const char *> ValidationLayers = {"VK_LAYER_KHRONOS_validation"};
	const std::vector<const char *> DeviceExtensions = {VK_KHR_SWAPCHAIN_EXTENSION_NAME};
};

}  // namespace BloodMoon
