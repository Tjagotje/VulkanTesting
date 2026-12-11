#pragma once

// Repeated actions:
// write descriptor sets
// createPipeline(shaderModule, shaderFunction, sizeof(PushData), descriptorsetLayout, device)
// record = cmd.bindPipeline, cmd.pushConstants, ... dispatch

#include "vulkanEngine/VulkanEngine.hpp"
#include <vulkan/vulkan_raii.hpp>

namespace FluidSim {

template <typename PushData>
class ComputeShader{
    static_assert(sizeof(PushData) <= 256, "Exceeds push constant size!");

public:
    ComputeShader(
        const vk::raii::ShaderModule& shaderModule,
        const char* shaderFunction,
        const vk::raii::DescriptorSetLayout& descriptorSetLayout,
        const VulkanEngine& vulkan
    );

    void record(vk::raii::CommandBuffer& cmd, PushData pd, uint32_t count_x, uint32_t count_y, uint32_t count_z);

    const vk::raii::ShaderModule& shaderModule;
    const char* shaderFunction;
    const vk::raii::DescriptorSetLayout& descriptorSetLayout;
    const VulkanEngine& vulkan;

};

}