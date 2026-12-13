#include "CellSortStage.hpp"
#include "vulkan/vulkan.hpp"
#include <vulkan/vulkan_core.h>
#include <vulkan/vulkan_raii.hpp>

#include <iostream>

namespace FluidSim {

CellSortStage::CellSortStage(
    const VulkanEngine& vulkan,
    const SimulationData& simData,
    uint32_t MAX_FRAMES_IN_FLIGHT
) : RenderStage(vulkan, simData)
  , MAX_FRAMES_IN_FLIGHT(MAX_FRAMES_IN_FLIGHT)
{
    vulkan.setName(cellBuffer.handle(), "cellBuffer");
    vulkan.setName(histoBuffer.handle(), "histoBuffer");
    vulkan.setName(offsetBuffer.handle(), "offsetBuffer");
    vulkan.setName(sortedBuffer.handle(), "sortedBuffer");
    
 }

void CellSortStage::record(
    vk::raii::CommandBuffer &cmd,
    uint32_t imageIndex,
    uint32_t frameIndex,
    float delta_frame
) {
    steps_since_cell_sort++;

    if(steps_since_cell_sort < 10){
        return;
    }

    //std::cout << "Sorting cells!" << std::endl;

    steps_since_cell_sort = 0;

    PushData pd = {
        .sphere_count = simData.sphere_count
    };

    uint32_t index = frameIndex;

    writeDescriptorSets(cmd, index);

    cmd.fillBuffer(histoBuffer.handle(), 0, vk::WholeSize, 0);

    computeBarrier(cmd);

    histShader.record(cmd, pd, group_count, 1, 1);

    computeBarrier(cmd);

    offsetShader.record(cmd, pd, 1, 1, 1);

    computeBarrier(cmd);

    scatterShader.record(cmd, pd, group_count, 1, 1);

    computeBarrier(cmd);

    permuteShader.record(cmd, pd, 1, 1, 1);

    computeBarrier(cmd);

}

vk::raii::DescriptorSetLayout CellSortStage::createDescriptorSetLayout() {
    // many bindings....
    // 0 = cells of uint32_t (calculated on GPU)
    // 1 = histogram (NUM_BUCKETS * NUM_GROUPS)
    // 2 = offsets (NUM_BUCKETS * NUM_GROUPS)
    // 3 = sortedIndices of uint32_t

    // 4 = newCells (= cells from simData to overwrite!)

    // inBufs[3]
    // outBufs[3]

    std::array<vk::DescriptorSetLayoutBinding, 8> bindings{};
    for (uint32_t i = 0; i < 6; i++) {
        bindings[i] = vk::DescriptorSetLayoutBinding{
            .binding = i,
            .descriptorType = vk::DescriptorType::eStorageBuffer,
            .descriptorCount = 1,
            .stageFlags = vk::ShaderStageFlagBits::eCompute
        };
    }

    bindings[6] = vk::DescriptorSetLayoutBinding{
        .binding = 6,
        .descriptorType = vk::DescriptorType::eStorageBuffer,
        .descriptorCount = 3,
        .stageFlags = vk::ShaderStageFlagBits::eCompute
    };

    bindings[7] = vk::DescriptorSetLayoutBinding{
        .binding = 7,
        .descriptorType = vk::DescriptorType::eStorageBuffer,
        .descriptorCount = 3,
        .stageFlags = vk::ShaderStageFlagBits::eCompute
    };

    vk::DescriptorSetLayoutCreateInfo layoutInfo{
        .flags = vk::DescriptorSetLayoutCreateFlagBits::ePushDescriptor,
        .bindingCount = 8,
        .pBindings = bindings.data()
    };

    return {vulkan.device(), layoutInfo};
} 

void CellSortStage::writeDescriptorSets(
    vk::raii::CommandBuffer &cmd,
    uint32_t index
) {
    std::array<ComputeShader<PushData>*, 4> shaders = {&histShader, &offsetShader, &scatterShader, &permuteShader};

    vk::Buffer buffers[6] = {
        cellBuffer.handle(),
        histoBuffer.handle(),
        offsetBuffer.handle(),
        sortedBuffer.handle(),
        simData.cells.handle(),
        simData.offsets.handle()
    };

    for(uint32_t i = 0; i < 6; i++){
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
        
        for (ComputeShader<PushData>* shader : shaders){
            shader->pushDescriptorSet(cmd, write);
        }
    }

    std::array<vk::DescriptorBufferInfo, 3> oldInfos{{
        { simData.spherePos[index].handle(), 0, vk::WholeSize },
        { simData.sphereVel[index].handle(), 0, vk::WholeSize },
        { simData.sphereAcc[index].handle(), 0, vk::WholeSize },
    }};

    vk::WriteDescriptorSet oldWrite{
        .dstBinding = 6,
        .dstArrayElement = 0, 
        .descriptorCount = 3,
        .descriptorType = vk::DescriptorType::eStorageBuffer,
        .pBufferInfo = oldInfos.data()
    };

    std::array<vk::DescriptorBufferInfo, 3> newInfos{{
        { simData.spherePos[MAX_FRAMES_IN_FLIGHT].handle(), 0, vk::WholeSize },
        { simData.sphereVel[MAX_FRAMES_IN_FLIGHT].handle(), 0, vk::WholeSize },
        { simData.sphereAcc[MAX_FRAMES_IN_FLIGHT].handle(), 0, vk::WholeSize },
    }};

    vk::WriteDescriptorSet newWrite{
        .dstBinding = 7,
        .dstArrayElement = 0, 
        .descriptorCount = 3,
        .descriptorType = vk::DescriptorType::eStorageBuffer,
        .pBufferInfo = newInfos.data()
    };

    for (ComputeShader<PushData>* shader : shaders){
        shader->pushDescriptorSet(cmd, oldWrite);
        shader->pushDescriptorSet(cmd, newWrite);
    }
}

}