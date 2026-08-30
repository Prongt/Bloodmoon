#include "BLWindow.h"

BloodMoon::BLWindow::BLWindow(int32_t Width, int32_t Height, const std::string& Title)
    : WindowWidth(Width), WindowHeight(Height), WindowTitle(Title)
{
    InitWindow();
}

BloodMoon::BLWindow::~BLWindow()
{
    glfwDestroyWindow(Window);
    glfwTerminate();
}

bool BloodMoon::BLWindow::ShouldClose() const
{
    return glfwWindowShouldClose(Window);
}

void BloodMoon::BLWindow::InitWindow()
{
    glfwInit();
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
    Window = glfwCreateWindow(WindowWidth, WindowHeight, WindowTitle.c_str(), nullptr, nullptr);
}
