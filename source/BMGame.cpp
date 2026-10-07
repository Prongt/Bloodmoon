#include "BMGame.h"

#define STB_IMAGE_IMPLEMENTATION
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wsign-conversion"
#pragma clang diagnostic ignored "-Wimplicit-int-conversion"
#include <stb_image.h>

#include "BMImage.h"
#pragma clang diagnostic pop

namespace BloodMoon
{
    BMGame::BMGame()
    {
        CreatePipelineLayout();
        CreateSwapChain();
        CreatePipeline();
        CreateCommandBuffers();
        CreateTextureImage();
        CreateTextureSampler();
        LoadModels();
        CreateUniformBuffers();
        CreateDescriptorPool();
        CreateDescriptorSets();
        CreateSyncObjects();
    }

    void BMGame::CreatePipelineLayout()
    {
        std::array<vk::DescriptorSetLayoutBinding, 2> Bindings{
            {
                {
                    .binding = 0,
                    .descriptorType = vk::DescriptorType::eUniformBuffer,
                    .descriptorCount = 1,
                    .stageFlags = vk::ShaderStageFlagBits::eVertex,
                },
                {
                    .binding = 1,
                    .descriptorType = vk::DescriptorType::eCombinedImageSampler,
                    .descriptorCount = 1,
                    .stageFlags = vk::ShaderStageFlagBits::eFragment,
                }
            }
        };

        const vk::DescriptorSetLayoutCreateInfo LayoutInfo{
            .bindingCount = static_cast<uint32_t>(Bindings.size()),
            .pBindings = Bindings.data(),
        };
        DescriptorSetLayout = Device.GetDevice().createDescriptorSetLayout(LayoutInfo);

        const vk::PipelineLayoutCreateInfo PipelineLayoutInfo{
            .setLayoutCount = 1,
            .pSetLayouts = &*DescriptorSetLayout,
        };
        PipelineLayout = Device.GetDevice().createPipelineLayout(PipelineLayoutInfo);
    }

    void BMGame::CreateSwapChain()
    {
        SwapChain = std::make_unique<BMSwapChain>(Device, Window.GetExtent());
    }

    void BMGame::CreatePipeline()
    {
        assert(SwapChain != nullptr && "Cannot create pipeline before creating swap chain!");
        assert(PipelineLayout != nullptr && "Cannot create pipeline before creating pipeline layout!");

        PipelineConfigInfo PipelineConfig{};
        BMPipeline::DefaultPipelineConfigInfo(PipelineConfig);
        PipelineConfig.ColorAttachmentFormat = SwapChain->GetSwapChainImageFormat();
        PipelineConfig.PipelineLayout = *PipelineLayout;
        Pipeline = std::make_unique<BMPipeline>(Device, PipelineConfig, "shaders/SimpleShader.vert.spv", "shaders/SimpleShader.frag.spv");
    }

    void BMGame::CreateCommandBuffers()
    {
        CommandBuffers.clear();
        const vk::CommandBufferAllocateInfo AllocateInfo{
            .commandPool = *Device.GetCommandPool(),
            .level = vk::CommandBufferLevel::ePrimary,
            .commandBufferCount = MAX_FRAMES_IN_FLIGHT,
        };

        CommandBuffers = Device.GetDevice().allocateCommandBuffers(AllocateInfo);
    }

