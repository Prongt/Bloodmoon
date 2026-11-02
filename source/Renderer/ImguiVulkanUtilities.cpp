#include "BMImage.h"
#include "Renderer/IMGUIVulkanUtil.h"

ImguiVulkanUtilities::ImguiVulkanUtilities(BMDevice& Device)
	: mDevice(Device)
{
	constexpr vk::MemoryPropertyFlags HostVisibleCoherent =
		vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent;
	
	mDevice.CreateBuffer(vk::DeviceSize{1},
	                     vk::BufferUsageFlagBits::eVertexBuffer,
	                     HostVisibleCoherent,
	                     mVertexBuffer,
	                     mVertexBufferMemory);

	mDevice.CreateBuffer(vk::DeviceSize{1},
	                     vk::BufferUsageFlagBits::eIndexBuffer,
	                     HostVisibleCoherent,
	                     mIndexBuffer,
	                     mIndexBufferMemory);

	
	mRenderingCreateInfo.colorAttachmentCount = 1;
	mRenderingCreateInfo.pColorAttachmentFormats = &mColorFormat;
}

ImguiVulkanUtilities::~ImguiVulkanUtilities()
{
	if (mDevice.GetDevice() != nullptr)
	{
		mDevice.GetDevice().waitIdle();
	}
}

void ImguiVulkanUtilities::Init(const float Width, const float Height)
{
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	
	ImGuiIO& Io = ImGui::GetIO();
	Io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
	
	Io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
	
	Io.DisplaySize = ImVec2(Width, Height);
	Io.DisplayFramebufferScale = ImVec2(1.0f, 1.0f);
	
	mVulkanStyle = ImGui::GetStyle();
	mVulkanStyle.Colors[ImGuiCol_TitleBg] = ImVec4(1.0f, 0.0f, 0.0f, 0.6f);
	mVulkanStyle.Colors[ImGuiCol_TitleBgActive] = ImVec4(1.0f, 0.0f, 0.0f, 0.8f);
	mVulkanStyle.Colors[ImGuiCol_MenuBarBg] = ImVec4(1.0f, 0.0f, 0.0f, 0.4f);
	mVulkanStyle.Colors[ImGuiCol_Header] = ImVec4(1.0f, 0.0f, 0.0f, 0.4f);
	mVulkanStyle.Colors[ImGuiCol_CheckMark] = ImVec4(0.0f, 1.0f, 0.0f, 1.0f);
	
	SetStyle(0);
}

void ImguiVulkanUtilities::InitResources()
{
	constexpr vk::SamplerCreateInfo SamplerInfo{
		.magFilter = vk::Filter::eLinear,
		.minFilter = vk::Filter::eLinear,
		.mipmapMode = vk::SamplerMipmapMode::eLinear,
		.addressModeU = vk::SamplerAddressMode::eClampToEdge,
		.addressModeV = vk::SamplerAddressMode::eClampToEdge,
		.addressModeW = vk::SamplerAddressMode::eClampToEdge,
		.borderColor = vk::BorderColor::eFloatOpaqueWhite,
	};
	
	mSampler = mDevice.GetDevice().createSampler(SamplerInfo);

	constexpr vk::DescriptorPoolSize PoolSize{
		.type = vk::DescriptorType::eCombinedImageSampler
	};

	const vk::DescriptorPoolCreateInfo PoolCreateInfo{
		.flags = vk::DescriptorPoolCreateFlagBits::eFreeDescriptorSet,
		.maxSets = 2,
		.poolSizeCount = 1,
		.pPoolSizes = &PoolSize,
	};
	
	mDescriptorPool = mDevice.GetDevice().createDescriptorPool(PoolCreateInfo);

	constexpr vk::DescriptorSetLayoutBinding Binding{
		.binding = 0,
		.descriptorType = vk::DescriptorType::eCombinedImageSampler,
		.descriptorCount = 1,
		.stageFlags = vk::ShaderStageFlagBits::eFragment
	};
	
	const vk::DescriptorSetLayoutCreateInfo LayoutInfo{
		.bindingCount = 1,
		.pBindings = &Binding
	};
	
	mDescriptorSetLayout = mDevice.GetDevice().createDescriptorSetLayout(LayoutInfo);
	
	const vk::DescriptorSetLayout Layouts[] = {mDescriptorSetLayout};
	const vk::DescriptorSetAllocateInfo AllocInfo{
		.descriptorPool = mDescriptorPool,
		.descriptorSetCount = 1,
		.pSetLayouts = Layouts
	};
	
	mDescriptorSet = std::move(mDevice.GetDevice().allocateDescriptorSets(AllocInfo).front());
	
	const vk::DescriptorImageInfo ImageInfo{
		.sampler = mSampler,
		.imageView = mFontImageView,
		.imageLayout = vk::ImageLayout::eShaderReadOnlyOptimal
	};
	
	const vk::WriteDescriptorSet WriteSet{
		.dstSet = mDescriptorSet,
		.dstBinding = 0,
		.descriptorCount = 1,
		.descriptorType = vk::DescriptorType::eCombinedImageSampler,
		.pImageInfo = &ImageInfo
	};
	
	mDevice.GetDevice().updateDescriptorSets(WriteSet, {});

	constexpr vk::PipelineCacheCreateInfo PipelineCacheInfo {};
	mPipelineCache = mDevice.GetDevice().createPipelineCache(PipelineCacheInfo);

	constexpr vk::PushConstantRange PushConstantRange{
		.stageFlags = vk::ShaderStageFlagBits::eVertex,
		.offset = 0,
		.size = sizeof(mPushConstBlock)
	};

	const vk::DescriptorSetLayout SetLayouts[] = {mDescriptorSetLayout};
	
	const vk::PipelineLayoutCreateInfo PipelineLayoutInfo{
		.setLayoutCount = 1,
		.pSetLayouts = SetLayouts,
		.pushConstantRangeCount = 1,
		.pPushConstantRanges = &PushConstantRange
	};
	
	mPipelineLayout = mDevice.GetDevice().createPipelineLayout(PipelineLayoutInfo);
	
}

