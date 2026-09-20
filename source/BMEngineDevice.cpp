#include "BMEngineDevice.h"

#include <iostream>
#include <set>
#include <unordered_set>

namespace BloodMoon {

// local callback functions
static VKAPI_ATTR vk::Bool32 VKAPI_CALL DebugCallback(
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

	constexpr vk::ApplicationInfo AppInfo{
		.pApplicationName = "Blood Moon Game",
		.applicationVersion = VK_MAKE_VERSION(1, 0, 0),
		.pEngineName = "Blood Moon",
		.engineVersion = VK_MAKE_VERSION(1, 0, 0),
		.apiVersion = vk::ApiVersion14,
	};

	std::vector<const char*> Extensions = GetRequiredExtensions();

	vk::InstanceCreateInfo CreateInfo{
		.pApplicationInfo = &AppInfo,
		.enabledExtensionCount = static_cast<uint32_t>(Extensions.size()),
		.ppEnabledExtensionNames = Extensions.data(),
	};

	vk::DebugUtilsMessengerCreateInfoEXT DebugCreateInfo;
	if (EnableValidationLayers) {
		CreateInfo.enabledLayerCount = static_cast<uint32_t>(ValidationLayers.size());
		CreateInfo.ppEnabledLayerNames = ValidationLayers.data();

		PopulateDebugMessengerCreateInfo(DebugCreateInfo);
		CreateInfo.pNext = &DebugCreateInfo;
	} else {
		CreateInfo.enabledLayerCount = 0;
		CreateInfo.pNext = nullptr;
	}

	Instance = vk::raii::Instance(Context, CreateInfo);

	CheckGlfwRequiredInstanceExtensions();
}

void BMDevice::PickPhysicalDevice() {
	const auto Devices = Instance.enumeratePhysicalDevices();
	if (Devices.empty()) {
		throw std::runtime_error("failed to find GPUs with Vulkan support!");
	}
	if (EnableValidationLayers) {
		std::cout << "Device count: " << Devices.size() << std::endl;
	}

	for (auto &Device : Devices) {
		if (IsDeviceSuitable(Device)) {
			PhysicalDevice = Device;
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
	QueueFamilyIndices Indices = FindQueueFamilies(PhysicalDevice);

	std::vector<vk::DeviceQueueCreateInfo> QueueCreateInfos;
	std::set<uint32_t> UniqueQueueFamilies = {Indices.GraphicsFamily, Indices.PresentFamily};

	float QueuePriority = 1.0f;
	for (uint32_t QueueFamily : UniqueQueueFamilies) {
		vk::DeviceQueueCreateInfo QueueCreateInfo{
			.queueFamilyIndex = QueueFamily,
			.queueCount = 1,
			.pQueuePriorities = &QueuePriority,
		};
		QueueCreateInfos.push_back(QueueCreateInfo);
	}

	vk::PhysicalDeviceFeatures DeviceFeatures{};
	DeviceFeatures.samplerAnisotropy = VK_TRUE;

	vk::DeviceCreateInfo CreateInfo{
		.queueCreateInfoCount = static_cast<uint32_t>(QueueCreateInfos.size()),
		.pQueueCreateInfos = QueueCreateInfos.data(),
		.enabledExtensionCount = static_cast<uint32_t>(DeviceExtensions.size()),
		.ppEnabledExtensionNames = DeviceExtensions.data(),
		.pEnabledFeatures = &DeviceFeatures,
	};

	Device_ = vk::raii::Device(PhysicalDevice, CreateInfo);

	GraphicsQueue_ = vk::raii::Queue(Device_, Indices.GraphicsFamily, 0);
	PresentQueue_ = vk::raii::Queue(Device_, Indices.PresentFamily, 0);
}

void BMDevice::CreateCommandPool() {
	const QueueFamilyIndices QueueFamilyIndices = FindPhysicalQueueFamilies();

	const vk::CommandPoolCreateInfo PoolInfo{
		.flags = vk::CommandPoolCreateFlagBits::eTransient | vk::CommandPoolCreateFlagBits::eResetCommandBuffer,
		.queueFamilyIndex = QueueFamilyIndices.GraphicsFamily,
	};

	CommandPool = vk::raii::CommandPool(Device_, PoolInfo);
}

void BMDevice::CreateSurface() {
	VkSurfaceKHR RawSurface = VK_NULL_HANDLE;
	const VkInstance RawInstance = *Instance;
	Window.CreateWindowSurface(RawInstance, &RawSurface);
	Surface_ = vk::raii::SurfaceKHR(Instance, RawSurface);
}

bool BMDevice::IsDeviceSuitable(vk::raii::PhysicalDevice const &Device) const
{
	QueueFamilyIndices Indices = FindQueueFamilies(Device);

	bool ExtensionsSupported = CheckDeviceExtensionSupport(Device);

	bool SwapChainAdequate = false;
	if (ExtensionsSupported) {
		SwapChainSupportDetails SwapChainSupport = QuerySwapChainSupport(Device);
		SwapChainAdequate = !SwapChainSupport.Formats.empty() && !SwapChainSupport.PresentModes.empty();
	}

	vk::PhysicalDeviceFeatures SupportedFeatures = Device.getFeatures();

	return Indices.IsComplete() && ExtensionsSupported && SwapChainAdequate &&
				 SupportedFeatures.samplerAnisotropy;
}

void BMDevice::PopulateDebugMessengerCreateInfo(
		vk::DebugUtilsMessengerCreateInfoEXT &CreateInfo) {
	CreateInfo = vk::DebugUtilsMessengerCreateInfoEXT{
		.messageSeverity = vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning |
		                   vk::DebugUtilsMessageSeverityFlagBitsEXT::eError,
		.messageType = vk::DebugUtilsMessageTypeFlagBitsEXT::eGeneral |
		               vk::DebugUtilsMessageTypeFlagBitsEXT::eValidation |
		               vk::DebugUtilsMessageTypeFlagBitsEXT::ePerformance,
		.pfnUserCallback = DebugCallback,
		.pUserData = nullptr,
	};
}

void BMDevice::SetupDebugMessenger() {
	if (!EnableValidationLayers) return;
	vk::DebugUtilsMessengerCreateInfoEXT CreateInfo;
	PopulateDebugMessengerCreateInfo(CreateInfo);
	DebugMessenger = Instance.createDebugUtilsMessengerEXT(CreateInfo);
}

bool BMDevice::CheckValidationLayerSupport() const
{
	const auto AvailableLayers = Context.enumerateInstanceLayerProperties();

	for (const char *LayerName : ValidationLayers) {
		bool LayerFound = false;

		for (const auto &LayerProperties : AvailableLayers) {
			if (strcmp(LayerName, LayerProperties.layerName) == 0) {
				LayerFound = true;
				break;
			}
		}

		if (!LayerFound) {
			return false;
		}
	}

	return true;
}

std::vector<const char *> BMDevice::GetRequiredExtensions() const
{
	uint32_t GlfwExtensionCount = 0;
	const char** GlfwExtensions = glfwGetRequiredInstanceExtensions(&GlfwExtensionCount);
	if (GlfwExtensions == nullptr)
	{
		throw std::runtime_error("failed to get required GLFW instance extensions — Vulkan not available");
	}

	std::vector<const char *> Extensions(GlfwExtensions, GlfwExtensions + GlfwExtensionCount);

	if (EnableValidationLayers) {
		Extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
	}

	return Extensions;
}

void BMDevice::CheckGlfwRequiredInstanceExtensions() const
{
	const auto Extensions = Context.enumerateInstanceExtensionProperties();

	std::unordered_set<std::string> Available;
	for (const auto &Extension : Extensions) {
		Available.insert(Extension.extensionName);
	}

	const auto RequiredExtensions = GetRequiredExtensions();
	for (const auto &Required : RequiredExtensions) {
		if (!Available.contains(Required)) {
			throw std::runtime_error("Missing required GLFW extension: " + std::string(Required));
		}
	}
}

bool BMDevice::CheckDeviceExtensionSupport(vk::raii::PhysicalDevice const &Device) const
{
	const auto AvailableExtensions = Device.enumerateDeviceExtensionProperties();

	std::set<std::string> RequiredExtensions(DeviceExtensions.begin(), DeviceExtensions.end());

	for (const auto &Extension : AvailableExtensions) {
		RequiredExtensions.erase(Extension.extensionName);
	}

	return RequiredExtensions.empty();
}

QueueFamilyIndices BMDevice::FindQueueFamilies(vk::raii::PhysicalDevice const &Device) const
{
	QueueFamilyIndices Indices;

	const auto QueueFamilies = Device.getQueueFamilyProperties();

	uint32_t I = 0;
	for (const auto &QueueFamily : QueueFamilies) {
		if (QueueFamily.queueCount > 0 && QueueFamily.queueFlags & vk::QueueFlagBits::eGraphics) {
			Indices.GraphicsFamily = I;
			Indices.GraphicsFamilyHasValue = true;
		}
		const vk::Bool32 PresentSupport = Device.getSurfaceSupportKHR(I, *Surface_);
		if (QueueFamily.queueCount > 0 && PresentSupport) {
			Indices.PresentFamily = I;
			Indices.PresentFamilyHasValue = true;
		}
		if (Indices.IsComplete()) {
			break;
		}

		I++;
	}

	return Indices;
}

SwapChainSupportDetails BMDevice::QuerySwapChainSupport(vk::raii::PhysicalDevice const &Device) const
{
	SwapChainSupportDetails Details;
	Details.Capabilities = Device.getSurfaceCapabilitiesKHR(*Surface_);
	Details.Formats = Device.getSurfaceFormatsKHR(*Surface_);
	Details.PresentModes = Device.getSurfacePresentModesKHR(*Surface_);
	return Details;
}

vk::Format BMDevice::FindSupportedFormat(
		const std::vector<vk::Format> &Candidates, const vk::ImageTiling Tiling, const vk::FormatFeatureFlags Features) const
{
	for (const vk::Format Format : Candidates) {
		vk::FormatProperties Props = PhysicalDevice.getFormatProperties(Format);

		if (Tiling == vk::ImageTiling::eLinear && (Props.linearTilingFeatures & Features) == Features) {
			return Format;
		}

		if (Tiling == vk::ImageTiling::eOptimal && (Props.optimalTilingFeatures & Features) == Features) {
			return Format;
		}
	}
	throw std::runtime_error("failed to find supported format!");
}

uint32_t BMDevice::FindMemoryType(const uint32_t TypeFilter, const vk::MemoryPropertyFlags Properties) const
{
	const vk::PhysicalDeviceMemoryProperties MemProperties = PhysicalDevice.getMemoryProperties();
	for (uint32_t I = 0; I < MemProperties.memoryTypeCount; I++) {
		if ((TypeFilter & (1U << I)) &&
				(MemProperties.memoryTypes[I].propertyFlags & Properties) == Properties) {
			return I;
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
	const vk::BufferCreateInfo BufferInfo{
		.size = Size,
		.usage = Usage,
		.sharingMode = vk::SharingMode::eExclusive,
	};

	Buffer = Device_.createBuffer(BufferInfo);

	const vk::MemoryRequirements MemRequirements = Buffer.getMemoryRequirements();

	const vk::MemoryAllocateInfo AllocInfo{
		.allocationSize = MemRequirements.size,
		.memoryTypeIndex = FindMemoryType(MemRequirements.memoryTypeBits, Properties),
	};

	BufferMemory = Device_.allocateMemory(AllocInfo);

	Buffer.bindMemory(*BufferMemory, 0);
}

vk::raii::CommandBuffer BMDevice::BeginSingleTimeCommands() const
{
	const vk::CommandBufferAllocateInfo AllocInfo{
		.commandPool = *CommandPool,
		.level = vk::CommandBufferLevel::ePrimary,
		.commandBufferCount = 1,
	};

	vk::raii::CommandBuffer CommandBuffer = std::move(Device_.allocateCommandBuffers(AllocInfo).front());

	constexpr vk::CommandBufferBeginInfo BeginInfo{
		.flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit,
	};

	CommandBuffer.begin(BeginInfo);
	return CommandBuffer;
}

void BMDevice::EndSingleTimeCommands(const vk::raii::CommandBuffer &CommandBuffer) const
{
	CommandBuffer.end();

	const vk::SubmitInfo SubmitInfo{
		.commandBufferCount = 1,
		.pCommandBuffers = &*CommandBuffer,
	};

	GraphicsQueue_.submit(SubmitInfo, nullptr);
	GraphicsQueue_.waitIdle();
}

void BMDevice::CopyBuffer(const vk::Buffer SrcBuffer, const vk::Buffer DstBuffer, const vk::DeviceSize Size) const
{
	const vk::raii::CommandBuffer CommandBuffer = BeginSingleTimeCommands();

	const vk::BufferCopy CopyRegion{
		.srcOffset = 0,
		.dstOffset = 0,
		.size = Size,
	};
	CommandBuffer.copyBuffer(SrcBuffer, DstBuffer, CopyRegion);

	EndSingleTimeCommands(CommandBuffer);
}

void BMDevice::CopyBufferToImage(
		const vk::Buffer Buffer, const vk::Image Image, const uint32_t Width, const uint32_t Height, const uint32_t LayerCount) const
{
	const vk::raii::CommandBuffer CommandBuffer = BeginSingleTimeCommands();

	const vk::BufferImageCopy Region{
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

	CommandBuffer.copyBufferToImage(Buffer, Image, vk::ImageLayout::eTransferDstOptimal, Region);

	EndSingleTimeCommands(CommandBuffer);
}

void BMDevice::CreateImageWithInfo(
		const vk::ImageCreateInfo &ImageInfo,
		const vk::MemoryPropertyFlags Properties,
		vk::raii::Image &Image,
		vk::raii::DeviceMemory &ImageMemory) const
{
	Image = Device_.createImage(ImageInfo);

	const vk::MemoryRequirements MemRequirements = Image.getMemoryRequirements();

	const vk::MemoryAllocateInfo AllocInfo{
		.allocationSize = MemRequirements.size,
		.memoryTypeIndex = FindMemoryType(MemRequirements.memoryTypeBits, Properties),
	};

	ImageMemory = Device_.allocateMemory(AllocInfo);

	Image.bindMemory(*ImageMemory, 0);
}

}  // namespace BloodMoon
