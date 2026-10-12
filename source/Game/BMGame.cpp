#include "Game/BMGame.h"

void BMGame::Run()
{
    try
    {
        while (!Window.ShouldClose())
        {
            glfwPollEvents();
            Renderer.DrawFrame();
        }
    }
    catch (...)
    {
        Device.GetDevice().waitIdle();
        throw;
    }

    Device.GetDevice().waitIdle();
}