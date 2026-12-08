#pragma once

// forward declarations: avoids including the huge VMA header here
struct VmaAllocator_T;
struct VmaAllocation_T;
struct VmaAllocatorCreateInfo;
struct VmaAllocationCreateInfo;

namespace FluidSim {

class Allocator {
public:
    Allocator() = default;
    Allocator(
        vk::raii::PhysicalDevice &physicalDevice,
        vk::raii::Device &device,
        vk::raii::Instance &instance
    );
    ~Allocator();

    Allocator(const Allocator&) = delete;
    Allocator& operator=(const Allocator&) = delete;

    Allocator(Allocator&& o) noexcept 
        : mAllocator(std::exchange(o.mAllocator, nullptr)) {}

    Allocator& operator=(Allocator&& other) noexcept;
     
    VmaAllocator_T* handle() const { return mAllocator; }

private:
    VmaAllocator_T* mAllocator = nullptr;
};

}