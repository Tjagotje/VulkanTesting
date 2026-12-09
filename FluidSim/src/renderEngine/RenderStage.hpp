#pragma once

#include <vulkan/vulkan_raii.hpp>
#include "vulkanEngine/VulkanEngine.hpp"

namespace FluidSim {

class RenderStage {
public:
    RenderStage(const VulkanEngine& vulkan) : vulkan(vulkan) {}
    virtual ~RenderStage() = default;
    virtual void record(vk::raii::CommandBuffer &cmd, uint32_t imageIndex, uint32_t frameIndex) = 0;
    virtual void resize(vk::Extent2D) = 0;
protected:
    vk::raii::ShaderModule readShader(
        const vk::raii::Device& device, const std::string& filename);

    vk::raii::DescriptorSetLayout descriptorSetLayout = nullptr;
    vk::raii::PipelineLayout pipelineLayout = nullptr;
    vk::raii::Pipeline pipeline = nullptr;

    const VulkanEngine& vulkan;
};

}