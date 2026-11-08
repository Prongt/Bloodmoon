
#define GLFW_INCLUDE_VULKAN
#include "GLFW/glfw3.h"

#include "BloodmoonApplication.h"

constexpr uint32_t WINDOW_WIDTH = 1280;
constexpr uint32_t WINDOW_HEIGHT = 720;

void BloodmoonApplication::Run()
{
	InitWindow();
	InitVulkan();
	MainLoop();
	Cleanup();
}

void BloodmoonApplication::InitWindow()
{
	glfwInit();
	glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
	glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
	mWindow = glfwCreateWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "Bloodmoon", nullptr, nullptr);
}

void BloodmoonApplication::InitVulkan() {}

void BloodmoonApplication::MainLoop()
{
	while (!glfwWindowShouldClose(mWindow))
	{
		glfwPollEvents();
	}
}

void BloodmoonApplication::Cleanup() const
{
	glfwDestroyWindow(mWindow);
	glfwTerminate();
}
