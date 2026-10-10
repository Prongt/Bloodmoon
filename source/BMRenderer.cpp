#include "BMRenderer.h"

#define STB_IMAGE_IMPLEMENTATION
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wsign-conversion"
#pragma clang diagnostic ignored "-Wimplicit-int-conversion"
#include <stb_image.h>

#include "BMImage.h"
#pragma clang diagnostic pop

namespace BloodMoon
{
    BMRenderer::BMRenderer(BMDevice &Device, BMWindow &Window)
        : Device(Device), Window(Window)
    {
        CreatePipelineLayout();
        CreateSwapChain();
        CreateDepthResources();
        CreatePipeline();
        CreateCommandBuffers();
        CreateTextureImage();
        CreateTextureSampler();
        LoadModels();
        CreateUniformBuffers();
        CreateDescriptorPool();
        CreateDescriptorSets();
        CreateSyncObjects();
        Editor = std::make_unique<BMEditor>(
            Device,
            Window,
            static_cast<VkFormat>(SwapChain->GetSwapChainImageFormat()),
            static_cast<uint32_t>(SwapChain->ImageCount()));
    }

    void BMRenderer::CreatePipelineLayout()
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

    void BMRenderer::CreateSwapChain()
    {
        SwapChain = std::make_unique<BMSwapChain>(Device, Window.GetExtent());
    }

    void BMRenderer::CreatePipeline()
    {
        assert(SwapChain != nullptr && "Cannot create pipeline before creating swap chain!");
        assert(PipelineLayout != nullptr && "Cannot create pipeline before creating pipeline layout!");

        PipelineConfigInfo PipelineConfig{};
        BMPipeline::DefaultPipelineConfigInfo(PipelineConfig);
        PipelineConfig.ColorAttachmentFormat = SwapChain->GetSwapChainImageFormat();
        PipelineConfig.DepthAttachmentFormat = DepthFormat;
        PipelineConfig.PipelineLayout = *PipelineLayout;
        Pipeline = std::make_unique<BMPipeline>(Device, PipelineConfig, "shaders/SimpleShader.vert.spv", "shaders/SimpleShader.frag.spv");
    }

    void BMRenderer::CreateCommandBuffers()
    {
        CommandBuffers.clear();
        const vk::CommandBufferAllocateInfo AllocateInfo{
            .commandPool = *Device.GetCommandPool(),
            .level = vk::CommandBufferLevel::ePrimary,
            .commandBufferCount = MAX_FRAMES_IN_FLIGHT,
        };

        CommandBuffers = Device.GetDevice().allocateCommandBuffers(AllocateInfo);
    }

    void BMRenderer::CreateUniformBuffers()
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

    void BMRenderer::CreateDescriptorPool()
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

    void BMRenderer::CreateDescriptorSets()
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

    void BMRenderer::UpdateUniformBuffer(const uint32_t CurrentFrame) const
    {
        static auto StartTime = std::chrono::high_resolution_clock::now();
        const auto CurrentTime = std::chrono::high_resolution_clock::now();
        const float Time = std::chrono::duration<float>(CurrentTime - StartTime).count();

        const float Aspect = Editor->GetMode() == BMEditorMode::Editor
                                 ? Editor->GetGameViewportAspect()
                                 : SwapChain->ExtentAspectRatio();
        const UniformBufferObject Ubo{
            .Model = glm::rotate(glm::mat4(1.0f), Time * glm::radians(90.0f), glm::vec3(0.0f, 0.0f, 1.0f)),
            .View = glm::lookAt(glm::vec3(2.0f, 2.0f, 2.0f), glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f)),
            .Proj = glm::perspective(glm::radians(45.0f), Aspect, 0.1f, 10.0f)
        };

