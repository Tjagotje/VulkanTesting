#pragma once

#include <utility>

#include "renderEngine/RenderStage.hpp"
#include "vulkanEngine/VulkanEngine.hpp"
#include "ComputeShader.hpp"
#include <vulkan/vulkan_raii.hpp>

namespace FluidSim {

class SimulateStage : public RenderStage {
public:
    SimulateStage(const VulkanEngine& vulkan,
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
    vk::raii::DescriptorSetLayout createDescriptorSetLayout();
    
    std::pair<vk::raii::Pipeline, vk::raii::PipelineLayout> createPipeline(
        const char* shaderFunction
    );

    void writeDescriptorSets(
        vk::raii::CommandBuffer &cmd,
        uint32_t prevIndex,
        uint32_t nextIndex);

    uint32_t MAX_FRAMES_IN_FLIGHT;

    vk::raii::DescriptorSetLayout descriptorSetLayout
        = createDescriptorSetLayout();

    vk::raii::ShaderModule shaderModule
        = readShader(
        vulkan.device(),
        "src/shaders/computeShader.spv"
    );
    
    struct PushData {
        float dt;
        uint32_t sphere_count;
    };

    ComputeShader<PushData> posShader;
    ComputeShader<PushData> accShader;
    
};

}