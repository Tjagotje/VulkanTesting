#pragma once

#include "renderEngine/RenderStage.hpp"
#include "vulkanEngine/VulkanEngine.hpp"

#include "memory/Buffer.hpp"
#include <vulkan/vulkan_raii.hpp>

namespace FluidSim {

class RenderEngine {
public:
    RenderEngine(VulkanEngine& vulkan, uint32_t sphere_count);
    ~RenderEngine();

    void drawFrame(uint32_t frameIndex);
private:
    void initCommandBuffers();
    void initSyncObjects();
    void initBuffers();

    const uint32_t sphere_count;

    void scImageTransitionDraw(vk::raii::CommandBuffer& cmd, const vk::Image &scImage);
    void scImageTransitionPresent(vk::raii::CommandBuffer& cmd, const vk::Image &scImage);

    VulkanEngine& vulkan;
    const uint32_t MAX_FRAMES_IN_FLIGHT;

    uint32_t graphicsQueueIndex;
    vk::raii::CommandPool graphicsCommandPool = nullptr;
    std::vector<vk::raii::CommandBuffer> graphicsCommandBuffers;

    std::vector<vk::raii::Semaphore>    renderedSemaphores;
    std::vector<vk::raii::Semaphore>    presentedSemaphores;
    std::vector<vk::raii::Fence>        inFlightFences;

    std::vector<Buffer> spherePos;
    std::vector<Buffer> sphereVel;

    std::vector<std::unique_ptr<RenderStage>> renderStages;
};

}