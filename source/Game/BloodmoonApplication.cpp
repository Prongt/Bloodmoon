
#define GLFW_INCLUDE_VULKAN
#include "GLFW/glfw3.h"

#include "BloodmoonApplication.h"

#include <map>

constexpr uint32_t WINDOW_WIDTH = 1280;
constexpr uint32_t WINDOW_HEIGHT = 720;
constexpr std::string ENGINE_NAME = "Bloodmoon Engine";

#ifdef NDEBUG
constexpr bool ENABLE_VALIDATION_LAYERS = false;
#else
constexpr bool ENABLE_VALIDATION_LAYERS = true;
#endif


void BloodmoonApplication::Run()
{
	InitWindow();
	InitVulkan();
	MainLoop();
	Cleanup();
}

void BloodmoonApplication::MainLoop()
{
	while (!glfwWindowShouldClose(mWindow))
	{
		glfwPollEvents();
	}
}

void BloodmoonApplication::Cleanup() const
{
	glfwDestroyWindow(mWindow);
	glfwTerminate();
}

void BloodmoonApplication::InitWindow()
{
	glfwInit();
	glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
	glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
	
	mWindow = glfwCreateWindow(WINDOW_WIDTH, WINDOW_HEIGHT, ENGINE_NAME.c_str(), nullptr, nullptr);
}

void BloodmoonApplication::InitVulkan()
{
	CreateInstance();
	SetupDebugMessenger();
	CreateSurface();
	PickPhysicalDevice();
	CreateLogicalDevice();
	CreateSwapChain();
	CreateSwapChainImageViews();
}

std::vector<const char*> BloodmoonApplication::GetRequiredInstanceExtensions() const
{
	uint32_t GlfwExtensionCount = 0;
	auto GlfwExtensions = glfwGetRequiredInstanceExtensions(&GlfwExtensionCount);

	// Check if the required GLFW extensions are supported by the Vulkan implementation.
	auto ExtensionProperties = mContext.enumerateInstanceExtensionProperties();
	for (uint32_t I = 0; I < GlfwExtensionCount; ++I)
	{
		if (std::ranges::none_of(ExtensionProperties,
								 [glfwExtension = GlfwExtensions[I]](auto const& ExtensionProperty)
								 { return strcmp(ExtensionProperty.extensionName, glfwExtension) == 0; }))
		{
			throw std::runtime_error("Required GLFW extension not supported: " + std::string(GlfwExtensions[I]));
		}
	}

	std::vector Extensions(GlfwExtensions, GlfwExtensions + GlfwExtensionCount);
	if (ENABLE_VALIDATION_LAYERS)
	{
		Extensions.push_back(vk::EXTDebugUtilsExtensionName);
	}
	
	Extensions.push_back(vk::KHRPortabilityEnumerationExtensionName);

	return Extensions;
}

std::vector<const char*> BloodmoonApplication::GetRequiredInstanceLayers() const
{
	const std::vector<char const*> ValidationLayers = {
		"VK_LAYER_KHRONOS_validation"
	};
	
	std::vector<char const*> RequiredLayers;
	if (ENABLE_VALIDATION_LAYERS)
	{
		RequiredLayers.assign(ValidationLayers.begin(), ValidationLayers.end());
	}
	
	auto LayerProperties = mContext.enumerateInstanceLayerProperties();
	const auto UnsupportedLayerIt = std::ranges::find_if(RequiredLayers,
	                                                     [&LayerProperties](auto const &RequiredLayer) {
		                                                     return std::ranges::none_of(LayerProperties,
		                                                                                 [RequiredLayer](auto const &LayerProperty) { return strcmp(LayerProperty.layerName, RequiredLayer) == 0; });
	                                                     });
	
	if (UnsupportedLayerIt != RequiredLayers.end())
	{
		throw std::runtime_error("Required layer not supported: " + std::string(*UnsupportedLayerIt));
	}
	
	return RequiredLayers;
}

static VKAPI_ATTR vk::Bool32 VKAPI_CALL DebugCallback(const vk::DebugUtilsMessageSeverityFlagBitsEXT Severity,
													  const vk::DebugUtilsMessageTypeFlagsEXT Type,
													  const vk::DebugUtilsMessengerCallbackDataEXT* CallbackData,
													  [[maybe_unused]] void* UserData)
{
	if (Severity == vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning ||
	  Severity == vk::DebugUtilsMessageSeverityFlagBitsEXT::eError) {
		std::cerr << "validation layer: type " << to_string(Type) << " msg: " << CallbackData->pMessage << std::endl;
	  }

	return vk::False;
}

