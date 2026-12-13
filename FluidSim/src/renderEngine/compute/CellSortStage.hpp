#pragma once

#include "renderEngine/RenderStage.hpp"
#include "memory/Buffer.hpp"
#include "ComputeShader.hpp"
#include "vulkan/vulkan.hpp"
#include <vulkan/vulkan_raii.hpp>

namespace FluidSim {

constexpr uint32_t cellslices = 20;
constexpr uint32_t cell_count = cellslices*cellslices*cellslices;
constexpr uint32_t groupsize = 256;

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

    bool sorted() { return steps_since_cell_sort == 0; }

private:
    vk::raii::DescriptorSetLayout createDescriptorSetLayout();
    void writeDescriptorSets(
        vk::raii::CommandBuffer &cmd,
        uint32_t index);

    void initBuffers();

    uint32_t group_count = (simData.sphere_count + groupsize - 1) / groupsize;
    uint32_t MAX_FRAMES_IN_FLIGHT;
    uint32_t steps_since_cell_sort = 0;


    vk::raii::DescriptorSetLayout descriptorSetLayout = createDescriptorSetLayout();

    vk::raii::ShaderModule shaderModule 
        = readShader(
        vulkan.device(),
        "src/shaders/cellSortShader.spv"
    );


    Buffer cellBuffer{
        &vulkan.allocator(),
        sizeof(uint32_t) * simData.sphere_count,
        vk::BufferUsageFlagBits::eStorageBuffer,
        BufferType::Device
    };
    Buffer histoBuffer{
        &vulkan.allocator(),
        sizeof(uint32_t) * cell_count,
        vk::BufferUsageFlagBits::eStorageBuffer | vk::BufferUsageFlagBits::eTransferDst,
        BufferType::Device
    };
    Buffer offsetBuffer{
        &vulkan.allocator(),
        sizeof(uint32_t) * cell_count * group_count,
        vk::BufferUsageFlagBits::eStorageBuffer,
        BufferType::Device
    };
    Buffer sortedBuffer{
        &vulkan.allocator(),
        sizeof(uint32_t) * simData.sphere_count,
        vk::BufferUsageFlagBits::eStorageBuffer,
        BufferType::Device
    };


    struct PushData {
        uint32_t sphere_count;
    };

    ComputeShader<PushData> histShader = {
        shaderModule, "buildHistogram",
        descriptorSetLayout, vulkan};
    ComputeShader<PushData> offsetShader = {
        shaderModule, "computeOffsets",
        descriptorSetLayout, vulkan};
    ComputeShader<PushData> scatterShader = {
        shaderModule, "scatter",
        descriptorSetLayout, vulkan};
    ComputeShader<PushData> permuteShader = {
        shaderModule, "permute",
        descriptorSetLayout, vulkan};

};

}