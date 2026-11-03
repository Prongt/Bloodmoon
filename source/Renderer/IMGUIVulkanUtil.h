#pragma once

#include "Core/BMPCH.h"
#include "Renderer/BMDevice.h"

#include <imgui.h>

// Custom Dear ImGui renderer backend for Bloodmoon: owns the UI pipeline,
// per-frame-in-flight geometry buffers and the textures ImGui asks for via the
// v1.92 RendererHasTextures protocol. Platform input is fed in by the caller
// (see BMGame) rather than through imgui_impl_glfw.
class ImguiVulkanUtilities
{
public:
	ImguiVulkanUtilities(BMDevice& Device, vk::Format ColorFormat, uint32_t FramesInFlight);
	~ImguiVulkanUtilities();

	ImguiVulkanUtilities(const ImguiVulkanUtilities &) = delete;
	ImguiVulkanUtilities &operator=(const ImguiVulkanUtilities &) = delete;
	ImguiVulkanUtilities(ImguiVulkanUtilities &&) = delete;
	ImguiVulkanUtilities &operator=(ImguiVulkanUtilities &&) = delete;

	void Init(float Width, float Height);
	void InitResources();
	void SetStyle(uint32_t Index);

	// Registers an externally owned image view (shader-read-only layout) so it
	// can be shown with ImGui::Image. The view must outlive this object.
	ImTextureID AddTexture(vk::ImageView ImageView);

	// Per-frame call order:
	//   NewFrame -> build widgets -> Render -> (fence wait) UpdateBuffers -> DrawFrame
	void NewFrame(ImVec2 DisplaySize, ImVec2 FramebufferScale, float DeltaTime);
	void Render();
	void UpdateBuffers(uint32_t FrameIndex);
	void DrawFrame(const vk::raii::CommandBuffer& CommandBuffer, uint32_t FrameIndex, vk::ImageView TargetView, vk::Extent2D TargetExtent);

	void HandleKey(int Key, int Scancode, int Action, int Mods);
	void HandleMousePos(float X, float Y);
	void HandleMouseButton(int Button, bool Pressed);
	void HandleMouseScroll(float XOffset, float YOffset);
	void HandleFocus(bool Focused);
	void CharPressed(uint32_t Key);
	bool GetWantKeyCapture() const;
	bool GetWantMouseCapture() const;
	bool GetWantTextInput() const;

private:
	struct FrameGeometry
	{
		vk::raii::DeviceMemory VertexMemory = nullptr;
		vk::raii::Buffer VertexBuffer = nullptr;
		vk::DeviceSize VertexSize = 0;
		vk::raii::DeviceMemory IndexMemory = nullptr;
		vk::raii::Buffer IndexBuffer = nullptr;
		vk::DeviceSize IndexSize = 0;
	};

	// GPU side of an ImTextureData (stored in its BackendUserData)
	struct TextureResource
	{
		vk::raii::DeviceMemory Memory = nullptr;
		vk::raii::Image Image = nullptr;
		vk::raii::ImageView View = nullptr;
		vk::raii::DescriptorSet DescriptorSet = nullptr;
	};

	void UpdateTexture(ImTextureData* Texture);
	void UploadTextureRegion(ImTextureData* Texture, const TextureResource& Resource, int X, int Y, int Width, int Height, vk::ImageLayout OldLayout);
	void DestroyTexture(ImTextureData* Texture);
	vk::raii::DescriptorSet AllocateTextureDescriptor(vk::ImageView ImageView);
	void SetupRenderState(const vk::raii::CommandBuffer& CommandBuffer, const FrameGeometry& Geometry, const ImDrawData* DrawData, vk::Extent2D TargetExtent);

	BMDevice& mDevice;
	vk::Format mColorFormat = vk::Format::eUndefined;

	std::vector<FrameGeometry> mFrames;

	vk::raii::Sampler mSampler = nullptr;
	vk::raii::PipelineCache mPipelineCache = nullptr;
	vk::raii::DescriptorSetLayout mDescriptorSetLayout = nullptr;
	vk::raii::PipelineLayout mPipelineLayout = nullptr;
	vk::raii::Pipeline mPipeline = nullptr;
	vk::raii::DescriptorPool mDescriptorPool = nullptr;

	// Declared after the pool so descriptor sets are freed before it
	std::vector<std::unique_ptr<TextureResource>> mTextures;
	std::vector<vk::raii::DescriptorSet> mUserTextureSets;

	ImGuiStyle mVulkanStyle;

	struct PushConstBlock
	{
		glm::vec2 mScale;
		glm::vec2 mTranslate;
	} mPushConstBlock{};
};
