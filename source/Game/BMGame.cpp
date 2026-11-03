#include "Game/BMGame.h"

#include <algorithm>

BMGame::BMGame()
{
    BindInput();
}

void BMGame::Run()
{
    try
    {
        auto LastTime = std::chrono::steady_clock::now();
        while (!Window.ShouldClose())
        {
            // 1. Input: GLFW callbacks fire here and are routed in BindInput
            glfwPollEvents();

            const auto Now = std::chrono::steady_clock::now();
            const float DeltaTime = std::chrono::duration<float>(Now - LastTime).count();
            LastTime = Now;

            // 2. UI: ImGui works in window (screen) coordinates; the
            //    framebuffer may be larger on Retina displays.
            const vk::Extent2D WindowSize = Window.GetWindowSize();
            const vk::Extent2D FramebufferSize = Window.GetFramebufferSize();
            const ImVec2 DisplaySize{static_cast<float>(WindowSize.width), static_cast<float>(WindowSize.height)};
            const ImVec2 FramebufferScale = (WindowSize.width > 0 && WindowSize.height > 0)
                ? ImVec2{static_cast<float>(FramebufferSize.width) / DisplaySize.x, static_cast<float>(FramebufferSize.height) / DisplaySize.y}
                : ImVec2{1.0f, 1.0f};

            Renderer.GetImGui().NewFrame(DisplaySize, FramebufferScale, DeltaTime);
            DrawGUI(DeltaTime);

            // 3. Render scene + UI (ends the ImGui frame)
            Renderer.DrawFrame(DeltaTime);
        }
    }
    catch (...)
    {
        Device.GetDevice().waitIdle();
        throw;
    }

    Device.GetDevice().waitIdle();
}

void BMGame::BindInput()
{
    WindowInputCallbacks Callbacks;

    Callbacks.OnKey = [this](const int Key, const int Scancode, const int Action, const int Mods)
    {
        ImguiVulkanUtilities &UI = Renderer.GetImGui();
        UI.HandleKey(Key, Scancode, Action, Mods);
        // Keyboard nav makes WantCaptureKeyboard true whenever an ImGui window
        // has focus, so only suppress hotkeys while a text field is being edited
        if (Action == GLFW_PRESS && !UI.GetWantTextInput())
        {
            HandleGameKey(Key);
        }
    };

    Callbacks.OnChar = [this](const uint32_t Codepoint)
    {
        Renderer.GetImGui().CharPressed(Codepoint);
    };

    Callbacks.OnMouseButton = [this](const int Button, const int Action, const int /*Mods*/)
    {
        ImguiVulkanUtilities &UI = Renderer.GetImGui();
        UI.HandleMouseButton(Button, Action == GLFW_PRESS);

        if (Button != GLFW_MOUSE_BUTTON_LEFT)
        {
            return;
        }
        if (Action == GLFW_PRESS)
        {
            // Clicks on UI widgets must not start a scene drag
            bDraggingModel = !UI.GetWantMouseCapture();
        }
        else if (Action == GLFW_RELEASE)
        {
            bDraggingModel = false;
        }
    };

    Callbacks.OnCursorPos = [this](const double X, const double Y)
    {
        Renderer.GetImGui().HandleMousePos(static_cast<float>(X), static_cast<float>(Y));

        if (bDraggingModel)
        {
            constexpr float DegreesPerPixel = 0.4f;
            RenderSettings &Settings = Renderer.GetSettings();
            Settings.ModelRotation.z += static_cast<float>(X - LastCursorX) * DegreesPerPixel;
            Settings.ModelRotation.x += static_cast<float>(Y - LastCursorY) * DegreesPerPixel;
        }
        LastCursorX = X;
        LastCursorY = Y;
    };

    Callbacks.OnScroll = [this](const double XOffset, const double YOffset)
    {
        ImguiVulkanUtilities &UI = Renderer.GetImGui();
        UI.HandleMouseScroll(static_cast<float>(XOffset), static_cast<float>(YOffset));

        if (!UI.GetWantMouseCapture())
        {
            RenderSettings &Settings = Renderer.GetSettings();
            const float Factor = std::pow(1.1f, static_cast<float>(YOffset));
            Settings.ModelScale = glm::clamp(Settings.ModelScale * Factor, glm::vec3(0.1f), glm::vec3(10.0f));
        }
    };

    Callbacks.OnFocus = [this](const bool bFocused)
    {
        Renderer.GetImGui().HandleFocus(bFocused);
    };

    Window.SetInputCallbacks(std::move(Callbacks));
}

void BMGame::HandleGameKey(const int Key)
{
    switch (Key)
    {
        case GLFW_KEY_F1:
            bShowUI = !bShowUI;
            break;
        case GLFW_KEY_R:
        {
            RenderSettings &Settings = Renderer.GetSettings();
            const glm::vec3 ClearColour = Settings.ClearColour;
            Settings = RenderSettings{};
            Settings.ClearColour = ClearColour;
            break;
        }
        default:
            break;
    }
}

void BMGame::DrawGUI(const float DeltaTime)
{
    FrameTimes[FrameTimeOffset] = DeltaTime * 1000.0f;
    FrameTimeOffset = (FrameTimeOffset + 1) % FRAME_HISTORY;

    if (!bShowUI)
    {
        return;
    }

    DrawMainMenuBar();
    DrawSceneControlsPanel();
    DrawRenderSettingsPanel();
    DrawPerformancePanel();
    DrawTextureViewerPanel();

    if (bShowDemoWindow)
    {
        ImGui::ShowDemoWindow(&bShowDemoWindow);
    }
}

