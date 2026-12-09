#pragma once

#include <vulkan/vulkan_raii.hpp>

namespace FluidSim {

class RenderStage {
public:
    virtual ~RenderStage() = default;
    virtual void record(vk::raii::CommandBuffer &cmd) = 0;
    virtual void resize(vk::Extent2D) {}
protected:
    vk::raii::ShaderModule readShader(
        const vk::raii::Device& device, const std::string& filename);
};

}