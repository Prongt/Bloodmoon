#include "BMApp.h"

void BloodMoon::BMApp::Run()
{
    while (!Window.ShouldClose())
    {
        glfwPollEvents();
    }
}
