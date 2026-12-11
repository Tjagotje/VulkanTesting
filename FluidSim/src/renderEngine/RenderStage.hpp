#pragma once

#include <vulkan/vulkan_raii.hpp>
#include "vulkanEngine/VulkanEngine.hpp"
#include "SimulationData.hpp"

namespace FluidSim {

class RenderStage {
public:
    RenderStage(const VulkanEngine& vulkan, const SimulationData& simData) 
    : vulkan(vulkan), simData(simData) {}
    virtual ~RenderStage() = default;
    virtual void record(
        vk::raii::CommandBuffer &cmd,
        uint32_t imageIndex,
        uint32_t frameIndex,
        float delta_frame
    ) = 0;
    virtual void resize(vk::Extent2D) = 0;
protected:
    vk::raii::ShaderModule readShader(
        const vk::raii::Device& device, const std::string& filename);

    void computeBarrier(vk::raii::CommandBuffer& cmd) {
        cmd.pipelineBarrier(
            vk::PipelineStageFlagBits::eComputeShader,
            vk::PipelineStageFlagBits::eComputeShader,
            {},
            vk::MemoryBarrier{
                .srcAccessMask = vk::AccessFlagBits::eShaderWrite,
                .dstAccessMask = vk::AccessFlagBits::eShaderRead
            },
            nullptr,
            nullptr
        );
    }

    const VulkanEngine& vulkan;
    const SimulationData& simData;
};

}