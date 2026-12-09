#include "RenderEngine.hpp"
#include "memory/Buffer.hpp"
#include "renderEngine/DrawStage.hpp"
#include "vulkan/vulkan.hpp"
#include "vulkanEngine/VulkanEngine.hpp"
#include "Vertex.hpp"

#include <iostream>
#include <stdexcept>
#include <memory>

namespace FluidSim {

RenderEngine::RenderEngine(VulkanEngine& vulkan) 
    : vulkan(vulkan),
      MAX_FRAMES_IN_FLIGHT(vulkan.MAX_FRAMES_IN_FLIGHT)
{
    initCommandBuffers();
    initSyncObjects();
    
    initBuffers();

    renderStages.push_back(std::make_unique<DrawStage>(vulkan.device()));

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

    auto &cmd = graphicsCommandBuffers[frameIndex];
    cmd.begin({});

    for(auto& stage : renderStages) {
        stage->record(cmd);
    }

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
    auto [vertices, indices] = Vertex::generateSphere(
        8, 16);

    // Allocate vertices
    vk::DeviceSize vertexBufferSize = sizeof(vertices[0]) * vertices.size();
    vertexBuffer = Buffer(
        &vulkan.allocator(),
        vertexBufferSize,
        vk::BufferUsageFlagBits::eVertexBuffer | vk::BufferUsageFlagBits::eTransferDst,
        BufferType::Device
    );

    vertexBuffer.copyMemoryStaged(
        vertices.data(),
        vertexBufferSize,
        graphicsCommandPool,
        vulkan.device(),
        vulkan.graphicsQueue()
    );

    // Allocate indices
    vk::DeviceSize indexBufferSize = sizeof(indices[0]) * indices.size();
    vertexBuffer = Buffer(
        &vulkan.allocator(),
        indexBufferSize,
        vk::BufferUsageFlagBits::eIndexBuffer | vk::BufferUsageFlagBits::eTransferDst,
        BufferType::Device
    );

    vertexBuffer.copyMemoryStaged(
        indices.data(),
        indexBufferSize,
        graphicsCommandPool,
        vulkan.device(),
        vulkan.graphicsQueue()
    );
}

}