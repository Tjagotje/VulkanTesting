#include "RenderEngine.hpp"
#include "memory/Buffer.hpp"
#include "renderEngine/compute/CellSortStage.hpp"
#include "vulkan/vulkan.hpp"
#include "vulkanEngine/VulkanEngine.hpp"

#include <iostream>
#include <stdexcept>
#include <random>

#include <vulkan/vulkan_core.h>



namespace FluidSim {

RenderEngine::RenderEngine(VulkanEngine& vulkan, uint32_t sphere_count) 
    : vulkan(vulkan),
      MAX_FRAMES_IN_FLIGHT(vulkan.MAX_FRAMES_IN_FLIGHT)
{
    simData.sphere_count = sphere_count;

    awaitSwap = std::vector<bool>(MAX_FRAMES_IN_FLIGHT);
    
    initCommandBuffers();
    initSyncObjects();
    initBuffers();

    // TODO fix simdata

    drawStage.emplace( vulkan, simData );
    simulateStage.emplace( vulkan, simData, MAX_FRAMES_IN_FLIGHT );
    cellSortStage.emplace( vulkan, simData, MAX_FRAMES_IN_FLIGHT );

    graphicsStages.push_back(&*drawStage);
    computeStages.push_back(&*simulateStage);
    computeStages.push_back(&*cellSortStage);

    std::cout << "RenderEngine init succesfull!" << std::endl;
}

RenderEngine::~RenderEngine() {
    vulkan.device().waitIdle();
}

void RenderEngine::initCommandBuffers() {
    // Pools
    vk::CommandPoolCreateInfo createInfo{
        .flags            = vk::CommandPoolCreateFlagBits::eResetCommandBuffer,
        .queueFamilyIndex = vulkan.graphicsQueueIndex()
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

    // COMPUTE

    createInfo = {
        .flags            = vk::CommandPoolCreateFlagBits::eResetCommandBuffer,
        .queueFamilyIndex = vulkan.computeQueueIndex()
    };
    computeCommandPool = vk::raii::CommandPool(vulkan.device(), createInfo);

    // Command Buffers
    allocateInfo = {
        .commandPool = computeCommandPool,
        .level = vk::CommandBufferLevel::ePrimary,
        .commandBufferCount = MAX_FRAMES_IN_FLIGHT,
    };

    computeCommandBuffers = vk::raii::CommandBuffers(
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
        computeFences.emplace_back(vulkan.device(), vk::FenceCreateInfo{
            .flags = vk::FenceCreateFlagBits::eSignaled
        });
    }
}

void RenderEngine::drawFrame(uint32_t frameIndex, float delta_frame){
    auto &device = vulkan.device();

    uint32_t prevIndex = (frameIndex + MAX_FRAMES_IN_FLIGHT - 1) % MAX_FRAMES_IN_FLIGHT;

    std::array<vk::Fence, 2> fences = {
        *inFlightFences[frameIndex],
        *computeFences[frameIndex]
    };

    // Wait for frame to finish presenting
    auto fenceResult = device.waitForFences(
        fences, vk::True, UINT64_MAX);
    if (fenceResult != vk::Result::eSuccess) {
        throw std::runtime_error("Failed to wait for in flight fence!");
    }
    device.resetFences(fences);


    // Get next swapchain image
    auto [result, imageIndex] = vulkan.swapChain().acquireNextImage(
        UINT64_MAX,
        *presentedSemaphores[frameIndex],
        nullptr
    );

    const vk::Image &scImage = vulkan.swapChainImage(imageIndex);

    // Submit graphics

    auto &gCmd = graphicsCommandBuffers[frameIndex];
    gCmd.begin({});

    scImageTransitionDraw(gCmd, scImage);

    for(auto& stage : graphicsStages) {
        stage->record(gCmd, imageIndex, frameIndex, delta_frame);
    }

    scImageTransitionPresent(gCmd, scImage);

    gCmd.end();

    // Submitting
    auto graphicsQueue = vulkan.graphicsQueue();
    vk::PipelineStageFlags waitDestinationStageMask(
        vk::PipelineStageFlagBits::eColorAttachmentOutput
    );
    const vk::SubmitInfo gSubmits{
        .waitSemaphoreCount = 1,
        .pWaitSemaphores    = &*presentedSemaphores[frameIndex],
        .pWaitDstStageMask  = &waitDestinationStageMask,
        .commandBufferCount = 1,
        .pCommandBuffers    = &*gCmd,
        .signalSemaphoreCount = 1,
        .pSignalSemaphores  = &*renderedSemaphores[imageIndex]
    };

    graphicsQueue.submit(gSubmits, *inFlightFences[frameIndex]);

    // Compute Queue

    auto &cCmd = computeCommandBuffers[frameIndex];
    cCmd.begin({});

    vk::MemoryBarrier2 barrier{
        .srcStageMask  = vk::PipelineStageFlagBits2::eComputeShader,
        .srcAccessMask = vk::AccessFlagBits2::eShaderStorageWrite,
        .dstStageMask  = vk::PipelineStageFlagBits2::eComputeShader,
        .dstAccessMask = vk::AccessFlagBits2::eShaderStorageRead |
                        vk::AccessFlagBits2::eShaderStorageWrite
    };
    cCmd.pipelineBarrier2({ .memoryBarrierCount = 1, .pMemoryBarriers = &barrier });

    // first sort stage

    cellSortStage->record(cCmd, imageIndex, prevIndex, delta_frame);

    if(cellSortStage->sorted()) {
        uint32_t temp = MAX_FRAMES_IN_FLIGHT;
        std::swap(simData.spherePos[prevIndex], simData.spherePos[temp]);
        std::swap(simData.sphereVel[prevIndex], simData.sphereVel[temp]);
        std::swap(simData.sphereAcc[prevIndex], simData.sphereAcc[temp]);
    }

    simulateStage->record(cCmd, imageIndex, frameIndex, delta_frame);

    cCmd.end();

    // Submitting
    auto computeQueue = vulkan.computeQueue();
    waitDestinationStageMask = {
        vk::PipelineStageFlagBits::eComputeShader
    };
    const vk::SubmitInfo cSubmits{
        .waitSemaphoreCount = 0,
        .pWaitDstStageMask  = &waitDestinationStageMask,
        .commandBufferCount = 1,
        .pCommandBuffers    = &*cCmd,
        .signalSemaphoreCount = 0
    };

    computeQueue.submit(cSubmits, *computeFences[frameIndex]);

    // Present

    const vk::PresentInfoKHR presentInfo {
        .waitSemaphoreCount = 1,
        .pWaitSemaphores    = &*renderedSemaphores[imageIndex],
        .swapchainCount     = 1,
        .pSwapchains        = &*vulkan.swapChain(),
        .pImageIndices      = &imageIndex,
    };

    result = graphicsQueue.presentKHR(presentInfo);
}

void RenderEngine::initBuffers() {
    uint32_t sphere_count = simData.sphere_count;
    vk::DeviceSize size = sizeof(glm::vec4) * sphere_count;

    std::vector<glm::vec4> hostSpherePos(sphere_count);
    std::vector<glm::vec4> hostSphereVel(sphere_count);
    std::vector<glm::vec4> hostSphereAcc(sphere_count);

    // Fill in uniform grid of spheres

    uint32_t side = static_cast<uint32_t>(std::cbrt(static_cast<double>(sphere_count))) + 10;
    uint32_t layer = side * side;
    float dr = 2.0 / (side - 1);
    for(uint32_t i = 0; i < sphere_count; i++){
        float x = static_cast<float>(i % side) * dr  - 1.0f;
        float y = static_cast<float>((i % layer) / side) * dr - 1.0f;
        float z = static_cast<float>(i / layer) * dr * 1.0f - 1.0f;

        hostSpherePos[i] = glm::vec4(x,y,z,1.0);
    }


    // Give random tiny velocities to start

    std::mt19937 rng{std::random_device{}()};
    std::uniform_real_distribution<float> dist(-0.05f, 0.05f);

    for (auto& v : hostSphereVel)
        v = glm::vec4( dist(rng), dist(rng) - 1.5f, 0.2f, 0.0f );

    const auto bufferUsage = 
        vk::BufferUsageFlagBits::eStorageBuffer
        | vk::BufferUsageFlagBits::eTransferDst
        | vk::BufferUsageFlagBits::eShaderDeviceAddress;

    for(auto frameIndex = 0; frameIndex < MAX_FRAMES_IN_FLIGHT + 2; ++frameIndex){
        std::string frameString = std::to_string(frameIndex);
        
        simData.spherePos.emplace_back(
            &vulkan.allocator(),
            size,
            bufferUsage,
            BufferType::Storage
        );
        simData.spherePos.back().copyMemoryStaged(
            hostSpherePos.data(),
            size,
            graphicsCommandPool,
            vulkan.device(),
            vulkan.graphicsQueue());
        vulkan.setName(simData.spherePos.back().handle(),
            ("posBuffer" + frameString).c_str());

        simData.sphereVel.emplace_back(
            &vulkan.allocator(),
            size,
            bufferUsage,
            BufferType::Storage
        );
        simData.sphereVel.back().copyMemoryStaged(
            hostSphereVel.data(),
            size,
            graphicsCommandPool,
            vulkan.device(),
            vulkan.graphicsQueue());
        vulkan.setName(simData.sphereVel.back().handle(),
            ("velBuffer" + frameString).c_str());

        simData.sphereAcc.emplace_back(
            &vulkan.allocator(),
            size,
            bufferUsage,
            BufferType::Storage
        );
        simData.sphereAcc.back().copyMemoryStaged(
            hostSphereAcc.data(),
            size,
            graphicsCommandPool,
            vulkan.device(),
            vulkan.graphicsQueue());
        vulkan.setName(simData.sphereAcc.back().handle(),
            ("accBuffer" + frameString).c_str());
    }

    simData.cells = {
        &vulkan.allocator(),
        sizeof(uint32_t) * sphere_count, 
        vk::BufferUsageFlagBits::eStorageBuffer | vk::BufferUsageFlagBits::eShaderDeviceAddress,
        BufferType::Storage
    };

    simData.offsets = {
        &vulkan.allocator(),
        sizeof(uint32_t) * (20 * 20 * 20 + 1),
        vk::BufferUsageFlagBits::eStorageBuffer | vk::BufferUsageFlagBits::eShaderDeviceAddress,
        BufferType::Storage
    };

    vulkan.setName(simData.cells.handle(), "cells");
    vulkan.setName(simData.offsets.handle(), "cellOffsets");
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