void ImguiVulkanUtilities::SetStyle(const uint32_t Index)
{
	ImGuiStyle& Style = ImGui::GetStyle();

	switch (Index)
	{
		case 0:
			Style = mVulkanStyle;
			break;
		case 1:
			ImGui::StyleColorsClassic();
			break;
		case 2:
			ImGui::StyleColorsDark();
			break;
		case 3:
			ImGui::StyleColorsLight();
			break;
		default: 
			throw std::runtime_error("Unknown ImGui style index");
	}
}

void ImguiVulkanUtilities::UpdateTexture(ImTextureData* Texture)
{
    if (Texture->Status != ImTextureStatus_WantCreate && Texture->Status != ImTextureStatus_WantUpdates)
    {
	    return;
    }
	
    const int TexWidth = Texture->Width;
    const int TexHeight = Texture->Height;
    const unsigned char* FontData = static_cast<unsigned char*>(Texture->Pixels);
    if (!FontData)
    {
	    return;
    }

    const vk::DeviceSize UploadSize = static_cast<vk::DeviceSize>(TexWidth * TexHeight * Texture->BytesPerPixel);
    const vk::Format Format = Texture->BytesPerPixel == 4 ? vk::Format::eR8G8B8A8Unorm : vk::Format::eR8Unorm;

    if (Texture->Status == ImTextureStatus_WantCreate)
    {
	    std::tie(mFontImage, mFontImageMemory) = BMImage::CreateImage(
													   mDevice,
													   static_cast<uint32_t>(TexWidth),
													   static_cast<uint32_t>(TexHeight),
													   Format,
													   vk::ImageTiling::eOptimal,
													   vk::ImageUsageFlagBits::eTransferDst | vk::ImageUsageFlagBits::eSampled,
													   vk::MemoryPropertyFlagBits::eDeviceLocal
													   );
    
    	mFontImageView = BMImage::CreateImageView(mDevice, mFontImage, Format, vk::ImageAspectFlagBits::eColor);
    }
	
    vk::raii::Buffer StagingBuffer = nullptr;
    vk::raii::DeviceMemory StagingBufferMemory = nullptr;
    
    mDevice.CreateBuffer(UploadSize, vk::BufferUsageFlagBits::eTransferSrc,
    	vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent,
    	StagingBuffer, StagingBufferMemory);

    
    // Copy data to staging buffer
    void* Data = StagingBufferMemory.mapMemory(0, UploadSize);
    std::memcpy(Data, FontData, static_cast<size_t>(UploadSize));
    StagingBufferMemory.unmapMemory();
	
	// Transition image layout and copy data
	const vk::raii::CommandBuffer CommandBuffer = mDevice.BeginSingleTimeCommands();
	BMImage::TransitionImageLayout(CommandBuffer, mFontImage, vk::ImageLayout::eUndefined, vk::ImageLayout::eTransferDstOptimal, vk::ImageAspectFlagBits::eColor);
	BMImage::CopyBufferToImage(CommandBuffer, StagingBuffer, mFontImage, static_cast<uint32_t>(TexWidth), static_cast<uint32_t>(TexHeight));
	BMImage::TransitionImageLayout(CommandBuffer, mFontImage, vk::ImageLayout::eTransferDstOptimal, vk::ImageLayout::eShaderReadOnlyOptimal, vk::ImageAspectFlagBits::eColor);
	mDevice.EndSingleTimeCommands(CommandBuffer);

	// Store descriptor set handle as the ImTextureID
	// In this implementation, we use a single descriptor set for the font atlas
	Texture->SetTexID((ImTextureID)(intptr_t)(VkDescriptorSet)*mDescriptorSet);
	Texture->SetStatus(ImTextureStatus_OK);

}
bool ImguiVulkanUtilities::NewFrame() {}
void ImguiVulkanUtilities::UpdateBuffers() {}
void ImguiVulkanUtilities::DrawFrame(vk::raii::CommandBuffer& CommandBuffer) {}
void ImguiVulkanUtilities::HandleKey(int Key, int Scancode, int Action, int Mods) {}
void ImguiVulkanUtilities::HandleMousePos(float X, float Y) {}
void ImguiVulkanUtilities::HandleMouseButton(int Button, bool Pressed) {}
bool ImguiVulkanUtilities::GetWantKeyCapture() {}
void ImguiVulkanUtilities::CharPressed(uint32_t Key) {}
