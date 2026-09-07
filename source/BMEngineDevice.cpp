#include "BMEngineDevice.h"

#include <cstring>
#include <iostream>
#include <set>
#include <unordered_set>

namespace BloodMoon {

// local callback functions
static VKAPI_ATTR vk::Bool32 VKAPI_CALL debugCallback(
	[[maybe_unused]] vk::DebugUtilsMessageSeverityFlagBitsEXT MessageSeverity,
	[[maybe_unused]] vk::DebugUtilsMessageTypeFlagsEXT MessageType,
		const vk::DebugUtilsMessengerCallbackDataEXT *PCallbackData,
		[[maybe_unused]] void *PUserData) {
	std::cerr << "validation layer: " << PCallbackData->pMessage << std::endl;

	return vk::False;
}

// class member functions
BMDevice::BMDevice(BMWindow &Window) : Window{Window} {
	CreateInstance();
	SetupDebugMessenger();
	CreateSurface();
	PickPhysicalDevice();
	CreateLogicalDevice();
	CreateCommandPool();
}

void BMDevice::CreateInstance() {
	if (EnableValidationLayers && !CheckValidationLayerSupport()) {
		throw std::runtime_error("validation layers requested, but not available!");
	}

	constexpr vk::ApplicationInfo appInfo{
		.pApplicationName = "Blood Moon Game",
		.applicationVersion = VK_MAKE_VERSION(1, 0, 0),
		.pEngineName = "Blood Moon",
		.engineVersion = VK_MAKE_VERSION(1, 0, 0),
		.apiVersion = vk::ApiVersion14,
	};

	auto extensions = GetRequiredExtensions();

	vk::InstanceCreateInfo createInfo{
		.pApplicationInfo = &appInfo,
		.enabledExtensionCount = static_cast<uint32_t>(extensions.size()),
		.ppEnabledExtensionNames = extensions.data(),
	};

	vk::DebugUtilsMessengerCreateInfoEXT debugCreateInfo;
	if (EnableValidationLayers) {
		createInfo.enabledLayerCount = static_cast<uint32_t>(ValidationLayers.size());
		createInfo.ppEnabledLayerNames = ValidationLayers.data();

		PopulateDebugMessengerCreateInfo(debugCreateInfo);
		createInfo.pNext = &debugCreateInfo;
	} else {
		createInfo.enabledLayerCount = 0;
		createInfo.pNext = nullptr;
	}

	Instance = vk::raii::Instance(Context, createInfo);

	CheckGlfwRequiredInstanceExtensions();
}

void BMDevice::PickPhysicalDevice() {
	auto devices = Instance.enumeratePhysicalDevices();
	if (devices.empty()) {
		throw std::runtime_error("failed to find GPUs with Vulkan support!");
	}
	if (EnableValidationLayers) {
		std::cout << "Device count: " << devices.size() << std::endl;
	}

	for (auto &device : devices) {
		if (IsDeviceSuitable(device)) {
			PhysicalDevice = device;
			break;
		}
	}

	if (PhysicalDevice == nullptr) {
		throw std::runtime_error("failed to find a suitable GPU!");
	}

	DeviceProperties = PhysicalDevice.getProperties();
	if (EnableValidationLayers) {
		std::cout << "physical device: " << DeviceProperties.deviceName << std::endl;
	}
}

void BMDevice::CreateLogicalDevice() {
	QueueFamilyIndices indices = FindQueueFamilies(PhysicalDevice);

	std::vector<vk::DeviceQueueCreateInfo> queueCreateInfos;
	std::set<uint32_t> uniqueQueueFamilies = {indices.GraphicsFamily, indices.PresentFamily};

	float queuePriority = 1.0f;
	for (uint32_t queueFamily : uniqueQueueFamilies) {
		vk::DeviceQueueCreateInfo queueCreateInfo{
			.queueFamilyIndex = queueFamily,
			.queueCount = 1,
			.pQueuePriorities = &queuePriority,
		};
		queueCreateInfos.push_back(queueCreateInfo);
	}

	vk::PhysicalDeviceFeatures deviceFeatures{};
	deviceFeatures.samplerAnisotropy = VK_TRUE;

	vk::DeviceCreateInfo createInfo{
		.queueCreateInfoCount = static_cast<uint32_t>(queueCreateInfos.size()),
		.pQueueCreateInfos = queueCreateInfos.data(),
		.enabledExtensionCount = static_cast<uint32_t>(DeviceExtensions.size()),
		.ppEnabledExtensionNames = DeviceExtensions.data(),
		.pEnabledFeatures = &deviceFeatures,
	};

	Device_ = vk::raii::Device(PhysicalDevice, createInfo);

	GraphicsQueue_ = vk::raii::Queue(Device_, indices.GraphicsFamily, 0);
	PresentQueue_ = vk::raii::Queue(Device_, indices.PresentFamily, 0);
}

void BMDevice::CreateCommandPool() {
	const QueueFamilyIndices queueFamilyIndices = FindPhysicalQueueFamilies();

	vk::CommandPoolCreateInfo poolInfo{
		.flags = vk::CommandPoolCreateFlagBits::eTransient | vk::CommandPoolCreateFlagBits::eResetCommandBuffer,
		.queueFamilyIndex = queueFamilyIndices.GraphicsFamily,
	};

	CommandPool = vk::raii::CommandPool(Device_, poolInfo);
}

void BMDevice::CreateSurface() {
	VkSurfaceKHR rawSurface = VK_NULL_HANDLE;
	VkInstance rawInstance = *Instance;
	Window.CreateWindowSurface(rawInstance, &rawSurface);
	Surface_ = vk::raii::SurfaceKHR(Instance, rawSurface);
}

bool BMDevice::IsDeviceSuitable(vk::raii::PhysicalDevice const &Device) const
{
	QueueFamilyIndices indices = FindQueueFamilies(Device);

	bool extensionsSupported = CheckDeviceExtensionSupport(Device);

	bool swapChainAdequate = false;
	if (extensionsSupported) {
		SwapChainSupportDetails swapChainSupport = QuerySwapChainSupport(Device);
		swapChainAdequate = !swapChainSupport.Formats.empty() && !swapChainSupport.PresentModes.empty();
	}

	vk::PhysicalDeviceFeatures supportedFeatures = Device.getFeatures();

	return indices.IsComplete() && extensionsSupported && swapChainAdequate &&
				 supportedFeatures.samplerAnisotropy;
}

void BMDevice::PopulateDebugMessengerCreateInfo(
		vk::DebugUtilsMessengerCreateInfoEXT &CreateInfo) {
	CreateInfo = vk::DebugUtilsMessengerCreateInfoEXT{
		.messageSeverity = vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning |
		                   vk::DebugUtilsMessageSeverityFlagBitsEXT::eError,
		.messageType = vk::DebugUtilsMessageTypeFlagBitsEXT::eGeneral |
		               vk::DebugUtilsMessageTypeFlagBitsEXT::eValidation |
		               vk::DebugUtilsMessageTypeFlagBitsEXT::ePerformance,
		.pfnUserCallback = debugCallback,
		.pUserData = nullptr,
	};
}

void BMDevice::SetupDebugMessenger() {
	if (!EnableValidationLayers) return;
	vk::DebugUtilsMessengerCreateInfoEXT createInfo;
	PopulateDebugMessengerCreateInfo(createInfo);
	DebugMessenger = Instance.createDebugUtilsMessengerEXT(createInfo);
}

bool BMDevice::CheckValidationLayerSupport() const
{
	auto availableLayers = Context.enumerateInstanceLayerProperties();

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
	auto extensions = Context.enumerateInstanceExtensionProperties();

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

bool BMDevice::CheckDeviceExtensionSupport(vk::raii::PhysicalDevice const &Device) const
{
	auto availableExtensions = Device.enumerateDeviceExtensionProperties();

	std::set<std::string> requiredExtensions(DeviceExtensions.begin(), DeviceExtensions.end());

	for (const auto &extension : availableExtensions) {
		requiredExtensions.erase(extension.extensionName);
	}

	return requiredExtensions.empty();
}

QueueFamilyIndices BMDevice::FindQueueFamilies(vk::raii::PhysicalDevice const &Device) const
{
	QueueFamilyIndices indices;

	auto queueFamilies = Device.getQueueFamilyProperties();

	uint32_t i = 0;
	for (const auto &queueFamily : queueFamilies) {
		if (queueFamily.queueCount > 0 && queueFamily.queueFlags & vk::QueueFlagBits::eGraphics) {
			indices.GraphicsFamily = i;
			indices.GraphicsFamilyHasValue = true;
		}
		vk::Bool32 presentSupport = Device.getSurfaceSupportKHR(i, *Surface_);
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

SwapChainSupportDetails BMDevice::QuerySwapChainSupport(vk::raii::PhysicalDevice const &Device) const
{
	SwapChainSupportDetails details;
	details.Capabilities = Device.getSurfaceCapabilitiesKHR(*Surface_);
	details.Formats = Device.getSurfaceFormatsKHR(*Surface_);
	details.PresentModes = Device.getSurfacePresentModesKHR(*Surface_);
	return details;
}

vk::Format BMDevice::FindSupportedFormat(
		const std::vector<vk::Format> &Candidates, const vk::ImageTiling Tiling, const vk::FormatFeatureFlags Features) const
{
	for (const vk::Format format : Candidates) {
		vk::FormatProperties props = PhysicalDevice.getFormatProperties(format);

		if (Tiling == vk::ImageTiling::eLinear && (props.linearTilingFeatures & Features) == Features) {
			return format;
		}

		if (Tiling == vk::ImageTiling::eOptimal && (props.optimalTilingFeatures & Features) == Features) {
			return format;
		}
	}
	throw std::runtime_error("failed to find supported format!");
}

uint32_t BMDevice::FindMemoryType(const uint32_t TypeFilter, const vk::MemoryPropertyFlags Properties) const
{
	vk::PhysicalDeviceMemoryProperties memProperties = PhysicalDevice.getMemoryProperties();
	for (uint32_t i = 0; i < memProperties.memoryTypeCount; i++) {
		if ((TypeFilter & (1U << i)) &&
				(memProperties.memoryTypes[i].propertyFlags & Properties) == Properties) {
			return i;
		}
	}

	throw std::runtime_error("failed to find suitable memory type!");
}

void BMDevice::CreateBuffer(
		const vk::DeviceSize Size,
		const vk::BufferUsageFlags Usage,
		const vk::MemoryPropertyFlags Properties,
		vk::raii::Buffer &Buffer,
		vk::raii::DeviceMemory &BufferMemory) const
{
	vk::BufferCreateInfo bufferInfo{
		.size = Size,
		.usage = Usage,
		.sharingMode = vk::SharingMode::eExclusive,
	};

	Buffer = Device_.createBuffer(bufferInfo);

	vk::MemoryRequirements memRequirements = Buffer.getMemoryRequirements();

	vk::MemoryAllocateInfo allocInfo{
		.allocationSize = memRequirements.size,
		.memoryTypeIndex = FindMemoryType(memRequirements.memoryTypeBits, Properties),
	};

	BufferMemory = Device_.allocateMemory(allocInfo);

	Buffer.bindMemory(*BufferMemory, 0);
}

vk::raii::CommandBuffer BMDevice::BeginSingleTimeCommands() const
{
	vk::CommandBufferAllocateInfo allocInfo{
		.commandPool = *CommandPool,
		.level = vk::CommandBufferLevel::ePrimary,
		.commandBufferCount = 1,
	};

	vk::raii::CommandBuffer commandBuffer = std::move(Device_.allocateCommandBuffers(allocInfo).front());

	vk::CommandBufferBeginInfo beginInfo{
		.flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit,
	};

	commandBuffer.begin(beginInfo);
	return commandBuffer;
}

void BMDevice::EndSingleTimeCommands(vk::raii::CommandBuffer &CommandBuffer) const
{
	CommandBuffer.end();

	vk::SubmitInfo submitInfo{
		.commandBufferCount = 1,
		.pCommandBuffers = &*CommandBuffer,
	};

	GraphicsQueue_.submit(submitInfo, nullptr);
	GraphicsQueue_.waitIdle();
}

void BMDevice::CopyBuffer(const vk::Buffer SrcBuffer, const vk::Buffer DstBuffer, const vk::DeviceSize Size) const
{
	vk::raii::CommandBuffer commandBuffer = BeginSingleTimeCommands();

	vk::BufferCopy copyRegion{
		.srcOffset = 0,
		.dstOffset = 0,
		.size = Size,
	};
	commandBuffer.copyBuffer(SrcBuffer, DstBuffer, copyRegion);

	EndSingleTimeCommands(commandBuffer);
}

void BMDevice::CopyBufferToImage(
		const vk::Buffer Buffer, const vk::Image Image, const uint32_t Width, const uint32_t Height, const uint32_t LayerCount) const
{
	vk::raii::CommandBuffer commandBuffer = BeginSingleTimeCommands();

	vk::BufferImageCopy region{
		.bufferOffset = 0,
		.bufferRowLength = 0,
		.bufferImageHeight = 0,
		.imageSubresource = vk::ImageSubresourceLayers{
			.aspectMask = vk::ImageAspectFlagBits::eColor,
			.mipLevel = 0,
			.baseArrayLayer = 0,
			.layerCount = LayerCount,
		},
		.imageOffset = vk::Offset3D{0, 0, 0},
		.imageExtent = vk::Extent3D{Width, Height, 1},
	};

	commandBuffer.copyBufferToImage(Buffer, Image, vk::ImageLayout::eTransferDstOptimal, region);

	EndSingleTimeCommands(commandBuffer);
}

void BMDevice::CreateImageWithInfo(
		const vk::ImageCreateInfo &ImageInfo,
		const vk::MemoryPropertyFlags Properties,
		vk::raii::Image &Image,
		vk::raii::DeviceMemory &ImageMemory) const
{
	Image = Device_.createImage(ImageInfo);

	vk::MemoryRequirements memRequirements = Image.getMemoryRequirements();

	vk::MemoryAllocateInfo allocInfo{
		.allocationSize = memRequirements.size,
		.memoryTypeIndex = FindMemoryType(memRequirements.memoryTypeBits, Properties),
	};

	ImageMemory = Device_.allocateMemory(allocInfo);

	Image.bindMemory(*ImageMemory, 0);
}

}  // namespace BloodMoon
