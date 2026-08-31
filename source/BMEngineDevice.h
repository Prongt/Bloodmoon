#pragma once

#include "BMWindow.h"

// std lib headers
#include <string>
#include <vector>

namespace BloodMoon {

struct SwapChainSupportDetails {
  VkSurfaceCapabilitiesKHR capabilities;
  std::vector<VkSurfaceFormatKHR> formats;
  std::vector<VkPresentModeKHR> presentModes;
};

struct QueueFamilyIndices {
  uint32_t graphicsFamily;
  uint32_t presentFamily;
  bool graphicsFamilyHasValue = false;
  bool presentFamilyHasValue = false;
  bool isComplete() { return graphicsFamilyHasValue && presentFamilyHasValue; }
};

class MyEngineDevice {
 public:
#ifdef NDEBUG
  const bool enableValidationLayers = false;
#else
  const bool enableValidationLayers = true;
#endif

  MyEngineDevice(BMWindow &Window);
  ~MyEngineDevice();

  // Not copyable or movable
  MyEngineDevice(const MyEngineDevice &) = delete;
  void operator=(const MyEngineDevice &) = delete;
  MyEngineDevice(MyEngineDevice &&) = delete;
  MyEngineDevice &operator=(MyEngineDevice &&) = delete;

  VkCommandPool getCommandPool() { return commandPool; }
  VkDevice device() { return device_; }
  VkSurfaceKHR surface() { return surface_; }
  VkQueue graphicsQueue() { return graphicsQueue_; }
  VkQueue presentQueue() { return presentQueue_; }

  SwapChainSupportDetails getSwapChainSupport() { return QuerySwapChainSupport(physicalDevice); }
  uint32_t FindMemoryType(uint32_t TypeFilter, VkMemoryPropertyFlags Properties) const;
  QueueFamilyIndices findPhysicalQueueFamilies() { return FindQueueFamilies(physicalDevice); }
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
  void setupDebugMessenger();
  void CreateSurface();
  void PickPhysicalDevice();
  void CreateLogicalDevice();
  void CreateCommandPool();

  // helper functions
  bool IsDeviceSuitable(VkPhysicalDevice Device) const;
  std::vector<const char *> GetRequiredExtensions() const;
  bool CheckValidationLayerSupport() const;
  QueueFamilyIndices FindQueueFamilies(VkPhysicalDevice Device) const;
  void populateDebugMessengerCreateInfo(VkDebugUtilsMessengerCreateInfoEXT &CreateInfo);
  void HasGflwRequiredInstanceExtensions() const;
  bool CheckDeviceExtensionSupport(VkPhysicalDevice Device) const;
  SwapChainSupportDetails QuerySwapChainSupport(VkPhysicalDevice Device) const;

  VkInstance instance;
  VkDebugUtilsMessengerEXT debugMessenger;
  VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
  BMWindow &window;
  VkCommandPool commandPool;

  VkDevice device_;
  VkSurfaceKHR surface_;
  VkQueue graphicsQueue_;
  VkQueue presentQueue_;

  const std::vector<const char *> validationLayers = {"VK_LAYER_KHRONOS_validation"};
  const std::vector<const char *> deviceExtensions = {VK_KHR_SWAPCHAIN_EXTENSION_NAME};
};

}  // namespace lve