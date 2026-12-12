#include "VulkanEngine.hpp"

#include <iostream>
#include <stdexcept>

#include <VkBootstrap.h>
#include <vulkan/vulkan.hpp>
#include <vulkan/vulkan_core.h>

#include "memory/Allocator.hpp"
#include "vulkan/vulkan.hpp"


namespace FluidSim {

VulkanEngine::VulkanEngine() {
    initGLFW();
    initVulkan();
    initAllocator();
    recreateSwapChain();

    std::cout << "VulkanEngine init succesfull!" << std::endl;
}

void VulkanEngine::initGLFW() {
    glfwInit();

    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
    mWindow = glfwCreateWindow(
        900, 900, "Vulkan", nullptr, nullptr
    );
}

void VulkanEngine::initVulkan() {

    // Instance + debug
    auto res_inst = vkb::InstanceBuilder{}
                .set_app_name("FluidSim")
                .enable_extension(vk::EXTDebugUtilsExtensionName)
                .request_validation_layers()
                .use_default_debug_messenger()
                .require_api_version(1,4,0)
                .build();
    if (!res_inst) {
        throw std::runtime_error(res_inst.error().message());
    }
    vkb::Instance vkbInstance = res_inst.value();
    mInstance = vk::raii::Instance(mContext, vkbInstance.instance);
    mDbgMsg = vk::raii::DebugUtilsMessengerEXT(mInstance, vkbInstance.debug_messenger);


    // Surface
    VkSurfaceKHR _surface;
    if (glfwCreateWindowSurface(*mInstance, mWindow, nullptr, &_surface) != 0) {
        throw std::runtime_error("failed to create window surface!");
    }
    mSurface = vk::raii::SurfaceKHR(mInstance, _surface);

    // physical device
    std::vector<const char*> requiredDeviceExtensions = {
        vk::KHRSwapchainExtensionName,
        vk::KHRPushDescriptorExtensionName,
        // for VMA
        vk::EXTMemoryBudgetExtensionName,
    };
    auto res_pd = vkb::PhysicalDeviceSelector{vkbInstance}
        .set_surface(*mSurface)
        .set_minimum_version(1, 4)
        .set_required_features_11(
            {.shaderDrawParameters = true})
        .set_required_features_12(
            {.bufferDeviceAddress = true})
        .set_required_features_13(
            {.synchronization2 = true, .dynamicRendering = true})
        .add_required_extensions(requiredDeviceExtensions)
        .select();
    if (!res_pd){
        throw std::runtime_error(res_pd.error().message());
    }
    auto vkbPhysDevice = res_pd.value();
    mPhysDevice = vk::raii::PhysicalDevice(mInstance, vkbPhysDevice);

    auto dev_ret = vkb::DeviceBuilder{vkbPhysDevice}.build();
    if (!dev_ret) {
        throw std::runtime_error(dev_ret.error().message());
    }
    auto vkbDevice = dev_ret.value();
    mDevice = vk::raii::Device(mPhysDevice, vkbDevice.device);

    mGraphicsQueue = vk::raii::Queue(
        mDevice, vkbDevice.get_queue(vkb::QueueType::graphics).value());
    mComputeQueue = vk::raii::Queue(
        mDevice, vkbDevice.get_queue(vkb::QueueType::compute).value());

    mGraphicsQueueIndex = vkbDevice.get_queue_index(vkb::QueueType::graphics).value();
    mComputeQueueIndex  = vkbDevice.get_queue_index(vkb::QueueType::compute ).value();

    mSetName = (PFN_vkSetDebugUtilsObjectNameEXT)
        vkGetInstanceProcAddr(*mInstance, "vkSetDebugUtilsObjectNameEXT");
}

void VulkanEngine::recreateSwapChain() {
    vkb::SwapchainBuilder swapchain_builder(
        *mPhysDevice, *mDevice, *mSurface);
    if (*mSwapChain)
        swapchain_builder.set_old_swapchain(*mSwapChain);
    auto swap_ret = swapchain_builder
        .set_desired_present_mode(VK_PRESENT_MODE_IMMEDIATE_KHR)
        .build();

    if (!swap_ret){
        throw std::runtime_error(swap_ret.error().message());
    }
    auto vkbSwapChain = swap_ret.value();
    mSwapChain = vk::raii::SwapchainKHR(mDevice, vkbSwapChain);


    // Swap Chain Images
    mScImages.clear();
    auto swap_image_ret = vkbSwapChain.get_images();
    if (!swap_image_ret){
        throw std::runtime_error(swap_image_ret.error().message());
    }
    for (auto& image : swap_image_ret.value()) {
        mScImages.push_back(image);
    }

    // Swap Chain Image Views
    mScImageViews.clear();
    auto swap_imageview_ret = vkbSwapChain.get_image_views();
    if (!swap_imageview_ret){
        throw std::runtime_error(swap_imageview_ret.error().message());
    }
    for (auto& view : swap_imageview_ret.value()) {
        mScImageViews.emplace_back(mDevice, view);
    }

    mScSurfaceFormat.format = static_cast<vk::Format>(vkbSwapChain.image_format);
    mScSurfaceFormat.colorSpace = static_cast<vk::ColorSpaceKHR>(vkbSwapChain.color_space);
    
    mScExtent = vkbSwapChain.extent;
}

void VulkanEngine::initAllocator() {
    mAllocator = FluidSim::Allocator(
        mPhysDevice, mDevice, mInstance
    );
}

}
