#include "ComputeStage.hpp"
#include "renderEngine/RenderStage.hpp"
#include "vulkan/vulkan.hpp"
#include <vulkan/vulkan_raii.hpp>

namespace FluidSim {

ComputeStage::ComputeStage(
    const VulkanEngine& vulkan,
    const SimulationData& simData,
    uint32_t MAX_FRAMES_IN_FLIGHT
) : RenderStage(vulkan, simData)
  , MAX_FRAMES_IN_FLIGHT(MAX_FRAMES_IN_FLIGHT)
{
    createDescriptorSetLayout();
    createPosPipeline();
    createAccPipeline();
}

void ComputeStage::record(
    vk::raii::CommandBuffer &cmd,
    uint32_t imageIndex,
    uint32_t frameIndex,
    float delta_frame
) {
    // ..
    // https://docs.vulkan.org/tutorial/latest/11_Compute_Shader.html

    //float dt = delta_frame * 0.2;
    float dt = 1.0f/1805;
    PushData pd = {
        .spherePos = simData.spherePos[frameIndex].address(vulkan.device()),
        .sphereVel = simData.sphereVel[frameIndex].address(vulkan.device()),
        .dt = dt,
        .sphere_count = simData.sphere_count
    };

    writeDescriptorSets(cmd, frameIndex);

    uint32_t dispatchCount = (simData.sphere_count + 63) / 64;

    // Pos pipeline

    cmd.bindPipeline(vk::PipelineBindPoint::eCompute, posPipeline);

    cmd.pushConstants<PushData>(
        *posPipelineLayout,
        vk::ShaderStageFlagBits::eCompute,
        0,
        pd
    );

    cmd.dispatch(dispatchCount, 1, 1);

    // Sync 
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

    // Acc pipeline

    cmd.bindPipeline(vk::PipelineBindPoint::eCompute, accPipeline);

    cmd.pushConstants<PushData>(
        *accPipelineLayout,
        vk::ShaderStageFlagBits::eCompute,
        0,
        pd
    );

    cmd.dispatch(dispatchCount, 1, 1);
}

void ComputeStage::createDescriptorSetLayout() {

    // particle pos: prev & new = 2 
    // structure = prev pos / new pos / prev vel / new vel / prev acc / new acc
    std::array<vk::DescriptorSetLayoutBinding, 6> bindings{};

    for (uint32_t i = 0; i < bindings.size(); i++) {
        bindings[i] = vk::DescriptorSetLayoutBinding{
            .binding = i,
            .descriptorType = vk::DescriptorType::eStorageBuffer,
            .descriptorCount = 1,
            .stageFlags = vk::ShaderStageFlagBits::eCompute
        };
    }

    vk::DescriptorSetLayoutCreateInfo layoutInfo{
        .flags = vk::DescriptorSetLayoutCreateFlagBits::ePushDescriptor,
        .bindingCount = 6,
        .pBindings = bindings.data()
    };

    descriptorSetLayout = vk::raii::DescriptorSetLayout(vulkan.device(), layoutInfo);
}


void ComputeStage::writeDescriptorSets(
    vk::raii::CommandBuffer &cmd,
    uint32_t frameIndex
) {
    uint32_t prevIndex = (frameIndex + MAX_FRAMES_IN_FLIGHT - 1) % MAX_FRAMES_IN_FLIGHT;

    constexpr uint32_t BUFFER_COUNT = 6;

    vk::Buffer buffers[BUFFER_COUNT] = {
        simData.spherePos[prevIndex].handle(),
        simData.spherePos[frameIndex].handle(),
        simData.sphereVel[prevIndex].handle(),
        simData.sphereVel[frameIndex].handle(),
        simData.sphereAcc[prevIndex].handle(),
        simData.sphereAcc[frameIndex].handle()
    };

    for(uint32_t i = 0; i < BUFFER_COUNT; i++){
        vk::DescriptorBufferInfo bufferInfo {
            .buffer = buffers[i],
            .offset = 0,
            .range = vk::WholeSize
        };

        vk::WriteDescriptorSet write{
            .dstBinding = i,
            .dstArrayElement = 0,
            .descriptorCount = 1,
            .descriptorType = vk::DescriptorType::eStorageBuffer,
            .pBufferInfo = &bufferInfo
        };

        cmd.pushDescriptorSet(
            vk::PipelineBindPoint::eCompute,
            posPipelineLayout,
            0,
            write
        );
        
        cmd.pushDescriptorSet(
            vk::PipelineBindPoint::eCompute,
            accPipelineLayout,
            0,
            write
        );
    }

}

void ComputeStage::createPosPipeline() {
    // Compute shader
    vk::raii::ShaderModule shaderModule = readShader(
        vulkan.device(),
        "src/shaders/computeShader.spv"
    );

    vk::PipelineShaderStageCreateInfo shaderStage{
        .stage = vk::ShaderStageFlagBits::eCompute,
        .module = shaderModule,
        .pName = "computePos"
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

    posPipelineLayout = vk::raii::PipelineLayout(vulkan.device(), pipelineLayoutInfo);

    vk::ComputePipelineCreateInfo createInfo {
        .stage = shaderStage,
        .layout = posPipelineLayout
    };

    posPipeline = vk::raii::Pipeline(
        vulkan.device().createComputePipeline(nullptr, createInfo)
    );

}


void ComputeStage::createAccPipeline() {
    // Compute shader
    vk::raii::ShaderModule shaderModule = readShader(
        vulkan.device(),
        "src/shaders/computeShader.spv"
    );

    vk::PipelineShaderStageCreateInfo shaderStage{
        .stage = vk::ShaderStageFlagBits::eCompute,
        .module = shaderModule,
        .pName = "computeAcc"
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

    accPipelineLayout = vk::raii::PipelineLayout(vulkan.device(), pipelineLayoutInfo);

    vk::ComputePipelineCreateInfo createInfo {
        .stage = shaderStage,
        .layout = accPipelineLayout
    };

    accPipeline = vk::raii::Pipeline(
        vulkan.device().createComputePipeline(nullptr, createInfo)
    );

}


void ComputeStage::createSemaphores() {
    for(auto i = 0; i < MAX_FRAMES_IN_FLIGHT; ++i) {
        computeSemaphores.emplace_back(vulkan.device(), vk::SemaphoreCreateInfo());
    }
}

}