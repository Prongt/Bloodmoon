#pragma once

#define GLFW_INCLUDE_VULKAN
#include <string>
#include <GLFW/glfw3.h>

namespace BloodMoon
{
class BMWindow
{
public:
    BMWindow(const int32_t Width, const int32_t Height, const std::string& Title);
    ~BMWindow();
	void createWindowSurface(VkInstance Instance, VkSurfaceKHR* Surface);

    // Prevent copies of the Window since we only ever want a single instance
    BMWindow(const BMWindow&) = delete;
    BMWindow& operator=(const BMWindow&) = delete;
    
    bool ShouldClose() const;

private:
    void InitWindow();
    
    const int32_t WindowWidth = 1280;
    const int32_t WindowHeight = 720;
    
    std::string WindowTitle;
    
    GLFWwindow* Window;
};
}
