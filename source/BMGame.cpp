#include "BMGame.h"

#define STB_IMAGE_IMPLEMENTATION
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wsign-conversion"
#pragma clang diagnostic ignored "-Wimplicit-int-conversion"
#include <stb_image.h>
#pragma clang diagnostic pop

namespace BloodMoon
{
    BMGame::BMGame()
    {
        LoadModels();
        CreatePipelineLayout();
        RecreateSwapChain();
        CreateCommandBuffers();
        CreateTextureImage();
    }

    void BMGame::CreatePipelineLayout()
    {
        constexpr vk::DescriptorSetLayoutBinding UboLayoutBinding{
            .binding = 0,
            .descriptorType = vk::DescriptorType::eUniformBuffer,
            .descriptorCount = 1,
            .stageFlags = vk::ShaderStageFlagBits::eVertex,
        };

        const vk::DescriptorSetLayoutCreateInfo LayoutInfo{
            .bindingCount = 1,
            .pBindings = &UboLayoutBinding,
        };
        DescriptorSetLayout = Device.GetDevice().createDescriptorSetLayout(LayoutInfo);

        const vk::PipelineLayoutCreateInfo PipelineLayoutInfo{
            .setLayoutCount = 1,
            .pSetLayouts = &*DescriptorSetLayout,
        };
        PipelineLayout = Device.GetDevice().createPipelineLayout(PipelineLayoutInfo);
    }

    void BMGame::CreatePipeline()
    {
        assert(SwapChain != nullptr && "Cannot create pipeline before creating swap chain!");
        assert(PipelineLayout != nullptr && "Cannot create pipeline before creating pipeline layout!");
        
        PipelineConfigInfo PipelineConfig{};
        BMPipeline::DefaultPipelineConfigInfo(PipelineConfig);
        PipelineConfig.RenderPass = SwapChain->GetRenderPass();
        PipelineConfig.PipelineLayout = *PipelineLayout;
        Pipeline = std::make_unique<BMPipeline>(Device, PipelineConfig, "shaders/SimpleShader.vert.spv", "shaders/SimpleShader.frag.spv");
    }

    void BMGame::CreateCommandBuffers()
    {
        const vk::CommandBufferAllocateInfo AllocateInfo{
            .commandPool = *Device.GetCommandPool(),
            .level = vk::CommandBufferLevel::ePrimary,
            .commandBufferCount = static_cast<uint32_t>(SwapChain->ImageCount()),
        };

        CommandBuffers = Device.GetDevice().allocateCommandBuffers(AllocateInfo);
    }
    void BMGame::FreeCommandBuffers()
    {
       CommandBuffers.clear();
    }

    void BMGame::DrawFrame()
    {
        uint32_t FrameIndex;
        vk::Result Result = SwapChain->AcquireNextImage(&FrameIndex);

        if (Result == vk::Result::eErrorOutOfDateKHR)
        {
            RecreateSwapChain();
            return;
        }

        if (Result != vk::Result::eSuccess && Result != vk::Result::eSuboptimalKHR)
        {
            throw std::runtime_error("failed to acquire swap chain image!");
        }

        UpdateUniformBuffer(FrameIndex);
        RecordCommandBuffer(FrameIndex);
        Result = SwapChain->SubmitCommandBuffers(&*CommandBuffers[FrameIndex], &FrameIndex);

        if (Result == vk::Result::eErrorOutOfDateKHR || Result == vk::Result::eSuboptimalKHR || Window.WasWindowResized())
        {
            Window.ResetWindowResized();
            RecreateSwapChain();
            return;
        }

        if (Result != vk::Result::eSuccess && Result != vk::Result::eSuboptimalKHR)
        {
            throw std::runtime_error("failed to present swap chain image!");
        }
    }
    
