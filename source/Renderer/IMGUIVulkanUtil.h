#pragma once

#include "Core/BMPCH.h"
#include "Renderer/BMDevice.h"

#include <imgui.h>

// The pipeline/descriptor/font members below are scaffolding for the backend
// methods that are not implemented yet; -Wunused-private-field (part of
// -Wall, and warnings are errors) fires for fields with no use in this
// translation unit. Remove this suppression as the methods get implemented.
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunused-private-field"

class ImguiVulkanUtilities
{
public:
	ImguiVulkanUtilities(BMDevice& Device);
	~ImguiVulkanUtilities();

	ImguiVulkanUtilities(const ImguiVulkanUtilities &) = delete;
	ImguiVulkanUtilities &operator=(const ImguiVulkanUtilities &) = delete;
	ImguiVulkanUtilities(ImguiVulkanUtilities &&) = delete;
	ImguiVulkanUtilities &operator=(ImguiVulkanUtilities &&) = delete;

	void Init(float Width, float Height);
	void InitResources();
	void SetStyle(uint32_t Index);
	void UpdateTexture(ImTextureData* Texture);

	bool NewFrame();
	void UpdateBuffers();
	void DrawFrame(vk::raii::CommandBuffer& CommandBuffer);

	void HandleKey(int Key, int Scancode, int Action, int Mods);
	void HandleMousePos(float X, float Y);
	void HandleMouseButton(int Button, bool Pressed);
	bool GetWantKeyCapture();
	void CharPressed(uint32_t Key);

private:
	BMDevice& mDevice;

	vk::raii::DeviceMemory mVertexBufferMemory = nullptr;
	vk::raii::Buffer mVertexBuffer = nullptr;
	uint32_t mVertexCount = 0;
	vk::raii::DeviceMemory mIndexBufferMemory = nullptr;
	vk::raii::Buffer mIndexBuffer = nullptr;
	uint32_t mIndexCount = 0;
	vk::raii::Image mFontImage = nullptr;
	vk::raii::DeviceMemory mFontImageMemory = nullptr;
	vk::ImageView mFontImageView = nullptr;

	vk::raii::Sampler mSampler = nullptr;
	vk::raii::PipelineCache mPipelineCache = nullptr;
	vk::raii::PipelineLayout mPipelineLayout = nullptr;
	vk::raii::Pipeline mPipeline = nullptr;
	vk::raii::DescriptorPool mDescriptorPool = nullptr;
	vk::raii::DescriptorSetLayout mDescriptorSetLayout = nullptr;
	vk::raii::DescriptorSet mDescriptorSet = nullptr;

	ImGuiStyle mVulkanStyle;

	struct PushConstBlock
	{
		glm::vec2 mScale;
		glm::vec2 mTranslate;
	} mPushConstBlock;

	bool mBufferUpdateRequired = false;

	vk::PipelineRenderingCreateInfo mRenderingCreateInfo{};
	vk::Format mColorFormat = vk::Format::eB8G8R8A8Unorm;
};

#pragma clang diagnostic pop
