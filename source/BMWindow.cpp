#include "BMWindow.h"

BloodMoon::BMWindow::BMWindow(int32_t Width, int32_t Height, const std::string& Title)
    : WindowWidth(Width), WindowHeight(Height), WindowTitle(Title)
{
    InitWindow();
}

BloodMoon::BMWindow::~BMWindow()
{
    glfwDestroyWindow(Window);
    glfwTerminate();
}

bool BloodMoon::BMWindow::ShouldClose() const
{
    return glfwWindowShouldClose(Window);
}

void BloodMoon::BMWindow::InitWindow()
{
    glfwInit();
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
    Window = glfwCreateWindow(WindowWidth, WindowHeight, WindowTitle.c_str(), nullptr, nullptr);
}