    void BMGame::CreateDescriptorPool()
    {
        const uint32_t SetCount = static_cast<uint32_t>(SwapChain->ImageCount());
        vk::DescriptorPoolSize PoolSize{
            .type = vk::DescriptorType::eUniformBuffer,
            .descriptorCount = SetCount
        };

        const vk::DescriptorPoolCreateInfo PoolInfo{
            .flags = vk::DescriptorPoolCreateFlagBits::eFreeDescriptorSet,
            .maxSets = SetCount,
            .poolSizeCount = 1,
            .pPoolSizes = &PoolSize
        };
        
        DescriptorPool = vk::raii::DescriptorPool(Device.GetDevice(), PoolInfo);
    }
    
    void BMGame::RecreateSwapChain()
    {
        vk::Extent2D Extent = Window.GetExtent();
        while (Extent.width == 0 || Extent.height == 0)
        {
            Extent = Window.GetExtent();
            glfwWaitEvents();
        }
        
        Device.GetDevice().waitIdle();
        
        if (SwapChain == nullptr)
        {
            SwapChain = std::make_unique<BMSwapChain>(Device, Extent);
        }
        else
        {
            SwapChain = std::make_unique<BMSwapChain>(Device, Extent, std::move(SwapChain));
            if (SwapChain->ImageCount() != CommandBuffers.size())
            {
                FreeCommandBuffers();
                CreateCommandBuffers();
            }
        }
        CreatePipeline();
        CreateUniformBuffers();
        CreateDescriptorPool();
        CreateDescriptorSets();
    }

    void BMGame::CreateUniformBuffers()
    {
        const size_t Count = SwapChain->ImageCount();
        
        UniformBuffers.clear();
        UniformBuffers.reserve(Count);
        UniformBuffersMapped.resize(Count);
        UniformBuffersMemory.clear();
        UniformBuffersMemory.reserve(Count);

        for (size_t I = 0; I < Count; I++)
        {
            constexpr vk::DeviceSize BufferSize = sizeof(UniformBufferObject);
            vk::raii::Buffer Buffer = nullptr;
            vk::raii::DeviceMemory BufferMemory = nullptr;
            Device.CreateBuffer(
                BufferSize,
                vk::BufferUsageFlagBits::eUniformBuffer,
                vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent,
                Buffer,
                BufferMemory);
            UniformBuffersMapped[I] = BufferMemory.mapMemory(0, BufferSize);
            UniformBuffers.push_back(std::move(Buffer));
            UniformBuffersMemory.push_back(std::move(BufferMemory));
        }
    }

    void BMGame::CreateDescriptorSets()
    {
        DescriptorSets.clear();
        
        const uint32_t SetCount = static_cast<uint32_t>(SwapChain->ImageCount());
        const std::vector<vk::DescriptorSetLayout> Layouts(SetCount, *DescriptorSetLayout);
        const vk::DescriptorSetAllocateInfo AllocInfo{
            .descriptorPool = *DescriptorPool,
            .descriptorSetCount = SetCount,
            .pSetLayouts = Layouts.data(),
        };
        DescriptorSets = Device.GetDevice().allocateDescriptorSets(AllocInfo);

        for (uint32_t I = 0; I < SetCount; I++)
        {
            const vk::DescriptorBufferInfo BufferInfo{
                .buffer = *UniformBuffers[I],
                .offset = 0,
                .range = sizeof(UniformBufferObject),
            };
            const vk::WriteDescriptorSet DescriptorWrite{
                .dstSet = *DescriptorSets[I],
                .dstBinding = 0,
                .dstArrayElement = 0,
                .descriptorCount = 1,
                .descriptorType = vk::DescriptorType::eUniformBuffer,
                .pBufferInfo = &BufferInfo,
            };
            Device.GetDevice().updateDescriptorSets(DescriptorWrite, {});
        }
    }

