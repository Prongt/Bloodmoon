#pragma once
#include <exception>
#include <iostream>
#include <ostream>

class BloodmoonApplication
{
    public:
    void Run();
    
private:
    // GLFW
    void InitWindow();
    
    void InitVulkan();
    void MainLoop();
    void Cleanup() const;
    
    class GLFWwindow* mWindow = nullptr;
};

// ReSharper disable once CppNonInlineFunctionDefinitionInHeaderFile
int main() 
{
    try
    {
        BloodmoonApplication App;
        App.Run();
    }
    catch (std::exception& e)
    {
        std::cerr << e.what() << std::endl;
        return EXIT_FAILURE;
    }
    
    return EXIT_SUCCESS;
}
