#include "Renderer/BMDevice.h"

#include <set>
#include <unordered_set>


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

	for (const vk::raii::PhysicalDevice& CurrentDevice : Devices) {
		if (IsDeviceSuitable(CurrentDevice)) {
			PhysicalDevice = CurrentDevice;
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
	QueueIndex = FindQueueFamilies(PhysicalDevice);
	if (QueueIndex == ~0u) {
		throw std::runtime_error("failed to find a queue family that supports graphics and present!");
	}

	// Enable the features required by the tutorial: dynamic rendering and
	// synchronization2 (Vulkan 1.3), shaderDrawParameters (Vulkan 1.1), and
	// extended dynamic state (promoted to core in Vulkan 1.3).
	vk::StructureChain<vk::PhysicalDeviceFeatures2,
	                   vk::PhysicalDeviceVulkan11Features,
	                   vk::PhysicalDeviceVulkan13Features,
	                   vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT>
		FeatureChain = {
			{.features = {.samplerAnisotropy = true}},                                                    // vk::PhysicalDeviceFeatures2
			{.shaderDrawParameters = true},                        // vk::PhysicalDeviceVulkan11Features
			{.synchronization2 = true, .dynamicRendering = true},  // vk::PhysicalDeviceVulkan13Features
			{.extendedDynamicState = true}                         // vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT
	};

	float QueuePriority = 0.5f;
	const vk::DeviceQueueCreateInfo QueueCreateInfo{
		.queueFamilyIndex = QueueIndex,
		.queueCount = 1,
		.pQueuePriorities = &QueuePriority,
	};

	const vk::DeviceCreateInfo CreateInfo{
		.pNext = &FeatureChain.get<vk::PhysicalDeviceFeatures2>(),
		.queueCreateInfoCount = 1,
		.pQueueCreateInfos = &QueueCreateInfo,
		.enabledExtensionCount = static_cast<uint32_t>(DeviceExtensions.size()),
		.ppEnabledExtensionNames = DeviceExtensions.data(),
	};

	Device = vk::raii::Device(PhysicalDevice, CreateInfo);

	Queue = vk::raii::Queue(Device, QueueIndex, 0);
}

void BMDevice::CreateCommandPool() {
	const vk::CommandPoolCreateInfo PoolInfo{
		.flags = vk::CommandPoolCreateFlagBits::eResetCommandBuffer,
		.queueFamilyIndex = QueueIndex,
	};

	CommandPool = vk::raii::CommandPool(Device, PoolInfo);
}

void BMDevice::CreateSurface() {
	VkSurfaceKHR RawSurface = VK_NULL_HANDLE;
	const VkInstance RawInstance = *Instance;
	Window.CreateWindowSurface(RawInstance, &RawSurface);
	Surface = vk::raii::SurfaceKHR(Instance, RawSurface);
}

bool BMDevice::IsDeviceSuitable(vk::raii::PhysicalDevice const &CurrentDevice) const
{
	// The device must support at least the Vulkan 1.3 API.
	const bool SupportsVulkan13 = CurrentDevice.getProperties().apiVersion >= VK_API_VERSION_1_3;

	// A single queue family must support both graphics and presentation.
	const bool SupportsGraphicsAndPresent = FindQueueFamilies(CurrentDevice) != ~0u;

	const bool ExtensionsSupported = CheckDeviceExtensionSupport(CurrentDevice);

	// The features used by the tutorial must be supported.
	const auto Features = CurrentDevice.getFeatures2<vk::PhysicalDeviceFeatures2,
	                                          vk::PhysicalDeviceVulkan11Features,
	                                          vk::PhysicalDeviceVulkan13Features,
	                                          vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT>();
	const bool SupportsRequiredFeatures =
		Features.get<vk::PhysicalDeviceFeatures2>().features.samplerAnisotropy &&
		Features.get<vk::PhysicalDeviceVulkan11Features>().shaderDrawParameters &&
		Features.get<vk::PhysicalDeviceVulkan13Features>().synchronization2 &&
		Features.get<vk::PhysicalDeviceVulkan13Features>().dynamicRendering &&
		Features.get<vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT>().extendedDynamicState;

	return SupportsVulkan13 && SupportsGraphicsAndPresent && ExtensionsSupported && SupportsRequiredFeatures;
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

bool BMDevice::CheckDeviceExtensionSupport(vk::raii::PhysicalDevice const &CurrentDevice) const
{
	const auto AvailableExtensions = CurrentDevice.enumerateDeviceExtensionProperties();

	std::set<std::string> RequiredExtensions(DeviceExtensions.begin(), DeviceExtensions.end());

	for (const auto &Extension : AvailableExtensions) {
		RequiredExtensions.erase(Extension.extensionName);
	}

	return RequiredExtensions.empty();
}

uint32_t BMDevice::FindQueueFamilies(vk::raii::PhysicalDevice const &CurrentDevice) const
{
	const auto QueueFamilies = CurrentDevice.getQueueFamilyProperties();

	uint32_t I = 0;
	for (const auto &QueueFamily : QueueFamilies) {
		if ((QueueFamily.queueFlags & vk::QueueFlagBits::eGraphics) &&
			CurrentDevice.getSurfaceSupportKHR(I, *Surface))
		{
			return I;
		}

		I++;
	}

	return ~0u;
}

SwapChainSupportDetails BMDevice::QuerySwapChainSupport(vk::raii::PhysicalDevice const &CurrentDevice) const
{
	SwapChainSupportDetails Details;
	Details.Capabilities = CurrentDevice.getSurfaceCapabilitiesKHR(*Surface);
	Details.Formats = CurrentDevice.getSurfaceFormatsKHR(*Surface);
	Details.PresentModes = CurrentDevice.getSurfacePresentModesKHR(*Surface);
	return Details;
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

	Buffer = Device.createBuffer(BufferInfo);

	const vk::MemoryRequirements MemRequirements = Buffer.getMemoryRequirements();

	const vk::MemoryAllocateInfo AllocInfo{
		.allocationSize = MemRequirements.size,
		.memoryTypeIndex = FindMemoryType(MemRequirements.memoryTypeBits, Properties),
	};

	BufferMemory = Device.allocateMemory(AllocInfo);

	Buffer.bindMemory(*BufferMemory, 0);
}

vk::raii::CommandBuffer BMDevice::BeginSingleTimeCommands() const
{
	const vk::CommandBufferAllocateInfo AllocInfo{
		.commandPool = *CommandPool,
		.level = vk::CommandBufferLevel::ePrimary,
		.commandBufferCount = 1,
	};

	vk::raii::CommandBuffer CommandBuffer = std::move(Device.allocateCommandBuffers(AllocInfo).front());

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

	Queue.submit(SubmitInfo, nullptr);
	Queue.waitIdle();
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

