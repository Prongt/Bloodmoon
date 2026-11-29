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
    
    void MainLoop();
    void Cleanup() const;

    GLFWwindow* mWindow = nullptr;
    
    vk::raii::Context mContext;
    vk::raii::Instance mInstance = nullptr;
    vk::raii::DebugUtilsMessengerEXT mDebugMessenger = nullptr;
    vk::raii::SurfaceKHR mSurface = nullptr;
    vk::raii::PhysicalDevice mPhysicalDevice = nullptr;
    vk::raii::Device mDevice = nullptr;
    vk::raii::Queue mGraphicsQueue = nullptr;
    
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
