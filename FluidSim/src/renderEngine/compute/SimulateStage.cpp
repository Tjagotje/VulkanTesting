#include "SimulateStage.hpp"
#include "renderEngine/compute/ComputeShader.hpp"
#include <cstdint>
#include <vulkan/vulkan_raii.hpp>

namespace FluidSim {

SimulateStage::SimulateStage(
    const VulkanEngine& vulkan,
    const SimulationData& simData,
    uint32_t MAX_FRAMES_IN_FLIGHT
) : RenderStage(vulkan, simData)
  , MAX_FRAMES_IN_FLIGHT(MAX_FRAMES_IN_FLIGHT)
 , posShader(shaderModule, "computePos", descriptorSetLayout, vulkan)
 , accShader(shaderModule, "computeAcc", descriptorSetLayout, vulkan)
{ }


const uint32_t ROUNDS = 10;

void SimulateStage::record(
    vk::raii::CommandBuffer &cmd,
    uint32_t imageIndex,
    uint32_t frameIndex,
    float delta_frame
) {
    // ..
    // https://docs.vulkan.org/tutorial/latest/11_Compute_Shader.html

    //float dt = delta_frame * 0.2;
    float dt = 0.003f / ROUNDS;
    PushData pd = {
        .dt = dt,
        .sphere_count = simData.sphere_count
    };

    uint32_t nextFrameIndex = (frameIndex + MAX_FRAMES_IN_FLIGHT - 1) % MAX_FRAMES_IN_FLIGHT;
    uint32_t dispatchCount = (simData.sphere_count + 63) / 64;

    uint32_t prevIndex = frameIndex;
    uint32_t nextIndex = MAX_FRAMES_IN_FLIGHT; // tempA


    for(auto round = 0; round < ROUNDS; ++round){
        writeDescriptorSets(cmd, prevIndex, nextIndex);

        // Pos pipeline

        posShader.record(cmd, pd, dispatchCount, 1, 1);

        computeBarrier(cmd);

        accShader.record(cmd, pd, dispatchCount, 1, 1);

        computeBarrier(cmd);

        prevIndex = nextIndex;
        if (round == ROUNDS - 2){
            nextIndex = nextFrameIndex;
        } else {
            nextIndex = MAX_FRAMES_IN_FLIGHT + (round % 2); //alternate tempA & tempB;
        }
    }
}

vk::raii::DescriptorSetLayout SimulateStage::createDescriptorSetLayout() {

    // particle pos: prev & new = 2 
    // structure = prev pos / new pos / prev vel / new vel / prev acc / new acc
    // #6 = cells!
    // #7 = offsets!
    std::array<vk::DescriptorSetLayoutBinding, 8> bindings{};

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
        .bindingCount = static_cast<uint32_t>(bindings.size()),
        .pBindings = bindings.data()
    };

    return {vulkan.device(), layoutInfo};
}


void SimulateStage::writeDescriptorSets(
    vk::raii::CommandBuffer &cmd,
    uint32_t prevIndex,
    uint32_t nextIndex
) {
    constexpr uint32_t BUFFER_COUNT = 8;

    vk::Buffer buffers[BUFFER_COUNT] = {
        simData.spherePos[prevIndex].handle(),
        simData.spherePos[nextIndex].handle(),
        simData.sphereVel[prevIndex].handle(),
        simData.sphereVel[nextIndex].handle(),
        simData.sphereAcc[prevIndex].handle(),
        simData.sphereAcc[nextIndex].handle(),
        simData.cells.handle(),
        simData.offsets.handle(),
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

        posShader.pushDescriptorSet(cmd, write);
        
        accShader.pushDescriptorSet(cmd, write);
    }

}


}