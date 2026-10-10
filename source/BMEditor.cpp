#include "BMEditor.h"

#include <algorithm>
#include <iterator>
#include <imgui.h>
#include <imgui_internal.h>
#include <backends/imgui_impl_glfw.h>
#include <backends/imgui_impl_vulkan.h>

namespace BloodMoon
{
    BMEditor::BMEditor(BMDevice &Device, BMWindow &Window, const VkFormat SwapChainImageFormat, const uint32_t ImageCount)
    {
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        GlfwWindow = Window.GetWindow();

        if (!ImGui_ImplGlfw_InitForVulkan(Window.GetWindow(), true))
        {
            throw std::runtime_error("failed to initialize ImGui GLFW backend!");
        }

        ImGui_ImplVulkan_InitInfo InitInfo{};
        InitInfo.ApiVersion = VK_API_VERSION_1_4;
        InitInfo.Instance = static_cast<VkInstance>(*Device.GetInstance());
        InitInfo.PhysicalDevice = static_cast<VkPhysicalDevice>(*Device.GetPhysicalDevice());
        InitInfo.Device = static_cast<VkDevice>(*Device.GetDevice());
        InitInfo.QueueFamily = Device.GetQueueFamily();
        InitInfo.Queue = static_cast<VkQueue>(*Device.Queue());
        InitInfo.DescriptorPoolSize = IMGUI_IMPL_VULKAN_MINIMUM_SAMPLED_IMAGE_POOL_SIZE;
        InitInfo.MinImageCount = 2;
        InitInfo.ImageCount = ImageCount;
        InitInfo.UseDynamicRendering = true;
        InitInfo.CheckVkResultFn = [](VkResult Result)
        {
            if (Result != VK_SUCCESS)
            {
                throw std::runtime_error("ImGui Vulkan backend error!");
            }
        };
        InitInfo.MinAllocationSize = 1024 * 1024;
        InitInfo.PipelineInfoMain.PipelineRenderingCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO_KHR;
        InitInfo.PipelineInfoMain.PipelineRenderingCreateInfo.colorAttachmentCount = 1;
        InitInfo.PipelineInfoMain.PipelineRenderingCreateInfo.pColorAttachmentFormats = &SwapChainImageFormat;

        if (!ImGui_ImplVulkan_Init(&InitInfo))
        {
            throw std::runtime_error("failed to initialize ImGui Vulkan backend!");
        }
    }

    BMEditor::~BMEditor()
    {
        ImGui_ImplVulkan_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
    }

    void BMEditor::HandleModeToggle()
    {
        const ImGuiIO &Io = ImGui::GetIO();

        // GLFW reports the ANSI grave key ("~", Windows) as
        // GLFW_KEY_GRAVE_ACCENT; on mac ISO layouts the section sign key at
        // the same physical spot reports as GLFW_KEY_WORLD_1 instead
        // (see cocoa_init.m: _glfw.ns.keycodes[0x0A] = GLFW_KEY_WORLD_1).
        // Poll both so the key left of "1" toggles the mode on every layout.
        bool KeyDown = glfwGetKey(GlfwWindow, GLFW_KEY_GRAVE_ACCENT) == GLFW_PRESS;
#ifdef __APPLE__
        KeyDown = KeyDown || glfwGetKey(GlfwWindow, GLFW_KEY_WORLD_1) == GLFW_PRESS;
#endif
        // Do not toggle while an ImGui text field has keyboard focus.
        const bool Pressed = KeyDown && !ToggleKeyDown && !Io.WantCaptureKeyboard;
        ToggleKeyDown = KeyDown;

        if (!Pressed)
        {
            return;
        }

        switch (Mode)
        {
        case BMEditorMode::Game:
            Mode = BMEditorMode::Overlay;
            break;
        case BMEditorMode::Overlay:
            Mode = BMEditorMode::Editor;
            break;
        case BMEditorMode::Editor:
            Mode = BMEditorMode::Game;
            break;
        }
    }