void BMGame::DrawMainMenuBar()
{
    if (!ImGui::BeginMainMenuBar())
    {
        return;
    }

    if (ImGui::BeginMenu("View"))
    {
        ImGui::MenuItem("Scene Controls", nullptr, &bShowSceneControls);
        ImGui::MenuItem("Render Settings", nullptr, &bShowRenderSettings);
        ImGui::MenuItem("Performance", nullptr, &bShowPerformance);
        ImGui::MenuItem("Texture Viewer", nullptr, &bShowTextureViewer);
        ImGui::MenuItem("ImGui Demo", nullptr, &bShowDemoWindow);
        ImGui::Separator();
        if (ImGui::MenuItem("Hide UI", "F1"))
        {
            bShowUI = false;
        }
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Style"))
    {
        constexpr std::array<const char *, 4> StyleNames{"Bloodmoon", "Classic", "Dark", "Light"};
        for (size_t I = 0; I < StyleNames.size(); I++)
        {
            const int Index = static_cast<int>(I);
            if (ImGui::MenuItem(StyleNames[I], nullptr, StyleIndex == Index))
            {
                ApplyStyle(Index);
            }
        }
        ImGui::EndMenu();
    }

    ImGui::EndMainMenuBar();
}

void BMGame::DrawSceneControlsPanel()
{
    if (!bShowSceneControls)
    {
        return;
    }

    ImGui::SetNextWindowPos(ImVec2(10.0f, 30.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(340.0f, 0.0f), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Scene Controls", &bShowSceneControls))
    {
        RenderSettings &Settings = Renderer.GetSettings();

        ImGui::SeparatorText("Model Transform");
        ImGui::DragFloat3("Position", &Settings.ModelPosition.x, 0.01f);
        ImGui::DragFloat3("Rotation", &Settings.ModelRotation.x, 1.0f, -180.0f, 180.0f, "%.1f deg");
        ImGui::DragFloat3("Scale", &Settings.ModelScale.x, 0.01f, 0.1f, 10.0f);

        ImGui::SeparatorText("Animation");
        ImGui::Checkbox("Auto Rotate", &Settings.bAutoRotate);
        ImGui::SliderFloat("Speed", &Settings.RotationSpeed, -360.0f, 360.0f, "%.0f deg/s");

        if (ImGui::Button("Reset (R)"))
        {
            HandleGameKey(GLFW_KEY_R);
        }

        ImGui::Spacing();
        ImGui::TextDisabled("Viewport: LMB drag rotates, scroll scales.");
        ImGui::TextDisabled("F1 toggles the UI.");
    }
    ImGui::End();
}

void BMGame::DrawRenderSettingsPanel()
{
    if (!bShowRenderSettings)
    {
        return;
    }

    ImGui::SetNextWindowPos(ImVec2(10.0f, 300.0f), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Render Settings", &bShowRenderSettings))
    {
        RenderSettings &Settings = Renderer.GetSettings();
        ImGui::ColorEdit3("Clear Colour", &Settings.ClearColour.x);

        constexpr const char *StyleNames = "Bloodmoon\0Classic\0Dark\0Light\0";
        int Selected = StyleIndex;
        if (ImGui::Combo("UI Style", &Selected, StyleNames))
        {
            ApplyStyle(Selected);
        }
    }
    ImGui::End();
}

void BMGame::DrawPerformancePanel()
{
    if (!bShowPerformance)
    {
        return;
    }

    const ImGuiIO &Io = ImGui::GetIO();
    ImGui::SetNextWindowPos(ImVec2(Io.DisplaySize.x - 310.0f, 30.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(300.0f, 0.0f), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Performance", &bShowPerformance))
    {
        const float Framerate = Io.Framerate > 0.0f ? Io.Framerate : 1.0f;
        ImGui::Text("%.1f FPS (%.2f ms/frame)", static_cast<double>(Framerate), static_cast<double>(1000.0f / Framerate));

        const float MaxFrameTime = *std::max_element(FrameTimes.begin(), FrameTimes.end());
        ImGui::PlotLines("##FrameTimes", FrameTimes.data(), static_cast<int>(FrameTimes.size()),
                         static_cast<int>(FrameTimeOffset), "Frame time (ms)", 0.0f,
                         std::max(MaxFrameTime, 1.0f) * 1.2f, ImVec2(-1.0f, 60.0f));

        ImGui::Text("Display: %.0f x %.0f (scale %.1f)",
                    static_cast<double>(Io.DisplaySize.x), static_cast<double>(Io.DisplaySize.y),
                    static_cast<double>(Io.DisplayFramebufferScale.x));
        ImGui::Text("UI wants mouse: %s, keyboard: %s",
                    Io.WantCaptureMouse ? "yes" : "no", Io.WantCaptureKeyboard ? "yes" : "no");
    }
    ImGui::End();
}

void BMGame::DrawTextureViewerPanel()
{
    if (!bShowTextureViewer)
    {
        return;
    }

    ImGui::SetNextWindowSize(ImVec2(320.0f, 360.0f), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Texture Viewer", &bShowTextureViewer))
    {
        const vk::Extent2D TextureSize = Renderer.GetSceneTextureSize();
        ImGui::Text("textures/Statue.jpg (%u x %u)", TextureSize.width, TextureSize.height);

        const float AvailableWidth = ImGui::GetContentRegionAvail().x;
        const float Aspect = TextureSize.width > 0
            ? static_cast<float>(TextureSize.height) / static_cast<float>(TextureSize.width)
            : 1.0f;
        ImGui::Image(ImTextureRef(Renderer.GetSceneTextureID()), ImVec2(AvailableWidth, AvailableWidth * Aspect));
    }
    ImGui::End();
}

void BMGame::ApplyStyle(const int Index)
{
    StyleIndex = Index;
    Renderer.GetImGui().SetStyle(static_cast<uint32_t>(Index));
}
