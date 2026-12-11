#pragma once

#include "renderEngine/RenderStage.hpp"
#include "vulkanEngine/VulkanEngine.hpp"

#include "renderEngine/graphics/DrawStage.hpp"
#include "renderEngine/compute/SimulateStage.hpp"
#include "renderEngine/compute/CellSortStage.hpp"

#include <vulkan/vulkan_raii.hpp>

namespace FluidSim {



class RenderEngine {
public:
    RenderEngine(VulkanEngine& vulkan, uint32_t sphere_count);
    ~RenderEngine();

    void drawFrame(uint32_t frameIndex, float delta_frame);
private:
    void initCommandBuffers();
    void initSyncObjects();
    void initBuffers();

    void scImageTransitionDraw(vk::raii::CommandBuffer& cmd, const vk::Image &scImage);
    void scImageTransitionPresent(vk::raii::CommandBuffer& cmd, const vk::Image &scImage);

    VulkanEngine& vulkan;
    const uint32_t MAX_FRAMES_IN_FLIGHT;

    uint32_t graphicsQueueIndex;
    vk::raii::CommandPool graphicsCommandPool = nullptr;
    std::vector<vk::raii::CommandBuffer> graphicsCommandBuffers;

    uint32_t computeQueueIndex;
    vk::raii::CommandPool computeCommandPool = nullptr;
    std::vector<vk::raii::CommandBuffer> computeCommandBuffers;

    std::vector<vk::raii::Semaphore>    renderedSemaphores;
    std::vector<vk::raii::Semaphore>    presentedSemaphores;
    std::vector<vk::raii::Fence>        inFlightFences;
    std::vector<vk::raii::Fence>        computeFences;

    SimulationData simData;

    DrawStage drawStage{ vulkan, simData };
    SimulateStage simulateStage{ vulkan, simData, MAX_FRAMES_IN_FLIGHT };
    CellSortStage cellSortStage{ vulkan, simData, MAX_FRAMES_IN_FLIGHT };

    std::vector<RenderStage*> graphicsStages;
    std::vector<RenderStage*> computeStages;
};

}