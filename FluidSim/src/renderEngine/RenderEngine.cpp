#include "RenderEngine.hpp"
#include "memory/Buffer.hpp"
#include "renderEngine/DrawStage.hpp"
#include "renderEngine/ComputeStage.hpp"
#include "vulkan/vulkan.hpp"
#include "vulkanEngine/VulkanEngine.hpp"

#include <iostream>
#include <stdexcept>
#include <memory>
#include <random>

#include <vulkan/vulkan_core.h>



namespace FluidSim {

RenderEngine::RenderEngine(VulkanEngine& vulkan, uint32_t sphere_count) 
    : vulkan(vulkan), 
      sphere_count(sphere_count),
      MAX_FRAMES_IN_FLIGHT(vulkan.MAX_FRAMES_IN_FLIGHT)
{
    initCommandBuffers();
    initSyncObjects();
    initBuffers();

    renderStages.push_back(
        std::make_unique<DrawStage>(
            vulkan, spherePos, sphereVel, sphere_count)
    );

    renderStages.push_back(
        std::make_unique<ComputeStage>(
            vulkan, spherePos, sphereVel, sphere_count)
    );

    std::cout << "RenderEngine init succesfull!" << std::endl;
}

RenderEngine::~RenderEngine() {
    vulkan.device().waitIdle();
}

void RenderEngine::initCommandBuffers() {
    // Pools
    vk::CommandPoolCreateInfo createInfo{
        .flags            = vk::CommandPoolCreateFlagBits::eResetCommandBuffer,
        .queueFamilyIndex = graphicsQueueIndex
    };
    graphicsCommandPool = vk::raii::CommandPool(vulkan.device(), createInfo);

    // Command Buffers
    vk::CommandBufferAllocateInfo allocateInfo{
        .commandPool = graphicsCommandPool,
        .level = vk::CommandBufferLevel::ePrimary,
        .commandBufferCount = MAX_FRAMES_IN_FLIGHT,
    };

    graphicsCommandBuffers = vk::raii::CommandBuffers(
        vulkan.device(), allocateInfo
    );
}

void RenderEngine::initSyncObjects(){

    // presentedSemaphore:  signal by acquireNextImage, wait by submit() --> frameIndex (parallel data)
    //      logic: presentedSemaphore only gives us index. GPU stil needs to wait semaphore for actual image use
    // renderedSemaphore:   signal by queue.submit(),  wait by queue.presentKHR() --> imageIndex (swapChainImage)
    // inFlightFence:       signal by queue.submit(), wait by CPU --> frameIndex (parallel data)

    for (size_t i = 0; i < vulkan.swapChainSize(); i++){
        renderedSemaphores.emplace_back(vulkan.device(), vk::SemaphoreCreateInfo());
    }

    for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++){
        presentedSemaphores.emplace_back(vulkan.device(), vk::SemaphoreCreateInfo());
        inFlightFences.emplace_back(vulkan.device(), vk::FenceCreateInfo{
            .flags = vk::FenceCreateFlagBits::eSignaled
        });
    }
}

void RenderEngine::drawFrame(uint32_t frameIndex){
    auto &device = vulkan.device();

    // Wait for frame to finish presenting
    auto fenceResult = device.waitForFences(*inFlightFences[frameIndex], vk::True, UINT64_MAX);
    if (fenceResult != vk::Result::eSuccess) {
        throw std::runtime_error("Failed to wait for in flight fence!");
    }
    device.resetFences(*inFlightFences[frameIndex]);

    // Get next swapchain image
    auto [result, imageIndex] = vulkan.swapChain().acquireNextImage(
        UINT64_MAX,
        *presentedSemaphores[frameIndex],
        nullptr
    );

    const vk::Image &scImage = vulkan.swapChainImage(imageIndex);

    auto &cmd = graphicsCommandBuffers[frameIndex];
    cmd.begin({});

    scImageTransitionDraw(cmd, scImage);
    

    for(auto& stage : renderStages) {
        stage->record(cmd, imageIndex, frameIndex);
    }

    scImageTransitionPresent(cmd, scImage);

    cmd.end();

    // Submitting
    auto queue = vulkan.graphicsQueue();
    vk::PipelineStageFlags waitDestinationStageMask(
        vk::PipelineStageFlagBits::eColorAttachmentOutput
    );
    const vk::SubmitInfo submits{
        .waitSemaphoreCount = 1,
        .pWaitSemaphores    = &*presentedSemaphores[frameIndex],
        .pWaitDstStageMask  = &waitDestinationStageMask,
        .commandBufferCount = 1,
        .pCommandBuffers    = &*cmd,
        .signalSemaphoreCount = 1,
        .pSignalSemaphores  = &*renderedSemaphores[imageIndex]
    };

    queue.submit(submits, *inFlightFences[frameIndex]);

    const vk::PresentInfoKHR presentInfo {
        .waitSemaphoreCount = 1,
        .pWaitSemaphores    = &*renderedSemaphores[imageIndex],
        .swapchainCount     = 1,
        .pSwapchains        = &*vulkan.swapChain(),
        .pImageIndices      = &imageIndex,
    };

    result = queue.presentKHR(presentInfo);

    frameIndex = (frameIndex + 1) % MAX_FRAMES_IN_FLIGHT;
}

