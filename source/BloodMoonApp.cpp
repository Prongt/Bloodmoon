#include "BloodMoonApp.h"

void BloodMoon::BloodMoonApp::Run()
{
    while (!Window.ShouldClose())
    {
        glfwPollEvents();
    }
}
