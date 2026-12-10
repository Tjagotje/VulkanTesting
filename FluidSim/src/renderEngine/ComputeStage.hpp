#pragma once

#include <utility>

#include "RenderStage.hpp"
#include "vulkanEngine/VulkanEngine.hpp"
#include <vulkan/vulkan_raii.hpp>

namespace FluidSim {

class ComputeStage : public RenderStage {
public:
    ComputeStage(const VulkanEngine& vulkan,
        const SimulationData& simData,
        uint32_t MAX_FRAMES_IN_FLIGHT
    );
    void record(
        vk::raii::CommandBuffer &cmd,
        uint32_t imageIndex,
        uint32_t frameIndex,
        float delta_frame
    ) override;
    void resize(vk::Extent2D ext) override {};
private:
    void createDescriptorSetLayout();
    
    std::pair<vk::raii::Pipeline, vk::raii::PipelineLayout> createPipeline(
        const char* shaderFunction
    );

    void createPosPipeline();
    void createAccPipeline();
    void createSemaphores();
    void writeDescriptorSets(
        vk::raii::CommandBuffer &cmd,
        uint32_t prevIndex,
        uint32_t nextIndex);

    uint32_t MAX_FRAMES_IN_FLIGHT;

    vk::raii::DescriptorSetLayout descriptorSetLayout = nullptr;

    vk::raii::ShaderModule shaderModule = nullptr;

    vk::raii::PipelineLayout posPipelineLayout = nullptr;
    vk::raii::Pipeline posPipeline = nullptr;

    vk::raii::PipelineLayout accPipelineLayout = nullptr;
    vk::raii::Pipeline accPipeline = nullptr;

    std::vector<vk::raii::Semaphore> computeSemaphores;

    struct PushData {
        vk::DeviceAddress spherePos;
        vk::DeviceAddress sphereVel;
        float dt;
        uint32_t sphere_count;
    };
};

}