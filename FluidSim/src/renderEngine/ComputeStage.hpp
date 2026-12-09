#pragma once

#include "RenderStage.hpp"
#include "vulkanEngine/VulkanEngine.hpp"
#include "memory/Buffer.hpp"

namespace FluidSim {

class ComputeStage : public RenderStage {
public:
    ComputeStage(const VulkanEngine& vulkan,
        const std::vector<Buffer>& spherePos,
        const std::vector<Buffer>& sphereVel,
        uint32_t sphereCount
    );
    void record(vk::raii::CommandBuffer &cmd, uint32_t imageIndex, uint32_t frameIndex) override;
    void resize(vk::Extent2D ext) override {};
private:
    void createDescriptorSetLayout();
    void createPipeline();

    uint32_t sphere_count;

    const std::vector<Buffer>& spherePos;
    const std::vector<Buffer>& sphereVel;  

    struct PushData {
        vk::DeviceAddress spherePos;
        vk::DeviceAddress sphereVel;
        float dt;
        uint32_t sphere_count;
    };
};

}