    void BMEditor::ComputeGameViewport()
    {
        const ImGuiIO &Io = ImGui::GetIO();

        float PosX = 0.0f;
        float PosY = 0.0f;
        float Width = Io.DisplaySize.x;
        float Height = Io.DisplaySize.y;

        if (Mode == BMEditorMode::Editor)
        {
            // The docked viewport is the region between the settings bar on
            // top, the scene outliner on the right and the project browser at
            // the bottom.
            PosY = SettingsBarHeight;
            Width = Io.DisplaySize.x - OutlinerWidth;
            Height = Io.DisplaySize.y - SettingsBarHeight - BrowserHeight;
        }

        const float ScaleX = Io.DisplayFramebufferScale.x;
        const float ScaleY = Io.DisplayFramebufferScale.y;
        GameViewport = vk::Rect2D{
            .offset = vk::Offset2D{
                .x = static_cast<int32_t>(PosX * ScaleX),
                .y = static_cast<int32_t>(PosY * ScaleY),
            },
            .extent = vk::Extent2D{
                .width = static_cast<uint32_t>(std::max(1.0f, Width * ScaleX)),
                .height = static_cast<uint32_t>(std::max(1.0f, Height * ScaleY)),
            },
        };
    }

    float BMEditor::GetGameViewportAspect() const
    {
        return static_cast<float>(GameViewport.extent.width) /
               static_cast<float>(GameViewport.extent.height);
    }

    void BMEditor::ScaleWindowsToDisplaySize() const
    {
        ImGuiIO &Io = ImGui::GetIO();

        if (LastDisplayWidth > 0.0f && LastDisplayHeight > 0.0f &&
            (Io.DisplaySize.x != LastDisplayWidth || Io.DisplaySize.y != LastDisplayHeight))
        {
            const float ScaleX = Io.DisplaySize.x / LastDisplayWidth;
            const float ScaleY = Io.DisplaySize.y / LastDisplayHeight;

            ImGuiContext &Context = *ImGui::GetCurrentContext();
            for (ImGuiWindow *Window : Context.Windows)
            {
                if (Window == nullptr)
                {
                    continue;
                }

                Window->Pos = ImVec2{Window->Pos.x * ScaleX, Window->Pos.y * ScaleY};
                Window->Size = ImVec2{Window->Size.x * ScaleX, Window->Size.y * ScaleY};
                Window->SizeFull = ImVec2{Window->SizeFull.x * ScaleX, Window->SizeFull.y * ScaleY};
            }
        }

        LastDisplayWidth = Io.DisplaySize.x;
        LastDisplayHeight = Io.DisplaySize.y;
    }

    void BMEditor::BuildFrame()
    {
        ImGui_ImplVulkan_NewFrame();
        ImGui_ImplGlfw_NewFrame();

        // The GLFW backend has just refreshed io.DisplaySize; rescale the
        // window rects before the new frame so they track the resize.
        ScaleWindowsToDisplaySize();

        ImGui::NewFrame();

        HandleModeToggle();

        if (Mode != BMEditorMode::Game)
        {
            BuildEditorUI();
        }

        ComputeGameViewport();

        ImGui::Render();
    }

    void BMEditor::BuildEditorUI()
    {
        // Snapshot the mode the frame started in: the radio buttons in the
        // settings bar can change Mode mid-build, and the style var pushed
        // at the top must be popped based on the mode that was pushed, not
        // the mode the build ended on.
        const BMEditorMode BuildMode = Mode;

        // In overlay mode the panels are drawn transparent so the game stays
        // visible through them; in editor mode they are fully opaque.
        if (BuildMode == BMEditorMode::Overlay)
        {
            ImGui::PushStyleVar(ImGuiStyleVar_Alpha, OverlayAlpha);
        }

        BuildSettingsBar();
        BuildProjectBrowser();
        BuildSceneOutliner();

        if (BuildMode == BMEditorMode::Overlay)
        {
            ImGui::PopStyleVar();
        }
    }

