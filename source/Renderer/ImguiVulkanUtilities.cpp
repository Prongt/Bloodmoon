#include "Renderer/IMGUIVulkanUtil.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <fstream>

#include "BMImage.h"

// Upper bound on textures ImGui can reference at once (font atlas pages plus
// any images registered through AddTexture)
static constexpr uint32_t MaxTextureDescriptors = 64;

static std::vector<char> ReadShaderFile(const std::string& Filepath)
{
	std::ifstream File(Filepath, std::ios::ate | std::ios::binary);
	if (!File.is_open())
	{
		throw std::runtime_error("Failed to open file: " + Filepath);
	}

	const std::streampos EndPos = File.tellg();
	if (EndPos == std::streampos(-1))
	{
		throw std::runtime_error("Failed to determine file size: " + Filepath);
	}
	const std::streamsize FileSize = EndPos;
	std::vector<char> Buffer(static_cast<std::vector<char>::size_type>(FileSize));

	File.seekg(0);
	File.read(Buffer.data(), FileSize);
	if (File.gcount() != FileSize)
	{
		throw std::runtime_error("Failed to read entire file: " + Filepath);
	}
	return Buffer;
}

static bool IsSrgbFormat(const vk::Format Format)
{
	switch (Format)
	{
		case vk::Format::eB8G8R8A8Srgb:
		case vk::Format::eR8G8B8A8Srgb:
		case vk::Format::eA8B8G8R8SrgbPack32:
			return true;
		default:
			return false;
	}
}

// The ImTextureID of every texture is the VkDescriptorSet that binds it
static ImTextureID ToTextureID(const vk::DescriptorSet Set)
{
	return static_cast<ImTextureID>(reinterpret_cast<uintptr_t>(static_cast<VkDescriptorSet>(Set)));
}

static vk::DescriptorSet FromTextureID(const ImTextureID TextureID)
{
	return vk::DescriptorSet{reinterpret_cast<VkDescriptorSet>(static_cast<uintptr_t>(TextureID))};
}

static void TransitionTexture(const vk::raii::CommandBuffer& CommandBuffer, const vk::Image Image, const vk::ImageLayout OldLayout, const vk::ImageLayout NewLayout)
{
	vk::ImageMemoryBarrier2 Barrier{
		.oldLayout = OldLayout,
		.newLayout = NewLayout,
		.srcQueueFamilyIndex = vk::QueueFamilyIgnored,
		.dstQueueFamilyIndex = vk::QueueFamilyIgnored,
		.image = Image,
		.subresourceRange = vk::ImageSubresourceRange{
			.aspectMask = vk::ImageAspectFlagBits::eColor,
			.baseMipLevel = 0,
			.levelCount = 1,
			.baseArrayLayer = 0,
			.layerCount = 1,
		},
	};

	if (OldLayout == vk::ImageLayout::eTransferDstOptimal)
	{
		Barrier.srcStageMask = vk::PipelineStageFlagBits2::eTransfer;
		Barrier.srcAccessMask = vk::AccessFlagBits2::eTransferWrite;
	}
	else if (OldLayout == vk::ImageLayout::eShaderReadOnlyOptimal)
	{
		// Write-after-read: an execution dependency on the fragment reads is enough
		Barrier.srcStageMask = vk::PipelineStageFlagBits2::eFragmentShader;
	}

	if (NewLayout == vk::ImageLayout::eTransferDstOptimal)
	{
		Barrier.dstStageMask = vk::PipelineStageFlagBits2::eTransfer;
		Barrier.dstAccessMask = vk::AccessFlagBits2::eTransferWrite;
	}
	else
	{
		Barrier.dstStageMask = vk::PipelineStageFlagBits2::eFragmentShader;
		Barrier.dstAccessMask = vk::AccessFlagBits2::eShaderRead;
	}

	const vk::DependencyInfo DependencyInfo{
		.imageMemoryBarrierCount = 1,
		.pImageMemoryBarriers = &Barrier,
	};
	CommandBuffer.pipelineBarrier2(DependencyInfo);
}

