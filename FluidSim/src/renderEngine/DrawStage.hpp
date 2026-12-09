#pragma once

#include "RenderStage.hpp"
#include "vulkan/vulkan.hpp"
#include "memory/Image.hpp"
#include "vulkanEngine/VulkanEngine.hpp"

namespace FluidSim {

class DrawStage : public RenderStage {
public:
    DrawStage(const VulkanEngine& vulkan, const Buffer& vertexBuffer, const Buffer& indexBuffer);
    void record(vk::raii::CommandBuffer &cmd, uint32_t imageIndex) override;
    void resize(vk::Extent2D ext) override;
private:
    void createDescriptorSetLayout();
    void createPipeline();
    void createImages();

    void transitionSwapChainWrite();
    void transitionSwapChainPresent();

    Image colorImage;
    Image depthImage;

    const Buffer& vertexBuffer;
    const Buffer& indexBuffer;

    struct PushData {
        glm::mat4 viewproj;
    };
};

}