#include "BMEngineDevice.h"

#include <cstring>
#include <iostream>
#include <set>
#include <unordered_set>

namespace BloodMoon {

// local callback functions
static VKAPI_ATTR VkBool32 VKAPI_CALL debugCallback(
	[[maybe_unused]] VkDebugUtilsMessageSeverityFlagBitsEXT MessageSeverity,
	[[maybe_unused]] VkDebugUtilsMessageTypeFlagsEXT MessageType,
		const VkDebugUtilsMessengerCallbackDataEXT *PCallbackData,
		[[maybe_unused]] void *PUserData) {
	std::cerr << "validation layer: " << PCallbackData->pMessage << std::endl;

	return VK_FALSE;
}

VkResult CreateDebugUtilsMessengerExt(
		const VkInstance Instance,
		const VkDebugUtilsMessengerCreateInfoEXT *PCreateInfo,
		const VkAllocationCallbacks *PAllocator,
		VkDebugUtilsMessengerEXT *PDebugMessenger) {
	const auto func = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(
			vkGetInstanceProcAddr(Instance, "vkCreateDebugUtilsMessengerEXT"));
	if (func != nullptr) {
		return func(Instance, PCreateInfo, PAllocator, PDebugMessenger);
	}
	
	return VK_ERROR_EXTENSION_NOT_PRESENT;
}

void DestroyDebugUtilsMessengerExt(
		const VkInstance Instance,
		const VkDebugUtilsMessengerEXT DebugMessenger,
		const VkAllocationCallbacks *PAllocator) {
	const auto func = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(
			vkGetInstanceProcAddr(Instance, "vkDestroyDebugUtilsMessengerEXT"));
	if (func != nullptr) {
		func(Instance, DebugMessenger, PAllocator);
	}
}

// class member functions
BMDevice::BMDevice(BMWindow &Window) : Window{Window} {
	try {
		CreateInstance();
		SetupDebugMessenger();
		CreateSurface();
		PickPhysicalDevice();
		CreateLogicalDevice();
		CreateCommandPool();
	}
	catch (...) {
		Cleanup();
		throw;
	}
}

BMDevice::~BMDevice() {
	Cleanup();
}

void BMDevice::Cleanup() {
	if (CommandPool != VK_NULL_HANDLE) {
		vkDestroyCommandPool(Device_, CommandPool, nullptr);
	}
	if (Device_ != VK_NULL_HANDLE) {
		vkDestroyDevice(Device_, nullptr);
	}
	if (EnableValidationLayers && DebugMessenger != VK_NULL_HANDLE) {
		DestroyDebugUtilsMessengerExt(Instance, DebugMessenger, nullptr);
	}
	if (Surface_ != VK_NULL_HANDLE) {
		vkDestroySurfaceKHR(Instance, Surface_, nullptr);
	}
	if (Instance != VK_NULL_HANDLE) {
		vkDestroyInstance(Instance, nullptr);
	}
}

void BMDevice::CreateInstance() {
	if (EnableValidationLayers && !CheckValidationLayerSupport()) {
		throw std::runtime_error("validation layers requested, but not available!");
	}

	VkApplicationInfo appInfo = {};
	appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
	appInfo.pApplicationName = "Blood Moon Game";
	appInfo.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
	appInfo.pEngineName = "Blood Moon";
	appInfo.engineVersion = VK_MAKE_VERSION(1, 0, 0);
	appInfo.apiVersion = VK_API_VERSION_1_4;

	VkInstanceCreateInfo createInfo = {};
	createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
	createInfo.pApplicationInfo = &appInfo;

	auto extensions = GetRequiredExtensions();
	createInfo.enabledExtensionCount = static_cast<uint32_t>(extensions.size());
	createInfo.ppEnabledExtensionNames = extensions.data();

	VkDebugUtilsMessengerCreateInfoEXT debugCreateInfo;
	if (EnableValidationLayers) {
		createInfo.enabledLayerCount = static_cast<uint32_t>(ValidationLayers.size());
		createInfo.ppEnabledLayerNames = ValidationLayers.data();

		PopulateDebugMessengerCreateInfo(debugCreateInfo);
		createInfo.pNext = &debugCreateInfo;
	} else {
		createInfo.enabledLayerCount = 0;
		createInfo.pNext = nullptr;
	}

	if (vkCreateInstance(&createInfo, nullptr, &Instance) != VK_SUCCESS) {
		throw std::runtime_error("failed to create instance!");
	}

	CheckGlfwRequiredInstanceExtensions();
}

void BMDevice::PickPhysicalDevice() {
	uint32_t deviceCount = 0;
	vkEnumeratePhysicalDevices(Instance, &deviceCount, nullptr);
	if (deviceCount == 0) {
		throw std::runtime_error("failed to find GPUs with Vulkan support!");
	}
	if (EnableValidationLayers) {
		std::cout << "Device count: " << deviceCount << std::endl;
	}
	std::vector<VkPhysicalDevice> devices(deviceCount);
	vkEnumeratePhysicalDevices(Instance, &deviceCount, devices.data());

	for (const auto &device : devices) {
		if (IsDeviceSuitable(device)) {
			PhysicalDevice = device;
			break;
		}
	}

	if (PhysicalDevice == VK_NULL_HANDLE) {
		throw std::runtime_error("failed to find a suitable GPU!");
	}

	vkGetPhysicalDeviceProperties(PhysicalDevice, &DeviceProperties);
	if (EnableValidationLayers) {
		std::cout << "physical device: " << DeviceProperties.deviceName << std::endl;
	}
}

void BMDevice::CreateLogicalDevice() {
	QueueFamilyIndices indices = FindQueueFamilies(PhysicalDevice);

	std::vector<VkDeviceQueueCreateInfo> queueCreateInfos;
	std::set<uint32_t> uniqueQueueFamilies = {indices.GraphicsFamily, indices.PresentFamily};

	float queuePriority = 1.0f;
	for (uint32_t queueFamily : uniqueQueueFamilies) {
		VkDeviceQueueCreateInfo queueCreateInfo = {};
		queueCreateInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
		queueCreateInfo.queueFamilyIndex = queueFamily;
		queueCreateInfo.queueCount = 1;
		queueCreateInfo.pQueuePriorities = &queuePriority;
		queueCreateInfos.push_back(queueCreateInfo);
	}

	VkPhysicalDeviceFeatures deviceFeatures = {};
	deviceFeatures.samplerAnisotropy = VK_TRUE;

	VkDeviceCreateInfo createInfo = {};
	createInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;

	createInfo.queueCreateInfoCount = static_cast<uint32_t>(queueCreateInfos.size());
	createInfo.pQueueCreateInfos = queueCreateInfos.data();

	createInfo.pEnabledFeatures = &deviceFeatures;
	createInfo.enabledExtensionCount = static_cast<uint32_t>(DeviceExtensions.size());
	createInfo.ppEnabledExtensionNames = DeviceExtensions.data();

	// Device-level validation layers are deprecated since Vulkan 1.0;
	// enabledLayerCount must be 0 per VUID-VkDeviceCreateInfo-enabledLayerCount-12384.
	// Validation is handled at the instance level only.
	createInfo.enabledLayerCount = 0;

	if (vkCreateDevice(PhysicalDevice, &createInfo, nullptr, &Device_) != VK_SUCCESS) {
		throw std::runtime_error("failed to create logical device!");
	}

	vkGetDeviceQueue(Device_, indices.GraphicsFamily, 0, &GraphicsQueue_);
	vkGetDeviceQueue(Device_, indices.PresentFamily, 0, &PresentQueue_);
}

void BMDevice::CreateCommandPool() {
	const QueueFamilyIndices queueFamilyIndices = FindPhysicalQueueFamilies();

	VkCommandPoolCreateInfo poolInfo = {};
	poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
	poolInfo.queueFamilyIndex = queueFamilyIndices.GraphicsFamily;
	poolInfo.flags =
			VK_COMMAND_POOL_CREATE_TRANSIENT_BIT | VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;

	if (vkCreateCommandPool(Device_, &poolInfo, nullptr, &CommandPool) != VK_SUCCESS) {
		throw std::runtime_error("failed to create command pool!");
	}
}

void BMDevice::CreateSurface() { Window.CreateWindowSurface(Instance, &Surface_); }

bool BMDevice::IsDeviceSuitable(VkPhysicalDevice Device) const
{
	QueueFamilyIndices indices = FindQueueFamilies(Device);

	bool extensionsSupported = CheckDeviceExtensionSupport(Device);

	bool swapChainAdequate = false;
	if (extensionsSupported) {
		SwapChainSupportDetails swapChainSupport = QuerySwapChainSupport(Device);
		swapChainAdequate = !swapChainSupport.Formats.empty() && !swapChainSupport.PresentModes.empty();
	}

	VkPhysicalDeviceFeatures supportedFeatures;
	vkGetPhysicalDeviceFeatures(Device, &supportedFeatures);

	return indices.IsComplete() && extensionsSupported && swapChainAdequate &&
				 supportedFeatures.samplerAnisotropy;
}

void BMDevice::PopulateDebugMessengerCreateInfo(
		VkDebugUtilsMessengerCreateInfoEXT &CreateInfo) {
	CreateInfo = {};
	CreateInfo.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
	CreateInfo.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
															 VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
	CreateInfo.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
													 VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
													 VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
	CreateInfo.pfnUserCallback = debugCallback;
	CreateInfo.pUserData = nullptr;  // Optional
}

void BMDevice::SetupDebugMessenger() {
	if (!EnableValidationLayers) return;
	VkDebugUtilsMessengerCreateInfoEXT createInfo;
	PopulateDebugMessengerCreateInfo(createInfo);
	if (CreateDebugUtilsMessengerExt(Instance, &createInfo, nullptr, &DebugMessenger) != VK_SUCCESS) {
		throw std::runtime_error("failed to set up debug messenger!");
	}
}

bool BMDevice::CheckValidationLayerSupport() const
{
	uint32_t layerCount;
	vkEnumerateInstanceLayerProperties(&layerCount, nullptr);

	std::vector<VkLayerProperties> availableLayers(layerCount);
	vkEnumerateInstanceLayerProperties(&layerCount, availableLayers.data());

	for (const char *layerName : ValidationLayers) {
		bool layerFound = false;

		for (const auto &layerProperties : availableLayers) {
			if (strcmp(layerName, layerProperties.layerName) == 0) {
				layerFound = true;
				break;
			}
		}

		if (!layerFound) {
			return false;
		}
	}

	return true;
}

std::vector<const char *> BMDevice::GetRequiredExtensions() const
{
	uint32_t glfwExtensionCount = 0;
	const char** glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);

