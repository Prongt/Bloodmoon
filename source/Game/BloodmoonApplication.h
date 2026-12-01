#pragma once
#include <exception>
#include <iostream>
#include <ostream>

#include <vulkan/vulkan_raii.hpp>

class BloodmoonApplication
{
    public:
    void Run();
    
private:
    void MainLoop();
    void Cleanup() const;
    
    // GLFW
    void InitWindow();
    
    void InitVulkan();
    std::vector<char const*> GetRequiredInstanceExtensions() const;
    std::vector<const char*> GetRequiredInstanceLayers() const;
    void CreateInstance();
    void SetupDebugMessenger();
    void CreateSurface();
    void PickPhysicalDevice();
    void CreateLogicalDevice();
    void CreateSwapChain();
    void CreateSwapChainImageViews();
    
    vk::SurfaceFormatKHR ChooseSwapSurfaceFormat(const std::vector<vk::SurfaceFormatKHR>& AvailableFormats);
    vk::PresentModeKHR ChooseSwapPresentMode(std::vector<vk::PresentModeKHR> const& AvailablePresentModes);
    vk::Extent2D ChooseSwapExtent(const vk::SurfaceCapabilitiesKHR& Capabilities);
    uint32_t ChooseSwapMinImageCount(const vk::SurfaceCapabilitiesKHR& SurfaceCapabilities);

    GLFWwindow* mWindow = nullptr;
    
    vk::raii::Context mContext;
    vk::raii::Instance mInstance = nullptr;
    vk::raii::DebugUtilsMessengerEXT mDebugMessenger = nullptr;
    vk::raii::SurfaceKHR mSurface = nullptr;
    vk::raii::PhysicalDevice mPhysicalDevice = nullptr;
    vk::raii::Device mDevice = nullptr;
    vk::raii::Queue mGraphicsQueue = nullptr;
    vk::Extent2D mSwapChainExtent;
    vk::SurfaceFormatKHR mSwapChainSurfaceFormat;
    vk::raii::SwapchainKHR mSwapChain = nullptr;
    std::vector<vk::Image> mSwapChainImages;
    std::vector<vk::raii::ImageView> mSwapChainImageViews;
};

// ReSharper disable once CppNonInlineFunctionDefinitionInHeaderFile
int main() 
{
    try
    {
        BloodmoonApplication App;
        App.Run();
    }
    catch (std::exception& e)
    {
        std::cerr << e.what() << std::endl;
        return EXIT_FAILURE;
    }
    
    return EXIT_SUCCESS;
}
