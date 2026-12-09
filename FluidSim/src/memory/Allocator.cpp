#include "Allocator.hpp"

#include "vk_mem_alloc.h"
#include <vulkan/vulkan.hpp>
#include <vulkan/vulkan_core.h>
#include <vulkan/vulkan_raii.hpp>

namespace FluidSim {
    
Allocator::Allocator(
    vk::raii::PhysicalDevice &physicalDevice,
    vk::raii::Device &device,
    vk::raii::Instance &instance
) {
    VmaAllocatorCreateFlags flags = 
        VMA_ALLOCATOR_CREATE_KHR_DEDICATED_ALLOCATION_BIT |
        VMA_ALLOCATOR_CREATE_KHR_BIND_MEMORY2_BIT |
        VMA_ALLOCATOR_CREATE_EXT_MEMORY_BUDGET_BIT |
        VMA_ALLOCATOR_CREATE_BUFFER_DEVICE_ADDRESS_BIT;

    VmaAllocatorCreateInfo allocatorCreateInfo {
        .flags = flags,
        .physicalDevice = *physicalDevice,
        .device = *device,
        .instance = *instance,
        .vulkanApiVersion = VK_API_VERSION_1_4,
    };

    mAllocator = VK_NULL_HANDLE;

    VkResult result = vmaCreateAllocator(
        &allocatorCreateInfo, &mAllocator
    );

    if (result != VK_SUCCESS) {
        throw std::runtime_error("vmaCreateAllocator failed: " +
            std::to_string(result));
    }
}

Allocator::~Allocator() {
    vmaDestroyAllocator(mAllocator);
}

Allocator& Allocator::operator=(Allocator&& other) noexcept {
    if (this != &other) {
        if (mAllocator) {
            vmaDestroyAllocator(mAllocator);
        };

        mAllocator = std::exchange(other.mAllocator, nullptr);
    }
    return *this;
}

}