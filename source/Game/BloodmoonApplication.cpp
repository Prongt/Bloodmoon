
#define GLFW_INCLUDE_VULKAN
#include "GLFW/glfw3.h"

#include "BloodmoonApplication.h"

constexpr uint32_t WINDOW_WIDTH = 1280;
constexpr uint32_t WINDOW_HEIGHT = 720;
constexpr std::string APPNAME = "Bloodmoon Engine";


void BloodmoonApplication::Run()
{
	InitWindow();
	InitVulkan();
	MainLoop();
	Cleanup();
}

void BloodmoonApplication::InitWindow()
{
	glfwInit();
	glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
	glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
	
	mWindow = glfwCreateWindow(WINDOW_WIDTH, WINDOW_HEIGHT, APPNAME.c_str(), nullptr, nullptr);
}

void BloodmoonApplication::InitVulkan()
{
	CreateInstance();
}

void BloodmoonApplication::CreateInstance() 
{
	constexpr vk::ApplicationInfo AppInfo{
		.pApplicationName = APPNAME.c_str(),
		.applicationVersion = VK_MAKE_VERSION(1, 0, 0),
		.pEngineName = APPNAME.c_str(),
		.engineVersion = VK_MAKE_VERSION(1, 0, 0),
		.apiVersion = vk::ApiVersion14
	};
	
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

	const vk::InstanceCreateInfo InstanceCreateInfo{
		.flags = vk::InstanceCreateFlagBits::eEnumeratePortabilityKHR,
		.pApplicationInfo = &AppInfo,
		.enabledExtensionCount = GlfwExtensionCount,
		.ppEnabledExtensionNames = GlfwExtensions
	};
	
	mInstance = vk::raii::Instance(mContext, InstanceCreateInfo);

	const std::vector<vk::ExtensionProperties> Extensions = mContext.enumerateInstanceExtensionProperties();
	std::cout << "Available extensions:\n";

	for (const auto& Extension : Extensions) {
		std::cout << '\t' << Extension.extensionName << '\n';
	}
	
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
