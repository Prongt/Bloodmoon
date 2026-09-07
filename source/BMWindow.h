#pragma once

#define GLFW_INCLUDE_VULKAN
#include <string>
#include <GLFW/glfw3.h>
#include <vulkan/vulkan_raii.hpp>

namespace BloodMoon
{
class BMWindow
{
public:
    BMWindow(const uint32_t Width, const uint32_t Height, const std::string& Title);
    ~BMWindow();
	void CreateWindowSurface(VkInstance Instance, VkSurfaceKHR* Surface);

    // Prevent copies of the Window since we only ever want a single instance
    BMWindow(const BMWindow&) = delete;
    BMWindow& operator=(const BMWindow&) = delete;
    BMWindow(BMWindow&&) = delete;
    BMWindow& operator=(BMWindow&&) = delete;
    
    bool ShouldClose() const;
    VkExtent2D GetExtent() const {return {WindowWidth, WindowHeight};};

private:
    void InitWindow();
    
    const uint32_t WindowWidth = 1280;
    const uint32_t WindowHeight = 720;
    
    std::string WindowTitle;
    
    GLFWwindow* Window = nullptr;
};
}
