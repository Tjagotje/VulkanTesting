#include "RenderStage.hpp"
#include "vulkan/vulkan.hpp"

#include <fstream>

namespace FluidSim {

static std::vector<char> readFile(const std::string& filename) {
    std::ifstream file(filename, std::ios::ate | std::ios::binary);

    if (!file.is_open()) {
        throw std::runtime_error("failed to open file!");
    }

    std::vector<char> buffer(file.tellg());
    file.seekg(0, std::ios::beg);
    file.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));
    file.close();

    return buffer;
}
    
vk::raii::ShaderModule RenderStage::readShader(const vk::raii::Device& device, const std::string& filename) {
    auto code = readFile(filename);
    vk::ShaderModuleCreateInfo createInfo{
        .codeSize = code.size() * sizeof(char),
        .pCode = reinterpret_cast<const uint32_t*>(code.data())
    };
    return {device, createInfo};
}

};