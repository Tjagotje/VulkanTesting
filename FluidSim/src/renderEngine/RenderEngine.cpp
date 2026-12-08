#include "RenderEngine.hpp"

#include <vulkan/vulkan.hpp>
#include <vulkan/vulkan_core.h>
#include <vulkan/vulkan_raii.hpp>

#include "memory/Allocator.hpp"
#include "vulkan/vulkan.hpp"

//#include <iostream>

#include <GLFW/glfw3.h>
#include <VkBootstrap.h>
#include <stdexcept>

namespace FluidSim {

void RenderEngine::init() {
    initGLFW();
    initVulkan();
    initAllocator();
    initCommandBuffers();
    recreateSwapChain();
}

void RenderEngine::initGLFW() {
    glfwInit();

    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
    window = glfwCreateWindow(
        900, 900, "Vulkan", nullptr, nullptr
    );
}

void RenderEngine::initVulkan() {

    // Instance + debug
    auto inst_ret = vkb::InstanceBuilder{}
                .set_app_name("FluidSim")
                .request_validation_layers()
                .use_default_debug_messenger()
                .require_api_version(1,4,0)
                .build();
    if (!inst_ret) {
        throw std::runtime_error(inst_ret.error().message());
    }
    vkb::Instance vkbInstance = inst_ret.value();
    instance = vk::raii::Instance(context, vkbInstance.instance);
    dbgMsg = vk::raii::DebugUtilsMessengerEXT(instance, vkbInstance.debug_messenger);


    // Surface
    VkSurfaceKHR _surface;
    if (glfwCreateWindowSurface(*instance, window, nullptr, &_surface) != 0) {
        throw std::runtime_error("failed to create window surface!");
    }
    surface = vk::raii::SurfaceKHR(instance, _surface);

    // physical device
    std::vector<const char*> requiredDeviceExtensions = {
        vk::KHRSwapchainExtensionName,
        vk::KHRPushDescriptorExtensionName,
        // for VMA
        vk::KHRDedicatedAllocationExtensionName,
        vk::KHRBindMemory2ExtensionName,
        vk::EXTMemoryBudgetExtensionName,
        vk::KHRBufferDeviceAddressExtensionName
    };
    auto pd_ret = vkb::PhysicalDeviceSelector{vkbInstance}
        .set_surface(*surface)
        .set_minimum_version(1, 4)
        .set_required_features(
            {.sampleRateShading = true, .samplerAnisotropy=true})
        .set_required_features_11(
            {.shaderDrawParameters = true})
        .set_required_features_12(
            {.bufferDeviceAddress = true})
        .set_required_features_13(
            {.synchronization2 = true, .dynamicRendering = true})
        .add_required_extensions(requiredDeviceExtensions)
        .select();
    if (!pd_ret){
        throw std::runtime_error(pd_ret.error().message());
    }
    auto vkbPhysDevice = pd_ret.value();
    physDevice = vk::raii::PhysicalDevice(instance, vkbPhysDevice);

    auto dev_ret = vkb::DeviceBuilder{vkbPhysDevice}.build();
    if (!dev_ret) {
        throw std::runtime_error(dev_ret.error().message());
    }
    auto vkbDevice = dev_ret.value();
    device = vk::raii::Device(physDevice, vkbDevice.device);

    graphicsQueueIndex = vkbDevice.get_queue_index(vkb::QueueType::graphics).value();
    computeQueueIndex  = vkbDevice.get_queue_index(vkb::QueueType::compute).value();
}

void RenderEngine::recreateSwapChain() {
    vkb::SwapchainBuilder swapchain_builder(
        *physDevice, *device, *surface);
    if (swapChain != nullptr)
        swapchain_builder.set_old_swapchain(*swapChain);
    auto swap_ret = swapchain_builder.build();

    if (!swap_ret){
        throw std::runtime_error(swap_ret.error().message());
    }
    auto vkbSwapChain = swap_ret.value();
    swapChain = vk::raii::SwapchainKHR(device, vkbSwapChain);

    scImageViews.clear();
    auto swap_imageview_ret = vkbSwapChain.get_image_views();
    if (!swap_imageview_ret){
        throw std::runtime_error(swap_imageview_ret.error().message());
    }
    for (auto& view : swap_imageview_ret.value()) {
        scImageViews.emplace_back(device, view);
    }

    scSurfaceFormat.format = static_cast<vk::Format>(vkbSwapChain.image_format);
    scSurfaceFormat.colorSpace = static_cast<vk::ColorSpaceKHR>(vkbSwapChain.color_space);
}

void RenderEngine::initAllocator() {
    allocator = FluidSim::Allocator(
        physDevice, device, instance
    );
}

void RenderEngine::initCommandBuffers() {
    // Pools
    vk::CommandPoolCreateInfo createInfo{
        .flags            = vk::CommandPoolCreateFlagBits::eResetCommandBuffer,
    };

    createInfo.queueFamilyIndex = graphicsQueueIndex;
    graphicsCommandPool = vk::raii::CommandPool(device, createInfo);

    createInfo.queueFamilyIndex = computeQueueIndex;
    computeCommandPool = vk::raii::CommandPool(device, createInfo);

    // Command Buffers
    vk::CommandBufferAllocateInfo allocateInfo{
        .level = vk::CommandBufferLevel::ePrimary,
        .commandBufferCount = MAX_FRAMES_IN_FLIGHT
    };

    allocateInfo.commandPool = graphicsCommandPool;
    graphicsCommandBuffers = vk::raii::CommandBuffers(
        device, allocateInfo
    );

    allocateInfo.commandPool = computeCommandPool;
    computeCommandBuffers = vk::raii::CommandBuffers(
        device, allocateInfo
    );

}


}
