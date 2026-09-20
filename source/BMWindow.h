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

    BMWindow(const BMWindow&) = delete;
    BMWindow& operator=(const BMWindow&) = delete;
    BMWindow(BMWindow&&) = delete;
    BMWindow& operator=(BMWindow&&) = delete;
    
    bool ShouldClose() const;
    vk::Extent2D GetExtent() const {return {.width = WindowWidth, .height = WindowHeight};}
	
	bool WasWindowResized() const { return FrameBufferResized; }
	void ResetWindowResized() { FrameBufferResized = false; }
private:
	static void FramebufferResizeCallback(GLFWwindow* Window, int Width, int Height);
    void InitWindow();
    
	uint32_t WindowWidth = 1280;
	uint32_t WindowHeight = 720;
	bool FrameBufferResized = false;
    
    std::string WindowTitle;
    
    GLFWwindow* Window = nullptr;
};
}