void BloodmoonApplication::CreateInstance() 
{
	constexpr vk::ApplicationInfo AppInfo{
		.pApplicationName = ENGINE_NAME.c_str(),
		.applicationVersion = VK_MAKE_VERSION(1, 0, 0),
		.pEngineName = ENGINE_NAME.c_str(),
		.engineVersion = VK_MAKE_VERSION(1, 0, 0),
		.apiVersion = vk::ApiVersion14
	};

	std::vector<char const*> RequiredExtensions = GetRequiredInstanceExtensions();
	std::vector<char const*> RequiredLayers = GetRequiredInstanceLayers();

	const vk::InstanceCreateInfo InstanceCreateInfo{
		.flags = vk::InstanceCreateFlagBits::eEnumeratePortabilityKHR,
		.pApplicationInfo = &AppInfo,
		.enabledLayerCount = static_cast<uint32_t>(RequiredLayers.size()),
		.ppEnabledLayerNames = RequiredLayers.data(),
		.enabledExtensionCount = static_cast<uint32_t>(RequiredExtensions.size()),
		.ppEnabledExtensionNames = RequiredExtensions.data()
	};
	
	mInstance = vk::raii::Instance(mContext, InstanceCreateInfo);

	const std::vector<vk::ExtensionProperties> Extensions = mContext.enumerateInstanceExtensionProperties();
	std::cout << "Available extensions:\n";

	for (const auto& Extension : Extensions) {
		std::cout << '\t' << Extension.extensionName << '\n';
	}

	const std::vector<vk::LayerProperties> Layers = mContext.enumerateInstanceLayerProperties();
	std::cout << "Available layers:\n";
	for (const auto& Layer : Layers)
	{
		std::cout << '\t' << Layer.layerName << '\n';
	}
}
void BloodmoonApplication::SetupDebugMessenger()
{
	if constexpr (!ENABLE_VALIDATION_LAYERS)
	{
		return;
	}

	constexpr vk::DebugUtilsMessageSeverityFlagsEXT SeverityFlags(
		vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning |
		vk::DebugUtilsMessageSeverityFlagBitsEXT::eError);
	
	constexpr vk::DebugUtilsMessageTypeFlagsEXT MessageTypeFlags(
				vk::DebugUtilsMessageTypeFlagBitsEXT::eGeneral | 
				vk::DebugUtilsMessageTypeFlagBitsEXT::ePerformance | 
				vk::DebugUtilsMessageTypeFlagBitsEXT::eValidation);

	constexpr vk::DebugUtilsMessengerCreateInfoEXT DebugUtilsMessengerCreateInfoExt{
		.messageSeverity = SeverityFlags,
		.messageType     = MessageTypeFlags,
		.pfnUserCallback = &DebugCallback
	};
	
	mDebugMessenger = mInstance.createDebugUtilsMessengerEXT( DebugUtilsMessengerCreateInfoExt );
}
void BloodmoonApplication::CreateSurface()
{
	VkSurfaceKHR Surface;
	if (glfwCreateWindowSurface(*mInstance, mWindow, nullptr, &Surface) != VK_SUCCESS) {
		throw std::runtime_error("failed to create window surface!");
	}
	mSurface = vk::raii::SurfaceKHR(mInstance, Surface);
}

