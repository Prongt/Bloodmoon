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
    void CreateInstance();
    
    void MainLoop();
    void Cleanup() const;
    
    class GLFWwindow* mWindow = nullptr;
    
    vk::raii::Context mContext;
    vk::raii::Instance mInstance = nullptr;
    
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