    void BMEditor::BuildSettingsBar()
    {
        const ImVec2 DisplaySize = ImGui::GetIO().DisplaySize;
        ImGui::SetNextWindowPos(ImVec2{0.0f, 0.0f}, ImGuiCond_Always);
        ImGui::SetNextWindowSize(ImVec2{std::max(1.0f, DisplaySize.x), SettingsBarHeight}, ImGuiCond_Always);

        constexpr ImGuiWindowFlags Flags =
            ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
            ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoFocusOnAppearing;
        if (!ImGui::Begin("##SettingsBar", nullptr, Flags))
        {
            ImGui::End();
            return;
        }

        if (ImGui::Button("New"))
        {
        }
        ImGui::SameLine();
        if (ImGui::Button("Open"))
        {
        }
        ImGui::SameLine();
        if (ImGui::Button("Save"))
        {
        }

        ImGui::SameLine();
        ImGui::SeparatorEx(ImGuiSeparatorFlags_Vertical);

        ImGui::SameLine();
        if (ImGui::RadioButton("Game", Mode == BMEditorMode::Game))
        {
            Mode = BMEditorMode::Game;
        }
        ImGui::SameLine();
        if (ImGui::RadioButton("Overlay", Mode == BMEditorMode::Overlay))
        {
            Mode = BMEditorMode::Overlay;
        }
        ImGui::SameLine();
        if (ImGui::RadioButton("Editor", Mode == BMEditorMode::Editor))
        {
            Mode = BMEditorMode::Editor;
        }

        ImGui::SameLine();
        ImGui::SeparatorEx(ImGuiSeparatorFlags_Vertical);

        ImGui::SameLine();
        if (ImGui::Button("Play"))
        {
        }
        ImGui::SameLine();
        if (ImGui::Button("Pause"))
        {
        }
        ImGui::SameLine();
        if (ImGui::Button("Stop"))
        {
        }

        const char *Info = "Bloodmoon Engine";
        const float InfoWidth = ImGui::CalcTextSize(Info).x;
        ImGui::SameLine(std::max(ImGui::GetCursorPosX(), DisplaySize.x - InfoWidth - ImGui::GetStyle().ItemSpacing.x));
        ImGui::TextUnformatted(Info);

        ImGui::End();
    }

    void BMEditor::BuildProjectBrowser()
    {
        const ImVec2 DisplaySize = ImGui::GetIO().DisplaySize;
        ImGui::SetNextWindowPos(ImVec2{0.0f, DisplaySize.y - BrowserHeight}, ImGuiCond_Always);
        ImGui::SetNextWindowSize(
            ImVec2{std::max(1.0f, DisplaySize.x - OutlinerWidth), BrowserHeight},
            ImGuiCond_Always);

        constexpr ImGuiWindowFlags Flags =
            ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse |
            ImGuiWindowFlags_NoSavedSettings;
        if (!ImGui::Begin("Project Browser", nullptr, Flags))
        {
            ImGui::End();
            return;
        }

        static char Search[64] = "";
        ImGui::SetNextItemWidth(180.0f);
        ImGui::InputText("##Search", Search, sizeof(Search));
        ImGui::SameLine();
        ImGui::TextUnformatted("Content / Meshes");

        const float Footer = ImGui::GetFrameHeightWithSpacing();
        ImGui::BeginChild("##Directories", ImVec2{180.0f, -Footer}, ImGuiChildFlags_Borders);

        static int SelectedDirectory = 0;
        const char *Directories[] = {"Content", "Meshes", "Textures", "Shaders", "Scenes", "Audio"};
        for (int I = 0; I < static_cast<int>(std::size(Directories)); I++)
        {
            if (ImGui::Selectable(Directories[I], SelectedDirectory == I))
            {
                SelectedDirectory = I;
            }
        }
        ImGui::EndChild();

        ImGui::SameLine();
        ImGui::BeginChild("##Files", ImVec2{0.0f, -Footer}, ImGuiChildFlags_Borders);

        struct FileEntry
        {
            const char *Name;
            const char *Type;
        };
        const FileEntry Files[] = {
            {"Statue.fbx", "Mesh"},
            {"Statue.jpg", "Texture"},
            {"Floor.fbx", "Mesh"},
            {"SimpleShader.vert", "Shader"},
            {"SimpleShader.frag", "Shader"},
            {"Bloodmoon.scene", "Scene"},
        };

        if (ImGui::BeginTable("##FileTable", 2, ImGuiTableFlags_RowBg))
        {
            static int SelectedFile = -1;
            for (int I = 0; I < static_cast<int>(std::size(Files)); I++)
            {
                ImGui::PushID(I);
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                if (ImGui::Selectable(Files[I].Name, SelectedFile == I, ImGuiSelectableFlags_SpanAllColumns))
                {
                    SelectedFile = I;
                }
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(Files[I].Type);
                ImGui::PopID();
            }
            ImGui::EndTable();
        }
        ImGui::EndChild();

        ImGui::TextUnformatted("6 assets");

        ImGui::End();
    }