    void BMGame::CreateUniformBuffers()
    {
        UniformBuffers.clear();
        UniformBuffersMemory.clear();
        UniformBuffersMapped.clear();

        for (uint32_t I = 0; I < MAX_FRAMES_IN_FLIGHT; I++)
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
            UniformBuffersMapped.push_back(BufferMemory.mapMemory(0, BufferSize));
            UniformBuffers.push_back(std::move(Buffer));
            UniformBuffersMemory.push_back(std::move(BufferMemory));
        }
    }

    void BMGame::CreateDescriptorPool()
    {
        std::array<vk::DescriptorPoolSize, 2> PoolSize{{
        {
                .type = vk::DescriptorType::eUniformBuffer,
                .descriptorCount = MAX_FRAMES_IN_FLIGHT
            },
        {
                .type = vk::DescriptorType::eCombinedImageSampler,
                .descriptorCount = MAX_FRAMES_IN_FLIGHT
            }
        }};

        const vk::DescriptorPoolCreateInfo PoolInfo{
            .flags = vk::DescriptorPoolCreateFlagBits::eFreeDescriptorSet,
            .maxSets = MAX_FRAMES_IN_FLIGHT,
            .poolSizeCount = static_cast<uint32_t>(PoolSize.size()),
            .pPoolSizes = PoolSize.data(),
        };

        DescriptorPool = vk::raii::DescriptorPool(Device.GetDevice(), PoolInfo);
    }

    void BMGame::CreateDescriptorSets()
    {
        DescriptorSets.clear();

        const std::vector<vk::DescriptorSetLayout> Layouts(MAX_FRAMES_IN_FLIGHT, *DescriptorSetLayout);
        const vk::DescriptorSetAllocateInfo AllocInfo{
            .descriptorPool = *DescriptorPool,
            .descriptorSetCount = static_cast<uint32_t>(Layouts.size()),
            .pSetLayouts = Layouts.data(),
        };
        DescriptorSets = Device.GetDevice().allocateDescriptorSets(AllocInfo);

        for (uint32_t I = 0; I < MAX_FRAMES_IN_FLIGHT; I++)
        {
            const vk::DescriptorBufferInfo BufferInfo{
                .buffer = *UniformBuffers[I],
                .offset = 0,
                .range = sizeof(UniformBufferObject),
            };
            
            const vk::DescriptorImageInfo ImageInfo{
                .sampler = *TextureSampler,
                .imageView = *TextureImageView,
                .imageLayout = vk::ImageLayout::eShaderReadOnlyOptimal,
            };
            
            std::array<vk::WriteDescriptorSet, 2> DescriptorWrites{{{
                    .dstSet = *DescriptorSets[I],
                    .dstBinding = 0,
                    .dstArrayElement = 0,
                    .descriptorCount = 1,
                    .descriptorType = vk::DescriptorType::eUniformBuffer,
                    .pBufferInfo = &BufferInfo,
                },
                {
                    .dstSet = *DescriptorSets[I],
                    .dstBinding = 1,
                    .dstArrayElement = 0,
                    .descriptorCount = 1,
                    .descriptorType = vk::DescriptorType::eCombinedImageSampler,
                    .pImageInfo = &ImageInfo,
                }
            }};
            
            Device.GetDevice().updateDescriptorSets(DescriptorWrites, {});
        }
    }

    void BMGame::UpdateUniformBuffer(const uint32_t CurrentFrame)
    {
        static auto StartTime = std::chrono::high_resolution_clock::now();
        const auto CurrentTime = std::chrono::high_resolution_clock::now();
        const float Time = std::chrono::duration<float>(CurrentTime - StartTime).count();

        const UniformBufferObject Ubo{
            .Model = glm::rotate(glm::mat4(1.0f), Time * glm::radians(90.0f), glm::vec3(0.0f, 0.0f, 1.0f)),
            .View = glm::lookAt(glm::vec3(2.0f, 2.0f, 2.0f), glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f)),
            .Proj = glm::perspective(glm::radians(45.0f), SwapChain->ExtentAspectRatio(), 0.1f, 10.0f)
        };

        std::memcpy(UniformBuffersMapped[CurrentFrame], &Ubo, sizeof(Ubo));
    }

    void BMGame::CreateSyncObjects()
    {
        ImageAvailableSemaphores.reserve(MAX_FRAMES_IN_FLIGHT);
        InFlightFences.reserve(MAX_FRAMES_IN_FLIGHT);
        RenderFinishedSemaphores.reserve(SwapChain->ImageCount());

        constexpr vk::SemaphoreCreateInfo SemaphoreInfo{};
        constexpr vk::FenceCreateInfo FenceInfo{
            .flags = vk::FenceCreateFlagBits::eSignaled,
        };

        for (uint32_t I = 0; I < MAX_FRAMES_IN_FLIGHT; I++)
        {
            ImageAvailableSemaphores.emplace_back(Device.GetDevice().createSemaphore(SemaphoreInfo));
            InFlightFences.emplace_back(Device.GetDevice().createFence(FenceInfo));
        }

        for (uint32_t I = 0; I < SwapChain->ImageCount(); I++)
        {
            RenderFinishedSemaphores.emplace_back(Device.GetDevice().createSemaphore(SemaphoreInfo));
        }
    }

    void BMGame::DrawFrame()
    {
        const vk::Result FenceResult = Device.GetDevice().waitForFences(
            *InFlightFences[FrameIndex], VK_TRUE, std::numeric_limits<uint64_t>::max());
        if (FenceResult != vk::Result::eSuccess)
        {
            throw std::runtime_error("failed to wait for fence!");
        }

        // With VULKAN_HPP_HANDLE_ERROR_OUT_OF_DATE_AS_SUCCESS defined,
        // eErrorOutOfDateKHR is returned as a result instead of thrown.
        const auto [Result, ImageIndex] = SwapChain->GetSwapChain().acquireNextImage(
            std::numeric_limits<uint64_t>::max(),
            *ImageAvailableSemaphores[FrameIndex],
            nullptr);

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

        Device.GetDevice().resetFences(*InFlightFences[FrameIndex]);

        CommandBuffers[FrameIndex].reset();
        RecordCommandBuffer(ImageIndex);

        constexpr vk::PipelineStageFlags WaitDstStageMask = vk::PipelineStageFlagBits::eColorAttachmentOutput;
        const vk::SubmitInfo SubmitInfo{
            .waitSemaphoreCount = 1,
            .pWaitSemaphores = &*ImageAvailableSemaphores[FrameIndex],
            .pWaitDstStageMask = &WaitDstStageMask,
            .commandBufferCount = 1,
            .pCommandBuffers = &*CommandBuffers[FrameIndex],
            .signalSemaphoreCount = 1,
            .pSignalSemaphores = &*RenderFinishedSemaphores[ImageIndex],
        };
        Device.Queue().submit(SubmitInfo, *InFlightFences[FrameIndex]);

        const vk::PresentInfoKHR PresentInfo{
            .waitSemaphoreCount = 1,
            .pWaitSemaphores = &*RenderFinishedSemaphores[ImageIndex],
            .swapchainCount = 1,
            .pSwapchains = &*SwapChain->GetSwapChain(),
            .pImageIndices = &ImageIndex,
        };
        const vk::Result PresentResult = Device.Queue().presentKHR(PresentInfo);

        if (PresentResult == vk::Result::eErrorOutOfDateKHR || PresentResult == vk::Result::eSuboptimalKHR || Window.WasWindowResized())
        {
            Window.ResetWindowResized();
            RecreateSwapChain();
        }
        else if (PresentResult != vk::Result::eSuccess)
        {
            throw std::runtime_error("failed to present swap chain image!");
        }

        FrameIndex = (FrameIndex + 1) % MAX_FRAMES_IN_FLIGHT;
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

        SwapChain = std::make_unique<BMSwapChain>(Device, Extent);
    }

    void BMGame::TransitionSwapChainImage(
        vk::raii::CommandBuffer &CommandBuffer,
        const uint32_t ImageIndex,
        const vk::ImageLayout OldLayout,
        const vk::ImageLayout NewLayout,
        const vk::AccessFlags2 SrcAccessMask,
        const vk::AccessFlags2 DstAccessMask,
        const vk::PipelineStageFlags2 SrcStageMask,
        const vk::PipelineStageFlags2 DstStageMask)
    {
        const vk::ImageMemoryBarrier2 Barrier{
            .srcStageMask = SrcStageMask,
            .srcAccessMask = SrcAccessMask,
            .dstStageMask = DstStageMask,
            .dstAccessMask = DstAccessMask,
            .oldLayout = OldLayout,
            .newLayout = NewLayout,
            .srcQueueFamilyIndex = vk::QueueFamilyIgnored,
            .dstQueueFamilyIndex = vk::QueueFamilyIgnored,
            .image = SwapChain->GetImage(ImageIndex),
            .subresourceRange = vk::ImageSubresourceRange{
                .aspectMask = vk::ImageAspectFlagBits::eColor,
                .baseMipLevel = 0,
                .levelCount = 1,
                .baseArrayLayer = 0,
                .layerCount = 1,
            },
        };
        const vk::DependencyInfo DependencyInfo{
            .dependencyFlags = {},
            .imageMemoryBarrierCount = 1,
            .pImageMemoryBarriers = &Barrier,
        };
        CommandBuffer.pipelineBarrier2(DependencyInfo);
    }

    void BMGame::RecordCommandBuffer(const uint32_t ImageIndex)
    {
        vk::raii::CommandBuffer &CommandBuffer = CommandBuffers[FrameIndex];

        constexpr vk::CommandBufferBeginInfo BeginInfo{};
        CommandBuffer.begin(BeginInfo);

        // Before starting rendering, transition the swap chain image to
        // eColorAttachmentOptimal.
        TransitionSwapChainImage(
            CommandBuffer,
            ImageIndex,
            vk::ImageLayout::eUndefined,
            vk::ImageLayout::eColorAttachmentOptimal,
            {},
            vk::AccessFlagBits2::eColorAttachmentWrite,
            vk::PipelineStageFlagBits2::eColorAttachmentOutput,
            vk::PipelineStageFlagBits2::eColorAttachmentOutput);

        vk::ClearValue ClearColour{};
        ClearColour.color = vk::ClearColorValue{0.0f, 0.0f, 0.0f, 1.0f};
        const vk::RenderingAttachmentInfo ColourAttachment{
            .imageView = SwapChain->GetImageView(ImageIndex),
            .imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
            .loadOp = vk::AttachmentLoadOp::eClear,
            .storeOp = vk::AttachmentStoreOp::eStore,
            .clearValue = ClearColour,
        };
        const vk::RenderingInfo RenderingInfo{
            .renderArea = vk::Rect2D{
                .offset = vk::Offset2D{.x = 0, .y = 0},
                .extent = SwapChain->GetSwapChainExtent(),
            },
            .layerCount = 1,
            .colorAttachmentCount = 1,
            .pColorAttachments = &ColourAttachment,
        };
        CommandBuffer.beginRendering(RenderingInfo);

        const vk::Viewport Viewport{
            .x = 0.0f,
            .y = static_cast<float>(SwapChain->GetSwapChainExtent().height),
            .width = static_cast<float>(SwapChain->GetSwapChainExtent().width),
            .height = -static_cast<float>(SwapChain->GetSwapChainExtent().height),
            .minDepth = 0.0f,
            .maxDepth = 1.0f
        };
        const vk::Rect2D Scissor{.offset = { .x = 0, .y = 0}, .extent = SwapChain->GetSwapChainExtent()};

        CommandBuffer.setViewport(0, Viewport);
        CommandBuffer.setScissor(0, Scissor);

        Pipeline->Bind(*CommandBuffer);
        CommandBuffer.bindDescriptorSets(
            vk::PipelineBindPoint::eGraphics,
            *PipelineLayout,
            0,
            *DescriptorSets[FrameIndex],
            {}
        );
        Model->Bind(*CommandBuffer);
        Model->Draw(*CommandBuffer);

        CommandBuffer.endRendering();

        // After rendering, transition the swap chain image to ePresentSrcKHR.
        TransitionSwapChainImage(
            CommandBuffer,
            ImageIndex,
            vk::ImageLayout::eColorAttachmentOptimal,
            vk::ImageLayout::ePresentSrcKHR,
            vk::AccessFlagBits2::eColorAttachmentWrite,
            {},
            vk::PipelineStageFlagBits2::eColorAttachmentOutput,
            vk::PipelineStageFlagBits2::eBottomOfPipe);

        CommandBuffer.end();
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
                .width = TextureWidth,
                .height = TextureHeight,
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
        vk::raii::Image Image = vk::raii::Image(Device.GetDevice(), ImageInfo);
        const vk::MemoryRequirements MemoryRequirements = Image.getMemoryRequirements();
        const vk::MemoryAllocateInfo MemoryAllocateInfo = {
            .allocationSize = MemoryRequirements.size,
            .memoryTypeIndex = Device.FindMemoryType(MemoryRequirements.memoryTypeBits, PropertyFlags),
        };
        vk::raii::DeviceMemory ImageMemory = vk::raii::DeviceMemory(Device.GetDevice(), MemoryAllocateInfo);
        Image.bindMemory(ImageMemory, 0);

        return {std::move(Image), std::move(ImageMemory)};
    }

    void BMGame::CreateTextureImage()
    {
        int TextureWidth, TextureHeight, TextureChannels;
        stbi_uc *Pixels = stbi_load("textures/Statue.jpg", &TextureWidth, &TextureHeight, &TextureChannels, STBI_rgb_alpha);
        if (!Pixels)
        {
            throw std::runtime_error("failed to load texture image!");
        }

        const vk::DeviceSize ImageSize = static_cast<vk::DeviceSize>(TextureWidth * TextureHeight * 4);

        vk::raii::Buffer StagingBuffer = nullptr;
        vk::raii::DeviceMemory StagingBufferMemory = nullptr;
        Device.CreateBuffer(
            ImageSize,
            vk::BufferUsageFlagBits::eTransferSrc,
            vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent,
            StagingBuffer,
            StagingBufferMemory);

        void *Data = StagingBufferMemory.mapMemory(0, ImageSize);
        std::memcpy(Data, Pixels, static_cast<size_t>(ImageSize));
        StagingBufferMemory.unmapMemory();

        stbi_image_free(Pixels);

        constexpr vk::Format Format = vk::Format::eR8G8B8A8Srgb;
        std::tie(TextureImage, TextureImageMemory) = CreateImage(
                                                           static_cast<uint32_t>(TextureWidth),
                                                           static_cast<uint32_t>(TextureHeight),
                                                           Format,
                                                           vk::ImageTiling::eOptimal,
                                                           vk::ImageUsageFlagBits::eTransferDst | vk::ImageUsageFlagBits::eSampled,
                                                           vk::MemoryPropertyFlagBits::eDeviceLocal);

        const vk::raii::CommandBuffer CommandBuffer = Device.BeginSingleTimeCommands();
        TransitionImageLayout(CommandBuffer, TextureImage, vk::ImageLayout::eUndefined, vk::ImageLayout::eTransferDstOptimal);
        CopyBufferToImage(
            CommandBuffer, 
            StagingBuffer, 
            TextureImage, 
            static_cast<uint32_t>(TextureWidth), 
            static_cast<uint32_t>(TextureHeight));
        TransitionImageLayout(CommandBuffer, TextureImage, vk::ImageLayout::eTransferDstOptimal, vk::ImageLayout::eShaderReadOnlyOptimal);
        Device.EndSingleTimeCommands(std::move(CommandBuffer));
        
        TextureImageView = BMImage::CreateImageView(Device, TextureImage, Format);
    }
    
    void BMGame::CreateTextureSampler()
    {
        const vk::PhysicalDeviceProperties PhysicalDeviceProperties = Device.DeviceProperties;
        const vk::SamplerCreateInfo SamplerCreateInfo{
            .magFilter = vk::Filter::eLinear,
            .minFilter = vk::Filter::eLinear,
            .mipmapMode = vk::SamplerMipmapMode::eLinear,
            .addressModeU = vk::SamplerAddressMode::eRepeat,
            .addressModeV = vk::SamplerAddressMode::eRepeat,
            .addressModeW = vk::SamplerAddressMode::eRepeat,
            .mipLodBias = 0.0f,
            .anisotropyEnable = vk::True,
            .maxAnisotropy = PhysicalDeviceProperties.limits.maxSamplerAnisotropy,
            .compareEnable = vk::True,
            .compareOp = vk::CompareOp::eAlways,
            .minLod = 0.0f,
            .maxLod = 0.0f,
            .borderColor = vk::BorderColor::eIntOpaqueBlack,
            .unnormalizedCoordinates = vk::False,
        };
        
        TextureSampler = vk::raii::Sampler(Device.GetDevice(), SamplerCreateInfo);
    }
    void BMGame::TransitionImageLayout(
        const vk::raii::CommandBuffer& CommandBuffer, 
        const vk::raii::Image& Image,
        const vk::ImageLayout OldLayout,
        const vk::ImageLayout NewLayout)
    {
        vk::ImageMemoryBarrier Barrier{
            .oldLayout = OldLayout,
            .newLayout = NewLayout,
            .srcQueueFamilyIndex = vk::QueueFamilyIgnored,
            .dstQueueFamilyIndex = vk::QueueFamilyIgnored,
            .image = *Image,
            .subresourceRange = vk::ImageSubresourceRange{
                .aspectMask = vk::ImageAspectFlagBits::eColor,
                .levelCount = 1,
                .layerCount = 1,
            },
        };

        vk::PipelineStageFlags SourceStage;
        vk::PipelineStageFlags DestinationStage;

        if (OldLayout == vk::ImageLayout::eUndefined && NewLayout == vk::ImageLayout::eTransferDstOptimal)
        {
            Barrier.srcAccessMask = {};
            Barrier.dstAccessMask = vk::AccessFlagBits::eTransferWrite;

            SourceStage = vk::PipelineStageFlagBits::eTopOfPipe;
            DestinationStage = vk::PipelineStageFlagBits::eTransfer;
        }
        else if (OldLayout == vk::ImageLayout::eTransferDstOptimal && NewLayout == vk::ImageLayout::eShaderReadOnlyOptimal)
        {
            Barrier.srcAccessMask = vk::AccessFlagBits::eTransferWrite;
            Barrier.dstAccessMask = vk::AccessFlagBits::eShaderRead;

            SourceStage = vk::PipelineStageFlagBits::eTransfer;
            DestinationStage = vk::PipelineStageFlagBits::eFragmentShader;
        }
        else
        {
            throw std::invalid_argument("unsupported layout transition!");
        }

        CommandBuffer.pipelineBarrier(SourceStage, DestinationStage, {}, {}, {}, Barrier);
    }

    void BMGame::CopyBufferToImage(
        const vk::raii::CommandBuffer& CommandBuffer, 
        const vk::raii::Buffer& Buffer, 
        const vk::raii::Image& Image, 
        const uint32_t Width, 
        const uint32_t Height)
    {
        const vk::BufferImageCopy CopyRegion{
            .bufferOffset = 0,
            .bufferRowLength = 0,
            .bufferImageHeight = 0,
            .imageSubresource = {
                .aspectMask = vk::ImageAspectFlagBits::eColor,
                .mipLevel = 0,
                .baseArrayLayer = 0,
                .layerCount = 1,
            },
            .imageOffset = {0},
            .imageExtent = {
                .width = Width, 
                .height = Height, 
                .depth = 1
            }
        };
        
        CommandBuffer.copyBufferToImage(Buffer, Image, vk::ImageLayout::eTransferDstOptimal, CopyRegion);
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
            {.Position = {-0.5f, -0.5f}, .Colour = {1.0f, 0.0f, 0.0f}, .TexCoord = {1.0f, 0.0f}},
            {.Position = {0.5f, -0.5f}, .Colour = {0.0f, 1.0f, 0.0f}, .TexCoord = {0.0f, 0.0f}},
            {.Position = {0.5f, 0.5f}, .Colour = {0.0f, 0.0f, 1.0f}, .TexCoord = {0.0f, 1.0f}},
            {.Position = {-0.5f, 0.5f}, .Colour = {1.0f, 1.0f, 0.0f}, .TexCoord = {1.0f, 1.0f}},
        };
        const std::vector<uint16_t> Indices {0, 1, 2, 2, 3, 0};

        Model = std::make_unique<BMModel>(Device, Vertices, Indices);
    }
}
