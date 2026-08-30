#pragma once

#define GLFW_INCLUDE_VULKAN
#include <string>
#include <GLFW/glfw3.h>

namespace BloodMoon
{
class BLWindow
{
public:
    BLWindow(const int32_t Width, const int32_t Height, const std::string& Title);
    ~BLWindow();
    
    // Prevent copies of the Window since we only ever want a single instance
    BLWindow(const BLWindow&) = delete;
    BLWindow& operator=(const BLWindow&) = delete;
    
    bool ShouldClose() const;

private:
    void InitWindow();
    
    const int32_t WindowWidth = 1280;
    const int32_t WindowHeight = 720;
    
    std::string WindowTitle;
    
    GLFWwindow* Window;
};
}