    void BMEditor::BuildSceneOutliner()
    {
        const ImVec2 DisplaySize = ImGui::GetIO().DisplaySize;
        ImGui::SetNextWindowPos(
            ImVec2{DisplaySize.x - OutlinerWidth, SettingsBarHeight},
            ImGuiCond_Always);
        ImGui::SetNextWindowSize(
            ImVec2{OutlinerWidth, std::max(1.0f, DisplaySize.y - SettingsBarHeight - BrowserHeight)},
            ImGuiCond_Always);

        constexpr ImGuiWindowFlags Flags =
            ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse |
            ImGuiWindowFlags_NoSavedSettings;
        if (!ImGui::Begin("Scene Outliner", nullptr, Flags))
        {
            ImGui::End();
            return;
        }

        static char Search[64] = "";
        ImGui::SetNextItemWidth(-1.0f);
        ImGui::InputText("##SearchEntities", Search, sizeof(Search));

        const float Footer = ImGui::GetFrameHeightWithSpacing();
        ImGui::BeginChild("##Hierarchy", ImVec2{0.0f, -Footer}, ImGuiChildFlags_Borders);

        constexpr ImGuiTreeNodeFlags GroupFlags =
            ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanFullWidth;

        if (ImGui::TreeNodeEx("Bloodmoon Scene", GroupFlags | ImGuiTreeNodeFlags_Framed))
        {
            static bool CameraVisible = true;
            if (ImGui::TreeNodeEx("Camera", GroupFlags))
            {
                ImGui::Checkbox("Main Camera", &CameraVisible);
                ImGui::TreePop();
            }

            if (ImGui::TreeNodeEx("Lights", GroupFlags))
            {
                static bool DirectionalLightVisible = true;
                ImGui::Checkbox("Directional Light", &DirectionalLightVisible);
                static bool PointLightVisible = true;
                ImGui::Checkbox("Point Light", &PointLightVisible);
                ImGui::TreePop();
            }

            if (ImGui::TreeNodeEx("Static Meshes", GroupFlags))
            {
                static bool StatueVisible = true;
                ImGui::Checkbox("Statue", &StatueVisible);
                ImGui::TreePop();
            }

            ImGui::TreePop();
        }

        ImGui::EndChild();

        ImGui::TextUnformatted("4 entities");

        ImGui::End();
    }

    void BMEditor::Render(const vk::raii::CommandBuffer &CommandBuffer, const vk::ImageView ImageView, const vk::Extent2D Extent) const
    {
        const vk::RenderingAttachmentInfo ColourAttachment{
            .imageView = ImageView,
            .imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
            .loadOp = vk::AttachmentLoadOp::eLoad,
            .storeOp = vk::AttachmentStoreOp::eStore,
        };
        const vk::RenderingInfo RenderingInfo{
            .renderArea = vk::Rect2D{
                .offset = vk::Offset2D{.x = 0, .y = 0},
                .extent = Extent,
            },
            .layerCount = 1,
            .colorAttachmentCount = 1,
            .pColorAttachments = &ColourAttachment,
        };
        CommandBuffer.beginRendering(RenderingInfo);
        ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), *CommandBuffer);
        CommandBuffer.endRendering();
    }
}