static ImGuiKey GlfwKeyToImGuiKey(const int Key)
{
	if (Key >= GLFW_KEY_A && Key <= GLFW_KEY_Z)
	{
		return static_cast<ImGuiKey>(ImGuiKey_A + (Key - GLFW_KEY_A));
	}
	if (Key >= GLFW_KEY_0 && Key <= GLFW_KEY_9)
	{
		return static_cast<ImGuiKey>(ImGuiKey_0 + (Key - GLFW_KEY_0));
	}
	if (Key >= GLFW_KEY_F1 && Key <= GLFW_KEY_F24)
	{
		return static_cast<ImGuiKey>(ImGuiKey_F1 + (Key - GLFW_KEY_F1));
	}
	if (Key >= GLFW_KEY_KP_0 && Key <= GLFW_KEY_KP_9)
	{
		return static_cast<ImGuiKey>(ImGuiKey_Keypad0 + (Key - GLFW_KEY_KP_0));
	}

	switch (Key)
	{
		case GLFW_KEY_TAB: return ImGuiKey_Tab;
		case GLFW_KEY_LEFT: return ImGuiKey_LeftArrow;
		case GLFW_KEY_RIGHT: return ImGuiKey_RightArrow;
		case GLFW_KEY_UP: return ImGuiKey_UpArrow;
		case GLFW_KEY_DOWN: return ImGuiKey_DownArrow;
		case GLFW_KEY_PAGE_UP: return ImGuiKey_PageUp;
		case GLFW_KEY_PAGE_DOWN: return ImGuiKey_PageDown;
		case GLFW_KEY_HOME: return ImGuiKey_Home;
		case GLFW_KEY_END: return ImGuiKey_End;
		case GLFW_KEY_INSERT: return ImGuiKey_Insert;
		case GLFW_KEY_DELETE: return ImGuiKey_Delete;
		case GLFW_KEY_BACKSPACE: return ImGuiKey_Backspace;
		case GLFW_KEY_SPACE: return ImGuiKey_Space;
		case GLFW_KEY_ENTER: return ImGuiKey_Enter;
		case GLFW_KEY_ESCAPE: return ImGuiKey_Escape;
		case GLFW_KEY_APOSTROPHE: return ImGuiKey_Apostrophe;
		case GLFW_KEY_COMMA: return ImGuiKey_Comma;
		case GLFW_KEY_MINUS: return ImGuiKey_Minus;
		case GLFW_KEY_PERIOD: return ImGuiKey_Period;
		case GLFW_KEY_SLASH: return ImGuiKey_Slash;
		case GLFW_KEY_SEMICOLON: return ImGuiKey_Semicolon;
		case GLFW_KEY_EQUAL: return ImGuiKey_Equal;
		case GLFW_KEY_LEFT_BRACKET: return ImGuiKey_LeftBracket;
		case GLFW_KEY_BACKSLASH: return ImGuiKey_Backslash;
		case GLFW_KEY_RIGHT_BRACKET: return ImGuiKey_RightBracket;
		case GLFW_KEY_GRAVE_ACCENT: return ImGuiKey_GraveAccent;
		case GLFW_KEY_CAPS_LOCK: return ImGuiKey_CapsLock;
		case GLFW_KEY_SCROLL_LOCK: return ImGuiKey_ScrollLock;
		case GLFW_KEY_NUM_LOCK: return ImGuiKey_NumLock;
		case GLFW_KEY_PRINT_SCREEN: return ImGuiKey_PrintScreen;
		case GLFW_KEY_PAUSE: return ImGuiKey_Pause;
		case GLFW_KEY_KP_DECIMAL: return ImGuiKey_KeypadDecimal;
		case GLFW_KEY_KP_DIVIDE: return ImGuiKey_KeypadDivide;
		case GLFW_KEY_KP_MULTIPLY: return ImGuiKey_KeypadMultiply;
		case GLFW_KEY_KP_SUBTRACT: return ImGuiKey_KeypadSubtract;
		case GLFW_KEY_KP_ADD: return ImGuiKey_KeypadAdd;
		case GLFW_KEY_KP_ENTER: return ImGuiKey_KeypadEnter;
		case GLFW_KEY_KP_EQUAL: return ImGuiKey_KeypadEqual;
		case GLFW_KEY_LEFT_SHIFT: return ImGuiKey_LeftShift;
		case GLFW_KEY_LEFT_CONTROL: return ImGuiKey_LeftCtrl;
		case GLFW_KEY_LEFT_ALT: return ImGuiKey_LeftAlt;
		case GLFW_KEY_LEFT_SUPER: return ImGuiKey_LeftSuper;
		case GLFW_KEY_RIGHT_SHIFT: return ImGuiKey_RightShift;
		case GLFW_KEY_RIGHT_CONTROL: return ImGuiKey_RightCtrl;
		case GLFW_KEY_RIGHT_ALT: return ImGuiKey_RightAlt;
		case GLFW_KEY_RIGHT_SUPER: return ImGuiKey_RightSuper;
		case GLFW_KEY_MENU: return ImGuiKey_Menu;
		default: return ImGuiKey_None;
	}
}

ImguiVulkanUtilities::ImguiVulkanUtilities(BMDevice& Device, const vk::Format ColorFormat, const uint32_t FramesInFlight)
	: mDevice(Device)
	, mColorFormat(ColorFormat)
{
	// One vertex/index buffer pair per frame in flight so the CPU never
	// rewrites geometry the GPU may still be reading. Buffers are created
	// lazily in UpdateBuffers once the required size is known.
	mFrames.resize(FramesInFlight);
}

ImguiVulkanUtilities::~ImguiVulkanUtilities()
{
	if (mDevice.GetDevice() != nullptr)
	{
		mDevice.GetDevice().waitIdle();
	}

	if (ImGui::GetCurrentContext() != nullptr)
	{
		// Hand every texture back to ImGui as destroyed before tearing down
		for (ImTextureData* Texture : ImGui::GetPlatformIO().Textures)
		{
			if (Texture->RefCount == 1)
			{
				DestroyTexture(Texture);
			}
		}

		ImGuiIO& Io = ImGui::GetIO();
		Io.BackendRendererName = nullptr;
		Io.BackendFlags &= ~(ImGuiBackendFlags_RendererHasTextures | ImGuiBackendFlags_RendererHasVtxOffset);
		ImGui::DestroyContext();
	}
}

