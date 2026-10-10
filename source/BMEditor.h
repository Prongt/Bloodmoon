#pragma once

#include "BMPCH.h"
#include "BMWindow.h"
#include "BMEngineDevice.h"

namespace BloodMoon
{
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

        void BuildFrame() const;
        void Render(const vk::raii::CommandBuffer &CommandBuffer, vk::ImageView ImageView, vk::Extent2D Extent) const;
    };
}