        std::memcpy(UniformBuffersMapped[CurrentFrame], &Ubo, sizeof(Ubo));
    }

    void BMRenderer::CreateSyncObjects()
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

    void BMRenderer::DrawFrame()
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

        Editor->BuildFrame();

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

    void BMRenderer::RecreateSwapChain()
    {
        vk::Extent2D Extent = Window.GetExtent();
        while (Extent.width == 0 || Extent.height == 0)
        {
            Extent = Window.GetExtent();
            glfwWaitEvents();
        }

        Device.GetDevice().waitIdle();

        SwapChain = std::make_unique<BMSwapChain>(Device, Extent);
        CreateDepthResources();
    }

    void BMRenderer::TransitionSwapChainImage(
        const vk::raii::CommandBuffer &CommandBuffer,
        const uint32_t ImageIndex,
        const vk::ImageLayout OldLayout,
        const vk::ImageLayout NewLayout,
        const vk::AccessFlags2 SrcAccessMask,
        const vk::AccessFlags2 DstAccessMask,
        const vk::PipelineStageFlags2 SrcStageMask,
        const vk::PipelineStageFlags2 DstStageMask) const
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

    void BMRenderer::RecordCommandBuffer(const uint32_t ImageIndex) const
    {
        const vk::raii::CommandBuffer &CommandBuffer = CommandBuffers[FrameIndex];

        constexpr vk::CommandBufferBeginInfo BeginInfo{};
        CommandBuffer.begin(BeginInfo);
        
        TransitionSwapChainImage(
            CommandBuffer,
            ImageIndex,
            vk::ImageLayout::eUndefined,
            vk::ImageLayout::eColorAttachmentOptimal,
            {},
            vk::AccessFlagBits2::eColorAttachmentWrite,
            vk::PipelineStageFlagBits2::eColorAttachmentOutput,
            vk::PipelineStageFlagBits2::eColorAttachmentOutput);

        const vk::ImageMemoryBarrier2 DepthBarrier{
            .srcStageMask = vk::PipelineStageFlagBits2::eEarlyFragmentTests | vk::PipelineStageFlagBits2::eLateFragmentTests,
            .srcAccessMask = vk::AccessFlagBits2::eDepthStencilAttachmentWrite,
            .dstStageMask = vk::PipelineStageFlagBits2::eEarlyFragmentTests | vk::PipelineStageFlagBits2::eLateFragmentTests,
            .dstAccessMask = vk::AccessFlagBits2::eDepthStencilAttachmentWrite | vk::AccessFlagBits2::eDepthStencilAttachmentRead,
            .oldLayout = vk::ImageLayout::eUndefined,
            .newLayout = vk::ImageLayout::eDepthAttachmentOptimal,
            .srcQueueFamilyIndex = vk::QueueFamilyIgnored,
            .dstQueueFamilyIndex = vk::QueueFamilyIgnored,
            .image = *DepthImage,
            .subresourceRange = vk::ImageSubresourceRange{
                .aspectMask = vk::ImageAspectFlagBits::eDepth,
                .baseMipLevel = 0,
                .levelCount = 1,
                .baseArrayLayer = 0,
                .layerCount = 1,
            },
        };
        const vk::DependencyInfo DepthDependencyInfo{
            .dependencyFlags = {},
            .imageMemoryBarrierCount = 1,
            .pImageMemoryBarriers = &DepthBarrier,
        };
        CommandBuffer.pipelineBarrier2(DepthDependencyInfo);

        // In editor mode the game is docked to the viewport between the
        // settings bar, project browser and scene outliner; the rest of the
        // swap chain image is filled with the opaque editor background.
        const vk::Extent2D SwapChainExtent = SwapChain->GetSwapChainExtent();
        const vk::Rect2D GameRect = Editor->GetMode() == BMEditorMode::Editor
                                        ? Editor->GetGameViewport()
                                        : vk::Rect2D{
                                              .offset = vk::Offset2D{.x = 0, .y = 0},
                                              .extent = SwapChainExtent,
                                          };

        vk::ClearValue ClearColour{{0.0f, 0.0f, 0.0f, 1.0f}};
        if (Editor->GetMode() == BMEditorMode::Editor)
        {
            ClearColour = vk::ClearValue{{0.09f, 0.09f, 0.11f, 1.0f}};
        }
        const vk::RenderingAttachmentInfo ColourAttachment{
            .imageView = SwapChain->GetImageView(ImageIndex),
            .imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
            .loadOp = vk::AttachmentLoadOp::eClear,
            .storeOp = vk::AttachmentStoreOp::eStore,
            .clearValue = ClearColour,
        };

        vk::ClearValue ClearDepth{{.depth = 1.0f, .stencil = 0}};
        const vk::RenderingAttachmentInfo DepthAttachment{
            .imageView = *DepthImageView,
            .imageLayout = vk::ImageLayout::eDepthAttachmentOptimal,
            .loadOp = vk::AttachmentLoadOp::eClear,
            .storeOp = vk::AttachmentStoreOp::eDontCare,
            .clearValue = ClearDepth,
        };

        const vk::RenderingInfo RenderingInfo{
            .renderArea = vk::Rect2D{
                .offset = vk::Offset2D{.x = 0, .y = 0},
                .extent = SwapChainExtent,
            },
            .layerCount = 1,
            .colorAttachmentCount = 1,
            .pColorAttachments = &ColourAttachment,
            .pDepthAttachment = &DepthAttachment,
        };
        CommandBuffer.beginRendering(RenderingInfo);

        const vk::Viewport Viewport{
            .x = static_cast<float>(GameRect.offset.x),
            .y = static_cast<float>(GameRect.offset.y) + static_cast<float>(GameRect.extent.height),
            .width = static_cast<float>(GameRect.extent.width),
            .height = -static_cast<float>(GameRect.extent.height),
            .minDepth = 0.0f,
            .maxDepth = 1.0f
        };
        const vk::Rect2D Scissor{.offset = GameRect.offset, .extent = GameRect.extent};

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

        // Render the editor UI on top of the scene. The editor opens its own
        // dynamic rendering scope with a load op that preserves the scene
        // already stored in the swap chain image. In game mode the editor
        // builds no windows, so the draw data is empty and this is a no-op.
        Editor->Render(CommandBuffer, SwapChain->GetImageView(ImageIndex), SwapChain->GetSwapChainExtent());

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

    void BMRenderer::CreateTextureImage()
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
        std::tie(TextureImage, TextureImageMemory) = BMImage::CreateImage(
                                                           Device,
                                                           static_cast<uint32_t>(TextureWidth),
                                                           static_cast<uint32_t>(TextureHeight),
                                                           Format,
                                                           vk::ImageTiling::eOptimal,
                                                           vk::ImageUsageFlagBits::eTransferDst | vk::ImageUsageFlagBits::eSampled,
                                                           vk::MemoryPropertyFlagBits::eDeviceLocal);

        const vk::raii::CommandBuffer CommandBuffer = Device.BeginSingleTimeCommands();
        BMImage::TransitionImageLayout(CommandBuffer, TextureImage, vk::ImageLayout::eUndefined, vk::ImageLayout::eTransferDstOptimal, vk::ImageAspectFlagBits::eColor);
        BMImage::CopyBufferToImage(
            CommandBuffer, 
            StagingBuffer, 
            TextureImage, 
            static_cast<uint32_t>(TextureWidth), 
            static_cast<uint32_t>(TextureHeight));
        BMImage::TransitionImageLayout(CommandBuffer, TextureImage, vk::ImageLayout::eTransferDstOptimal, vk::ImageLayout::eShaderReadOnlyOptimal, vk::ImageAspectFlagBits::eColor);
        Device.EndSingleTimeCommands(std::move(CommandBuffer));
        
        TextureImageView = BMImage::CreateImageView(Device, TextureImage, Format, vk::ImageAspectFlagBits::eColor);
    }
    
    void BMRenderer::CreateTextureSampler()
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
    
    void BMRenderer::CreateDepthResources()
    {
        DepthFormat = FindSupportedDepthFormat(
            {   vk::Format::eD32Sfloat, 
                vk::Format::eD32SfloatS8Uint, 
                vk::Format::eD24UnormS8Uint
            },
            vk::ImageTiling::eOptimal,
            vk::FormatFeatureFlagBits::eDepthStencilAttachment);
        
        std::tie(DepthImage, DepthImageMemory) = BMImage::CreateImage(
           Device,
           SwapChain->GetSwapChainExtent().width,
           SwapChain->GetSwapChainExtent().height,
           DepthFormat,
           vk::ImageTiling::eOptimal,
           vk::ImageUsageFlagBits::eDepthStencilAttachment,
           vk::MemoryPropertyFlagBits::eDeviceLocal);
        DepthImageView = BMImage::CreateImageView(Device, DepthImage, DepthFormat,vk::ImageAspectFlagBits::eDepth);
    }
    
    vk::Format BMRenderer::FindSupportedDepthFormat(const std::vector<vk::Format>& Formats, const vk::ImageTiling Tiling, const vk::FormatFeatureFlags Features) const
    {
        const vk::raii::PhysicalDevice PhysicalDevice = Device.GetPhysicalDevice();
        assert(PhysicalDevice != nullptr && "Cannot find supported formats! Physical Device is null!");
        
        for (const vk::Format& Format : Formats)
        {
            const vk::FormatProperties FormatProperties = PhysicalDevice.getFormatProperties(Format);
            
            const bool BTilingLinear = Tiling == vk::ImageTiling::eLinear && (FormatProperties.linearTilingFeatures & Features) == Features;
            const bool BTilingOptimal = Tiling == vk::ImageTiling::eOptimal && (FormatProperties.optimalTilingFeatures & Features) == Features;
            if (BTilingLinear || BTilingOptimal)
            {
                return Format;
            }
        }
        
        throw std::runtime_error("Not supported format!");
    }

    void BMRenderer::LoadModels()
    {
        std::vector<BMModel::Vertex> Vertices {
        BMModel::Vertex({-0.5f, -0.5f, 0.0f}, {1.0f, 0.0f, 0.0f}, {0.0f, 0.0f}),
        BMModel::Vertex({0.5f, -0.5f, 0.0f}, {0.0f, 1.0f, 0.0f}, {1.0f, 0.0f}),
        BMModel::Vertex({0.5f, 0.5f, 0.0f}, {0.0f, 0.0f, 1.0f}, {1.0f, 1.0f}),
        BMModel::Vertex({-0.5f, 0.5f, 0.0f}, {1.0f, 1.0f, 1.0f}, {0.0f, 1.0f}),

        BMModel::Vertex({-0.5f, -0.5f, -0.5f}, {1.0f, 0.0f, 0.0f}, {0.0f, 0.0f}),
        BMModel::Vertex({0.5f, -0.5f, -0.5f}, {0.0f, 1.0f, 0.0f}, {1.0f, 0.0f}),
        BMModel::Vertex({0.5f, 0.5f, -0.5f}, {0.0f, 0.0f, 1.0f}, {1.0f, 1.0f}),
        BMModel::Vertex({-0.5f, 0.5f, -0.5f}, {1.0f, 1.0f, 1.0f}, {0.0f, 1.0f})
        };
        const std::vector<uint16_t> Indices {
            0, 1, 2, 2, 3, 0,
            4, 5, 6, 6, 7, 4};

        Model = std::make_unique<BMModel>(Device, Vertices, Indices);
    }
}