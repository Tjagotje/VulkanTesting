#pragma once

//#include <vulkan/vulkan.hpp>
#include "vulkan/vulkan.hpp"
#include <vulkan/vulkan_core.h>
#include <vulkan/vulkan_raii.hpp>
#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#include "memory/Allocator.hpp"

namespace FluidSim {

class VulkanEngine {
public:
    VulkanEngine();
    ~VulkanEngine() {
        mDevice.waitIdle();
        glfwDestroyWindow(mWindow);
        glfwTerminate();
    };

    // Getters
    GLFWwindow* window() { return mWindow; }
    const vk::raii::Device& device() const  { return mDevice; }
    const vk::raii::SwapchainKHR& swapChain() const { return mSwapChain; }
    const vk::Image& swapChainImage(uint32_t index) const { return mScImages[index]; }
    const vk::ImageView& swapChainImageView(uint32_t index) const { return *mScImageViews[index]; }
    const vk::raii::Queue& graphicsQueue() const { return mGraphicsQueue; }
    const vk::raii::Queue& computeQueue() const { return mComputeQueue; }
    const Allocator& allocator() const { return mAllocator; }

    vk::Extent2D extent() const { return mScExtent; }
    uint32_t frameIndex() const { return mFrameIndex; }
    uint32_t graphicsQueueIndex() const { return mGraphicsQueueIndex; }
    uint32_t computeQueueIndex() const { return mComputeQueueIndex; }
    vk::SurfaceFormatKHR swapChainFormat() const { return mScSurfaceFormat; }

    template <typename T>
    void setName(T handle, const char* name) const {
        mDevice.setDebugUtilsObjectNameEXT({
            .objectType   = T::objectType,
            .objectHandle = reinterpret_cast<uint64_t>(
                static_cast<typename T::CType>(handle)),
            .pObjectName  = name
        });
    }
    
    // public values
    const uint32_t MAX_FRAMES_IN_FLIGHT = 3;

    // Other helper functions
    size_t swapChainSize() { return mScImageViews.size(); }
    void increaseFrameIndex() const { mFrameIndex = (mFrameIndex + 1) % MAX_FRAMES_IN_FLIGHT; }


private:
    void initGLFW();
    void initVulkan();
    void initAllocator();
    void initCommandBuffers();
    void recreateSwapChain();
    void initSyncObjects();

    mutable uint32_t mFrameIndex = 0;

    vk::raii::Context mContext;
    vk::raii::Instance mInstance = nullptr;
    vk::raii::DebugUtilsMessengerEXT mDbgMsg = nullptr;
    vk::raii::PhysicalDevice mPhysDevice = nullptr;
    vk::raii::Device mDevice = nullptr;

    GLFWwindow *mWindow = nullptr;
    vk::raii::SurfaceKHR mSurface = nullptr;

    vk::raii::SwapchainKHR mSwapChain = nullptr;
    vk::SurfaceFormatKHR mScSurfaceFormat;
    vk::Extent2D    mScExtent;
    std::vector<vk::Image> mScImages;
    std::vector<vk::raii::ImageView> mScImageViews;

    vk::raii::Queue mGraphicsQueue = nullptr;
    uint32_t mGraphicsQueueIndex;
    vk::raii::Queue mComputeQueue = nullptr;
    uint32_t mComputeQueueIndex;

    Allocator mAllocator;

    PFN_vkSetDebugUtilsObjectNameEXT mSetName = nullptr;

};

}