	std::vector<const char *> extensions(glfwExtensions, glfwExtensions + glfwExtensionCount);

	if (EnableValidationLayers) {
		extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
	}

	return extensions;
}

void BMDevice::CheckGlfwRequiredInstanceExtensions() const
{
	uint32_t extensionCount = 0;
	vkEnumerateInstanceExtensionProperties(nullptr, &extensionCount, nullptr);
	std::vector<VkExtensionProperties> extensions(extensionCount);
	vkEnumerateInstanceExtensionProperties(nullptr, &extensionCount, extensions.data());

	std::unordered_set<std::string> available;
	for (const auto &extension : extensions) {
		available.insert(extension.extensionName);
	}

	const auto requiredExtensions = GetRequiredExtensions();
	for (const auto &required : requiredExtensions) {
		if (!available.contains(required)) {
			throw std::runtime_error("Missing required GLFW extension: " + std::string(required));
		}
	}
}

bool BMDevice::CheckDeviceExtensionSupport(const VkPhysicalDevice Device) const
{
	uint32_t extensionCount;
	vkEnumerateDeviceExtensionProperties(Device, nullptr, &extensionCount, nullptr);

	std::vector<VkExtensionProperties> availableExtensions(extensionCount);
	vkEnumerateDeviceExtensionProperties(
			Device,
			nullptr,
			&extensionCount,
			availableExtensions.data());

	std::set<std::string> requiredExtensions(DeviceExtensions.begin(), DeviceExtensions.end());

	for (const auto &extension : availableExtensions) {
		requiredExtensions.erase(extension.extensionName);
	}

	return requiredExtensions.empty();
}