void RenderEngine::initBuffers() {
    vk::DeviceSize size = sizeof(glm::vec4) * sphere_count;

    std::vector<glm::vec4> hostSpherePos(sphere_count);
    std::vector<glm::vec4> hostSphereVel(sphere_count);

    std::mt19937 rng{std::random_device{}()};
    std::uniform_real_distribution<float> dist(-1.0f, 1.0f);

    for (auto& p : hostSpherePos)
        p = glm::vec4(dist(rng), dist(rng), dist(rng), 1.0f);

    for (auto& v : hostSphereVel)
        v = glm::vec4( 0.1f, 0.1f, 0.0f, 0.0f );

    const auto bufferUsage = 
        vk::BufferUsageFlagBits::eStorageBuffer
        | vk::BufferUsageFlagBits::eTransferDst
        | vk::BufferUsageFlagBits::eShaderDeviceAddress;

    for(auto frameIndex = 0; frameIndex < MAX_FRAMES_IN_FLIGHT; ++frameIndex){
        spherePos.emplace_back(
            &vulkan.allocator(),
            size,
            bufferUsage,
            BufferType::Storage
        );
        spherePos.back().copyMemoryStaged(
            hostSpherePos.data(),
            size,
            graphicsCommandPool,
            vulkan.device(),
            vulkan.graphicsQueue());

        sphereVel.emplace_back(
            &vulkan.allocator(),
            size,
            bufferUsage,
            BufferType::Storage
        );

        sphereVel.back().copyMemoryStaged(
            hostSphereVel.data(),
            size,
            graphicsCommandPool,
            vulkan.device(),
            vulkan.graphicsQueue());
    }

}

void RenderEngine::scImageTransitionDraw(vk::raii::CommandBuffer &cmd, const vk::Image &scImage){
    vk::ImageMemoryBarrier2 barrier = {
        .srcStageMask       = vk::PipelineStageFlagBits2::eColorAttachmentOutput, 
        .srcAccessMask      = {},
        .dstStageMask       = vk::PipelineStageFlagBits2::eColorAttachmentOutput,
        .dstAccessMask      = vk::AccessFlagBits2::eColorAttachmentWrite,
        .oldLayout          = vk::ImageLayout::eUndefined,
        .newLayout          = vk::ImageLayout::eColorAttachmentOptimal,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .image              = scImage,
        .subresourceRange   = {
            .aspectMask = vk::ImageAspectFlagBits::eColor,
            .baseMipLevel = 0,
            .levelCount = 1,
            .baseArrayLayer = 0,
            .layerCount = 1
        }
    };
    cmd.pipelineBarrier2({
        .dependencyFlags = {},
        .imageMemoryBarrierCount = 1,
        .pImageMemoryBarriers = &barrier
    });
}

void RenderEngine::scImageTransitionPresent(vk::raii::CommandBuffer &cmd, const vk::Image &scImage){
    vk::ImageMemoryBarrier2 barrier = {
        .srcStageMask       = vk::PipelineStageFlagBits2::eColorAttachmentOutput, 
        .srcAccessMask      = vk::AccessFlagBits2::eColorAttachmentWrite,
        .dstStageMask       = vk::PipelineStageFlagBits2::eBottomOfPipe,
        .dstAccessMask      = {},
        .oldLayout          = vk::ImageLayout::eColorAttachmentOptimal,
        .newLayout          = vk::ImageLayout::ePresentSrcKHR,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .image              = scImage,
        .subresourceRange   = {
            .aspectMask = vk::ImageAspectFlagBits::eColor,
            .baseMipLevel = 0,
            .levelCount = 1,
            .baseArrayLayer = 0,
            .layerCount = 1
        }
    };
    cmd.pipelineBarrier2({
        .dependencyFlags = {},
        .imageMemoryBarrierCount = 1,
        .pImageMemoryBarriers = &barrier
    });
}



}