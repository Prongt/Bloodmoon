#pragma once

#include "BMPCH.h"
#include "BMWindow.h"
#include "BMEngineDevice.h"

namespace BloodMoon
{
    // Editor UI visibility modes, cycled with the key left of "1"
    // ("~" on Windows ANSI layouts, the section sign on mac ISO layouts).
    enum class BMEditorMode
    {
        Game,    // no editor UI at all
        Overlay, // game fills the screen, editor panels drawn transparent over it
        Editor   // opaque editor panels, game docked to the remaining viewport
    };

    // ImGui layer: owns the ImGui context, connects it to the GLFW window and
    // the Vulkan device, and records the UI on top of the scene each frame.
    class BMEditor
    {
    public:
        BMEditor(BMDevice &Device, BMWindow &Window, VkFormat SwapChainImageFormat, uint32_t ImageCount);
        ~BMEditor();

        BMEditor(const BMEditor &) = delete;
        BMEditor &operator=(const BMEditor &) = delete;
        BMEditor(BMEditor &&) = delete;
        BMEditor &operator=(BMEditor &&) = delete;

        void BuildFrame();
        void Render(const vk::raii::CommandBuffer &CommandBuffer, vk::ImageView ImageView, vk::Extent2D Extent) const;

        BMEditorMode GetMode() const { return Mode; }
        // Pixel rect the game scene is rendered into; in Game/Overlay modes
        // this is the full swap chain image, in Editor mode the region left
        // between the settings bar, project browser and scene outliner.
        const vk::Rect2D &GetGameViewport() const { return GameViewport; }
        float GetGameViewportAspect() const;

    private:
        static constexpr float SettingsBarHeight = 36.0f;
        static constexpr float OutlinerWidth = 280.0f;
        static constexpr float BrowserHeight = 220.0f;
        static constexpr float OverlayAlpha = 0.4f;

        // Rescales every ImGui window rect proportionally when the display
        // size changes, so windows keep their relative positions and sizes
        // across window resizes.
        void ScaleWindowsToDisplaySize() const;

        void HandleModeToggle();
        void ComputeGameViewport();
        void BuildEditorUI();
        void BuildSettingsBar();
        void BuildProjectBrowser();
        void BuildSceneOutliner();

        GLFWwindow *GlfwWindow = nullptr;
        BMEditorMode Mode = BMEditorMode::Editor;
        vk::Rect2D GameViewport{};
        bool ToggleKeyDown = false;

        mutable float LastDisplayWidth = 0.0f;
        mutable float LastDisplayHeight = 0.0f;
    };
}