void ImguiVulkanUtilities::Init(const float Width, const float Height)
{
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();

	ImGuiIO& Io = ImGui::GetIO();
	Io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

	Io.BackendRendererName = "Bloodmoon Vulkan";
	Io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
	// DrawFrame honours ImDrawCmd::VtxOffset, so large meshes work with 16-bit indices
	Io.BackendFlags |= ImGuiBackendFlags_RendererHasVtxOffset;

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
		.type = vk::DescriptorType::eCombinedImageSampler,
		.descriptorCount = MaxTextureDescriptors,
	};

	const vk::DescriptorPoolCreateInfo PoolCreateInfo{
		.flags = vk::DescriptorPoolCreateFlagBits::eFreeDescriptorSet,
		.maxSets = MaxTextureDescriptors,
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

	// Texture descriptor sets are allocated per texture in UpdateTexture /
	// AddTexture (ImGuiBackendFlags_RendererHasTextures protocol).

	constexpr vk::PipelineCacheCreateInfo PipelineCacheInfo {};
	mPipelineCache = mDevice.GetDevice().createPipelineCache(PipelineCacheInfo);

	constexpr vk::PushConstantRange PushConstantRange{
		.stageFlags = vk::ShaderStageFlagBits::eVertex,
		.offset = 0,
		.size = sizeof(PushConstBlock)
	};

	const vk::DescriptorSetLayout SetLayouts[] = {mDescriptorSetLayout};

	const vk::PipelineLayoutCreateInfo PipelineLayoutInfo{
		.setLayoutCount = 1,
		.pSetLayouts = SetLayouts,
		.pushConstantRangeCount = 1,
		.pPushConstantRanges = &PushConstantRange
	};

	mPipelineLayout = mDevice.GetDevice().createPipelineLayout(PipelineLayoutInfo);

	// Create the graphics pipeline with dynamic rendering. The pipeline is
	// tailored for UI rendering: triangle list, no culling, no depth testing,
	// alpha blending, and dynamic viewport/scissor.
	const std::vector<char> VertexShaderCode = ReadShaderFile("shaders/ImguiShader.vert.spv");
	const std::vector<char> FragmentShaderCode = ReadShaderFile("shaders/ImguiShader.frag.spv");

	const vk::ShaderModuleCreateInfo VertexModuleInfo{
		.codeSize = VertexShaderCode.size(),
		.pCode = reinterpret_cast<const uint32_t*>(VertexShaderCode.data()),
	};
	const vk::ShaderModuleCreateInfo FragmentModuleInfo{
		.codeSize = FragmentShaderCode.size(),
		.pCode = reinterpret_cast<const uint32_t*>(FragmentShaderCode.data()),
	};
	vk::raii::ShaderModule VertexShaderModule = mDevice.GetDevice().createShaderModule(VertexModuleInfo);
	vk::raii::ShaderModule FragmentShaderModule = mDevice.GetDevice().createShaderModule(FragmentModuleInfo);

	// ImGui colours are authored in sRGB. When the target is an sRGB format the
	// hardware encodes on write, so the vertex shader must linearize first.
	const vk::Bool32 LinearizeColour = IsSrgbFormat(mColorFormat) ? vk::True : vk::False;
	const vk::SpecializationMapEntry SpecializationEntry{
		.constantID = 0,
		.offset = 0,
		.size = sizeof(vk::Bool32),
	};
	const vk::SpecializationInfo VertexSpecialization{
		.mapEntryCount = 1,
		.pMapEntries = &SpecializationEntry,
		.dataSize = sizeof(vk::Bool32),
		.pData = &LinearizeColour,
	};

	const vk::PipelineShaderStageCreateInfo ShaderStages[2]{
		{
			.stage = vk::ShaderStageFlagBits::eVertex,
			.module = *VertexShaderModule,
			.pName = "main",
			.pSpecializationInfo = &VertexSpecialization,
		},
		{
			.stage = vk::ShaderStageFlagBits::eFragment,
			.module = *FragmentShaderModule,
			.pName = "main",
		},
	};

	// ImDrawVert layout: ImVec2 pos, ImVec2 uv, ImU32 col (packed RGBA)
	const vk::VertexInputBindingDescription BindingDescription{
		.binding = 0,
		.stride = static_cast<uint32_t>(sizeof(ImDrawVert)),
		.inputRate = vk::VertexInputRate::eVertex,
	};
	const std::array<vk::VertexInputAttributeDescription, 3> AttributeDescriptions{{
		{
			.location = 0,
			.binding = 0,
			.format = vk::Format::eR32G32Sfloat,
			.offset = static_cast<uint32_t>(offsetof(ImDrawVert, pos)),
		},
		{
			.location = 1,
			.binding = 0,
			.format = vk::Format::eR32G32Sfloat,
			.offset = static_cast<uint32_t>(offsetof(ImDrawVert, uv)),
		},
		{
			.location = 2,
			.binding = 0,
			.format = vk::Format::eR8G8B8A8Unorm,
			.offset = static_cast<uint32_t>(offsetof(ImDrawVert, col)),
		},
	}};
	const vk::PipelineVertexInputStateCreateInfo VertexInputInfo{
		.vertexBindingDescriptionCount = 1,
		.pVertexBindingDescriptions = &BindingDescription,
		.vertexAttributeDescriptionCount = static_cast<uint32_t>(AttributeDescriptions.size()),
		.pVertexAttributeDescriptions = AttributeDescriptions.data(),
	};

	const vk::PipelineInputAssemblyStateCreateInfo InputAssemblyInfo{
		.topology = vk::PrimitiveTopology::eTriangleList,
		.primitiveRestartEnable = VK_FALSE,
	};

	// Viewport and scissor are dynamic, set per draw call
	const vk::PipelineViewportStateCreateInfo ViewportStateInfo{
		.viewportCount = 1,
		.scissorCount = 1,
	};

	const vk::PipelineRasterizationStateCreateInfo RasterizationInfo{
		.depthClampEnable = VK_FALSE,
		.rasterizerDiscardEnable = VK_FALSE,
		.polygonMode = vk::PolygonMode::eFill,
		.cullMode = vk::CullModeFlagBits::eNone,
		.frontFace = vk::FrontFace::eCounterClockwise,
		.depthBiasEnable = VK_FALSE,
		.lineWidth = 1.0f,
	};

	const vk::PipelineMultisampleStateCreateInfo MultisampleInfo{
		.rasterizationSamples = vk::SampleCountFlagBits::e1,
		.sampleShadingEnable = VK_FALSE,
	};

	// Alpha blending so the UI composites over the scene
	const vk::PipelineColorBlendAttachmentState ColorBlendAttachment{
		.blendEnable = VK_TRUE,
		.srcColorBlendFactor = vk::BlendFactor::eSrcAlpha,
		.dstColorBlendFactor = vk::BlendFactor::eOneMinusSrcAlpha,
		.colorBlendOp = vk::BlendOp::eAdd,
		.srcAlphaBlendFactor = vk::BlendFactor::eOne,
		.dstAlphaBlendFactor = vk::BlendFactor::eOneMinusSrcAlpha,
		.alphaBlendOp = vk::BlendOp::eAdd,
		.colorWriteMask = vk::ColorComponentFlagBits::eR | vk::ColorComponentFlagBits::eG |
		                  vk::ColorComponentFlagBits::eB | vk::ColorComponentFlagBits::eA,
	};
	const vk::PipelineColorBlendStateCreateInfo ColorBlendInfo{
		.logicOpEnable = VK_FALSE,
		.attachmentCount = 1,
		.pAttachments = &ColorBlendAttachment,
	};

	const std::array<vk::DynamicState, 2> DynamicStates{
		vk::DynamicState::eViewport,
		vk::DynamicState::eScissor,
	};
	const vk::PipelineDynamicStateCreateInfo DynamicStateInfo{
		.dynamicStateCount = static_cast<uint32_t>(DynamicStates.size()),
		.pDynamicStates = DynamicStates.data(),
	};

	// Dynamic rendering: one color attachment, no depth attachment (the UI is
	// an overlay and does not depth-test)
	const vk::StructureChain<vk::GraphicsPipelineCreateInfo, vk::PipelineRenderingCreateInfo> PipelineCreateInfoChain = {
		{
			.stageCount = 2,
			.pStages = ShaderStages,
			.pVertexInputState = &VertexInputInfo,
			.pInputAssemblyState = &InputAssemblyInfo,
			.pViewportState = &ViewportStateInfo,
			.pRasterizationState = &RasterizationInfo,
			.pMultisampleState = &MultisampleInfo,
			.pDepthStencilState = nullptr,
			.pColorBlendState = &ColorBlendInfo,
			.pDynamicState = &DynamicStateInfo,
			.layout = *mPipelineLayout,
			.basePipelineIndex = -1,
		},
		{
			.colorAttachmentCount = 1,
			.pColorAttachmentFormats = &mColorFormat,
		},
	};

	mPipeline = mDevice.GetDevice().createGraphicsPipeline(
		mPipelineCache, PipelineCreateInfoChain.get<vk::GraphicsPipelineCreateInfo>());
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

vk::raii::DescriptorSet ImguiVulkanUtilities::AllocateTextureDescriptor(const vk::ImageView ImageView)
{
	const vk::DescriptorSetLayout Layouts[] = {*mDescriptorSetLayout};
	const vk::DescriptorSetAllocateInfo AllocInfo{
		.descriptorPool = *mDescriptorPool,
		.descriptorSetCount = 1,
		.pSetLayouts = Layouts
	};
	vk::raii::DescriptorSet DescriptorSet = std::move(mDevice.GetDevice().allocateDescriptorSets(AllocInfo).front());

	const vk::DescriptorImageInfo ImageInfo{
		.sampler = *mSampler,
		.imageView = ImageView,
		.imageLayout = vk::ImageLayout::eShaderReadOnlyOptimal
	};
	const vk::WriteDescriptorSet WriteSet{
		.dstSet = *DescriptorSet,
		.dstBinding = 0,
		.descriptorCount = 1,
		.descriptorType = vk::DescriptorType::eCombinedImageSampler,
		.pImageInfo = &ImageInfo
	};
	mDevice.GetDevice().updateDescriptorSets(WriteSet, {});

	return DescriptorSet;
}

ImTextureID ImguiVulkanUtilities::AddTexture(const vk::ImageView ImageView)
{
	mUserTextureSets.push_back(AllocateTextureDescriptor(ImageView));
	return ToTextureID(*mUserTextureSets.back());
}

void ImguiVulkanUtilities::UpdateTexture(ImTextureData* Texture)
{
	switch (Texture->Status)
	{
		case ImTextureStatus_WantCreate:
		{
			IM_ASSERT(Texture->TexID == ImTextureID_Invalid && Texture->BackendUserData == nullptr);

			// Alpha8 atlases are expanded to (1,1,1,a) by the view swizzle so
			// the shader can always multiply vertex colour by the sample
			const bool IsAlpha8 = Texture->Format == ImTextureFormat_Alpha8;
			const vk::Format Format = IsAlpha8 ? vk::Format::eR8Unorm : vk::Format::eR8G8B8A8Unorm;

			auto Resource = std::make_unique<TextureResource>();
			std::tie(Resource->Image, Resource->Memory) = BMImage::CreateImage(
				mDevice,
				static_cast<uint32_t>(Texture->Width),
				static_cast<uint32_t>(Texture->Height),
				Format,
				vk::ImageTiling::eOptimal,
				vk::ImageUsageFlagBits::eTransferDst | vk::ImageUsageFlagBits::eSampled,
				vk::MemoryPropertyFlagBits::eDeviceLocal);

			const vk::ImageViewCreateInfo ViewInfo{
				.image = *Resource->Image,
				.viewType = vk::ImageViewType::e2D,
				.format = Format,
				.components = IsAlpha8
					? vk::ComponentMapping{
						.r = vk::ComponentSwizzle::eOne,
						.g = vk::ComponentSwizzle::eOne,
						.b = vk::ComponentSwizzle::eOne,
						.a = vk::ComponentSwizzle::eR,
					}
					: vk::ComponentMapping{},
				.subresourceRange = vk::ImageSubresourceRange{
					.aspectMask = vk::ImageAspectFlagBits::eColor,
					.baseMipLevel = 0,
					.levelCount = 1,
					.baseArrayLayer = 0,
					.layerCount = 1,
				},
			};
			Resource->View = mDevice.GetDevice().createImageView(ViewInfo);
			Resource->DescriptorSet = AllocateTextureDescriptor(*Resource->View);

			UploadTextureRegion(Texture, *Resource, 0, 0, Texture->Width, Texture->Height, vk::ImageLayout::eUndefined);

			Texture->SetTexID(ToTextureID(*Resource->DescriptorSet));
			Texture->BackendUserData = Resource.get();
			mTextures.push_back(std::move(Resource));
			Texture->SetStatus(ImTextureStatus_OK);
			break;
		}
		case ImTextureStatus_WantUpdates:
		{
			// Only the dirty rectangle is re-uploaded; the rest is preserved
			const auto* Resource = static_cast<const TextureResource*>(Texture->BackendUserData);
			const ImTextureRect& Rect = Texture->UpdateRect;
			UploadTextureRegion(Texture, *Resource, Rect.x, Rect.y, Rect.w, Rect.h, vk::ImageLayout::eShaderReadOnlyOptimal);
			Texture->SetStatus(ImTextureStatus_OK);
			break;
		}
		case ImTextureStatus_WantDestroy:
			DestroyTexture(Texture);
			break;
		default:
			break;
	}
}

void ImguiVulkanUtilities::UploadTextureRegion(
	ImTextureData* Texture,
	const TextureResource& Resource,
	const int X,
	const int Y,
	const int Width,
	const int Height,
	const vk::ImageLayout OldLayout)
{
	if (Width <= 0 || Height <= 0)
	{
		return;
	}

	const size_t RowBytes = static_cast<size_t>(Width) * static_cast<size_t>(Texture->BytesPerPixel);
	const vk::DeviceSize UploadSize = RowBytes * static_cast<size_t>(Height);

	vk::raii::Buffer StagingBuffer = nullptr;
	vk::raii::DeviceMemory StagingBufferMemory = nullptr;
	mDevice.CreateBuffer(UploadSize, vk::BufferUsageFlagBits::eTransferSrc,
		vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent,
		StagingBuffer, StagingBufferMemory);

	// Pack the (possibly partial) rows tightly into the staging buffer
	auto* Dst = static_cast<unsigned char*>(StagingBufferMemory.mapMemory(0, UploadSize));
	for (int Row = 0; Row < Height; Row++)
	{
		std::memcpy(Dst + RowBytes * static_cast<size_t>(Row), Texture->GetPixelsAt(X, Y + Row), RowBytes);
	}
	StagingBufferMemory.unmapMemory();

	const vk::raii::CommandBuffer CommandBuffer = mDevice.BeginSingleTimeCommands();
	TransitionTexture(CommandBuffer, *Resource.Image, OldLayout, vk::ImageLayout::eTransferDstOptimal);

	const vk::BufferImageCopy Region{
		.bufferOffset = 0,
		.bufferRowLength = 0,
		.bufferImageHeight = 0,
		.imageSubresource = vk::ImageSubresourceLayers{
			.aspectMask = vk::ImageAspectFlagBits::eColor,
			.mipLevel = 0,
			.baseArrayLayer = 0,
			.layerCount = 1,
		},
		.imageOffset = vk::Offset3D{.x = X, .y = Y, .z = 0},
		.imageExtent = vk::Extent3D{
			.width = static_cast<uint32_t>(Width),
			.height = static_cast<uint32_t>(Height),
			.depth = 1,
		},
	};
	CommandBuffer.copyBufferToImage(*StagingBuffer, *Resource.Image, vk::ImageLayout::eTransferDstOptimal, Region);

	TransitionTexture(CommandBuffer, *Resource.Image, vk::ImageLayout::eTransferDstOptimal, vk::ImageLayout::eShaderReadOnlyOptimal);
	mDevice.EndSingleTimeCommands(CommandBuffer);
}

void ImguiVulkanUtilities::DestroyTexture(ImTextureData* Texture)
{
	const auto* Resource = static_cast<const TextureResource*>(Texture->BackendUserData);
	if (Resource != nullptr)
	{
		std::erase_if(mTextures, [Resource](const std::unique_ptr<TextureResource>& Entry) { return Entry.get() == Resource; });
	}

	Texture->SetTexID(ImTextureID_Invalid);
	Texture->SetStatus(ImTextureStatus_Destroyed);
	Texture->BackendUserData = nullptr;
}

void ImguiVulkanUtilities::NewFrame(const ImVec2 DisplaySize, const ImVec2 FramebufferScale, const float DeltaTime)
{
	ImGuiIO& Io = ImGui::GetIO();
	Io.DisplaySize = DisplaySize;
	Io.DisplayFramebufferScale = FramebufferScale;
	Io.DeltaTime = DeltaTime > 0.0f ? DeltaTime : 1.0f / 60.0f;

	ImGui::NewFrame();
}

void ImguiVulkanUtilities::Render()
{
	ImGui::Render();
}

void ImguiVulkanUtilities::UpdateBuffers(const uint32_t FrameIndex)
{
	const ImDrawData* DrawData = ImGui::GetDrawData();
	if (DrawData == nullptr)
	{
		return;
	}

	// Process texture requests (v1.92+ RendererHasTextures protocol): font
	// atlas creation, incremental glyph uploads and destruction. These are
	// rare, so a device wait keeps them safe against in-flight frames that may
	// still sample the textures.
	if (DrawData->Textures != nullptr)
	{
		const auto NeedsWork = [](const ImTextureData* Texture)
		{
			return Texture->Status == ImTextureStatus_WantCreate ||
			       Texture->Status == ImTextureStatus_WantUpdates ||
			       Texture->Status == ImTextureStatus_WantDestroy;
		};

		if (std::any_of(DrawData->Textures->begin(), DrawData->Textures->end(), NeedsWork))
		{
			mDevice.GetDevice().waitIdle();
			for (ImTextureData* Texture : *DrawData->Textures)
			{
				if (NeedsWork(Texture))
				{
					UpdateTexture(Texture);
				}
			}
		}
	}

	if (DrawData->TotalVtxCount <= 0)
	{
		return;
	}

	FrameGeometry& Geometry = mFrames[FrameIndex];

	const vk::DeviceSize VertexSize = static_cast<vk::DeviceSize>(DrawData->TotalVtxCount) * sizeof(ImDrawVert);
	const vk::DeviceSize IndexSize = static_cast<vk::DeviceSize>(DrawData->TotalIdxCount) * sizeof(ImDrawIdx);

	constexpr vk::MemoryPropertyFlags HostVisibleCoherent =
		vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent;

	// Grow with headroom so a slowly growing UI doesn't reallocate every frame.
	// The fence for this frame index has been waited on, so replacing its
	// buffers cannot race the GPU.
	if (VertexSize > Geometry.VertexSize)
	{
		Geometry.VertexSize = VertexSize + VertexSize / 2;
		mDevice.CreateBuffer(Geometry.VertexSize, vk::BufferUsageFlagBits::eVertexBuffer, HostVisibleCoherent, Geometry.VertexBuffer, Geometry.VertexMemory);
	}
	if (IndexSize > Geometry.IndexSize)
	{
		Geometry.IndexSize = IndexSize + IndexSize / 2;
		mDevice.CreateBuffer(Geometry.IndexSize, vk::BufferUsageFlagBits::eIndexBuffer, HostVisibleCoherent, Geometry.IndexBuffer, Geometry.IndexMemory);
	}

	auto* VtxDst = static_cast<ImDrawVert*>(Geometry.VertexMemory.mapMemory(0, VertexSize));
	auto* IdxDst = static_cast<ImDrawIdx*>(Geometry.IndexMemory.mapMemory(0, IndexSize));

	for (const ImDrawList* CmdList : DrawData->CmdLists)
	{
		std::memcpy(VtxDst, CmdList->VtxBuffer.Data, static_cast<size_t>(CmdList->VtxBuffer.Size) * sizeof(ImDrawVert));
		std::memcpy(IdxDst, CmdList->IdxBuffer.Data, static_cast<size_t>(CmdList->IdxBuffer.Size) * sizeof(ImDrawIdx));
		VtxDst += CmdList->VtxBuffer.Size;
		IdxDst += CmdList->IdxBuffer.Size;
	}

	Geometry.VertexMemory.unmapMemory();
	Geometry.IndexMemory.unmapMemory();
}

void ImguiVulkanUtilities::SetupRenderState(
	const vk::raii::CommandBuffer& CommandBuffer,
	const FrameGeometry& Geometry,
	const ImDrawData* DrawData,
	const vk::Extent2D TargetExtent)
{
	CommandBuffer.bindPipeline(vk::PipelineBindPoint::eGraphics, *mPipeline);

	const vk::DeviceSize Offset = 0;
	CommandBuffer.bindVertexBuffers(0, *Geometry.VertexBuffer, Offset);
	CommandBuffer.bindIndexBuffer(*Geometry.IndexBuffer, 0, sizeof(ImDrawIdx) == 2 ? vk::IndexType::eUint16 : vk::IndexType::eUint32);

	// Viewport covers the framebuffer in pixels (DisplaySize * FramebufferScale)
	const vk::Viewport Viewport{
		.x = 0.0f,
		.y = 0.0f,
		.width = static_cast<float>(TargetExtent.width),
		.height = static_cast<float>(TargetExtent.height),
		.minDepth = 0.0f,
		.maxDepth = 1.0f,
	};
	CommandBuffer.setViewport(0, Viewport);

	// Map ImGui's logical coordinates [DisplayPos, DisplayPos + DisplaySize]
	// into clip space [-1, 1]
	mPushConstBlock.mScale = glm::vec2(2.0f / DrawData->DisplaySize.x, 2.0f / DrawData->DisplaySize.y);
	mPushConstBlock.mTranslate = glm::vec2(
		-1.0f - DrawData->DisplayPos.x * mPushConstBlock.mScale.x,
		-1.0f - DrawData->DisplayPos.y * mPushConstBlock.mScale.y);
	CommandBuffer.pushConstants<PushConstBlock>(*mPipelineLayout, vk::ShaderStageFlagBits::eVertex, 0, mPushConstBlock);
}

void ImguiVulkanUtilities::DrawFrame(
	const vk::raii::CommandBuffer& CommandBuffer,
	const uint32_t FrameIndex,
	const vk::ImageView TargetView,
	const vk::Extent2D TargetExtent)
{
	const ImDrawData* DrawData = ImGui::GetDrawData();
	if (DrawData == nullptr || DrawData->TotalVtxCount <= 0 ||
	    DrawData->DisplaySize.x <= 0.0f || DrawData->DisplaySize.y <= 0.0f ||
	    TargetExtent.width == 0 || TargetExtent.height == 0)
	{
		return;
	}

	const FrameGeometry& Geometry = mFrames[FrameIndex];

	// Second dynamic rendering scope on the swapchain image: load the scene
	// that was just drawn and composite the UI over it. No depth attachment.
	const vk::RenderingAttachmentInfo ColorAttachment{
		.imageView = TargetView,
		.imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
		.loadOp = vk::AttachmentLoadOp::eLoad,
		.storeOp = vk::AttachmentStoreOp::eStore,
	};
	const vk::RenderingInfo RenderingInfo{
		.renderArea = vk::Rect2D{
			.offset = vk::Offset2D{.x = 0, .y = 0},
			.extent = TargetExtent,
		},
		.layerCount = 1,
		.colorAttachmentCount = 1,
		.pColorAttachments = &ColorAttachment,
	};
	CommandBuffer.beginRendering(RenderingInfo);

	SetupRenderState(CommandBuffer, Geometry, DrawData, TargetExtent);

	// Clip rects are in logical coordinates; project them into framebuffer pixels
	const ImVec2 ClipOffset = DrawData->DisplayPos;
	const ImVec2 ClipScale = DrawData->FramebufferScale;
	const float TargetWidth = static_cast<float>(TargetExtent.width);
	const float TargetHeight = static_cast<float>(TargetExtent.height);

	uint32_t GlobalVertexOffset = 0;
	uint32_t GlobalIndexOffset = 0;
	for (const ImDrawList* CmdList : DrawData->CmdLists)
	{
		for (const ImDrawCmd& Cmd : CmdList->CmdBuffer)
		{
			if (Cmd.UserCallback != nullptr)
			{
				if (Cmd.UserCallback == ImDrawCallback_ResetRenderState)
				{
					SetupRenderState(CommandBuffer, Geometry, DrawData, TargetExtent);
				}
				else
				{
					Cmd.UserCallback(CmdList, &Cmd);
				}
				continue;
			}

			const float ClipMinX = std::max((Cmd.ClipRect.x - ClipOffset.x) * ClipScale.x, 0.0f);
			const float ClipMinY = std::max((Cmd.ClipRect.y - ClipOffset.y) * ClipScale.y, 0.0f);
			const float ClipMaxX = std::min((Cmd.ClipRect.z - ClipOffset.x) * ClipScale.x, TargetWidth);
			const float ClipMaxY = std::min((Cmd.ClipRect.w - ClipOffset.y) * ClipScale.y, TargetHeight);
			if (ClipMaxX <= ClipMinX || ClipMaxY <= ClipMinY)
			{
				continue;
			}

			const vk::Rect2D Scissor{
				.offset = vk::Offset2D{
					.x = static_cast<int32_t>(ClipMinX),
					.y = static_cast<int32_t>(ClipMinY),
				},
				.extent = vk::Extent2D{
					.width = static_cast<uint32_t>(ClipMaxX - ClipMinX),
					.height = static_cast<uint32_t>(ClipMaxY - ClipMinY),
				},
			};
			CommandBuffer.setScissor(0, Scissor);

			// The TexID is the VkDescriptorSet that binds this draw's texture
			CommandBuffer.bindDescriptorSets(vk::PipelineBindPoint::eGraphics, *mPipelineLayout, 0, FromTextureID(Cmd.GetTexID()), {});

			CommandBuffer.drawIndexed(
				Cmd.ElemCount,
				1,
				Cmd.IdxOffset + GlobalIndexOffset,
				static_cast<int32_t>(Cmd.VtxOffset + GlobalVertexOffset),
				0);
		}
		GlobalIndexOffset += static_cast<uint32_t>(CmdList->IdxBuffer.Size);
		GlobalVertexOffset += static_cast<uint32_t>(CmdList->VtxBuffer.Size);
	}

	CommandBuffer.endRendering();
}

void ImguiVulkanUtilities::HandleKey(const int Key, const int /*Scancode*/, const int Action, const int Mods)
{
	if (Action != GLFW_PRESS && Action != GLFW_RELEASE)
	{
		return;
	}

	ImGuiIO& Io = ImGui::GetIO();
	const bool Pressed = Action == GLFW_PRESS;

	// GLFW reports the modifier state from before this event, so a modifier
	// key's own press/release is applied on top of it
	const bool Ctrl = (Key == GLFW_KEY_LEFT_CONTROL || Key == GLFW_KEY_RIGHT_CONTROL) ? Pressed : (Mods & GLFW_MOD_CONTROL) != 0;
	const bool Shift = (Key == GLFW_KEY_LEFT_SHIFT || Key == GLFW_KEY_RIGHT_SHIFT) ? Pressed : (Mods & GLFW_MOD_SHIFT) != 0;
	const bool Alt = (Key == GLFW_KEY_LEFT_ALT || Key == GLFW_KEY_RIGHT_ALT) ? Pressed : (Mods & GLFW_MOD_ALT) != 0;
	const bool Super = (Key == GLFW_KEY_LEFT_SUPER || Key == GLFW_KEY_RIGHT_SUPER) ? Pressed : (Mods & GLFW_MOD_SUPER) != 0;
	Io.AddKeyEvent(ImGuiMod_Ctrl, Ctrl);
	Io.AddKeyEvent(ImGuiMod_Shift, Shift);
	Io.AddKeyEvent(ImGuiMod_Alt, Alt);
	Io.AddKeyEvent(ImGuiMod_Super, Super);

	const ImGuiKey ImKey = GlfwKeyToImGuiKey(Key);
	if (ImKey != ImGuiKey_None)
	{
		Io.AddKeyEvent(ImKey, Pressed);
	}
}

void ImguiVulkanUtilities::HandleMousePos(const float X, const float Y)
{
	ImGui::GetIO().AddMousePosEvent(X, Y);
}

void ImguiVulkanUtilities::HandleMouseButton(const int Button, const bool Pressed)
{
	if (Button >= 0 && Button < ImGuiMouseButton_COUNT)
	{
		ImGui::GetIO().AddMouseButtonEvent(Button, Pressed);
	}
}

void ImguiVulkanUtilities::HandleMouseScroll(const float XOffset, const float YOffset)
{
	ImGui::GetIO().AddMouseWheelEvent(XOffset, YOffset);
}

void ImguiVulkanUtilities::HandleFocus(const bool Focused)
{
	ImGui::GetIO().AddFocusEvent(Focused);
}

void ImguiVulkanUtilities::CharPressed(const uint32_t Key)
{
	ImGui::GetIO().AddInputCharacter(Key);
}

bool ImguiVulkanUtilities::GetWantKeyCapture() const
{
	return ImGui::GetIO().WantCaptureKeyboard;
}

bool ImguiVulkanUtilities::GetWantMouseCapture() const
{
	return ImGui::GetIO().WantCaptureMouse;
}

bool ImguiVulkanUtilities::GetWantTextInput() const
{
	return ImGui::GetIO().WantTextInput;
}
