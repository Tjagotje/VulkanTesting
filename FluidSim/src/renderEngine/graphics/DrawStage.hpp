#pragma once

#include "renderEngine/RenderStage.hpp"
#include "renderEngine/SimulationData.hpp"
#include "vulkan/vulkan.hpp"
#include "memory/Image.hpp"
#include "vulkanEngine/VulkanEngine.hpp"
#include <vulkan/vulkan_raii.hpp>

namespace FluidSim {

class DrawStage : public RenderStage {
public:
    DrawStage(const VulkanEngine& vulkan,
        const SimulationData& simData
    );
    void record(
        vk::raii::CommandBuffer &cmd,
        uint32_t imageIndex,
        uint32_t frameIndex,
        float delta_frame
    ) override;
    void resize(vk::Extent2D ext) override;
private:
    void createDescriptorSetLayout();
    void createPipeline();
    void createImages();

    void transitionSwapChainWrite();
    void transitionSwapChainPresent();

    Image depthImage;
    
    vk::raii::DescriptorSetLayout descriptorSetLayout = nullptr;
    vk::raii::Pipeline pipeline = nullptr;
    vk::raii::PipelineLayout pipelineLayout = nullptr;

    struct PushData {
        glm::mat4 view;
        glm::mat4 proj;
        vk::DeviceAddress spherePos;
        vk::DeviceAddress sphereVel;
    };
};

}