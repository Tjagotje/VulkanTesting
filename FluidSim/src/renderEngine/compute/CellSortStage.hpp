#pragma once

#include "renderEngine/RenderStage.hpp"

namespace FluidSim {

class CellSortStage : public RenderStage {
public:
    CellSortStage(const VulkanEngine& vulkan,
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
    void writeDescriptorSets(
        vk::raii::CommandBuffer &cmd,
        uint32_t prevIndex,
        uint32_t nextIndex);

    uint32_t MAX_FRAMES_IN_FLIGHT;

    vk::raii::DescriptorSetLayout descriptorSetLayout = nullptr;

    vk::raii::ShaderModule shaderModule = nullptr;

    vk::raii::PipelineLayout pipelineLayout = nullptr;
    vk::raii::Pipeline posPipeline = nullptr;

};

}