QueueFamilyIndices BMDevice::FindQueueFamilies(const VkPhysicalDevice Device) const
{
	QueueFamilyIndices indices;

	uint32_t queueFamilyCount = 0;
	vkGetPhysicalDeviceQueueFamilyProperties(Device, &queueFamilyCount, nullptr);

	std::vector<VkQueueFamilyProperties> queueFamilies(queueFamilyCount);
	vkGetPhysicalDeviceQueueFamilyProperties(Device, &queueFamilyCount, queueFamilies.data());

	uint32_t i = 0;
	for (const auto &queueFamily : queueFamilies) {
		if (queueFamily.queueCount > 0 && queueFamily.queueFlags & VK_QUEUE_GRAPHICS_BIT) {
			indices.GraphicsFamily = i;
			indices.GraphicsFamilyHasValue = true;
		}
		VkBool32 presentSupport = false;
		vkGetPhysicalDeviceSurfaceSupportKHR(Device, i, Surface_, &presentSupport);
		if (queueFamily.queueCount > 0 && presentSupport) {
			indices.PresentFamily = i;
			indices.PresentFamilyHasValue = true;
		}
		if (indices.IsComplete()) {
			break;
		}

		i++;
	}

	return indices;
}

SwapChainSupportDetails BMDevice::QuerySwapChainSupport(const VkPhysicalDevice Device) const
{
	SwapChainSupportDetails details;
	vkGetPhysicalDeviceSurfaceCapabilitiesKHR(Device, Surface_, &details.Capabilities);

	uint32_t formatCount;
	vkGetPhysicalDeviceSurfaceFormatsKHR(Device, Surface_, &formatCount, nullptr);

	if (formatCount != 0) {
		details.Formats.resize(formatCount);
		vkGetPhysicalDeviceSurfaceFormatsKHR(Device, Surface_, &formatCount, details.Formats.data());
	}

	uint32_t presentModeCount;
	vkGetPhysicalDeviceSurfacePresentModesKHR(Device, Surface_, &presentModeCount, nullptr);

	if (presentModeCount != 0) {
		details.PresentModes.resize(presentModeCount);
		vkGetPhysicalDeviceSurfacePresentModesKHR(
				Device,
				Surface_,
				&presentModeCount,
				details.PresentModes.data());
	}
	return details;
}

