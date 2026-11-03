#pragma once

#include "Core/BMPCH.h"

#include "Core/BMWindow.h"
#include "Renderer/BMDevice.h"
#include "Renderer/BMRenderer.h"

class BMGame
{
public:
    static constexpr uint32_t WIDTH = 1280;
    static constexpr uint32_t HEIGHT = 720;

    BMGame();
    ~BMGame() = default;

    BMGame(const BMGame &) = delete;
    BMGame &operator=(const BMGame &) = delete;
    BMGame(BMGame &&) = delete;
    BMGame &operator=(BMGame &&) = delete;

    void Run();

private:
    static constexpr size_t FRAME_HISTORY = 120;

    // Input routing: every event goes to ImGui first; the game only reacts
    // when ImGui does not want to capture that device.
    void BindInput();
    void HandleGameKey(int Key);

    // Editor UI
    void DrawGUI(float DeltaTime);
    void DrawMainMenuBar();
    void DrawSceneControlsPanel();
    void DrawRenderSettingsPanel();
    void DrawPerformancePanel();
    void DrawTextureViewerPanel();
    void ApplyStyle(int Index);

    BMWindow Window{WIDTH, HEIGHT, "BloodMoon"};
    BMDevice Device{Window};
    BMRenderer Renderer{Device, Window};

    bool bShowUI = true;
    bool bShowSceneControls = true;
    bool bShowRenderSettings = false;
    bool bShowPerformance = true;
    bool bShowTextureViewer = false;
    bool bShowDemoWindow = false;
    int StyleIndex = 0;

    std::array<float, FRAME_HISTORY> FrameTimes{};
    size_t FrameTimeOffset = 0;

    bool bDraggingModel = false;
    double LastCursorX = 0.0;
    double LastCursorY = 0.0;
};