void BloodmoonApplication::PickPhysicalDevice()
{
	const auto PhysicalDevices = mInstance.enumeratePhysicalDevices();
	if (PhysicalDevices.empty())
	{
		throw std::runtime_error("No physical devices found");
	}
	
	std::multimap<uint32_t, vk::raii::PhysicalDevice> DeviceRankings;
	
	for (const vk::raii::PhysicalDevice& Device : PhysicalDevices)
	{
		const vk::PhysicalDeviceProperties Properties = Device.getProperties();
		const bool SupportsVulkan = Device.getProperties().apiVersion >= vk::ApiVersion14;
		if (!SupportsVulkan)
		{
			continue;
		}

		const std::vector<vk::QueueFamilyProperties> QueueFamilies = Device.getQueueFamilyProperties();
		const bool SupportsGraphics =
			std::ranges::any_of(QueueFamilies, [](auto const &Qfp) { return !!(Qfp.queueFlags & vk::QueueFlagBits::eGraphics); });
		if (!SupportsGraphics)
		{
			continue;
		}
		
		std::vector<const char*> RequiredDeviceExtension = {vk::KHRSwapchainExtensionName};

		const std::vector<vk::ExtensionProperties> AvailableExtensions = Device.enumerateDeviceExtensionProperties();
		const bool SupportsAllRequiredExtensions =
		  std::ranges::all_of( RequiredDeviceExtension,
							   [&AvailableExtensions]( auto const & RequiredExtension )
							   {
								   return std::ranges::any_of( AvailableExtensions,
															   [RequiredExtension]( auto const & AvailableDeviceExtension )
															   { return strcmp( AvailableDeviceExtension.extensionName, RequiredExtension ) == 0; } );
							   } );
		
		if (!SupportsAllRequiredExtensions)
		{
			continue;
		}
		
		uint32_t Score = 0;
		const vk::PhysicalDeviceFeatures Features = Device.getFeatures();
		if (!Features.geometryShader)
		{
			// Geometry Shaders are not supported by metal
			// See https://community.khronos.org/t/macos-moltenvk-basic-physical-device-features-and-geometryshader/7488
			Score += 1;
		}
		
		auto Features2  = Device.getFeatures2<
			vk::PhysicalDeviceFeatures2,
			vk::PhysicalDeviceVulkan11Features,
			vk::PhysicalDeviceVulkan13Features,
			vk::PhysicalDeviceVulkan14Features,
			vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT>();
		
		
		bool SupportsRequiredFeatures = Features2.get<vk::PhysicalDeviceVulkan11Features>().shaderDrawParameters &&
										Features2.get<vk::PhysicalDeviceVulkan13Features>().dynamicRendering &&
										Features2.get<vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT>().extendedDynamicState;
		
		if (!SupportsRequiredFeatures)
		{
			continue;
		}
		
		if (Properties.deviceType == vk::PhysicalDeviceType::eDiscreteGpu) {
			Score += 1000;
		}
		
		Score += Properties.limits.maxImageDimension2D;
		DeviceRankings.insert(std::make_pair(Score, Device));
	}
	
	if (DeviceRankings.empty() || DeviceRankings.rbegin()->first <= 0)
	{
		throw std::runtime_error("Failed to find a suitable physical device");
	}
	
	mPhysicalDevice = DeviceRankings.rbegin()->second;
}

void BloodmoonApplication::CreateLogicalDevice()
{
	const std::vector<vk::QueueFamilyProperties> QueueFamilyProperties = mPhysicalDevice.getQueueFamilyProperties();
	uint32_t GraphicsQueueIndex = UINT32_MAX;
	for (uint32_t QfpIndex = 0; QfpIndex < QueueFamilyProperties.size(); QfpIndex++)
	{
		if (QueueFamilyProperties[QfpIndex].queueFlags & vk::QueueFlagBits::eGraphics &&
			mPhysicalDevice.getSurfaceSupportKHR(QfpIndex, *mSurface))
		{
			// Found a queue family that supports both graphics and present
			GraphicsQueueIndex = QfpIndex;
			break;
		}
	}
	
	if (GraphicsQueueIndex == UINT32_MAX)
	{
		throw std::runtime_error("Could not find a queue for graphics and present -> terminating");
	}
	
	// Create a chain of feature structures
	vk::StructureChain<vk::PhysicalDeviceFeatures2,
					   vk::PhysicalDeviceVulkan11Features,
					   vk::PhysicalDeviceVulkan13Features,
					   vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT>
		FeatureChain = {
		{},                                    // vk::PhysicalDeviceFeatures2 (empty for now)
		{.shaderDrawParameters = true},        // Enable shader draw parameters from Vulkan 1.1
		{.dynamicRendering = true},            // Enable dynamic rendering from Vulkan 1.3
		{.extendedDynamicState = true}         // Enable extended dynamic state from the extension
		};
	
	std::vector<const char*> RequiredDeviceExtension = 
	{
		vk::KHRSwapchainExtensionName
	};
	
	constexpr float QueuePriority = 0.5f;
	vk::DeviceQueueCreateInfo DeviceQueueCreateInfo {
		.queueFamilyIndex = GraphicsQueueIndex,
		.queueCount = 1,
		.pQueuePriorities = &QueuePriority
	};
	
	vk::DeviceCreateInfo DeviceCreateInfo {
		.pNext = &FeatureChain.get<vk::PhysicalDeviceFeatures2>(),
		.queueCreateInfoCount = 1,
		.pQueueCreateInfos = &DeviceQueueCreateInfo,
		.enabledExtensionCount = static_cast<uint32_t>(RequiredDeviceExtension.size()),
		.ppEnabledExtensionNames = RequiredDeviceExtension.data(),
	};
	
	mDevice = vk::raii::Device(mPhysicalDevice, DeviceCreateInfo);
	
	mGraphicsQueue = vk::raii::Queue(mDevice, GraphicsQueueIndex, 0);
}