VkFormat BMDevice::FindSupportedFormat(
		const std::vector<VkFormat> &Candidates, const VkImageTiling Tiling, const VkFormatFeatureFlags Features) const
{
	for (const VkFormat format : Candidates) {
		VkFormatProperties props;
		vkGetPhysicalDeviceFormatProperties(PhysicalDevice, format, &props);

		if (Tiling == VK_IMAGE_TILING_LINEAR && (props.linearTilingFeatures & Features) == Features) {
			return format;
		}
		
		if (Tiling == VK_IMAGE_TILING_OPTIMAL && (props.optimalTilingFeatures & Features) == Features) {
			return format;
		}
	}
	throw std::runtime_error("failed to find supported format!");
}

uint32_t BMDevice::FindMemoryType(const uint32_t TypeFilter, const VkMemoryPropertyFlags Properties) const
{
	VkPhysicalDeviceMemoryProperties memProperties;
	vkGetPhysicalDeviceMemoryProperties(PhysicalDevice, &memProperties);
	for (uint32_t i = 0; i < memProperties.memoryTypeCount; i++) {
		if ((TypeFilter & (1 << i)) &&
				(memProperties.memoryTypes[i].propertyFlags & Properties) == Properties) {
			return i;
		}
	}

	throw std::runtime_error("failed to find suitable memory type!");
}

void BMDevice::CreateBuffer(
		const VkDeviceSize Size,
		const VkBufferUsageFlags Usage,
		const VkMemoryPropertyFlags Properties,
		VkBuffer &Buffer,
		VkDeviceMemory &BufferMemory) const
{
	VkBufferCreateInfo bufferInfo{};
	bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
	bufferInfo.size = Size;
	bufferInfo.usage = Usage;
	bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

	if (vkCreateBuffer(Device_, &bufferInfo, nullptr, &Buffer) != VK_SUCCESS) {
		throw std::runtime_error("failed to create vertex buffer!");
	}

	VkMemoryRequirements memRequirements;
	vkGetBufferMemoryRequirements(Device_, Buffer, &memRequirements);

	VkMemoryAllocateInfo allocInfo{};
	allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
	allocInfo.allocationSize = memRequirements.size;
	allocInfo.memoryTypeIndex = FindMemoryType(memRequirements.memoryTypeBits, Properties);

	if (vkAllocateMemory(Device_, &allocInfo, nullptr, &BufferMemory) != VK_SUCCESS) {
		vkDestroyBuffer(Device_, Buffer, nullptr);
		Buffer = VK_NULL_HANDLE;
		throw std::runtime_error("failed to allocate vertex buffer memory!");
	}

	vkBindBufferMemory(Device_, Buffer, BufferMemory, 0);
}

