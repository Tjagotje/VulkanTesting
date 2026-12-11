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
    ) : shaderModule(shaderModule)
      , shaderFunction(shaderFunction)
      , descriptorSetLayout(descriptorSetLayout)
      , vulkan(vulkan)
    {
        vk::PipelineShaderStageCreateInfo shaderStage{
            .stage = vk::ShaderStageFlagBits::eCompute,
            .module = shaderModule,
            .pName = shaderFunction
        };

        vk::PushConstantRange pushRange{
            .stageFlags = vk::ShaderStageFlagBits::eCompute,
            .offset     = 0,
            .size       = sizeof(PushData)
        };

        vk::PipelineLayoutCreateInfo pipelineLayoutInfo{
            .setLayoutCount         = 1,
            .pSetLayouts            = &*descriptorSetLayout,
            .pushConstantRangeCount = 1,
            .pPushConstantRanges    = &pushRange
        };

        pipelineLayout = vk::raii::PipelineLayout(vulkan.device(), pipelineLayoutInfo);

        vk::ComputePipelineCreateInfo createInfo {
            .stage = shaderStage,
            .layout = pipelineLayout
        };

        pipeline = vk::raii::Pipeline(
            vulkan.device().createComputePipeline(nullptr, createInfo)
        );
    }

    void record(
        vk::raii::CommandBuffer& cmd,
        PushData pd,
        uint32_t count_x,
        uint32_t count_y,
        uint32_t count_z
    ){
        cmd.bindPipeline(
            vk::PipelineBindPoint::eCompute,
            pipeline
        );

        cmd.pushConstants<PushData>(
                *pipelineLayout,
                vk::ShaderStageFlagBits::eCompute,
                0,
                pd
            );

        cmd.dispatch(count_x, count_y, count_z);
    }
    
   void pushDescriptorSet(
        vk::raii::CommandBuffer& cmd, vk::WriteDescriptorSet& write
    ) {
        cmd.pushDescriptorSet(
            vk::PipelineBindPoint::eCompute,
            pipelineLayout,
            0,
            write
        );
    }
private:
    const vk::raii::ShaderModule& shaderModule;
    const char* shaderFunction;
    const vk::raii::DescriptorSetLayout& descriptorSetLayout;
    const VulkanEngine& vulkan;

    vk::raii::PipelineLayout pipelineLayout = nullptr;
    vk::raii::Pipeline pipeline = nullptr;

};

}