    void BMGame::UpdateUniformBuffer(const uint32_t FrameIndex)
    {
        static auto StartTime = std::chrono::high_resolution_clock::now();
        const auto CurrentTime = std::chrono::high_resolution_clock::now();
        const float Time = std::chrono::duration<float>(CurrentTime - StartTime).count();

        const UniformBufferObject Ubo{
            .Model = glm::rotate(glm::mat4(1.0f), Time * glm::radians(90.0f), glm::vec3(0.0f, 0.0f, 1.0f)),
            .View = glm::lookAt(glm::vec3(2.0f, 2.0f, 2.0f), glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f)),
            .Proj = glm::perspective(glm::radians(45.0f), SwapChain->ExtentAspectRatio(), 0.1f, 10.0f)
        };

        std::memcpy(UniformBuffersMapped[FrameIndex], &Ubo, sizeof(Ubo));
    }
    
    void BMGame::RecordCommandBuffer(const uint32_t FrameIndex)
    {
        constexpr vk::CommandBufferBeginInfo BeginInfo{};
            
        CommandBuffers[FrameIndex].begin(BeginInfo);
            
        vk::RenderPassBeginInfo RenderPassInfo{
            .renderPass = SwapChain->GetRenderPass(),
            .framebuffer = SwapChain->GetFrameBuffer(FrameIndex),
            .renderArea = vk::Rect2D{
                .offset = vk::Offset2D{.x = 0, .y = 0},
                .extent = SwapChain->GetSwapChainExtent(),
            },
        };
            
        std::array<vk::ClearValue, 2> ClearValues{};
        ClearValues[0].color = vk::ClearColorValue{0.1f, 0.1f, 0.1f, 1.0f};
        ClearValues[1].depthStencil = vk::ClearDepthStencilValue{.depth = 1.0f, .stencil = 0};
        RenderPassInfo.clearValueCount = static_cast<uint32_t>(ClearValues.size());
        RenderPassInfo.pClearValues = ClearValues.data();
            
        CommandBuffers[FrameIndex].beginRenderPass(RenderPassInfo, vk::SubpassContents::eInline);

        const vk::Viewport Viewport{
            .x = 0.0f,
            .y = static_cast<float>(SwapChain->GetSwapChainExtent().height),
            .width = static_cast<float>(SwapChain->GetSwapChainExtent().width),
            .height = -static_cast<float>(SwapChain->GetSwapChainExtent().height),
            .minDepth = 0.0f,
            .maxDepth = 1.0f
        };
        const vk::Rect2D Scissor{.offset = { .x = 0, .y = 0}, .extent = SwapChain->GetSwapChainExtent()};
        
        CommandBuffers[FrameIndex].setViewport(0, Viewport);
        CommandBuffers[FrameIndex].setScissor(0, Scissor);
        
            
        Pipeline->Bind(*CommandBuffers[FrameIndex]);
        CommandBuffers[FrameIndex].bindDescriptorSets(
            vk::PipelineBindPoint::eGraphics, 
            *PipelineLayout, 
            0,
            *DescriptorSets[FrameIndex], 
{}
        );
        Model->Bind(*CommandBuffers[FrameIndex]);
        Model->Draw(*CommandBuffers[FrameIndex]);
            
        CommandBuffers[FrameIndex].endRenderPass();
        CommandBuffers[FrameIndex].end();
    }

    std::pair<vk::raii::Image, vk::raii::DeviceMemory> BMGame::CreateImage(
        const uint32_t TextureWidth, 
        const uint32_t TextureHeight, 
        const vk::Format Format, 
        const vk::ImageTiling Tiling, 
        const vk::ImageUsageFlags Usage, 
        const vk::MemoryPropertyFlags PropertyFlags) const
    {
        const vk::ImageCreateInfo ImageInfo = {
            .imageType = vk::ImageType::e2D,
            .format = Format,
            .extent = {
                .width = static_cast<uint32_t>(TextureWidth), 
                .height = static_cast<uint32_t>(TextureHeight), 
                .depth = 1
            },
            .mipLevels = 1,
            .arrayLayers = 1,
            .samples = vk::SampleCountFlagBits::e1,
            .tiling = Tiling,
            .usage = Usage,
            .sharingMode = vk::SharingMode::eExclusive,
            .initialLayout = vk::ImageLayout::eUndefined,
        };
        vk::raii::Image TextureImage = vk::raii::Image(Device.GetDevice(), ImageInfo);
        const vk::MemoryRequirements MemoryRequirements = TextureImage.getMemoryRequirements();
        const vk::MemoryAllocateInfo MemoryAllocateInfo = {
            .allocationSize = MemoryRequirements.size,
            .memoryTypeIndex = Device.FindMemoryType(MemoryRequirements.memoryTypeBits, PropertyFlags),
        };
        vk::raii::DeviceMemory ImageMemory = vk::raii::DeviceMemory(Device.GetDevice(), MemoryAllocateInfo);
        TextureImage.bindMemory(ImageMemory, 0);
        
        return {std::move(TextureImage), std::move(ImageMemory)};
    }
    void BMGame::CreateTextureImage()
    {
        int TextureWidth, TextureHeight, TextureChannels;
        stbi_uc* Pixels = stbi_load("textures/Statue.jpg", &TextureWidth, &TextureHeight, &TextureChannels, STBI_rgb_alpha);
        if (!Pixels)
        {
            throw std::runtime_error("failed to load texture image");
        }

        const vk::DeviceSize ImageSize = static_cast<uint64_t>(TextureWidth * TextureHeight * 4);
        constexpr vk::Flags<vk::MemoryPropertyFlagBits> MemoryProperties = vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent;
        vk::raii::Buffer Buffer = nullptr;
        vk::raii::DeviceMemory BufferMemory = nullptr;
        Device.CreateBuffer(
            ImageSize, 
            vk::BufferUsageFlagBits::eTransferSrc, 
            MemoryProperties, 
            Buffer, 
            BufferMemory);
        
        void* Data = BufferMemory.mapMemory(0, ImageSize);
        memcpy(Data, Pixels, ImageSize);
        
        stbi_image_free(Pixels);

        vk::raii::Image TextureImage = nullptr;
        vk::raii::DeviceMemory TextureImageMemory = nullptr;
        std::tie(TextureImage, TextureImageMemory) = CreateImage(
            static_cast<uint32_t>(TextureWidth), 
            static_cast<uint32_t>(TextureHeight), 
            vk::Format::eR8G8B8A8Srgb, 
            vk::ImageTiling::eOptimal, 
            vk::ImageUsageFlagBits::eTransferDst | vk::ImageUsageFlagBits::eSampled,
            MemoryProperties);
    }

    void BMGame::Run()
    {
        try
        {
            while (!Window.ShouldClose())
            {
                glfwPollEvents();
                DrawFrame();
            }
        }
        catch (...)
        {
            Device.GetDevice().waitIdle();
            throw;
        }
        
        Device.GetDevice().waitIdle();
    }
    
    void BMGame::LoadModels()
    {
        std::vector<BMModel::Vertex> Vertices {
            {.Position = {-0.5f, -0.5f}, .Colour = {1.0f, 0.0f, 0.0f}},
            {.Position = {0.5f, -0.5f}, .Colour = {0.0f, 1.0f, 0.0f}},
            {.Position = {0.5f, 0.5f}, .Colour = {0.0f, 0.0f, 1.0f}},
            {.Position = {-0.5f, -0.5f}, .Colour = {1.0f, 0.0f, 0.0f}},
            {.Position = {0.5f, 0.5f}, .Colour = {0.0f, 0.0f, 1.0f}},
            {.Position = {-0.5f, 0.5f}, .Colour = {1.0f, 1.0f, 0.0f}},
        };
        
        Model = std::make_unique<BMModel>(Device, Vertices);
    }
}
