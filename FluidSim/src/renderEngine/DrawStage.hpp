#pragma once

#include "RenderStage.hpp"
#include "vulkan/vulkan.hpp"
#include "memory/Image.hpp"
#include "vulkanEngine/VulkanEngine.hpp"

namespace FluidSim {

class DrawStage : public RenderStage {
public:
    DrawStage(const VulkanEngine& vulkan,
        const std::vector<Buffer>& spherePos,
        const std::vector<Buffer>& sphereVel,
        uint32_t sphereCount
    );
    void record(vk::raii::CommandBuffer &cmd, uint32_t imageIndex, uint32_t frameIndex) override;
    void resize(vk::Extent2D ext) override;
private:
    void createDescriptorSetLayout();
    void createPipeline();
    void createImages();

    void transitionSwapChainWrite();
    void transitionSwapChainPresent();

    Image colorImage;
    Image depthImage;

    uint32_t sphere_count;

    const std::vector<Buffer>& spherePos;
    const std::vector<Buffer>& sphereVel;

    struct PushData {
        glm::mat4 view;
        glm::mat4 proj;
        vk::DeviceAddress spherePos;
        vk::DeviceAddress sphereVel;
    };
};

}