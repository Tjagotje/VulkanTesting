#include "ComputeStage.hpp"
#include "renderEngine/RenderStage.hpp"
#include "vulkan/vulkan.hpp"
#include <vulkan/vulkan_raii.hpp>

#include <iostream>

namespace FluidSim {

ComputeStage::ComputeStage(
    const VulkanEngine& vulkan,
    const std::vector<Buffer>& spherePos,
    const std::vector<Buffer>& sphereVel,
    uint32_t sphere_count
) : RenderStage(vulkan), spherePos(spherePos), sphereVel(sphereVel), sphere_count(sphere_count)
{
    createDescriptorSetLayout();
    createPipeline();
}

void ComputeStage::record(vk::raii::CommandBuffer &cmd, uint32_t imageIndex, uint32_t frameIndex) {
    // ..
    // https://docs.vulkan.org/tutorial/latest/11_Compute_Shader.html

    cmd.bindPipeline(vk::PipelineBindPoint::eCompute, pipeline);

    PushData pd = {
        .spherePos = spherePos[frameIndex].address(vulkan.device()),
        .sphereVel = sphereVel[frameIndex].address(vulkan.device()),
        .dt = 0.002f,
        .sphere_count = sphere_count
    };


    cmd.pushConstants<PushData>(
        *pipelineLayout,
        vk::ShaderStageFlagBits::eCompute,
        0,
        pd
    );

    uint32_t dispatchCount = (sphere_count + 63) / 64;

    cmd.dispatch(dispatchCount, 1, 1);
}

void ComputeStage::createDescriptorSetLayout() {
    vk::DescriptorSetLayoutCreateInfo layoutInfo{};
    descriptorSetLayout = vk::raii::DescriptorSetLayout(vulkan.device(), layoutInfo);
}

void ComputeStage::createPipeline() {
    // Compute shader
    vk::raii::ShaderModule shaderModule = readShader(
        vulkan.device(),
        "src/shaders/computeShader.spv"
    );

    vk::PipelineShaderStageCreateInfo shaderStage{
        .stage = vk::ShaderStageFlagBits::eCompute,
        .module = shaderModule,
        .pName = "computeMain"
    };


    // push constants & layout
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


}