VkCommandBuffer BMDevice::BeginSingleTimeCommands() const
{
	VkCommandBufferAllocateInfo allocInfo{};
	allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
	allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
	allocInfo.commandPool = CommandPool;
	allocInfo.commandBufferCount = 1;

	VkCommandBuffer commandBuffer;
	if (vkAllocateCommandBuffers(Device_, &allocInfo, &commandBuffer) != VK_SUCCESS) {
		throw std::runtime_error("failed to allocate single-time command buffer!");
	}

	VkCommandBufferBeginInfo beginInfo{};
	beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
	beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;

	if (vkBeginCommandBuffer(commandBuffer, &beginInfo) != VK_SUCCESS) {
		vkFreeCommandBuffers(Device_, CommandPool, 1, &commandBuffer);
		throw std::runtime_error("failed to begin single-time command buffer!");
	}
	return commandBuffer;
}

void BMDevice::EndSingleTimeCommands(const VkCommandBuffer CommandBuffer) const
{
	if (vkEndCommandBuffer(CommandBuffer) != VK_SUCCESS) {
		vkFreeCommandBuffers(Device_, CommandPool, 1, &CommandBuffer);
		throw std::runtime_error("failed to end single-time command buffer!");
	}

	VkSubmitInfo submitInfo{};
	submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
	submitInfo.commandBufferCount = 1;
	submitInfo.pCommandBuffers = &CommandBuffer;

	if (vkQueueSubmit(GraphicsQueue_, 1, &submitInfo, VK_NULL_HANDLE) != VK_SUCCESS) {
		vkFreeCommandBuffers(Device_, CommandPool, 1, &CommandBuffer);
		throw std::runtime_error("failed to submit single-time command buffer!");
	}
	vkQueueWaitIdle(GraphicsQueue_);

	vkFreeCommandBuffers(Device_, CommandPool, 1, &CommandBuffer);
}

void BMDevice::CopyBuffer(const VkBuffer SrcBuffer, const VkBuffer DstBuffer, const VkDeviceSize Size) const
{
	const VkCommandBuffer commandBuffer = BeginSingleTimeCommands();

	VkBufferCopy copyRegion;
	copyRegion.srcOffset = 0;  // Optional
	copyRegion.dstOffset = 0;  // Optional
	copyRegion.size = Size;
	vkCmdCopyBuffer(commandBuffer, SrcBuffer, DstBuffer, 1, &copyRegion);

	EndSingleTimeCommands(commandBuffer);
}

void BMDevice::CopyBufferToImage(
		const VkBuffer Buffer, const VkImage Image, const uint32_t Width, const uint32_t Height, const uint32_t LayerCount) const
{
	const VkCommandBuffer commandBuffer = BeginSingleTimeCommands();

	VkBufferImageCopy region;
	region.bufferOffset = 0;
	region.bufferRowLength = 0;
	region.bufferImageHeight = 0;

	region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
	region.imageSubresource.mipLevel = 0;
	region.imageSubresource.baseArrayLayer = 0;
	region.imageSubresource.layerCount = LayerCount;

	region.imageOffset = {.x = 0, .y = 0, .z = 0};
	region.imageExtent = {.width = Width, .height = Height, .depth = 1};

	vkCmdCopyBufferToImage(
			commandBuffer,
			Buffer,
			Image,
			VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
			1,
			&region);
	EndSingleTimeCommands(commandBuffer);
}

void BMDevice::CreateImageWithInfo(
		const VkImageCreateInfo &ImageInfo,
		const VkMemoryPropertyFlags Properties,
		VkImage &Image,
		VkDeviceMemory &ImageMemory) const
{
	if (vkCreateImage(Device_, &ImageInfo, nullptr, &Image) != VK_SUCCESS) {
		throw std::runtime_error("failed to create image!");
	}

	VkMemoryRequirements memRequirements;
	vkGetImageMemoryRequirements(Device_, Image, &memRequirements);

	VkMemoryAllocateInfo allocInfo{};
	allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
	allocInfo.allocationSize = memRequirements.size;
	allocInfo.memoryTypeIndex = FindMemoryType(memRequirements.memoryTypeBits, Properties);

	if (vkAllocateMemory(Device_, &allocInfo, nullptr, &ImageMemory) != VK_SUCCESS) {
		vkDestroyImage(Device_, Image, nullptr);
		Image = VK_NULL_HANDLE;
		throw std::runtime_error("failed to allocate image memory!");
	}

	if (vkBindImageMemory(Device_, Image, ImageMemory, 0) != VK_SUCCESS) {
		vkFreeMemory(Device_, ImageMemory, nullptr);
		ImageMemory = VK_NULL_HANDLE;
		vkDestroyImage(Device_, Image, nullptr);
		Image = VK_NULL_HANDLE;
		throw std::runtime_error("failed to bind image memory!");
	}
}

}  // namespace BloodMoon