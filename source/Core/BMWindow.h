#pragma once

#include "Core/BMPCH.h"

#include <functional>

// Raw GLFW input forwarded by BMWindow. The owner decides how events are
// routed (e.g. to ImGui first, then to the game if ImGui does not capture).
struct WindowInputCallbacks
{
	std::function<void(int Key, int Scancode, int Action, int Mods)> OnKey;
	std::function<void(uint32_t Codepoint)> OnChar;
	std::function<void(double X, double Y)> OnCursorPos;
	std::function<void(int Button, int Action, int Mods)> OnMouseButton;
	std::function<void(double XOffset, double YOffset)> OnScroll;
	std::function<void(bool Focused)> OnFocus;
};

class BMWindow
{
public:
    BMWindow(const uint32_t Width, const uint32_t Height, const std::string& Title);
    ~BMWindow();
	void CreateWindowSurface(VkInstance Instance, VkSurfaceKHR* Surface);

    BMWindow(const BMWindow&) = delete;
    BMWindow& operator=(const BMWindow&) = delete;
    BMWindow(BMWindow&&) = delete;
    BMWindow& operator=(BMWindow&&) = delete;
    
    bool ShouldClose() const;
    vk::Extent2D GetExtent() const {return {.width = WindowWidth, .height = WindowHeight};}
	
	bool WasWindowResized() const { return FrameBufferResized; }
	void ResetWindowResized() { FrameBufferResized = false; }

	void SetInputCallbacks(WindowInputCallbacks Callbacks) { InputCallbacks = std::move(Callbacks); }

	// Window size in screen coordinates (what GLFW cursor positions use) and
	// framebuffer size in pixels. They differ on Retina displays.
	vk::Extent2D GetWindowSize() const;
	vk::Extent2D GetFramebufferSize() const;

	void SetShouldClose(bool bShouldClose);

private:
	static void FramebufferResizeCallback(GLFWwindow* Window, int Width, int Height);
	static void KeyCallback(GLFWwindow* Window, int Key, int Scancode, int Action, int Mods);
	static void CharCallback(GLFWwindow* Window, unsigned int Codepoint);
	static void CursorPosCallback(GLFWwindow* Window, double X, double Y);
	static void MouseButtonCallback(GLFWwindow* Window, int Button, int Action, int Mods);
	static void ScrollCallback(GLFWwindow* Window, double XOffset, double YOffset);
	static void FocusCallback(GLFWwindow* Window, int Focused);
	static BMWindow& FromGLFW(GLFWwindow* Window);
    void InitWindow();
    
	uint32_t WindowWidth = 1280;
	uint32_t WindowHeight = 720;
	bool FrameBufferResized = false;
    
    std::string WindowTitle;
	WindowInputCallbacks InputCallbacks;
    
    GLFWwindow* Window = nullptr;
};