void BloodmoonApplication::CreateSwapChain()
{
	const vk::SurfaceCapabilitiesKHR SurfaceCapabilities = mPhysicalDevice.getSurfaceCapabilitiesKHR(mSurface);
	mSwapChainExtent = ChooseSwapExtent(SurfaceCapabilities);
	const uint32_t MinImageCount = ChooseSwapMinImageCount(SurfaceCapabilities);

	const std::vector<vk::SurfaceFormatKHR> AvailableFormats = mPhysicalDevice.getSurfaceFormatsKHR(mSurface);
	mSwapChainSurfaceFormat = ChooseSwapSurfaceFormat(AvailableFormats);

	const std::vector<vk::PresentModeKHR> AvailablePresentModes = mPhysicalDevice.getSurfacePresentModesKHR(mSurface);
	
	vk::SwapchainCreateInfoKHR SwapChainCreateInfo{
		.surface          = mSurface,
        .minImageCount    = MinImageCount,
        .imageFormat      = mSwapChainSurfaceFormat.format,
        .imageColorSpace  = mSwapChainSurfaceFormat.colorSpace,
        .imageExtent      = mSwapChainExtent,
        .imageArrayLayers = 1,
        .imageUsage       = vk::ImageUsageFlagBits::eColorAttachment,
        .imageSharingMode = vk::SharingMode::eExclusive,
        .preTransform     = SurfaceCapabilities.currentTransform,
        .compositeAlpha   = vk::CompositeAlphaFlagBitsKHR::eOpaque,
        .presentMode      = ChooseSwapPresentMode(AvailablePresentModes),
        .clipped          = true
	};
	
	SwapChainCreateInfo.oldSwapchain = nullptr;
	
	mSwapChain = vk::raii::SwapchainKHR(mDevice, SwapChainCreateInfo);
	mSwapChainImages = mSwapChain.getImages();
}
void BloodmoonApplication::CreateSwapChainImageViews()
{
	vk::ImageViewCreateInfo ImageViewCreateInfo{
		.viewType = vk::ImageViewType::e2D,
		.format = mSwapChainSurfaceFormat.format,
		.subresourceRange = {
			.aspectMask = vk::ImageAspectFlagBits::eColor,
			.levelCount = 1, 
			.layerCount = 1
		}
	}; 
	
	for (const vk::Image& Image : mSwapChainImages)
	{
		ImageViewCreateInfo.image = Image;
		mSwapChainImageViews.emplace_back(mDevice, ImageViewCreateInfo);
	}
}

vk::SurfaceFormatKHR BloodmoonApplication::ChooseSwapSurfaceFormat(const std::vector<vk::SurfaceFormatKHR>& AvailableFormats)
{
	const auto FormatIt = std::ranges::find_if(
		AvailableFormats,
		[](const auto &Format) { return Format.format == vk::Format::eB8G8R8A8Srgb && Format.colorSpace == vk::ColorSpaceKHR::eSrgbNonlinear; });
	return FormatIt != AvailableFormats.end() ? *FormatIt : AvailableFormats[0];
}

vk::PresentModeKHR BloodmoonApplication::ChooseSwapPresentMode(std::vector<vk::PresentModeKHR> const &AvailablePresentModes)
{
	assert(std::ranges::any_of(AvailablePresentModes, [](auto presentMode) { return presentMode == vk::PresentModeKHR::eFifo; }));
	return std::ranges::any_of(AvailablePresentModes,
							   [](const vk::PresentModeKHR Value) { return vk::PresentModeKHR::eMailbox == Value; }) ?
			   vk::PresentModeKHR::eMailbox :
			   vk::PresentModeKHR::eFifo;
}

vk::Extent2D BloodmoonApplication::ChooseSwapExtent(const vk::SurfaceCapabilitiesKHR& Capabilities)
{
	// currentExtent is only set to the special "undefined" value described above
	// when the window manager lets us choose the extent ourselves; any other value
	// means the surface already dictates a fixed extent that we must use as-is.
	if (Capabilities.currentExtent.width != std::numeric_limits<uint32_t>::max())
	{
		return Capabilities.currentExtent;
	}
	
	int PixelWidth, PixelHeight;
	glfwGetFramebufferSize(mWindow, &PixelWidth, &PixelHeight);

	return {
		.width = std::clamp<uint32_t>((uint32_t)PixelWidth, Capabilities.minImageExtent.width, Capabilities.maxImageExtent.width),
		.height = std::clamp<uint32_t>((uint32_t)PixelHeight, Capabilities.minImageExtent.height, Capabilities.maxImageExtent.height)
	};
}

uint32_t BloodmoonApplication::ChooseSwapMinImageCount(const vk::SurfaceCapabilitiesKHR& SurfaceCapabilities)
{
	uint32_t MinImageCount = std::max(3u, SurfaceCapabilities.minImageCount);
	if (0 < SurfaceCapabilities.maxImageCount && SurfaceCapabilities.maxImageCount < MinImageCount)
	{
		MinImageCount = SurfaceCapabilities.maxImageCount;
	}
	return MinImageCount;
}