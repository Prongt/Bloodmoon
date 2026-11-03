#include "Core/BMWindow.h"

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
void BMWindow::CreateWindowSurface(VkInstance Instance, VkSurfaceKHR* Surface)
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

void BMWindow::FramebufferResizeCallback(GLFWwindow* Window, int Width, int Height)
{
    BMWindow* WindowPtr = reinterpret_cast<BMWindow*>(glfwGetWindowUserPointer(Window));
    WindowPtr->FrameBufferResized = true;
    WindowPtr->WindowWidth = static_cast<uint32_t>(Width);
    WindowPtr->WindowHeight = static_cast<uint32_t>(Height);
}

void BMWindow::InitWindow()
{
    if (glfwInit() == GLFW_FALSE)
    {
        throw std::runtime_error("failed to initialize GLFW!");
    }
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);
    Window = glfwCreateWindow(static_cast<int>(WindowWidth), static_cast<int>(WindowHeight), WindowTitle.c_str(), nullptr, nullptr);
    if (Window == nullptr)
    {
        throw std::runtime_error("failed to create GLFW window!");
    }
    glfwSetWindowUserPointer(Window, this);
    glfwSetFramebufferSizeCallback(Window, FramebufferResizeCallback);
    glfwSetKeyCallback(Window, KeyCallback);
    glfwSetCharCallback(Window, CharCallback);
    glfwSetCursorPosCallback(Window, CursorPosCallback);
    glfwSetMouseButtonCallback(Window, MouseButtonCallback);
    glfwSetScrollCallback(Window, ScrollCallback);
    glfwSetWindowFocusCallback(Window, FocusCallback);
}

vk::Extent2D BMWindow::GetWindowSize() const
{
    int Width = 0;
    int Height = 0;
    glfwGetWindowSize(Window, &Width, &Height);
    return {.width = static_cast<uint32_t>(Width), .height = static_cast<uint32_t>(Height)};
}

vk::Extent2D BMWindow::GetFramebufferSize() const
{
    int Width = 0;
    int Height = 0;
    glfwGetFramebufferSize(Window, &Width, &Height);
    return {.width = static_cast<uint32_t>(Width), .height = static_cast<uint32_t>(Height)};
}

void BMWindow::SetShouldClose(const bool bShouldClose)
{
    glfwSetWindowShouldClose(Window, bShouldClose ? GLFW_TRUE : GLFW_FALSE);
}

BMWindow& BMWindow::FromGLFW(GLFWwindow* Window)
{
    return *static_cast<BMWindow*>(glfwGetWindowUserPointer(Window));
}

void BMWindow::KeyCallback(GLFWwindow* Window, const int Key, const int Scancode, const int Action, const int Mods)
{
    const BMWindow& Self = FromGLFW(Window);
    if (Self.InputCallbacks.OnKey)
    {
        Self.InputCallbacks.OnKey(Key, Scancode, Action, Mods);
    }
}

void BMWindow::CharCallback(GLFWwindow* Window, const unsigned int Codepoint)
{
    const BMWindow& Self = FromGLFW(Window);
    if (Self.InputCallbacks.OnChar)
    {
        Self.InputCallbacks.OnChar(Codepoint);
    }
}

void BMWindow::CursorPosCallback(GLFWwindow* Window, const double X, const double Y)
{
    const BMWindow& Self = FromGLFW(Window);
    if (Self.InputCallbacks.OnCursorPos)
    {
        Self.InputCallbacks.OnCursorPos(X, Y);
    }
}

void BMWindow::MouseButtonCallback(GLFWwindow* Window, const int Button, const int Action, const int Mods)
{
    const BMWindow& Self = FromGLFW(Window);
    if (Self.InputCallbacks.OnMouseButton)
    {
        Self.InputCallbacks.OnMouseButton(Button, Action, Mods);
    }
}

void BMWindow::ScrollCallback(GLFWwindow* Window, const double XOffset, const double YOffset)
{
    const BMWindow& Self = FromGLFW(Window);
    if (Self.InputCallbacks.OnScroll)
    {
        Self.InputCallbacks.OnScroll(XOffset, YOffset);
    }
}

void BMWindow::FocusCallback(GLFWwindow* Window, const int Focused)
{
    const BMWindow& Self = FromGLFW(Window);
    if (Self.InputCallbacks.OnFocus)
    {
        Self.InputCallbacks.OnFocus(Focused == GLFW_TRUE);
    }
}