#include "BMWindow.h"

namespace BloodMoon
{
    BMWindow::BMWindow(uint32_t Width, uint32_t Height, const std::string& Title)
        : WindowWidth(Width), WindowHeight(Height), WindowTitle(Title)
    {
        InitWindow();
    }

    BMWindow::~BMWindow()
    {
        glfwDestroyWindow(Window);
        glfwTerminate();
    }
    void BMWindow::createWindowSurface(VkInstance Instance, VkSurfaceKHR* Surface)
    {
        if (glfwCreateWindowSurface(Instance, Window, nullptr, Surface) != VK_SUCCESS)
        {
            throw std::runtime_error("failed to create window surface!");
        }    
    }

    bool BMWindow::ShouldClose() const
    {
        return glfwWindowShouldClose(Window);
    }

    void BMWindow::InitWindow()
    {
        glfwInit();
        glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
        glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
        Window = glfwCreateWindow(static_cast<int>(WindowWidth), static_cast<int>(WindowHeight), WindowTitle.c_str(), nullptr, nullptr);
    }
}