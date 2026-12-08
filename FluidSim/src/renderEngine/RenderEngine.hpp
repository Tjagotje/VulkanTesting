#pragma once

// #include "vulkan/vulkan.hpp"
#include "vulkan/vulkan.hpp"
#include <vulkan/vulkan.hpp>
#include <vulkan/vulkan_raii.hpp>
#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#include "memory/Allocator.hpp"

namespace FluidSim {

class RenderEngine {
public:
    RenderEngine() = default;
    ~RenderEngine() = default;

    void init();

private:
    void initGLFW();
    void initVulkan();
    void initAllocator();
    void initCommandBuffers();
    void recreateSwapChain();

    const uint32_t MAX_FRAMES_IN_FLIGHT = 3;

    vk::raii::Context context;
    vk::raii::Instance instance = nullptr;
    vk::raii::DebugUtilsMessengerEXT dbgMsg = nullptr;
    vk::raii::PhysicalDevice physDevice = nullptr;
    vk::raii::Device device = nullptr;

    GLFWwindow *window = nullptr;
    vk::raii::SurfaceKHR surface = nullptr;

    vk::raii::SwapchainKHR swapChain = nullptr;
    vk::SurfaceFormatKHR scSurfaceFormat;
    vk::Extent2D    scExtent;
    std::vector<vk::raii::ImageView> scImageViews;

    uint32_t graphicsQueueIndex;
    vk::raii::CommandPool graphicsCommandPool = nullptr;
    std::vector<vk::raii::CommandBuffer> graphicsCommandBuffers;

    uint32_t computeQueueIndex;
    vk::raii::CommandPool computeCommandPool = nullptr;
    std::vector<vk::raii::CommandBuffer> computeCommandBuffers;


    Allocator allocator;

};

}