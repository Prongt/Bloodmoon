#include "Game/BMGame.h"

namespace BloodMoon
{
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
}